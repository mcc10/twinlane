#include <juce_core/juce_core.h>
#include "Model.h"

// M4A and AAC, by Windows itself: it has the decoder, and no other is free of patents and conditions. Its libraries are looked for when they are
// needed, because the N editions of Windows do not have them and Twinlane has to start there too.
#if JUCE_WINDOWS
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
 #include <initguid.h>
 #include <mfapi.h>
 #include <mfidl.h>
 #include <mfreadwrite.h>
#endif
namespace tl
{
#if JUCE_WINDOWS
template <typename T> struct Held { T* p = nullptr; ~Held() { if (p != nullptr) p->Release(); } T** operator&() { return &p; } T* operator->() const { return p; } };
SamplePtr loadWithWindows (const juce::File& f, double maxSeconds)
{
    static const auto plat = LoadLibraryW (L"mfplat.dll"), rw = LoadLibraryW (L"mfreadwrite.dll"); if (plat == nullptr || rw == nullptr) return nullptr;
    static const auto startup = (decltype (&MFStartup)) (void*) GetProcAddress (plat, "MFStartup"); static const auto newType = (decltype (&MFCreateMediaType)) (void*) GetProcAddress (plat, "MFCreateMediaType"); static const auto newReader = (decltype (&MFCreateSourceReaderFromURL)) (void*) GetProcAddress (rw, "MFCreateSourceReaderFromURL"); if (! startup || ! newType || ! newReader) return nullptr;
    const HRESULT com = CoInitializeEx (nullptr, COINIT_MULTITHREADED); struct Com { HRESULT r; ~Com() { if (SUCCEEDED (r)) CoUninitialize(); } } done { com }; static const HRESULT up = startup (MF_VERSION, MFSTARTUP_LITE); if (FAILED (up)) return nullptr;
    Held<IMFSourceReader> r; if (FAILED (newReader (f.getFullPathName().toWideCharPointer(), nullptr, &r))) return nullptr; const DWORD stream = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM; r->SetStreamSelection ((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE); r->SetStreamSelection (stream, TRUE);
    Held<IMFMediaType> want, is; if (FAILED (newType (&want))) return nullptr; want->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio); want->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_Float); if (FAILED (r->SetCurrentMediaType (stream, nullptr, want.p)) || FAILED (r->GetCurrentMediaType (stream, &is))) return nullptr;
    UINT32 rate = 0, chans = 0; is->GetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate); is->GetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, &chans); if (rate < 1000 || chans < 1 || chans > 16) return nullptr; const size_t most = std::min ((size_t) 1 << 28, maxSeconds > 0 ? (size_t) (maxSeconds * rate) : (size_t) 1 << 28); std::vector<float> all[2];
    while (all[0].size() < most)
    {
        DWORD flags = 0; Held<IMFSample> s; if (FAILED (r->ReadSample (stream, 0, nullptr, &flags, nullptr, &s)) || (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)) != 0) break; if (s.p == nullptr) continue;
        Held<IMFMediaBuffer> b; if (FAILED (s->ConvertToContiguousBuffer (&b))) break; BYTE* d = nullptr; DWORD n = 0; if (FAILED (b->Lock (&d, nullptr, &n))) break; const auto* x = (const float*) d; const size_t frames = n / 4 / chans; for (size_t i = 0; i < frames && all[0].size() < most; ++i) for (UINT32 c = 0; c < std::min (2u, chans); ++c) all[c].push_back (x[i * chans + c]); b->Unlock();
    }
    if (all[0].size() < 2) return nullptr; auto d = std::make_shared<SampleData>(); const int ch = chans > 1 ? 2 : 1; d->audio.setSize (ch, (int) all[0].size()); for (int c = 0; c < ch; ++c) d->audio.copyFrom (c, 0, all[c].data(), (int) all[c].size()); d->rate = rate; d->name = f.getFileNameWithoutExtension(); d->buildPeaks(); return d;
}
const char* windowsSounds() { return ".m4a;.aac;.mp4;.m4b;.3gp"; }
#else
SamplePtr loadWithWindows (const juce::File&, double) { return nullptr; }
const char* windowsSounds() { return ""; }
#endif
} // namespace tl
