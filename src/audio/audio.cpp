#include "audio.h"
#define MINIMP3_ONLY_MP3
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
#include "aac.h"

AudioStream::AudioStream() : ring_(kRing, 0.0f), side_(kRing, 0.0f) {
    event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    thread_ = std::thread([this] { Run(); });
}

AudioStream::~AudioStream() {
    quit_ = true;
    SetEvent(event_);
    thread_.join();
    CloseHandle(event_);
}

void AudioStream::SelectStation(int station) {
    station_ = station;
    SetEvent(event_);
}

std::wstring AudioStream::Status() {
    std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

int AudioStream::Latest(std::vector<double>& out, int count) {
    out.assign(count, 0.0);
    std::lock_guard<std::mutex> lock(mutex_);
    MMTIME t{};
    t.wType = TIME_SAMPLES;
    if (!wave_ || waveOutGetPosition(wave_, &t, sizeof(t)) != MMSYSERR_NOERROR)
        return hz_;
    const long long start = base_ + t.u.sample - count;
    for (int n = 0; n < count; ++n)
        if (start + n >= 0) out[n] = At(start + n);
    return hz_;
}

int AudioStream::LatestStereo(std::vector<double>& left, std::vector<double>& right, int count) {
    left.assign(count, 0.0);
    right.assign(count, 0.0);
    std::lock_guard<std::mutex> lock(mutex_);
    MMTIME t{};
    t.wType = TIME_SAMPLES;
    if (!wave_ || waveOutGetPosition(wave_, &t, sizeof(t)) != MMSYSERR_NOERROR) return hz_;
    const long long start = base_ + t.u.sample - count;
    for (int n = 0; n < count; ++n) {
        const long long i = start + n;
        if (i < 0) continue;
        left[n] = At(i) + side_[i & (kRing - 1)];
        right[n] = At(i) - side_[i & (kRing - 1)];
    }
    return hz_;
}

int AudioStream::Snapshot(std::vector<double>& out, int count, int warm) {
    out.assign(warm + count, 0.0);
    std::lock_guard<std::mutex> lock(mutex_);
    if (!wave_) return 44100;
    MMTIME t{};
    t.wType = TIME_SAMPLES;
    if (waveOutGetPosition(wave_, &t, sizeof(t)) != MMSYSERR_NOERROR) return hz_;
    const long long end = base_ + t.u.sample;
    long long start = end - count;
    for (long long i = start; i > start - 1500 && i > 0; --i) {
        if (At(i - 1) <= 0 && At(i) > 0) { start = i; break; }
    }
    for (int n = 0; n < warm + count; ++n) {
        const long long i = start - warm + n;
        if (i >= 0) out[n] = At(i);
    }
    return hz_;
}

const wchar_t* AudioStream::StationName() const {
    static const wchar_t* const names[] = {L"80's Music", L"Cypress Radio", L"70's Music",
        L"The Music - Dance, House and Techno. Live DJs", L"Ethereal Radio",
        L"Move Da House", L"Pure Country"};
    return names[station_];
}

void AudioStream::SetStatus(const std::wstring& s) {
    std::lock_guard<std::mutex> lock(mutex_);
    status_ = s;
}

void AudioStream::Run() {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const HRESULT mf = MFStartup(MF_VERSION);
    while (!quit_) {
        active_ = station_;
        Connect();
        CloseOutput();
        for (int i = 0; i < 30 && !Stop(); ++i) Sleep(100);  // then retry
    }
    if (SUCCEEDED(mf)) MFShutdown();
    if (SUCCEEDED(com)) CoUninitialize();
}

void AudioStream::Connect() {
    static const Station stations[] = {
        // "/;" asks SHOUTcast servers for audio instead of the status page.
        {L"ssl.nexuscast.com", 9044, L"/;", WINHTTP_FLAG_SECURE},
        {L"CypressRadio.org", 8000, L"/stream", 0},  // plain HTTP
        {L"ice3.securenetsystems.net", 443, L"/S70S", WINHTTP_FLAG_SECURE},
        {L"uk6.internet-radio.com", 8172, L"/live", 0},
        {L"us4.internet-radio.com", 8073, L"/live", 0},
        {L"uk7.internet-radio.com", 8000, L"/stream;", 0},
        {L"ice23.securenetsystems.net", 443, L"/QXFM", WINHTTP_FLAG_SECURE},
    };
    const Station& st = stations[active_];
    SetStatus(L"Connecting to " + std::wstring(st.host) + L"...");
    HINTERNET session = WinHttpOpen(L"Oscilloscope/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!session) return SetStatus(L"WinHTTP failed to start");
    WinHttpSetTimeouts(session, 5000, 5000, 5000, 5000);
    HINTERNET conn = WinHttpConnect(session, st.host, st.port, 0);
    HINTERNET req = conn ? WinHttpOpenRequest(conn, L"GET", st.path, nullptr,
        nullptr, nullptr, st.flags) : nullptr;

    if (req && WinHttpSendRequest(req, nullptr, 0, nullptr, 0, 0, 0) &&
        WinHttpReceiveResponse(req, nullptr)) {
        wchar_t type[128] = L"unknown";
        DWORD size = sizeof(type);
        WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_TYPE, nullptr, type, &size, nullptr);
        DWORD code = 0;
        size = sizeof(code);
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            nullptr, &code, &size, nullptr);
        if (code == 200 && std::wstring(type).find(L"mpeg") != std::wstring::npos) {
            Decode(req);
        } else if (code == 200 && std::wstring(type).find(L"aac") != std::wstring::npos) {
            DecodeAac(req);
        } else {
            SetStatus(L"Unsupported stream: HTTP " + std::to_wstring(code) + L", " + type);
        }
    } else {
        SetStatus(L"Connection failed, error " + std::to_wstring(GetLastError()));
    }
    if (req) WinHttpCloseHandle(req);
    if (conn) WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);
}

