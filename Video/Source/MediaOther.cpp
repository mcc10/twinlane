#include "Media.h"
#include <juce_gui_basics/juce_gui_basics.h>
#if ! JUCE_WINDOWS
#include <cstdio>
#include <csignal>
// Linux: the ffmpeg program does the work.
namespace tv
{
static String quoted (const String& s) { return "'" + s.replace ("'", "'\\''") + "'"; }
static String ask (const String& cmd) { String o; if (auto* p = popen (cmd.toRawUTF8(), "r")) { char b[4096]; size_t n; while ((n = fread (b, 1, sizeof b, p)) > 0) o += String::fromUTF8 (b, (int) n); pclose (p); } return o; }
MediaInfo probe (const File& f)
{
    MediaInfo i; const auto t = ask ("ffprobe -v error -show_entries stream=codec_type,width,height,avg_frame_rate:stream_side_data=rotation:format=duration -of json " + quoted (f.getFullPathName()) + " 2>/dev/null"); const auto v = juce::JSON::parse (t);
    if (auto* a = v["streams"].getArray()) for (auto& s : *a) { if (s["codec_type"].toString() == "audio") i.audio = true; if (s["codec_type"].toString() == "video" && ! i.video) { i.video = true; i.w = s["width"]; i.h = s["height"]; const auto r = s["avg_frame_rate"].toString(); const double d = r.fromFirstOccurrenceOf ("/", false, false).getDoubleValue(); if (d > 0) i.fps = r.getDoubleValue() / d; if (i.fps <= 0) i.fps = 30; if (auto* q = s["side_data_list"].getArray()) for (auto& z : *q) if (std::abs ((int) z["rotation"]) % 180 == 90) std::swap (i.w, i.h); } }
    i.seconds = v["format"]["duration"].toString().getDoubleValue(); if (! i.video && ! i.audio) i.error = "It could not be read"; return i;
}
struct PipeReader : VideoReader
{
    File f; FILE* p = nullptr; juce::int64 n = -1; int w = 0, h = 0; FramePtr last; ~PipeReader() override { shut(); } void shut() { if (p) pclose (p); p = nullptr; }
    FramePtr at (double sec, int want) override
    {
        int down = 1; while (info.h / (down * 2) >= want && down < 8) down *= 2; const int nw = std::max (2, info.w / down) & ~1, nh = std::max (2, info.h / down) & ~1; const auto k = (juce::int64) std::floor (std::max (0.0, sec) * info.fps + 1.0e-4); if (nw == w && nh == h && k == n && last) return last;
        if (! p || nw != w || nh != h || k < n || k > n + (juce::int64) (info.fps * 2)) { shut(); w = nw; h = nh; const double from = (double) k / info.fps; p = popen (("ffmpeg -v quiet -nostdin -ss " + String (std::max (0.0, from - 0.0005), 5) + " -i " + quoted (f.getFullPathName()) + " -an -vf scale=" + String (w) + ":" + String (h) + ",fps=" + String (info.fps, 5) + " -f rawvideo -pix_fmt bgra - 2>/dev/null").toRawUTF8(), "r"); n = k - 1; if (! p) return last; }
        while (n < k) { auto x = std::make_shared<Frame> (w, h); if (fread (x->px.data(), 1, x->px.size(), p) != x->px.size()) break; last = x; ++n; } n = k; return last;
    }
};
std::unique_ptr<VideoReader> openVideo (const File& f, String& e) { auto i = probe (f); if (! i.video) { e = "There is no video in it that can be read"; return nullptr; } auto r = std::make_unique<PipeReader>(); r->f = f; r->info = i; return r; }
SoundPtr soundOfVideo (const File& f)
{
    auto* p = popen (("ffmpeg -v quiet -nostdin -i " + quoted (f.getFullPathName()) + " -vn -t 7200 -f s16le -ac 2 -ar 48000 - 2>/dev/null").toRawUTF8(), "r"); if (! p) return nullptr; auto s = std::make_shared<Sound>(); juce::int16 b[8192]; size_t n; while ((n = fread (b, 4, 4096, p)) > 0) for (size_t i = 0; i < n; ++i) { s->x[0].push_back (b[i * 2]); s->x[1].push_back (b[i * 2 + 1]); } pclose (p); if (s->size() < 2) return nullptr; s->measure(); return s;
}
struct PipeWriter : MovieWriter
{
    File f, pics, wav; FILE* p = nullptr; std::unique_ptr<juce::AudioFormatWriter> a; ~PipeWriter() override { if (p) pclose (p); a.reset(); pics.deleteFile(); wav.deleteFile(); }
    bool picture (const Frame& x) override { return fwrite (x.px.data(), 1, x.px.size(), p) == x.px.size(); } bool sound (const float* l, const float* r, int n) override { const float* c[] = { l, r }; return a == nullptr || a->writeFromFloatArrays (c, 2, n); }
    bool finish() override { const bool ok = pclose (p) == 0; p = nullptr; if (! ok) { error = "ffmpeg stopped"; return false; } if (! a) return pics.moveFileTo (f); a.reset(); f.deleteFile(); return system (("ffmpeg -v error -nostdin -y -i " + quoted (pics.getFullPathName()) + " -i " + quoted (wav.getFullPathName()) + " -c:v copy -c:a aac -b:a 192k -movflags +faststart " + quoted (f.getFullPathName())).toRawUTF8()) == 0; }
};
std::unique_ptr<MovieWriter> MovieWriter::create (const File& f, int w, int h, int fps, bool snd, double q, String& e)
{
    signal (SIGPIPE, SIG_IGN); auto o = std::make_unique<PipeWriter>(); o->f = f; o->pics = f.getSiblingFile (f.getFileNameWithoutExtension() + ".part.mp4"); o->wav = o->pics.withFileExtension ("wav");
    o->p = popen (("ffmpeg -v error -nostats -y -f rawvideo -pix_fmt bgra -s " + String (w) + "x" + String (h) + " -r " + String (fps) + " -i - -c:v libx264 -preset veryfast -crf " + String (juce::roundToInt (22 - q * 3)) + " -pix_fmt yuv420p -movflags +faststart " + quoted (o->pics.getFullPathName())).toRawUTF8(), "w"); if (! o->p) { e = "ffmpeg is needed, and was not found"; return nullptr; }
    if (snd) { juce::WavAudioFormat wf; auto s = std::make_unique<juce::FileOutputStream> (o->wav); s->setPosition (0); s->truncate(); o->a.reset (wf.createWriterFor (s.get(), 48000, 2, 16, {}, 0)); if (o->a) s.release(); } return o;
}
std::vector<Screen> screens() { std::vector<Screen> v; int n = 0; for (auto& d : juce::Desktop::getInstance().getDisplays().displays) v.push_back ({ "Screen " + String (++n) + (d.isMain ? " (main)" : ""), (d.totalArea.toDouble() * d.scale).toNearestInt() }); return v; }
struct PipeGrabber : ScreenGrabber { FILE* p = nullptr; int w = 0, h = 0; ~PipeGrabber() override { if (p) pclose (p); } std::shared_ptr<const Frame> grab() override { auto f = std::make_shared<Frame> (w, h); return fread (f->px.data(), 1, f->px.size(), p) == f->px.size() ? f : nullptr; } };
std::unique_ptr<ScreenGrabber> ScreenGrabber::create (const Screen& s, int fps, String& e)
{
    auto g = std::make_unique<PipeGrabber>(); g->w = s.area.getWidth() & ~1; g->h = s.area.getHeight() & ~1; g->p = popen (("ffmpeg -v quiet -nostdin -f x11grab -framerate " + String (fps) + " -video_size " + String (g->w) + "x" + String (g->h) + " -i $DISPLAY+" + String (s.area.getX()) + "," + String (s.area.getY()) + " -f rawvideo -pix_fmt bgra - 2>/dev/null").toRawUTF8(), "r"); if (! g->p || ! g->grab()) { e = "The screen could not be read"; return nullptr; } return g;
}
juce::StringArray windowTitles() { return {}; }
std::unique_ptr<ScreenGrabber> ScreenGrabber::window (const String& title, void* own, String& e, bool) // here only Twinlane's own
{
    if (title.isNotEmpty() || own == nullptr) { e = "That window is not open"; return nullptr; } auto g = std::make_unique<PipeGrabber>(); { FILE* q = popen (("ffmpeg -v info -nostdin -f x11grab -window_id " + String ((juce::int64) own) + " -i $DISPLAY -frames:v 1 -f null - 2>&1").toRawUTF8(), "r"); char line[1024]; while (q && fgets (line, sizeof line, q)) { const String l (line); if (l.contains ("Video: rawvideo") && g->w == 0) for (auto& t : juce::StringArray::fromTokens (l, " ,", {})) if (t.containsChar ('x') && t.containsOnly ("0123456789x") && ! t.startsWith ("0x")) { g->w = t.upToFirstOccurrenceOf ("x", false, false).getIntValue() & ~1; g->h = t.fromFirstOccurrenceOf ("x", false, false).getIntValue() & ~1; break; } } if (q) pclose (q); } if (g->w < 2) { e = "The window could not be read"; return nullptr; }
    g->p = popen (("ffmpeg -v quiet -nostdin -f x11grab -window_id " + String ((juce::int64) own) + " -framerate 30 -video_size " + String (g->w) + "x" + String (g->h) + " -i $DISPLAY -f rawvideo -pix_fmt bgra - 2>/dev/null").toRawUTF8(), "r"); if (! g->p || ! g->grab()) { e = "The window could not be read"; return nullptr; } return g;
}
// Webcams by ffmpeg. For the tests, TWINLANE_WEBCAM_TEST names a made-up one that sends a moving picture.
static std::vector<std::pair<String, String>> webcams() { std::vector<std::pair<String, String>> v; const auto t = juce::SystemStats::getEnvironmentVariable ("TWINLANE_WEBCAM_TEST", {}); if (t.isNotEmpty()) v.push_back ({ t, "" }); for (auto& d : File ("/sys/class/video4linux").findChildFiles (File::findDirectories, false)) { auto n = d.getChildFile ("name").loadFileAsString().trim().replaceCharacter ('|', '/'); if (d.getChildFile ("index").loadFileAsString().trim() != "0") continue; int same = 1; for (auto& x : v) if (x.first == n || x.first.startsWith (n + " (")) ++same; if (same > 1) n << " (" << same << ")"; v.push_back ({ n, "/dev/" + d.getFileName() }); } return v; }
juce::StringArray webcamNames() { juce::StringArray n; for (auto& w : webcams()) n.add (w.first); return n; }
struct PipeWebcam : WebcamReader { FILE* p = nullptr; int w = 0, h = 0; ~PipeWebcam() override { if (p) pclose (p); } FramePtr next() override { auto f = std::make_shared<Frame> (w, h); return fread (f->px.data(), 1, f->px.size(), p) == f->px.size() ? f : nullptr; } };
std::unique_ptr<WebcamReader> openWebcam (const String& name, int tall, String& e)
{
    for (auto& [n, dev] : webcams()) if (n == name) { auto c = std::make_unique<PipeWebcam>(); c->h = tall; c->w = (tall * 16 / 9 + 1) & ~1; const auto size = String (c->w) + "x" + String (c->h); c->p = popen (((dev.isEmpty() ? "ffmpeg -v quiet -nostdin -re -f lavfi -i testsrc=size=" + size + ":rate=30" : "ffmpeg -v quiet -nostdin -f v4l2 -framerate 30 -video_size " + size + " -i " + dev + " -vf scale=" + String (c->w) + ":" + String (c->h)) + " -f rawvideo -pix_fmt bgra - 2>/dev/null").toRawUTF8(), "r"); if (c->p && c->next()) return c; e = "The webcam did not start"; return nullptr; }
    e = "This webcam is not plugged in"; return nullptr;
}
std::shared_ptr<SoundTap> tapComputer() { return nullptr; }
String videoFiles() { return "*.mp4;*.mov;*.m4v;*.mkv;*.webm;*.avi;*.wmv"; } String soundFiles() { return "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3;*.m4a;*.aac"; }
} // namespace tv
#endif
