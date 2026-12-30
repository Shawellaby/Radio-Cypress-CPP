#include "aac.h"

size_t AacDecoder::FrameLength(const unsigned char* h) {
    if (h[0] != 0xFF || (h[1] & 0xF6) != 0xF0 || ((h[2] >> 2) & 15) > 12) return 0;
    const size_t n = ((h[3] & 3) << 11) | (h[4] << 3) | (h[5] >> 5);
    return n > 7 ? n : 0;
}

bool AacDecoder::Open(const unsigned char* h) {
    static const UINT32 rates[] = {96000, 88200, 64000, 48000, 44100, 32000,
                                   24000, 22050, 16000, 12000, 11025, 8000, 7350};
    const int profile = (h[2] >> 6) + 1, rate = (h[2] >> 2) & 15;
    const int channels = ((h[2] & 1) << 2) | (h[3] >> 6);

    // HEAACWAVEINFO tail (payload type 1 = ADTS) plus AudioSpecificConfig.
    UINT8 config[14] = {1, 0, 0xFE};
    config[12] = static_cast<UINT8>((profile << 3) | (rate >> 1));
    config[13] = static_cast<UINT8>(((rate & 1) << 7) | (channels << 3));

    Microsoft::WRL::ComPtr<IMFTransform> mft;
    Microsoft::WRL::ComPtr<IMFMediaType> type;
    if (FAILED(CoCreateInstance(CLSID_CMSAACDecMFT, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&mft))) ||
        FAILED(MFCreateMediaType(&type))) return false;
    type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
    type->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    type->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rates[rate]);
    type->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channels);
    type->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 1);
    type->SetBlob(MF_MT_USER_DATA, config, sizeof(config));
    if (FAILED(mft->SetInputType(0, type.Get(), 0))) return false;
    mft_ = mft;
    if (SetOutputType()) return true;
    mft_.Reset();
    return false;
}

bool AacDecoder::SetOutputType() {
    Microsoft::WRL::ComPtr<IMFMediaType> type;
    for (DWORD i = 0; SUCCEEDED(mft_->GetOutputAvailableType(0, i, &type)); ++i) {
        GUID sub{};
        UINT32 bits = 0;
        type->GetGUID(MF_MT_SUBTYPE, &sub);
        type->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, &bits);
        if (sub == MFAudioFormat_PCM && bits == 16 &&
            SUCCEEDED(mft_->SetOutputType(0, type.Get(), 0))) {
            type->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &hz_);
            type->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels_);
            return hz_ > 0 && channels_ > 0;
        }
        type.Reset();
    }
    return false;
}