void AudioStream::Decode(HINTERNET req) {
    mp3dec_t dec;
    mp3dec_init(&dec);
    std::vector<unsigned char> data;
    unsigned char chunk[4096];
    short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    int hz = 0, channels = 0;

    while (!Stop()) {
        DWORD got = 0;
        if (!WinHttpReadData(req, chunk, sizeof(chunk), &got) || got == 0)
            return SetStatus(L"Stream dropped, reconnecting...");
        data.insert(data.end(), chunk, chunk + got);

        // Keep several frames buffered so the decoder can stay in sync.
        size_t used = 0;
        while (!Stop() && data.size() - used > 16384) {
            mp3dec_frame_info_t info{};
            const int samples = mp3dec_decode_frame(&dec, data.data() + used,
                static_cast<int>(data.size() - used), pcm, &info);
            if (info.frame_bytes == 0) break;
            used += info.frame_bytes;
            if (samples == 0) continue;
            if (info.hz != hz || info.channels != channels) {
                hz = info.hz;
                channels = info.channels;
                if (!OpenOutput(hz, channels)) return SetStatus(L"No audio output");
                SetStatus(L"MP3  " + std::to_wstring(info.bitrate_kbps) + L" kbps");
            }
            Play(pcm, samples, channels);
        }
        data.erase(data.begin(), data.begin() + used);
    }
}

void AudioStream::DecodeAac(HINTERNET req) {
    AacDecoder decoder;
    std::vector<unsigned char> data;
    unsigned char chunk[4096];
    int hz = 0, channels = 0;
    bool ok = true;
    // ADTS frames do not state a bitrate, so take the one the server advertises.
    std::wstring format = L"AAC";
    wchar_t br[32]{};
    DWORD size = sizeof(br);
    if (WinHttpQueryHeaders(req, WINHTTP_QUERY_CUSTOM, L"icy-br", br, &size, nullptr) &&
        _wtoi(br) > 0)
        format += L"  " + std::to_wstring(_wtoi(br)) + L" kbps";
    auto sink = [&](const short* pcm, int samples, int rate, int ch) {
        if (rate != hz || ch != channels) {
            hz = rate;
            channels = ch;
            if (!OpenOutput(hz, channels)) { ok = false; return; }
            SetStatus(format);
        }
        if (ok) Play(pcm, samples, channels);
    };

    while (!Stop()) {
        DWORD got = 0;
        if (!WinHttpReadData(req, chunk, sizeof(chunk), &got) || got == 0)
            return SetStatus(L"Stream dropped, reconnecting...");
        data.insert(data.end(), chunk, chunk + got);

        size_t used = 0;
        while (!Stop() && data.size() - used >= 7) {
            const size_t n = AacDecoder::FrameLength(&data[used]);
            if (n == 0) { ++used; continue; }           // resync
            if (data.size() - used < n + 7) break;      // need more data
            if (!AacDecoder::FrameLength(&data[used + n])) { ++used; continue; }
            if (!decoder.Decode(&data[used], n, sink) || !ok)
                return SetStatus(L"AAC decode or audio output failed");
            used += n;
        }
        data.erase(data.begin(), data.begin() + used);
    }
}

bool AudioStream::OpenOutput(int hz, int channels) {
    CloseOutput();
    WAVEFORMATEX f{};
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = static_cast<WORD>(channels);
    f.nSamplesPerSec = hz;
    f.wBitsPerSample = 16;
    f.nBlockAlign = static_cast<WORD>(channels * 2);
    f.nAvgBytesPerSec = hz * f.nBlockAlign;
    std::lock_guard<std::mutex> lock(mutex_);
    base_ = written_;
    hz_ = hz;
    next_ = 0;
    return waveOutOpen(&wave_, WAVE_MAPPER, &f, reinterpret_cast<DWORD_PTR>(event_),
                       0, CALLBACK_EVENT) == MMSYSERR_NOERROR;
}

void AudioStream::Play(const short* pcm, int samples, int channels) {
    WAVEHDR& h = headers_[next_];
    // Wait until the device has finished with this buffer.
    while ((h.dwFlags & WHDR_PREPARED) && !(h.dwFlags & WHDR_DONE) && !Stop())
        WaitForSingleObject(event_, 100);
    if (Stop()) return;
    if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(wave_, &h, sizeof(h));

    buffers_[next_].assign(pcm, pcm + samples * channels);
    h = WAVEHDR{};
    h.lpData = reinterpret_cast<LPSTR>(buffers_[next_].data());
    h.dwBufferLength = static_cast<DWORD>(samples * channels * sizeof(short));
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (int i = 0; i < samples; ++i) {
            const int left = pcm[i * channels];
            const int right = pcm[i * channels + channels - 1];
            side_[written_ & (kRing - 1)] = (left - right) / 65536.0f;
            ring_[written_++ & (kRing - 1)] = (left + right) / 65536.0f;
        }
    }
    waveOutPrepareHeader(wave_, &h, sizeof(h));
    waveOutWrite(wave_, &h, sizeof(h));
    next_ = (next_ + 1) % kBuffers;
}

void AudioStream::CloseOutput() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!wave_) return;
    waveOutReset(wave_);
    for (auto& h : headers_) {
        if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(wave_, &h, sizeof(h));
        h = WAVEHDR{};
    }
    waveOutClose(wave_);
    wave_ = nullptr;
}
