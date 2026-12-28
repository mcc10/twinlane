#include "Media.h"
#if JUCE_WINDOWS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
#include <propvarutil.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
// Windows: Media Foundation reads and writes video. Its libraries are looked for when they are needed, because the N editions of Windows do not have them.
namespace tv
{
using Microsoft::WRL::ComPtr;
#define TV_CALL(lib, name) const decltype (&::name) name = lib != nullptr ? (decltype (&::name)) (void*) GetProcAddress (lib, #name) : nullptr;
struct Mf
{
    HMODULE plat = LoadLibraryW (L"mfplat.dll"), rw = LoadLibraryW (L"mfreadwrite.dll"); bool ok = false;
    TV_CALL (plat, MFStartup) TV_CALL (plat, MFCreateMediaType) TV_CALL (plat, MFCreateAttributes) TV_CALL (plat, MFCreateSample) TV_CALL (plat, MFCreateMemoryBuffer) TV_CALL (rw, MFCreateSourceReaderFromURL) TV_CALL (rw, MFCreateSinkWriterFromURL) TV_CALL (rw, MFCreateSourceReaderFromMediaSource)
    HMODULE cam = LoadLibraryW (L"mf.dll"); TV_CALL (cam, MFEnumDeviceSources)
    Mf() { ok = MFStartup && MFCreateMediaType && MFCreateAttributes && MFCreateSample && MFCreateMemoryBuffer && MFCreateSourceReaderFromURL && MFCreateSinkWriterFromURL && SUCCEEDED (MFStartup (MF_VERSION, MFSTARTUP_LITE)); }
    static const Mf& get() { static const Mf m; return m; }
};
static const char* const kMissing = "This edition of Windows has no video support. Install Microsoft's free Media Feature Pack, then try again";
constexpr DWORD kVideoStream = (DWORD) MF_SOURCE_READER_FIRST_VIDEO_STREAM, kSoundStream = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM, kAll = (DWORD) MF_SOURCE_READER_ALL_STREAMS;
static String why (HRESULT r) { return " (Windows error " + String::toHexString ((int) r) + ")"; }

struct WinReader : VideoReader
{
    ComPtr<IMFSourceReader> r; int fw = 0, fh = 0, cx = 0, cy = 0, turn = 0; LONG stride = 0; struct Got { ComPtr<IMFSample> s; double t = -1; } cur, next; bool ended = false; FramePtr last; double lastT = -1; int lastDown = 0;
    bool open (const File& f, String& e)
    {
        const auto& m = Mf::get(); if (! m.ok) { e = kMissing; return false; } ComPtr<IMFAttributes> a; m.MFCreateAttributes (&a, 1); a->SetUINT32 (MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
        HRESULT h = m.MFCreateSourceReaderFromURL (f.getFullPathName().toWideCharPointer(), a.Get(), &r); if (FAILED (h)) { e = "Windows cannot open this kind of file" + why (h); return false; }
        PROPVARIANT d; PropVariantInit (&d); if (SUCCEEDED (r->GetPresentationAttribute ((DWORD) MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &d)) && d.vt == VT_UI8) info.seconds = (double) d.uhVal.QuadPart / 1.0e7; PropVariantClear (&d);
        ComPtr<IMFMediaType> n; if (SUCCEEDED (r->GetNativeMediaType (kSoundStream, 0, &n))) info.audio = true; n.Reset(); if (FAILED (r->GetNativeMediaType (kVideoStream, 0, &n))) { e = "There is no video in it"; return false; }
        UINT32 q = 0, p = 0; if (SUCCEEDED (MFGetAttributeRatio (n.Get(), MF_MT_FRAME_RATE, &q, &p)) && p > 0 && q > 0) info.fps = (double) q / p; turn = (int) MFGetAttributeUINT32 (n.Get(), MF_MT_VIDEO_ROTATION, 0) / 90 % 4;
        r->SetStreamSelection (kAll, FALSE); r->SetStreamSelection (kVideoStream, TRUE); ComPtr<IMFMediaType> want; m.MFCreateMediaType (&want); want->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Video); want->SetGUID (MF_MT_SUBTYPE, MFVideoFormat_RGB32);
        h = r->SetCurrentMediaType (kVideoStream, nullptr, want.Get()); if (FAILED (h)) { e = "Windows has no decoder for this video. For HEVC, get Microsoft's HEVC Video Extensions" + why (h); return false; } if (! shape()) { e = "The size of the video is not known"; return false; } info.video = true; return true;
    }
    bool shape()
    {
        ComPtr<IMFMediaType> t; if (FAILED (r->GetCurrentMediaType (kVideoStream, &t))) return false; UINT32 w = 0, h = 0; if (FAILED (MFGetAttributeSize (t.Get(), MF_MT_FRAME_SIZE, &w, &h)) || w < 1 || h < 1 || w > 16384 || h > 16384) return false; fw = (int) w; fh = (int) h; int vw = fw, vh = fh; cx = cy = 0;
        MFVideoArea ar; for (const GUID* g : { &MF_MT_MINIMUM_DISPLAY_APERTURE, &MF_MT_GEOMETRIC_APERTURE }) if (SUCCEEDED (t->GetBlob (*g, (UINT8*) &ar, sizeof ar, nullptr)) && ar.Area.cx > 0 && ar.Area.cy > 0 && ar.OffsetX.value + ar.Area.cx <= fw && ar.OffsetY.value + ar.Area.cy <= fh) { cx = ar.OffsetX.value; cy = ar.OffsetY.value; vw = ar.Area.cx; vh = ar.Area.cy; break; }
        UINT32 s = 0; stride = SUCCEEDED (t->GetUINT32 (MF_MT_DEFAULT_STRIDE, &s)) ? (LONG) (INT32) s : (LONG) fw * 4; showW = vw; showH = vh; info.w = turn & 1 ? vh : vw; info.h = turn & 1 ? vw : vh; return true;
    }
    int showW = 0, showH = 0;
    Got read()
    {
        while (! ended) { DWORD flags = 0; LONGLONG t = 0; ComPtr<IMFSample> s; if (FAILED (r->ReadSample (kVideoStream, 0, nullptr, &flags, &t, &s)) || (flags & MF_SOURCE_READERF_ERROR)) { ended = true; break; } if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) shape(); if (flags & MF_SOURCE_READERF_ENDOFSTREAM) ended = true; if (s) return { s, (double) t / 1.0e7 }; } return {};
    }
    FramePtr at (double sec, int want) override
    {
        const double half = 0.25 / info.fps; sec += half; // files round their times
        if (! cur.s || sec < cur.t || (next.s && sec > next.t + 2)) { PROPVARIANT p; PropVariantInit (&p); p.vt = VT_I8; p.hVal.QuadPart = (LONGLONG) (std::max (0.0, sec - half) * 1.0e7); r->SetCurrentPosition (GUID_NULL, p); PropVariantClear (&p); ended = false; cur = read(); next = read(); }
        while (next.s && next.t <= sec) { cur = next; next = read(); } if (! cur.s) return last; int down = 1; while (info.h / (down * 2) >= want && down < 8) down *= 2; if (last && lastT == cur.t && lastDown == down) return last;
        if (auto f = convert (cur.s.Get(), down)) { last = f; lastT = cur.t; lastDown = down; } return last;
    }
    FramePtr convert (IMFSample* s, int down)
    {
        ComPtr<IMFMediaBuffer> b; if (FAILED (s->ConvertToContiguousBuffer (&b))) return nullptr; BYTE* d = nullptr; DWORD n = 0; if (FAILED (b->Lock (&d, nullptr, &n))) return nullptr; const LONG pitch = std::abs (stride); if ((juce::int64) n < (juce::int64) pitch * fh) { b->Unlock(); return nullptr; }
        const int w = std::max (1, showW / down), h = std::max (1, showH / down); auto f = std::make_shared<Frame> (turn & 1 ? h : w, turn & 1 ? w : h); auto line = [&] (int y) { y += cy; return (const juce::uint8*) d + (size_t) pitch * (size_t) (stride < 0 ? fh - 1 - y : y) + cx * 4; };
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        {
            juce::uint8* o = turn == 0 ? f->row (y) + x * 4 : turn == 1 ? f->row (x) + (h - 1 - y) * 4 : turn == 2 ? f->row (h - 1 - y) + (w - 1 - x) * 4 : f->row (w - 1 - x) + y * 4;
            if (down == 1) { const auto* q = line (y) + x * 4; o[0] = q[0]; o[1] = q[1]; o[2] = q[2]; } else { const int k = down / 2; const auto *p = line (y * down) + x * down * 4, *q = line (y * down + k) + x * down * 4; for (int c = 0; c < 3; ++c) o[c] = (juce::uint8) ((p[c] + p[k * 4 + c] + q[c] + q[k * 4 + c] + 2) >> 2); } o[3] = 255;
        }
        b->Unlock(); return f;
    }
};
std::unique_ptr<VideoReader> openVideo (const File& f, String& e) { auto r = std::make_unique<WinReader>(); return r->open (f, e) ? std::move (r) : nullptr; }
MediaInfo probe (const File& f)
{
    WinReader r; String e; if (r.open (f, e)) return r.info; MediaInfo i = r.info; i.video = false; i.error = e; return i;
}
SoundPtr soundOfVideo (const File& f)
{
    const auto& m = Mf::get(); if (! m.ok) return nullptr; ComPtr<IMFSourceReader> r; if (FAILED (m.MFCreateSourceReaderFromURL (f.getFullPathName().toWideCharPointer(), nullptr, &r))) return nullptr; r->SetStreamSelection (kAll, FALSE); if (FAILED (r->SetStreamSelection (kSoundStream, TRUE))) return nullptr;
    ComPtr<IMFMediaType> want, is; m.MFCreateMediaType (&want); want->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio); want->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_Float); if (FAILED (r->SetCurrentMediaType (kSoundStream, nullptr, want.Get())) || FAILED (r->GetCurrentMediaType (kSoundStream, &is))) return nullptr;
    const UINT32 rate = MFGetAttributeUINT32 (is.Get(), MF_MT_AUDIO_SAMPLES_PER_SECOND, 0), ch = MFGetAttributeUINT32 (is.Get(), MF_MT_AUDIO_NUM_CHANNELS, 0); if (rate < 1000 || ch < 1 || ch > 16) return nullptr; auto s = std::make_shared<Sound>(); s->rate = rate; bool first = true;
    while (s->size() < (size_t) rate * 7200)
    {
        DWORD flags = 0; LONGLONG t = 0; ComPtr<IMFSample> x; if (FAILED (r->ReadSample (kSoundStream, 0, nullptr, &flags, &t, &x)) || (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED))) break;
        if (x) { if (first) { first = false; if (t > 0) for (auto& c : s->x) c.resize ((size_t) ((double) t / 1.0e7 * rate)); } ComPtr<IMFMediaBuffer> b; BYTE* d = nullptr; DWORD n = 0; if (FAILED (x->ConvertToContiguousBuffer (&b)) || FAILED (b->Lock (&d, nullptr, &n))) break; const auto* p = (const float*) d; for (size_t i = 0; i + ch <= n / 4; i += ch) for (UINT32 c = 0; c < 2; ++c) s->x[c].push_back ((juce::int16) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, p[i + std::min (c, ch - 1)]) * 32767)); b->Unlock(); }
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
    }
    if (s->size() < 2) return nullptr; s->measure(); return s;
}

