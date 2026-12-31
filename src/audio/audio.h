// Streams MP3 or AAC (WinHTTP), decodes (minimp3 / Media Foundation), plays (waveOut)
// and exposes the samples that are audible right now.
#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <winhttp.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class AudioStream {
public:
    AudioStream();
    ~AudioStream();

    // 0 to 6; the worker thread notices the change and reconnects.
    void SelectStation(int station);

    // Format and bitrate of the stream, or what is going wrong with it.
    std::wstring Status();

    const wchar_t* StationName() const;

    // The `count` samples that were played most recently. Returns the sample rate.
    int Latest(std::vector<double>& out, int count);

    // Like Latest, but with the two channels kept apart.
    int LatestStereo(std::vector<double>& left, std::vector<double>& right, int count);

    // Copies `count` samples ending near the playback position, starting on a
    // rising zero crossing so that steady tones hold still. `warm` extra samples
    // come first, to settle filters. Returns the sample rate.
    int Snapshot(std::vector<double>& out, int count, int warm);

private:
    static constexpr int kRing = 1 << 18, kBuffers = 32;

    struct Station {
        const wchar_t* host;
        INTERNET_PORT port;
        const wchar_t* path;
        DWORD flags;
    };

    bool Stop() const { return quit_ || station_ != active_; }

    float At(long long i) const { return ring_[i & (kRing - 1)]; }

    void SetStatus(const std::wstring& s);

    void Run();

    void Connect();

    void Decode(HINTERNET req);

    void DecodeAac(HINTERNET req);

    bool OpenOutput(int hz, int channels);

    void Play(const short* pcm, int samples, int channels);

    void CloseOutput();

    std::atomic<bool> quit_{false};
    std::atomic<int> station_{0};
    int active_ = 0;  // used by the worker thread only
    std::mutex mutex_;
    std::wstring status_;
    std::vector<float> ring_, side_;  // (L+R)/2 and (L-R)/2
    long long written_ = 0, base_ = 0;
    int hz_ = 44100;
    HWAVEOUT wave_ = nullptr;
    HANDLE event_ = nullptr;
    WAVEHDR headers_[kBuffers]{};
    std::vector<short> buffers_[kBuffers];
    int next_ = 0;
    std::thread thread_;  // declared last: uses everything above
};
