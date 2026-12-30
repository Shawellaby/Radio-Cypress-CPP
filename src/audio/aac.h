// ADTS AAC / AAC+ decoding with the Windows Media Foundation decoder.
#pragma once
#include <windows.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mftransform.h>
#include <wmcodecdsp.h>
#include <wrl/client.h>

#include <cstring>

class AacDecoder {
public:
    // Length of the ADTS frame starting at h (needs 7 bytes), or 0 if not a header.
    static size_t FrameLength(const unsigned char* h);

    // Decodes one ADTS frame. sink(pcm, samplesPerChannel, hz, channels)
    // is called for each block of 16-bit PCM. Returns false on failure.
    template <class Sink>
    bool Decode(const unsigned char* frame, size_t size, Sink sink) {
        if (!mft_ && !Open(frame)) return false;

        Microsoft::WRL::ComPtr<IMFSample> in;
        Microsoft::WRL::ComPtr<IMFMediaBuffer> buffer;
        BYTE* p = nullptr;
        if (FAILED(MFCreateMemoryBuffer(static_cast<DWORD>(size), &buffer)) ||
            FAILED(buffer->Lock(&p, nullptr, nullptr))) return false;
        std::memcpy(p, frame, size);
        buffer->Unlock();
        buffer->SetCurrentLength(static_cast<DWORD>(size));
        if (FAILED(MFCreateSample(&in)) || FAILED(in->AddBuffer(buffer.Get())) ||
            FAILED(mft_->ProcessInput(0, in.Get(), 0))) return false;

        for (;;) {
            MFT_OUTPUT_STREAM_INFO info{};
            if (FAILED(mft_->GetOutputStreamInfo(0, &info))) return false;
            Microsoft::WRL::ComPtr<IMFSample> out;
            Microsoft::WRL::ComPtr<IMFMediaBuffer> pcm;
            if (FAILED(MFCreateSample(&out)) ||
                FAILED(MFCreateMemoryBuffer(info.cbSize, &pcm)) ||
                FAILED(out->AddBuffer(pcm.Get()))) return false;

            MFT_OUTPUT_DATA_BUFFER data{};
            data.pSample = out.Get();
            DWORD status = 0;
            const HRESULT hr = mft_->ProcessOutput(0, 1, &data, &status);
            if (data.pEvents) data.pEvents->Release();
            if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT) return true;
            if (hr == MF_E_TRANSFORM_STREAM_CHANGE) {  // e.g. AAC+ doubles the rate
                if (!SetOutputType()) return false;
                continue;
            }
            if (FAILED(hr)) return false;

            DWORD bytes = 0;
            if (FAILED(pcm->Lock(&p, nullptr, &bytes))) return false;
            sink(reinterpret_cast<const short*>(p),
                 static_cast<int>(bytes / (2 * channels_)),
                 static_cast<int>(hz_), static_cast<int>(channels_));
            pcm->Unlock();
        }
    }

private:
    bool Open(const unsigned char* h);

    bool SetOutputType();

    Microsoft::WRL::ComPtr<IMFTransform> mft_;
    UINT32 hz_ = 0, channels_ = 0;
};