struct WinWriter : MovieWriter
{
    ComPtr<IMFSinkWriter> k; DWORD vs = 0, as = 0; int w = 0, h = 0, fps = 30; juce::int64 frames = 0, samples = 0; bool snd = false, open = false; std::vector<juce::int16> held; juce::SharedResourcePointer<Pool> pool; ~WinWriter() override { if (open) k->Finalize(); }
    bool bad (HRESULT r, const char* what) { if (SUCCEEDED (r)) return false; error = String (what) + why (r); return true; }
    bool start (const File& f, double q)
    {
        const auto& m = Mf::get(); if (! m.ok) { error = kMissing; return false; } f.deleteFile(); ComPtr<IMFAttributes> a; m.MFCreateAttributes (&a, 3); a->SetUINT32 (MF_LOW_LATENCY, TRUE); a->SetUINT32 (MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, FALSE); a->SetUINT32 (MF_SINK_WRITER_DISABLE_THROTTLING, TRUE); // Windows' own encoder gives the same result on every computer
        if (bad (m.MFCreateSinkWriterFromURL (f.getFullPathName().toWideCharPointer(), nullptr, a.Get(), &k), "The file could not be made")) return false; auto kind = [&] (ComPtr<IMFMediaType>& t, const GUID& sub) { m.MFCreateMediaType (&t); t->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetGUID (MF_MT_SUBTYPE, sub); t->SetUINT32 (MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive); MFSetAttributeSize (t.Get(), MF_MT_FRAME_SIZE, (UINT32) w, (UINT32) h); MFSetAttributeRatio (t.Get(), MF_MT_FRAME_RATE, (UINT32) fps, 1); MFSetAttributeRatio (t.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1); t->SetUINT32 (MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709); t->SetUINT32 (MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709); t->SetUINT32 (MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709); t->SetUINT32 (MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235); };
        ComPtr<IMFMediaType> o, i; kind (o, MFVideoFormat_H264); o->SetUINT32 (MF_MT_AVG_BITRATE, (UINT32) juce::jlimit (1.0e6, 8.0e7, w * (double) h * fps * 0.13 * q)); o->SetUINT32 (MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High); if (bad (k->AddStream (o.Get(), &vs), "This size of video cannot be made")) return false; kind (i, MFVideoFormat_NV12); i->SetUINT32 (MF_MT_DEFAULT_STRIDE, (UINT32) w); ComPtr<IMFAttributes> how; m.MFCreateAttributes (&how, 3); how->SetUINT32 (CODECAPI_AVEncMPVDefaultBPictureCount, 0); /* pictures that wait for later ones would make all of them one late against the sound */ if (q > 2) { how->SetUINT32 (CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_Quality); how->SetUINT32 (CODECAPI_AVEncCommonQuality, q > 2.5 ? 92 : 80); } // as many bits as the picture needs, not so many a second
        if (FAILED (k->SetInputMediaType (vs, i.Get(), how.Get())) && bad (k->SetInputMediaType (vs, i.Get(), nullptr), "Windows' video encoder did not start")) return false;
        if (snd) { ComPtr<IMFMediaType> x, y; auto au = [&] (ComPtr<IMFMediaType>& t, const GUID& sub) { m.MFCreateMediaType (&t); t->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio); t->SetGUID (MF_MT_SUBTYPE, sub); t->SetUINT32 (MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000); t->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, 2); }; au (x, MFAudioFormat_AAC); x->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000); au (y, MFAudioFormat_PCM); y->SetUINT32 (MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); y->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 192000); if (bad (k->AddStream (x.Get(), &as), "The sound could not be added") || bad (k->SetInputMediaType (as, y.Get(), nullptr), "Windows' sound encoder did not start")) return false; }
        if (bad (k->BeginWriting(), "The file could not be started")) return false; open = true; return true;
    }
    bool send (DWORD s, const std::function<void (BYTE*)>& fill, DWORD size, double from, double to)
    {
        const auto& m = Mf::get(); ComPtr<IMFMediaBuffer> b; if (bad (m.MFCreateMemoryBuffer (size, &b), "Out of memory")) return false; BYTE* d = nullptr; if (bad (b->Lock (&d, nullptr, nullptr), "Out of memory")) return false; fill (d); b->Unlock(); b->SetCurrentLength (size); ComPtr<IMFSample> x; m.MFCreateSample (&x); x->AddBuffer (b.Get()); const auto t = (LONGLONG) std::llround (from * 1.0e7); x->SetSampleTime (t); x->SetSampleDuration ((LONGLONG) std::llround (to * 1.0e7) - t); return ! bad (k->WriteSample (s, x.Get()), "Writing stopped. Is the disk full?");
    }
    bool picture (const Frame& f) override
    {
        if (f.w != w || f.h != h) { error = "The size changed"; return false; } const auto n = frames++;
        return send (vs, [&] (BYTE* d) // to NV12, by the BT.709 rules
        {
            pool->each ((h + 31) / 32, [&] (int band) { for (int y = band * 32; y < std::min (h, band * 32 + 32); ++y) { const auto* s = f.row (y); auto* o = d + (size_t) y * (size_t) w; for (int x = 0; x < w; ++x, s += 4) o[x] = (BYTE) (16 + ((s[2] * 11966 + s[1] * 40254 + s[0] * 4064 + 32768) >> 16)); if (y & 1) continue; const auto *p = f.row (y), *q = f.row (y + 1); auto* c = d + (size_t) w * (size_t) h + (size_t) (y / 2) * (size_t) w; for (int x = 0; x < w; x += 2, p += 8, q += 8) { const int B = p[0] + p[4] + q[0] + q[4], G = p[1] + p[5] + q[1] + q[5], R = p[2] + p[6] + q[2] + q[6]; c[x] = (BYTE) (128 + ((-6596 * R - 22189 * G + 28784 * B + 131072) >> 18)); c[x + 1] = (BYTE) (128 + ((28784 * R - 26145 * G - 2639 * B + 131072) >> 18)); } } });
        }, (DWORD) (w * h * 3 / 2), (double) n / fps, (double) (n + 1) / fps) && breathe();
    }
    // Windows takes pictures much faster than it encodes them, and keeps all that wait in memory: 3 MB each at 1080p. A long film would fill the computer's memory, so here we wait for it.
    bool breathe()
    {
        const auto room = (juce::int64) juce::jlimit (12.0, 240.0, 3.0e8 / (w * (double) h * 1.5)); juce::int64 before = -1; double since = 0;
        for (;;)
        {
            MF_SINK_WRITER_STATISTICS s {}; s.cb = sizeof s; if (FAILED (k->GetStatistics (vs, &s))) return true; const auto wait = (juce::int64) s.qwNumSamplesReceived - (juce::int64) s.qwNumSamplesEncoded; most = std::max (most, (int) wait); if (! patient() || wait <= room) return true;
            const double now = juce::Time::getMillisecondCounterHiRes(); if (const auto done = (juce::int64) s.qwNumSamplesEncoded; done != before) { before = done; since = now; } else if (now - since > 4000) return true; juce::Thread::sleep (2); // an encoder that wants to see more first gets more
        }
    }
    bool pushSound (size_t n) { const auto at = samples; samples += (juce::int64) n; const bool ok = send (as, [&] (BYTE* d) { std::memcpy (d, held.data(), n * 4); }, (DWORD) (n * 4), (double) at / 48000, (double) samples / 48000); held.erase (held.begin(), held.begin() + (std::ptrdiff_t) n * 2); return ok; }
    bool sound (const float* l, const float* r, int n) override { if (! snd) return true; for (int i = 0; i < n; ++i) for (const float* c : { l, r }) held.push_back ((juce::int16) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, c[i]) * 32767)); while (held.size() >= 2048) if (! pushSound (1024)) return false; return true; }
    bool finish() override { if (snd && ! held.empty() && ! pushSound (held.size() / 2)) return false; open = false; return ! bad (k->Finalize(), "The file could not be finished"); }
};
std::unique_ptr<MovieWriter> MovieWriter::create (const File& f, int w, int h, int fps, bool snd, double q, String& e) { auto o = std::make_unique<WinWriter>(); o->w = w; o->h = h; o->fps = fps; o->snd = snd; if (o->start (f, q)) return o; e = o->error; o->k.Reset(); f.deleteFile(); return nullptr; }

// ---------------------------------------------------------------- the screen
std::vector<Screen> screens()
{
    std::vector<Screen> v; EnumDisplayMonitors (nullptr, nullptr, [] (HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL { auto& o = *(std::vector<Screen>*) p; MONITORINFO i {}; i.cbSize = sizeof i; if (GetMonitorInfoW (m, &i)) { const auto& r = i.rcMonitor; const int w = r.right - r.left, h = r.bottom - r.top; o.push_back ({ "Screen " + String ((int) o.size() + 1) + "   " + String (w) + " x " + String (h) + (i.dwFlags & MONITORINFOF_PRIMARY ? "   (main)" : ""), { (int) r.left, (int) r.top, w, h } }); } return TRUE; }, (LPARAM) &v); return v;
}
struct WinGrabber : ScreenGrabber
{
    juce::Rectangle<int> a; int down = 1; HDC scr = nullptr, mem = nullptr; HBITMAP bmp = nullptr; HGDIOBJ was = nullptr; juce::uint8* bits = nullptr; ~WinGrabber() override { if (mem) { SelectObject (mem, was); DeleteDC (mem); } if (bmp) DeleteObject (bmp); if (scr) ReleaseDC (nullptr, scr); }
    bool open() { scr = GetDC (nullptr); mem = CreateCompatibleDC (scr); BITMAPINFO i {}; i.bmiHeader.biSize = sizeof (BITMAPINFOHEADER); i.bmiHeader.biWidth = a.getWidth(); i.bmiHeader.biHeight = -a.getHeight(); i.bmiHeader.biPlanes = 1; i.bmiHeader.biBitCount = 32; bmp = CreateDIBSection (mem, &i, DIB_RGB_COLORS, (void**) &bits, nullptr, 0); if (! bmp) return false; was = SelectObject (mem, bmp); return true; }
    std::shared_ptr<const Frame> grab() override
    {
        if (! BitBlt (mem, 0, 0, a.getWidth(), a.getHeight(), scr, a.getX(), a.getY(), SRCCOPY | CAPTUREBLT)) return nullptr; CURSORINFO c {}; c.cbSize = sizeof c; if (GetCursorInfo (&c) && (c.flags & CURSOR_SHOWING)) { ICONINFO i {}; if (GetIconInfo (c.hCursor, &i)) { DrawIconEx (mem, c.ptScreenPos.x - (int) i.xHotspot - a.getX(), c.ptScreenPos.y - (int) i.yHotspot - a.getY(), c.hCursor, 0, 0, 0, nullptr, DI_NORMAL); if (i.hbmMask) DeleteObject (i.hbmMask); if (i.hbmColor) DeleteObject (i.hbmColor); } } GdiFlush();
        const int w = (a.getWidth() / down) & ~1, h = (a.getHeight() / down) & ~1; auto f = std::make_shared<Frame> (w, h); const size_t pitch = (size_t) a.getWidth() * 4; for (int y = 0; y < h; ++y) { auto* o = f->row (y); const auto* s = bits + (size_t) (y * down) * pitch; if (down == 1) { std::memcpy (o, s, (size_t) w * 4); for (int x = 0; x < w; ++x) o[x * 4 + 3] = 255; } else for (int x = 0; x < w; ++x, o += 4, s += 8) { for (int k = 0; k < 3; ++k) o[k] = (juce::uint8) ((s[k] + s[k + 4] + s[k + pitch] + s[k + 4 + pitch] + 2) >> 2); o[3] = 255; } } return f;
    }
};
std::unique_ptr<ScreenGrabber> ScreenGrabber::create (const Screen& s, int, String& e) { auto g = std::make_unique<WinGrabber>(); g->a = s.area; if (s.area.getWidth() > 2600 || s.area.getHeight() > 1700) g->down = 2; if (! g->open() || ! g->grab()) { e = "Windows did not allow the screen to be read"; return nullptr; } return g; }

// One window. Windows draws it for us, so it is whole also when others are in front of it. Its size may change: the film keeps the size it began with.
static bool worthIt (HWND h) { if (! IsWindowVisible (h) || GetWindowTextLengthW (h) == 0 || (GetWindowLongPtrW (h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) return false; DWORD pid = 0; GetWindowThreadProcessId (h, &pid); if (pid == GetCurrentProcessId()) return false; using Get = HRESULT (WINAPI*) (HWND, DWORD, PVOID, DWORD); static const auto get = (Get) (void*) GetProcAddress (LoadLibraryW (L"dwmapi.dll"), "DwmGetWindowAttribute"); DWORD cloaked = 0; return ! (get && SUCCEEDED (get (h, 14 /* cloaked */, &cloaked, sizeof cloaked)) && cloaked != 0); }
static String titleOf (HWND h) { WCHAR t[512] {}; GetWindowTextW (h, t, 511); return String (t); }
juce::StringArray windowTitles() { juce::StringArray v; EnumWindows ([] (HWND h, LPARAM p) -> BOOL { if (worthIt (h)) ((juce::StringArray*) p)->addIfNotAlreadyThere (titleOf (h)); return TRUE; }, (LPARAM) &v); return v; }
struct WinWindow : ScreenGrabber
{
    HWND h = nullptr; HDC scr = nullptr, mem = nullptr; HBITMAP bmp = nullptr; HGDIOBJ was = nullptr; juce::uint8* bits = nullptr; int bw = 0, bh = 0, w = 0, hh = 0; bool inside = false; bool gone() const override { return ! IsWindow (h); } std::shared_ptr<const Frame> last; ~WinWindow() override { drop(); if (scr) ReleaseDC (nullptr, scr); }
    void drop() { if (mem) { SelectObject (mem, was); DeleteDC (mem); mem = nullptr; } if (bmp) { DeleteObject (bmp); bmp = nullptr; } bw = bh = 0; }
    bool room (int x, int y) { if (x == bw && y == bh) return true; drop(); if (! scr) scr = GetDC (nullptr); mem = CreateCompatibleDC (scr); BITMAPINFO i {}; i.bmiHeader.biSize = sizeof (BITMAPINFOHEADER); i.bmiHeader.biWidth = x; i.bmiHeader.biHeight = -y; i.bmiHeader.biPlanes = 1; i.bmiHeader.biBitCount = 32; bmp = CreateDIBSection (mem, &i, DIB_RGB_COLORS, (void**) &bits, nullptr, 0); if (! bmp) { DeleteDC (mem); mem = nullptr; return false; } was = SelectObject (mem, bmp); bw = x; bh = y; return true; }
    std::shared_ptr<const Frame> grab() override
    {
        RECT r {}, in {}; if (! IsWindow (h) || IsIconic (h) || ! (inside ? GetClientRect (h, &r) : GetWindowRect (h, &r))) return last; const int fw = r.right - r.left, fh = r.bottom - r.top; if (fw < 16 || fh < 16 || fw > 16000 || fh > 16000 || ! room (fw, fh) || ! PrintWindow (h, mem, inside ? 3 : 2 /* with what the graphics card drew */)) return last; GdiFlush();
        using Get = HRESULT (WINAPI*) (HWND, DWORD, PVOID, DWORD); static const auto get = (Get) (void*) GetProcAddress (LoadLibraryW (L"dwmapi.dll"), "DwmGetWindowAttribute"); if (inside || ! get || FAILED (get (h, 9 /* without the shadow */, &in, sizeof in))) in = r; const int x0 = juce::jlimit (0, fw - 8, (int) (in.left - r.left)), y0 = juce::jlimit (0, fh - 8, (int) (in.top - r.top)), iw = juce::jlimit (8, fw - x0, (int) (in.right - in.left)), ih = juce::jlimit (8, fh - y0, (int) (in.bottom - in.top));
        if (w == 0) { const int down = iw > 2600 || ih > 1700 ? 2 : 1; w = (iw / down) & ~1; hh = (ih / down) & ~1; } auto f = std::make_shared<Frame> (w, hh); const double k = std::max ((double) iw / w, (double) ih / hh); const int dw = std::min (w, (int) (iw / k)), dh = std::min (hh, (int) (ih / k)), ox = (w - dw) / 2, oy = (hh - dh) / 2;
        for (int y = 0; y < hh; ++y) { auto* o = f->row (y); for (int x = 0; x < w; ++x) { o[x * 4] = o[x * 4 + 1] = o[x * 4 + 2] = 0; o[x * 4 + 3] = 255; } if (y < oy || y >= oy + dh) continue; const auto* s = bits + (size_t) (y0 + std::min (ih - 1, (int) ((y - oy) * k))) * (size_t) fw * 4 + (size_t) x0 * 4; if (k == 1) { std::memcpy (o + ox * 4, s, (size_t) dw * 4); for (int x = 0; x < dw; ++x) o[(ox + x) * 4 + 3] = 255; } else for (int x = 0; x < dw; ++x) std::memcpy (o + (ox + x) * 4, s + (size_t) std::min (iw - 1, (int) (x * k)) * 4, 3); }
        last = f; return f;
    }
};
std::unique_ptr<ScreenGrabber> ScreenGrabber::window (const String& title, void* own, String& e, bool inside)
{
    auto g = std::make_unique<WinWindow>(); g->inside = inside; if (title.isEmpty()) g->h = own ? GetAncestor ((HWND) own, GA_ROOT) : nullptr; else { struct Look { String t; HWND h = nullptr, like = nullptr; } l; l.t = title; EnumWindows ([] (HWND h, LPARAM p) -> BOOL { auto& q = *(Look*) p; if (! worthIt (h)) return TRUE; const auto n = titleOf (h); if (n == q.t) { q.h = h; return FALSE; } const auto a = n.fromLastOccurrenceOf (" - ", false, false), b = q.t.fromLastOccurrenceOf (" - ", false, false); if (! q.like && a.isNotEmpty() && a == b) q.like = h; return TRUE; }, (LPARAM) &l); g->h = l.h ? l.h : l.like; } // the same program with another file open will do
    if (! g->h) { e = "That window is not open"; return nullptr; } if (! g->grab()) { e = "Windows did not allow that window to be read. It may be minimised"; return nullptr; } return g;
}

// ---------------------------------------------------------------- webcams
static std::vector<std::pair<String, ComPtr<IMFActivate>>> webcams()
{
    std::vector<std::pair<String, ComPtr<IMFActivate>>> v; const auto& m = Mf::get(); if (! m.ok || ! m.MFEnumDeviceSources) return v; ComPtr<IMFAttributes> a; if (FAILED (m.MFCreateAttributes (&a, 1))) return v; a->SetGUID (MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID); IMFActivate** all = nullptr; UINT32 n = 0; if (FAILED (m.MFEnumDeviceSources (a.Get(), &all, &n))) return v;
    for (UINT32 i = 0; i < n; ++i) { WCHAR* s = nullptr; UINT32 len = 0; String name ("Webcam"); if (SUCCEEDED (all[i]->GetAllocatedString (MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME, &s, &len)) && s) { name = String (s).trim().replaceCharacter ('|', '/'); CoTaskMemFree (s); } int same = 1; for (auto& x : v) if (x.first == name || x.first.startsWith (name + " (")) ++same; if (same > 1) name << " (" << same << ")"; ComPtr<IMFActivate> c; c.Attach (all[i]); v.push_back ({ name, c }); } CoTaskMemFree (all); return v;
}
juce::StringArray webcamNames() { juce::StringArray n; for (auto& w : webcams()) n.add (w.first); return n; }
struct WinWebcam : WebcamReader
{
    WinReader v; ComPtr<IMFMediaSource> source; ~WinWebcam() override { v.cur = {}; v.r.Reset(); if (source) source->Shutdown(); }
    static String reason (HRESULT h)
    {
        if (h == E_ACCESSDENIED) return "Windows keeps the camera from programs. In Windows' Settings, open Privacy > Camera and allow desktop apps to use it"; if (h == (HRESULT) 0xC00D3EA2L) return "The webcam was unplugged"; if (h == (HRESULT) 0xC00D3704L || h == (HRESULT) 0xC00D3EA3L || h == HRESULT_FROM_WIN32 (ERROR_SHARING_VIOLATION) || h == HRESULT_FROM_WIN32 (ERROR_BUSY)) return "Another program is using this webcam. Close it there first"; return "The webcam did not start" + why (h);
    }
    bool open (const String& name, int tall, String& e)
    {
        const auto& m = Mf::get(); if (! m.ok || ! m.MFCreateSourceReaderFromMediaSource) { e = kMissing; return false; } ComPtr<IMFActivate> who; for (auto& w : webcams()) if (w.first == name) who = w.second; if (! who) { e = "This webcam is not plugged in"; return false; }
        HRESULT h = who->ActivateObject (IID_PPV_ARGS (&source)); if (FAILED (h)) { e = reason (h); return false; } ComPtr<IMFAttributes> a; m.MFCreateAttributes (&a, 1); a->SetUINT32 (MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE); h = m.MFCreateSourceReaderFromMediaSource (source.Get(), a.Get(), &v.r); if (FAILED (h)) { e = reason (h); return false; } v.r->SetStreamSelection (kAll, FALSE); v.r->SetStreamSelection (kVideoStream, TRUE);
        struct Way { DWORD n; double cost; ComPtr<IMFMediaType> t; }; std::vector<Way> ways; for (DWORD i = 0; i < 400; ++i) { ComPtr<IMFMediaType> t; if (FAILED (v.r->GetNativeMediaType (kVideoStream, i, &t))) break; UINT32 w = 0, hh = 0, q = 0, p = 0; if (FAILED (MFGetAttributeSize (t.Get(), MF_MT_FRAME_SIZE, &w, &hh)) || hh == 0) continue; MFGetAttributeRatio (t.Get(), MF_MT_FRAME_RATE, &q, &p); const double fps = p > 0 ? (double) q / p : 30, shape = (double) w / hh; ways.push_back ({ i, std::abs ((double) hh - tall) / 100 + (fps < 24 ? (24 - fps) : fps > 31 ? 0.5 : 0) + std::abs (shape - 16.0 / 9) * 1.5, t }); } // the size first, then enough pictures a second
        std::stable_sort (ways.begin(), ways.end(), [] (auto& x, auto& y) { return x.cost < y.cost; }); h = E_FAIL; const size_t most = std::min<size_t> (ways.size(), 12);
        for (size_t i = 0; i <= most; ++i) // the last try leaves the choice to Windows
        {
            ComPtr<IMFMediaType> want; m.MFCreateMediaType (&want); want->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Video); want->SetGUID (MF_MT_SUBTYPE, MFVideoFormat_RGB32); if (i < most) { auto* t = ways[i].t.Get(); if (FAILED (h = v.r->SetCurrentMediaType (kVideoStream, nullptr, t))) continue; UINT32 x = 0, y = 0; if (SUCCEEDED (MFGetAttributeSize (t, MF_MT_FRAME_SIZE, &x, &y))) MFSetAttributeSize (want.Get(), MF_MT_FRAME_SIZE, x, y); if (SUCCEEDED (MFGetAttributeRatio (t, MF_MT_FRAME_RATE, &x, &y))) MFSetAttributeRatio (want.Get(), MF_MT_FRAME_RATE, x, y); }
            if (FAILED (h = v.r->SetCurrentMediaType (kVideoStream, nullptr, want.Get())) || ! v.shape()) continue; DWORD flags = 0; LONGLONG t = 0; ComPtr<IMFSample> s; h = v.r->ReadSample (kVideoStream, 0, nullptr, &flags, &t, &s); if (SUCCEEDED (h) && ! (flags & MF_SOURCE_READERF_ERROR)) return true; if (h == E_ACCESSDENIED || h == (HRESULT) 0xC00D3704L || h == (HRESULT) 0xC00D3EA3L || h == (HRESULT) 0xC00D3EA2L) break;
        }
        e = reason (h); return false;
    }
    FramePtr next() override
    {
        for (int i = 0; i < 60; ++i) { DWORD flags = 0; LONGLONG t = 0; ComPtr<IMFSample> s; const HRESULT h = v.r->ReadSample (kVideoStream, 0, nullptr, &flags, &t, &s); if (FAILED (h) || (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_ENDOFSTREAM))) { error = reason (FAILED (h) ? h : (HRESULT) 0xC00D3EA2L); return nullptr; } if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) v.shape(); if (s) return v.convert (s.Get(), 1); } return nullptr;
    }
};
std::unique_ptr<WebcamReader> openWebcam (const String& n, int h, String& e) { auto w = std::make_unique<WinWebcam>(); if (! w->open (n, h, e)) return nullptr; return w; }

struct Loopback : SoundTap
{
    std::thread t; std::atomic<bool> quit { false }; juce::WaitableEvent ready; ~Loopback() override { quit = true; if (t.joinable()) t.join(); }
    void run()
    {
        ComThread com; ComPtr<IMMDeviceEnumerator> e; ComPtr<IMMDevice> d; ComPtr<IAudioClient> c; ComPtr<IAudioCaptureClient> k; WAVEFORMATEX* wf = nullptr; HRESULT r = CoCreateInstance (__uuidof (MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS (&e)); if (SUCCEEDED (r)) r = e->GetDefaultAudioEndpoint (eRender, eConsole, &d); if (SUCCEEDED (r)) r = d->Activate (__uuidof (IAudioClient), CLSCTX_ALL, nullptr, (void**) c.GetAddressOf()); if (SUCCEEDED (r)) r = c->GetMixFormat (&wf);
        if (SUCCEEDED (r)) r = c->Initialize (AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 5000000, 0, wf, nullptr); if (SUCCEEDED (r)) r = c->GetService (IID_PPV_ARGS (&k)); if (SUCCEEDED (r)) r = c->Start(); const bool fl = wf != nullptr && wf->wBitsPerSample == 32; if (SUCCEEDED (r) && ! fl) r = E_FAIL; if (FAILED (r)) { error = "The computer's sound could not be recorded" + why (r) + (r == AUDCLNT_E_DEVICE_IN_USE ? ". A program has the sound card to itself (exclusive mode)" : ""); ready.signal(); if (wf) CoTaskMemFree (wf); return; } ready.signal();
        const int ch = wf->nChannels; const double rate = wf->nSamplesPerSec; std::vector<float> a, b; while (! quit) { Sleep (8); UINT32 n = 0; while (SUCCEEDED (k->GetNextPacketSize (&n)) && n > 0) { BYTE* p = nullptr; DWORD fg = 0; if (FAILED (k->GetBuffer (&p, &n, &fg, nullptr, nullptr))) break; a.assign (n, 0); b.assign (n, 0); if (! (fg & AUDCLNT_BUFFERFLAGS_SILENT)) for (UINT32 i = 0; i < n; ++i) { const auto* q = (const float*) p + (size_t) i * (size_t) ch; a[i] = q[0]; b[i] = q[ch > 1 ? 1 : 0]; } put (a.data(), b.data(), (int) n, rate); k->ReleaseBuffer (n); } } c->Stop(); CoTaskMemFree (wf);
    }
};
std::shared_ptr<SoundTap> tapComputer() { auto l = std::make_shared<Loopback>(); l->t = std::thread ([p = l.get()] { p->run(); }); l->ready.wait (4000); return l; }
String videoFiles() { return "*.mp4;*.mov;*.m4v;*.wmv;*.avi;*.mkv;*.webm;*.3gp"; } String soundFiles() { return "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3;*.m4a;*.aac;*.wma"; }
} // namespace tv
#endif
