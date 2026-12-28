#include "Core.h"
#if JUCE_WINDOWS
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
 #include <objbase.h>
#endif
namespace tv
{
ComThread::ComThread()
{
   #if JUCE_WINDOWS
    on = SUCCEEDED (CoInitializeEx (nullptr, COINIT_MULTITHREADED));
   #endif
}
ComThread::~ComThread()
{
   #if JUCE_WINDOWS
    if (on) CoUninitialize();
   #endif
}

// ---------------------------------------------------------------- pictures
FramePtr Frame::half() const
{
    const std::lock_guard<std::mutex> l (lock); if (halved) return halved;
    auto o = std::make_shared<Frame> (std::max (1, w / 2), std::max (1, h / 2));
    for (int y = 0; y < o->h; ++y)
    {
        const auto* a = row (std::min (h - 1, y * 2)); const auto* b = row (std::min (h - 1, y * 2 + 1)); auto* d = o->row (y); const int right = w > 1 ? 4 : 0;
        for (int x = 0; x < o->w; ++x, a += 8, b += 8, d += 4) for (int c = 0; c < 4; ++c) d[c] = (juce::uint8) ((a[c] + a[c + right] + b[c] + b[c + right] + 2) >> 2);
    }
    return halved = o;
}
juce::Image toImage (const Frame& f)
{
    juce::Image i (juce::Image::ARGB, f.w, f.h, false, juce::SoftwareImageType()); juce::Image::BitmapData d (i, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < f.h; ++y) std::memcpy (d.getLinePointer (y), f.row (y), (size_t) f.w * 4); return i;
}
FramePtr fromImage (const juce::Image& in)
{
    if (! in.isValid()) return nullptr; const auto i = juce::SoftwareImageType().convert (in.convertedToFormat (juce::Image::ARGB)); auto f = std::make_shared<Frame> (i.getWidth(), i.getHeight()); juce::Image::BitmapData d (i, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < f->h; ++y) std::memcpy (f->row (y), d.getLinePointer (y), (size_t) f->w * 4); return f;
}

Pool::Pool()
{
    const int n = juce::jlimit (1, 15, (int) std::thread::hardware_concurrency() - 1);
    for (int i = 0; i < n; ++i) threads.emplace_back ([this]
    {
        ComThread com; std::unique_lock<std::mutex> l (lock);
        for (;;)
        {
            wake.wait (l, [this] { return quit || ! jobs.empty(); }); if (quit) return;
            auto j = jobs.front(); if (j->next >= j->n) { jobs.pop_front(); continue; } l.unlock(); help (*j); l.lock();
        }
    });
}
Pool::~Pool() { { const std::lock_guard<std::mutex> l (lock); quit = true; } wake.notify_all(); for (auto& t : threads) t.join(); }
void Pool::help (Job& j) { for (int i; (i = j.next++) < j.n;) { (*j.f) (i); if (++j.done == j.n) { const std::lock_guard<std::mutex> l (lock); finished.notify_all(); } } }
void Pool::each (int n, const std::function<void (int)>& f)
{
    if (n <= 0) return; if (n == 1) { f (0); return; } auto j = std::make_shared<Job>(); j->f = &f; j->n = n; { const std::lock_guard<std::mutex> l (lock); jobs.push_back (j); } wake.notify_all(); help (*j);
    std::unique_lock<std::mutex> l (lock); finished.wait (l, [&] { return j->done >= n; }); jobs.erase (std::remove (jobs.begin(), jobs.end(), j), jobs.end());
}

// ---------------------------------------------------------------- settings
const ParamInfo& info (int p)
{
    static const ParamInfo all[kParams] = {
        { "opacity", "Opacity", 0, 1, 1, "%", 1, "How much you can see through it. 0% is not there, 100% hides what is behind." }, { "x", "Across", -1.5f, 1.5f, 0, "%", 1, "Moves it left or right. You can also drag in the picture." }, { "y", "Down", -1.5f, 1.5f, 0, "%", 1, "Moves it up or down. You can also drag in the picture." }, { "size", "Size", 0, 4, 1, "%", 2, "How big it is. The mouse wheel in the picture does the same." }, { "rotate", "Turn", -360, 360, 0, "deg", 1, "Turns it. Automate it from 0 to 360 for one full turn." },
        { "hue", "Hue", -180, 180, 0, "deg", 1, "Shifts every colour around the colour wheel." }, { "saturation", "Saturation", 0, 3, 1, "%", 1, "How strong the colours are. 0% is black and white." }, { "brightness", "Brightness", -1, 1, 0, "%", 1, "Makes it lighter or darker." }, { "contrast", "Contrast", 0, 3, 1, "%", 1, "The difference between light and dark." }, { "tint", "Tint", 0, 1, 0, "%", 1, "Mixes in the tint colour. 100% shows the picture in that colour only." }, { "key", "Colour key", 0, 1, 0, "%", 1, "Makes the key colour see-through, for a green screen. Turn it up until the background is gone." },
        { "pulseSize", "Pulse size", 0, 1, 0, "%", 1, "Grows with the sound it listens to." }, { "pulseLight", "Pulse light", 0, 1, 0, "%", 1, "Gets lighter with the sound it listens to." }, { "pulseWarp", "Pulse warp", 0, 1, 0, "%", 1, "Bends the synth's shapes with the sound it listens to." }, { "sound", "Volume", 0, 1.5f, 1, "%", 1, "How loud the clip's own sound is." },
        { "textSize", "Text size", 0.02f, 0.6f, 0.14f, "%", 1, "How tall the letters are, as a part of the picture's height." }, { "reveal", "Type on", 0, 1, 1, "%", 1, "How much of the text shows. Automate it from 0 to 100% and the text types itself." }, { "outline", "Outline", 0, 1, 0, "%", 1, "A black edge around the letters, to read them over a busy picture." },
        { "freqX", "Shapes across", 0, 24, 2.5f, "", 2, "How many shapes fit across." }, { "freqY", "Shapes down", 0, 24, 2, "", 2, "How many shapes fit down, or how many spokes there are around the middle." }, { "warp", "Warp", 0, 2, 0.35f, "%", 1, "Bends the shapes." }, { "rate", "Rate", -4, 4, 0.25f, "/beat", 1, "How fast it moves, in turns a beat. Below 0 it goes the other way." },
        { "synHue", "Colour", 0, 1, 0.55f, "%", 1, "The colour it starts from. It goes around: 100% is the same as 0%." }, { "spread", "Colour spread", 0, 2, 0.35f, "%", 1, "How many different colours it has. 0% is one colour." }, { "synSat", "Colour depth", 0, 1, 0.85f, "%", 1, "How strong the colours are. 0% is black and white." }, { "fold", "Fold", 1, 8, 1, "x", 1, "Folds the shapes over themselves, for more and finer lines." }, { "mirror", "Mirrors", 1, 12, 1, "int", 1, "Copies it around the middle, as a kaleidoscope does." }, { "pixel", "Pixels", 0, 1, 0, "%", 1, "Turns it into big blocks." }, { "knob1", "Knob 1", 0, 1, 0.5f, "%", 1, "k1 in the code. What it does is up to the code." }, { "knob2", "Knob 2", 0, 1, 0.5f, "%", 1, "k2 in the code. What it does is up to the code." }, { "knob3", "Knob 3", 0, 1, 0.5f, "%", 1, "k3 in the code. What it does is up to the code." }, { "knob4", "Knob 4", 0, 1, 0.5f, "%", 1, "k4 in the code. What it does is up to the code." } };
    return all[p];
}
String paramText (int p, float v)
{
    const String u (info (p).unit); if (u == "%") return String (juce::roundToInt (v * 100)) + "%"; if (u == "deg") return String (juce::roundToInt (v)) + juce::String::charToString (0xb0); if (u == "int") return String (juce::roundToInt (v)); if (u == "/beat") return String (v, 2) + " a beat"; return String (v, 2) + (u == "x" ? "x" : "");
}
const char* const blendNames[kBlends] = { "Normal", "Add", "Screen", "Multiply", "Difference", "Lighten" };
const char* const shapeNames[kShapes] = { "Bars", "Rings", "Plasma", "Tunnel", "Weave", "Moire", "Scope", "Clouds" };
const char* const bandNames[4] = { "Everything", "Bass", "Middle", "Treble" };

const char* const waveNames[kWaves] = { "Sine", "Triangle", "Rise", "Fall", "Square", "Steps", "Drift" };
const float lfoTimes[kLfoTimes] = { 0.25f, 0.5f, 0.75f, 1, 1.5f, 2, 3, 4, 6, 8, 16, 32, 64 };
String beatsText (float b) { if (b >= 8 && std::fmod (b, 4.0f) == 0) return String ((int) b / 4) + " bars"; if (b == 4) return "1 bar"; if (b == 0.25f) return "1/4 beat"; if (b == 0.5f) return "1/2 beat"; if (b == 0.75f) return "3/4 beat"; return String (b == std::floor (b) ? String ((int) b) : String (b, 1)) + (b == 1 ? " beat" : " beats"); }
int nearestTime (float b) { int n = 0; for (int i = 1; i < kLfoTimes; ++i) if (std::abs (std::log (lfoTimes[i] / b)) < std::abs (std::log (lfoTimes[n] / b))) n = i; return n; }
float waveAt (int w, double turns, int seed)
{
    const double whole = std::floor (turns); const auto t = (float) (turns - whole); auto dice = [seed] (juce::int64 k) { auto h = (juce::uint32) k * 2654435761u + (juce::uint32) seed * 40503u + 12345u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16; return (float) (h & 0xffffff) / 8388607.5f - 1; };
    switch (w) { case wTriangle: return t < 0.25f ? t * 4 : t < 0.75f ? 2 - t * 4 : t * 4 - 4; case wRise: return t * 2 - 1; case wFall: return 1 - t * 2; case wSquare: return t < 0.5f ? 1.0f : -1.0f; case wSteps: return dice ((juce::int64) whole); case wDrift: { const float a = dice ((juce::int64) whole), b = dice ((juce::int64) whole + 1), k = t * t * (3 - 2 * t); return a + (b - a) * k; } default: return std::sin (t * juce::MathConstants<float>::twoPi); }
}
String sourceName (int w) { if (w < kWaves) return waveNames[std::max (0, w)]; w -= kWaves; return "Track " + String::charToString ('A' + w / 2) + (w & 1 ? " pitch" : " loudness"); }
// The LFOs of a clip at one moment. Their places come from the song's beat, unless one of them changes another's speed: then the time since the clip began is added up in small steps, so that it is the same each time.
struct Clip::Bank
{
    Bank (const Clip& k, const Follow* f) : c (k), follow (f), n (std::min (k.lfos.size(), kMostLfos)) { for (size_t i = 0; i < n; ++i) if (const int t = c.lfos[i].target; t >= kParams && ((t - kParams) & 1)) bends = true; step = std::max (1.0 / 16, c.len / 2048); set (c.start); }
    void set (double beat) { for (size_t i = 0; i < n; ++i) turns[i] = beat / std::max (0.01f, c.lfos[i].beats) + c.lfos[i].phase; now = beat; }
    void go (double beat) { if (! bends || beat <= c.start) { set (beat); return; } while (now < beat - 1.0e-9) { const double d = std::min (step, beat - now); double fast[kMostLfos]; for (size_t i = 0; i < n; ++i) fast[i] = d / std::max (0.01f, c.lfos[i].beats) * std::exp2 (3 * juce::jlimit (-2.0f, 2.0f, on (Lfo::speedOf ((int) i), 0))); for (size_t i = 0; i < n; ++i) turns[i] += fast[i]; now += d; } }
    float on (int target, unsigned busy) const { float v = 0; for (size_t i = 0; i < n; ++i) if (c.lfos[i].target == target && ! (busy >> i & 1u)) v += value (i, busy); return v; } // everything that moves this target. busy: those being worked out, so that a ring of LFOs ends
    float value (size_t i, unsigned busy) const { const auto& l = c.lfos[i]; busy |= 1u << i; const float a = juce::jlimit (-1.0f, 1.0f, l.amount + on (Lfo::amountOf ((int) i), busy)); return a * (l.wave >= kWaves ? (follow ? follow->v[(size_t) (l.wave - kWaves)] * 2 : 0) : waveAt (l.wave, turns[i], (int) i)); }
    const Clip& c; const Follow* follow; size_t n; bool bends = false; double turns[kMostLfos] {}, now = 0, step;
};
double Clip::lfoTurns (size_t n, double beat) const { Bank b (*this, nullptr); b.go (beat); return n < b.n ? b.turns[n] : 0; }
static float moved2 (int p, float v) { const auto& n = info (p); if (p == pSynHue) return v - std::floor (v); if (p == pHue) return v > 180 ? v - 360 : v < -180 ? v + 360 : v; return juce::jlimit (n.lo, n.hi, v); }
float Clip::sway (int p, double beat, const Follow* f) const { if (! moved (p)) return 0; Bank b (*this, f); b.go (beat); return b.on (p, 0) * (info (p).hi - info (p).lo) * 0.5f; }
float Clip::at (int p, double beat, const Follow* f) const { const float v = base (p, beat); if (! moved (p)) return v; Bank b (*this, f); b.go (beat); return moved2 (p, v + b.on (p, 0) * (info (p).hi - info (p).lo) * 0.5f); }
String Clip::targetId (int t) { return t < 0 ? String ("none") : t < kParams ? String (info (t).id) : "lfo" + String ((t - kParams) / 2 + 1) + ((t - kParams) & 1 ? "speed" : "amount"); }
String Clip::targetName (int t) { return t < 0 ? String ("Nothing") : t < kParams ? String (info (t).name) : "LFO " + String ((t - kParams) / 2 + 1) + ((t - kParams) & 1 ? " speed" : " amount"); }
int Clip::targetFrom (const String& id) { for (int t = 0; t < kParams + (int) kMostLfos * 2; ++t) if (targetId (t) == id) return t; return -1; }
void Clip::dropLfo (size_t n) { if (n >= lfos.size()) return; lfos.erase (lfos.begin() + (std::ptrdiff_t) n); for (auto& l : lfos) if (l.target >= kParams) { const int which = (l.target - kParams) / 2; if (which == (int) n) l.target = -1; else if (which > (int) n) l.target -= 2; } }
float curveAt (const Curve& c, double b)
{
    if (c.empty()) return 0; if (b <= c.front().beat) return c.front().v; if (b >= c.back().beat) return c.back().v;
    const auto i = std::upper_bound (c.begin(), c.end(), b, [] (double x, const Key& k) { return x < k.beat; }); const auto& n = *i; const auto& a = *(i - 1);
    float t = (float) ((b - a.beat) / std::max (1.0e-9, n.beat - a.beat)); if (a.kind == 2) return a.v; if (a.kind == 1) t = t * t * (3 - 2 * t); return a.v + (n.v - a.v) * t;
}
Clip::Clip() { for (int p = 0; p < kParams; ++p) v[(size_t) p] = info (p).def; }
double Clip::turns (double beat) const
{
    const auto i = curves.find (pRate); const double to = beat - start, was = kind == kSynth ? in : 0; if (! moved (pRate) && (i == curves.end() || i->second.empty())) return was + to * v[pRate];
    double sum = was; const double step = 0.125; const int n = (int) std::floor (std::max (0.0, to) / step); Bank b (*this, nullptr); const float half = (info (pRate).hi - info (pRate).lo) * 0.5f; auto rateAt = [&] (double x) { b.go (x); return moved2 (pRate, base (pRate, x) + b.on (pRate, 0) * half); }; for (int k = 0; k < n; ++k) sum += rateAt (start + (k + 0.5) * step) * step; const double rest = to - n * step; return sum + rest * rateAt (start + n * step + rest / 2);
}
float Clip::fade (double b) const
{
    double g = 1; if (fadeIn > 0 && b < start + fadeIn) g = std::max (0.0, (b - start) / fadeIn); if (fadeOut > 0 && b > end() - fadeOut) g = std::min (g, std::max (0.0, (end() - b) / fadeOut)); return (float) g;
}
bool Clip::has (int p) const
{
    if (p == pSound) return sounds(); if (kind == kAudio) return false; if (p == pKey) return kind == kVideo || kind == kPicture || kind == kCamera; if (p >= pTextSize && p <= pOutline) return kind == kText; if (p >= pKnob1) return kind == kHydra; if (p >= pFreqX) return kind == kSynth && source == 0; if (p == pPulseWarp) return kind == kSynth; return true;
}

// ---------------------------------------------------------------- time
double Project::secAt (double b) const
{
    const double s = 60 / std::max (1.0, bpm); if (timing.size() < 2) return b * s; const auto& t = timing; if (b <= t.front().first) return t.front().second + (b - t.front().first) * s;
    auto i = std::upper_bound (t.begin(), t.end(), b, [] (double x, auto& q) { return x < q.first; }); if (i == t.end()) --i; const auto& n = *i; const auto& a = *(i - 1); return a.second + (b - a.first) * (n.second - a.second) / std::max (1.0e-9, n.first - a.first);
}
double Project::beatAt (double sec) const
{
    const double s = 60 / std::max (1.0, bpm); if (timing.size() < 2) return sec / s; const auto& t = timing; if (sec <= t.front().second) return t.front().first + (sec - t.front().second) / s;
    auto i = std::upper_bound (t.begin(), t.end(), sec, [] (double x, auto& q) { return x < q.second; }); if (i == t.end()) --i; const auto& n = *i; const auto& a = *(i - 1); return a.first + (sec - a.second) * (n.first - a.first) / std::max (1.0e-9, n.second - a.second);
}
double Project::end() const { double e = 0; for (auto& t : tracks) for (auto& c : t.clips) e = std::max (e, c.end()); return e; }
double Project::source (const Clip& c, double beat) const
{
    double s = c.in + (c.follow ? (beat - c.start) * c.spb : secAt (beat) - secAt (c.start)) * c.speed; if (c.media <= 0) return std::max (0.0, s);
    if (c.loop) { s = std::fmod (s, c.media); return s < 0 ? s + c.media : s; } return s < 0 ? -1 : s >= c.media ? (c.picture() && s < c.media + 0.1 ? c.media - 0.001 : -1) : s;
}
Clip* Project::find (int id) { if (id < 0) { for (auto& t : tracks) if (t.id == -id) return &t.moves; return nullptr; } for (auto& t : tracks) for (auto& c : t.clips) if (c.id == id) return &c; return nullptr; }
int Project::trackOf (int id) const { for (size_t i = 0; i < tracks.size(); ++i) for (auto& c : tracks[i].clips) if (c.id == id) return (int) i; return -1; }
bool Project::shown (const Track& t) const { bool solo = false; for (auto& x : tracks) solo |= x.solo; return ! t.mute && (! solo || t.solo); }
Clip& Project::add (int t, Clip c) { if (c.id == 0) c.id = newId(); auto& v = tracks[(size_t) t].clips; v.push_back (std::move (c)); return v.back(); }
std::vector<int> Project::visibleBetween (const std::vector<int>& l) const { std::vector<int> v; if (l.empty()) return v; const auto [a, b] = std::minmax_element (l.begin(), l.end()); for (int i = *a; i <= *b; ++i) if (std::find (l.begin(), l.end(), i) == l.end() && shown (tracks[(size_t) i])) for (auto& c : tracks[(size_t) i].clips) if (c.picture()) { v.push_back (i); break; } return v; }
void Project::unbounce (int id) // the layers as they were before the bounce, each where it is now
{
    const int at = trackOf (id); if (at < 0) return; const auto old = find (id)->origin; Project was; if (! fromXml (old, was)) return; auto& v = tracks[(size_t) at].clips; v.erase (std::remove_if (v.begin(), v.end(), [id] (auto& c) { return c.id == id; }), v.end()); int place = at;
    for (auto& t : was.tracks) { int to = -1; for (int i = 0; i < (int) tracks.size(); ++i) if (tracks[(size_t) i].id == t.id) to = i; if (to < 0) { Track n; n.id = t.id; to = std::min (place + 1, (int) tracks.size()); tracks.insert (tracks.begin() + to, n); } auto& now = tracks[(size_t) to]; now.name = t.name; if (now.clips.empty()) { now.opacity = t.opacity; now.blend = t.blend; now.tint = t.tint; now.tintBy = t.tintBy; now.mute = t.mute; now.moves.lfos = t.moves.lfos; } for (auto c : t.clips) { if (find (c.id)) c.id = newId(); nextId = std::max (nextId, c.id + 1); now.clips.push_back (std::move (c)); } place = to; }
}
int Project::freeTrack (double a, double b, const String& name)
{
    for (size_t i = 0; i < tracks.size(); ++i) if (tracks[i].name == name) { bool ok = true; for (auto& c : tracks[i].clips) ok &= c.end() <= a + 1.0e-6 || c.start >= b - 1.0e-6; if (ok) return (int) i; }
    Track t; t.id = newId(); t.name = name; tracks.insert (tracks.begin(), t); return 0;
}
const SynthState* SynthTake::find (int ch, double b) const
{
    auto i = std::upper_bound (all.begin(), all.end(), b, [] (double x, const At& a) { return x < a.beat; }); while (i != all.begin()) { --i; if (i->channel == ch) return b - i->beat < 1 ? &i->s : nullptr; } return nullptr;
}
const SynthTake::Heard* SynthTake::heardAt (double b) const { if (heard.empty()) return nullptr; auto i = std::upper_bound (heard.begin(), heard.end(), b, [] (double x, const Heard& k) { return x < k.beat; }); if (i != heard.begin()) --i; return &*i; }
const std::array<float, 16>* SynthTake::knobsAt (double b) const
{
    if (knobs.empty()) return nullptr; auto i = std::upper_bound (knobs.begin(), knobs.end(), b, [] (double x, const Knobs& k) { return x < k.beat; }); if (i != knobs.begin()) --i; return &i->v;
}

// ---------------------------------------------------------------- saving
static String hex (juce::uint32 c) { return juce::String::toHexString ((int) c); }
static juce::uint32 unhex (const juce::XmlElement& e, const char* n, juce::uint32 other) { return e.hasAttribute (n) ? (juce::uint32) e.getStringAttribute (n).getHexValue32() : other; }
static void putLfos (juce::XmlElement& e, const Clip& c) { for (auto& l : c.lfos) { auto* u = e.createNewChildElement ("LFO"); u->setAttribute ("target", Clip::targetId (l.target)); u->setAttribute ("wave", l.wave); u->setAttribute ("amount", l.amount); u->setAttribute ("beats", l.beats); u->setAttribute ("phase", l.phase); } }
static void getLfos (const juce::XmlElement& e, Clip& c) { auto num = [] (double v, double lo, double hi, double other) { return std::isfinite (v) ? juce::jlimit (lo, hi, v) : other; }; for (auto* u : e.getChildWithTagNameIterator ("LFO")) if (c.lfos.size() < Clip::kMostLfos) c.lfos.push_back ({ Clip::targetFrom (u->getStringAttribute ("target")), juce::jlimit (0, kSources - 1, u->getIntAttribute ("wave")), (float) num (u->getDoubleAttribute ("amount"), -1, 1, 0), (float) num (u->getDoubleAttribute ("beats", 4), 0.05, 1024, 4), (float) num (u->getDoubleAttribute ("phase"), 0, 1, 0) }); }
String Project::toXml() const
{
    juce::XmlElement x ("TWINLANEVIDEO"); x.setAttribute ("version", 1); x.setAttribute ("bpm", bpm); x.setAttribute ("w", w); x.setAttribute ("h", h); x.setAttribute ("fps", fps); x.setAttribute ("next", nextId);
    if (! timing.empty()) { String s; for (auto& t : timing) s << String (t.first, 6) << "," << String (t.second, 6) << " "; x.setAttribute ("timing", s.trim()); }
    for (auto& t : tracks)
    {
        auto* e = x.createNewChildElement ("TRACK"); e->setAttribute ("id", t.id); e->setAttribute ("name", t.name); if (t.arm) e->setAttribute ("arm", true); if (t.input.isNotEmpty()) e->setAttribute ("input", t.input); e->setAttribute ("mute", t.mute); e->setAttribute ("solo", t.solo); e->setAttribute ("opacity", t.opacity); e->setAttribute ("tintBy", t.tintBy); e->setAttribute ("tint", hex (t.tint)); e->setAttribute ("blend", t.blend); putLfos (*e, t.moves);
        for (auto& c : t.clips)
        {
            auto* k = e->createNewChildElement ("CLIP"); k->setAttribute ("id", c.id); k->setAttribute ("kind", (int) c.kind); k->setAttribute ("name", c.name); if (c.file.isNotEmpty()) k->setAttribute ("file", c.file); if (c.matte.isNotEmpty()) k->setAttribute ("matte", c.matte); if (c.origin.isNotEmpty()) k->createNewChildElement ("ORIGIN")->addTextElement (c.origin); k->setAttribute ("start", c.start); k->setAttribute ("len", c.len); k->setAttribute ("in", c.in); k->setAttribute ("speed", c.speed); k->setAttribute ("spb", c.spb); k->setAttribute ("media", c.media);
            k->setAttribute ("fadeIn", c.fadeIn); k->setAttribute ("fadeOut", c.fadeOut); k->setAttribute ("follow", c.follow); k->setAttribute ("loop", c.loop); k->setAttribute ("fill", c.fill); k->setAttribute ("guide", c.guide); k->setAttribute ("band", c.band); k->setAttribute ("colour", hex (c.colour)); k->setAttribute ("tint", hex (c.tint)); k->setAttribute ("key", hex (c.key));
            if (c.kind == kText) { k->setAttribute ("font", c.font); k->setAttribute ("bold", c.bold); k->setAttribute ("italic", c.italic); k->setAttribute ("align", c.align); k->createNewChildElement ("TEXT")->addTextElement (c.text); } if (c.kind == kHydra) k->createNewChildElement ("TEXT")->addTextElement (c.text); if (c.kind == kSynth) { k->setAttribute ("shape", c.shape); k->setAttribute ("source", c.source); }
            for (int p = 0; p < kParams; ++p) if (c.v[(size_t) p] != info (p).def) k->setAttribute (String ("p_") + info (p).id, c.v[(size_t) p]);
            putLfos (*k, c);
            for (auto& [p, q] : c.curves) { String s; for (auto& a : q) s << String (a.beat, 5) << "," << String (a.v, 5) << "," << a.kind << " "; auto* u = k->createNewChildElement ("CURVE"); u->setAttribute ("p", info (p).id); u->setAttribute ("points", s.trim()); }
        }
    }
    if (take && ! take->knobs.empty()) { String s; for (auto& k : take->knobs) { s << String (k.beat, 5); for (float f : k.v) s << "," << String (f, 4); s << " "; } x.createNewChildElement ("KNOBTAKE")->addTextElement (s.trim()); }
    if (take && ! take->heard.empty()) { juce::MemoryOutputStream m; { juce::GZIPCompressorOutputStream z (m, 9); for (auto& a : take->heard) { z.writeDouble (a.beat); for (float f : a.v) z.writeFloat (f); } } auto* q = x.createNewChildElement ("TRACKTAKE"); q->setAttribute ("tracks", kTracks); q->addTextElement (juce::Base64::toBase64 (m.getData(), m.getDataSize())); }
    if (take && ! take->all.empty()) { juce::MemoryOutputStream m; { juce::GZIPCompressorOutputStream z (m, 9); for (auto& a : take->all) { z.writeDouble (a.beat); z.writeInt (a.channel); z.write (&a.s, sizeof (SynthState)); } } auto* e = x.createNewChildElement ("SYNTHTAKE"); e->setAttribute ("size", (int) sizeof (SynthState)); e->addTextElement (juce::Base64::toBase64 (m.getData(), m.getDataSize())); }
    return x.toString();
}
bool Project::fromXml (const String& s, Project& p)
{
    const auto x = juce::parseXML (s); if (x == nullptr || ! x->hasTagName ("TWINLANEVIDEO")) return false; Project o; auto num = [] (double v, double lo, double hi, double other) { return std::isfinite (v) ? juce::jlimit (lo, hi, v) : other; };
    o.bpm = num (x->getDoubleAttribute ("bpm", 120), 10, 1000, 120); o.w = juce::jlimit (16, 4096, x->getIntAttribute ("w", 1920)) & ~1; o.h = juce::jlimit (16, 4096, x->getIntAttribute ("h", 1080)) & ~1; o.fps = juce::jlimit (1, 120, x->getIntAttribute ("fps", 30)); o.nextId = std::max (1, x->getIntAttribute ("next", 1));
    for (auto& t : juce::StringArray::fromTokens (x->getStringAttribute ("timing"), " ", "")) if (t.containsChar (',')) { const double b = t.upToFirstOccurrenceOf (",", false, false).getDoubleValue(), q = t.fromFirstOccurrenceOf (",", false, false).getDoubleValue(); if (o.timing.empty() || (b > o.timing.back().first && q > o.timing.back().second)) o.timing.push_back ({ b, q }); }
    for (auto* e : x->getChildWithTagNameIterator ("TRACK"))
    {
        Track t; t.id = e->getIntAttribute ("id"); t.name = e->getStringAttribute ("name"); t.arm = e->getBoolAttribute ("arm"); t.input = e->getStringAttribute ("input"); t.mute = e->getBoolAttribute ("mute"); t.solo = e->getBoolAttribute ("solo"); t.opacity = (float) num (e->getDoubleAttribute ("opacity", 1), 0, 1, 1); t.tintBy = (float) num (e->getDoubleAttribute ("tintBy"), 0, 1, 0); t.tint = unhex (*e, "tint", t.tint); t.blend = juce::jlimit (0, kBlends - 1, e->getIntAttribute ("blend")); getLfos (*e, t.moves);
        for (auto* k : e->getChildWithTagNameIterator ("CLIP"))
        {
            Clip c; c.id = k->getIntAttribute ("id"); c.kind = (Kind) juce::jlimit (0, (int) kHydra, k->getIntAttribute ("kind")); c.name = k->getStringAttribute ("name"); c.file = k->getStringAttribute ("file"); c.matte = k->getStringAttribute ("matte"); if (auto* q = k->getChildByName ("ORIGIN")) c.origin = q->getAllSubText(); c.start = num (k->getDoubleAttribute ("start"), 0, 1.0e6, 0); c.len = num (k->getDoubleAttribute ("len", 16), 0.01, 1.0e6, 16); c.in = num (k->getDoubleAttribute ("in"), 0, 1.0e7, 0); c.speed = num (k->getDoubleAttribute ("speed", 1), -16, 16, 1); c.spb = num (k->getDoubleAttribute ("spb", 0.5), 0.01, 60, 0.5); c.media = num (k->getDoubleAttribute ("media"), 0, 1.0e7, 0);
            c.fadeIn = num (k->getDoubleAttribute ("fadeIn"), 0, c.len, 0); c.fadeOut = num (k->getDoubleAttribute ("fadeOut"), 0, c.len, 0); c.follow = k->getBoolAttribute ("follow"); c.loop = k->getBoolAttribute ("loop"); c.fill = k->getBoolAttribute ("fill"); c.guide = k->getBoolAttribute ("guide"); c.band = juce::jlimit (0, 3, k->getIntAttribute ("band", 1)); c.colour = unhex (*k, "colour", c.colour); c.tint = unhex (*k, "tint", c.tint); c.key = unhex (*k, "key", c.key);
            c.font = k->getStringAttribute ("font"); c.bold = k->getBoolAttribute ("bold", true); c.italic = k->getBoolAttribute ("italic"); c.align = juce::jlimit (0, 2, k->getIntAttribute ("align", 1)); if (auto* q = k->getChildByName ("TEXT")) c.text = q->getAllSubText(); c.shape = juce::jlimit (0, kShapes - 1, k->getIntAttribute ("shape", sPlasma)); c.source = juce::jlimit (0, 8, k->getIntAttribute ("source"));
            for (int i = 0; i < kParams; ++i) { const auto& n = info (i); c.v[(size_t) i] = (float) num (k->getDoubleAttribute (String ("p_") + n.id, n.def), n.lo, n.hi, n.def); }
            getLfos (*k, c);
            for (auto* u : k->getChildWithTagNameIterator ("CURVE")) for (int i = 0; i < kParams; ++i) if (u->getStringAttribute ("p") == info (i).id)
            {
                Curve q; for (auto& t2 : juce::StringArray::fromTokens (u->getStringAttribute ("points"), " ", "")) { const auto f = juce::StringArray::fromTokens (t2, ",", ""); if (f.size() == 3) q.push_back ({ num (f[0].getDoubleValue(), -1.0e6, 1.0e6, 0), (float) num (f[1].getDoubleValue(), info (i).lo, info (i).hi, info (i).def), juce::jlimit (0, 2, f[2].getIntValue()) }); }
                std::stable_sort (q.begin(), q.end(), [] (auto& a, auto& b) { return a.beat < b.beat; }); if (! q.empty()) c.curves[i] = q;
            }
            o.nextId = std::max (o.nextId, c.id + 1); t.clips.push_back (std::move (c));
        }
        o.nextId = std::max (o.nextId, t.id + 1); o.tracks.push_back (std::move (t));
    }
    if (auto* e = x->getChildByName ("SYNTHTAKE"); e != nullptr && e->getIntAttribute ("size") == (int) sizeof (SynthState))
    {
        juce::MemoryOutputStream m; if (juce::Base64::convertFromBase64 (m, e->getAllSubText().removeCharacters (" \r\n\t"))) { juce::MemoryInputStream i (m.getData(), m.getDataSize(), false); juce::GZIPDecompressorInputStream z (i); auto t = std::make_shared<SynthTake>(); while (! z.isExhausted() && t->all.size() < 2000000) { SynthTake::At a; a.beat = z.readDouble(); a.channel = z.readInt(); if (z.read (&a.s, sizeof (SynthState)) != (int) sizeof (SynthState)) break; a.s.voices = juce::jlimit (0, 4, a.s.voices); if (std::isfinite (a.beat)) t->all.push_back (a); } o.take = t; }
    }
    if (auto* e = x->getChildByName ("KNOBTAKE"))
    {
        auto t = o.take ? std::make_shared<SynthTake> (*o.take) : std::make_shared<SynthTake>(); for (auto& w2 : juce::StringArray::fromTokens (e->getAllSubText(), " \n", "")) { const auto f = juce::StringArray::fromTokens (w2, ",", ""); if (f.size() != 17) continue; SynthTake::Knobs k; k.beat = f[0].getDoubleValue(); for (int i = 0; i < 16; ++i) k.v[(size_t) i] = (float) num (f[i + 1].getDoubleValue(), -400, 400, 0); t->knobs.push_back (k); } o.take = t;
    }
    if (auto* e = x->getChildByName ("TRACKTAKE"))
    {
        auto t = o.take ? std::make_shared<SynthTake> (*o.take) : std::make_shared<SynthTake>(); juce::MemoryOutputStream m; if (juce::Base64::convertFromBase64 (m, e->getAllSubText().removeCharacters (" \r\n\t"))) { juce::MemoryInputStream i (m.getData(), m.getDataSize(), false); juce::GZIPDecompressorInputStream z (i); while (! z.isExhausted() && t->heard.size() < 2000000) { SynthTake::Heard a; char raw[8 + kTracks * 8] {}; const int many = juce::jlimit (1, kTracks, e->getIntAttribute ("tracks", 8)); if (z.read (raw, 8 + many * 8) != 8 + many * 8) break; juce::MemoryInputStream r (raw, sizeof raw, false); a.beat = r.readDouble(); for (auto& f : a.v) { f = r.readFloat(); if (! std::isfinite (f)) f = 0; } if (std::isfinite (a.beat)) t->heard.push_back (a); } } o.take = t;
    }
    p = std::move (o); return true;
}

// ---------------------------------------------------------------- making and cutting
Clip makeClip (Project& p, Kind k, double start, double len)
{
    static const char* names[] = { "Video", "Picture", "Text", "Synth", "Colour", "Sound", "Camera", "Hydra" }; Clip c; c.id = p.newId(); c.kind = k; c.name = names[k]; c.start = start; c.len = len; c.spb = 60 / p.bpm; if (k == kText) c.v[pTint] = 0; if (k == kColour) c.colour = 0xff000000; return c;
}
static void shiftCurves (Clip& c, double by) { for (auto& [p, q] : c.curves) for (auto& k : q) k.beat += by; }
void trimLeft (const Project& p, Clip& c, double to)
{
    to = juce::jlimit (0.0, c.end() - 0.0625, to); if (c.sounds()) { double s = c.in + (c.follow ? (to - c.start) * c.spb : p.secAt (to) - p.secAt (c.start)) * c.speed; if (c.loop && c.media > 0) { s = std::fmod (s, c.media); if (s < 0) s += c.media; } else if (s < 0 && c.speed > 0) { const double back = -s / c.speed; to = c.follow ? to + back / c.spb : p.beatAt (p.secAt (to) + back); s = 0; } c.in = std::max (0.0, s); }
    std::vector<double> places; for (size_t i = 0; i < c.lfos.size(); ++i) places.push_back (c.lfoTurns (i, to) - to / std::max (0.01f, c.lfos[i].beats)); const auto rateTurns = c.kind == kSynth ? c.turns (to) : 0.0;
    for (size_t i = 0; i < c.lfos.size(); ++i) c.lfos[i].phase = (float) (places[i] - std::floor (places[i])); // the LFOs go on where they were too
    if (c.kind == kHydra) c.in += p.secAt (to) - p.secAt (c.start); // so does the code's time
    if (c.kind == kSynth) { const double q = std::fmod (rateTurns, 1000.0); c.in = q < 0 ? q + 1000 : q; } // it goes on where it was
    shiftCurves (c, c.start - to); c.len = c.end() - to; c.start = to; c.fadeIn = std::min (c.fadeIn, c.len); c.fadeOut = std::min (c.fadeOut, c.len);
}
void splitClip (Project& p, int id, double beat)
{
    const int t = p.trackOf (id); if (t < 0) return; auto* c = p.find (id); if (beat <= c->start + 0.03 || beat >= c->end() - 0.03) return; Clip b = *c; b.id = p.newId(); trimLeft (p, b, beat); b.fadeIn = 0; c->len = beat - c->start; c->fadeOut = 0; c->fadeIn = std::min (c->fadeIn, c->len); p.add (t, std::move (b));
}
Project starter()
{
    Project p; for (auto* n : { "Text", "Layer 3", "Layer 2", "Synth" }) { Track t; t.id = p.newId(); t.name = n; p.tracks.push_back (t); }
    auto s = makeClip (p, kSynth, 0, 128); s.name = "Plasma"; s.v[pPulseWarp] = 0.5f; s.v[pPulseLight] = 0.3f; p.add (3, s); return p;
}
Project demo()
{
    Project p; for (auto* n : { "Titles", "Rings", "Colour wash", "Weave" }) { Track t; t.id = p.newId(); t.name = n; p.tracks.push_back (t); } p.tracks[1].blend = bScreen; p.tracks[1].opacity = 0.8f; p.tracks[2].blend = bMultiply;
    auto a = makeClip (p, kSynth, 0, 64); a.shape = sWeave; a.name = "Weave"; a.v[pFreqX] = 3; a.v[pFreqY] = 1.5f; a.v[pSynHue] = 0.6f; a.v[pPulseWarp] = 0.4f; a.curves[pWarp] = { { 0, 0.1f, 1 }, { 32, 1.1f, 1 }, { 64, 0.1f, 0 } }; a.fadeIn = 4; a.fadeOut = 8; a.lfos.push_back ({ pFreqX, wSine, 0.08f, 8, 0 }); p.add (3, a);
    auto w = makeClip (p, kColour, 16, 48); w.colour = 0xffff6a3d; w.v[pOpacity] = 0.6f; w.curves[pHue] = { { 0, 0, 0 }, { 48, 180, 0 } }; w.fadeIn = 8; w.fadeOut = 8; p.add (2, w);
    auto r = makeClip (p, kSynth, 8, 48); r.shape = sRings; r.name = "Rings"; r.v[pFreqX] = 4; r.v[pFreqY] = 6; r.v[pWarp] = 0.2f; r.v[pMirror] = 6; r.v[pSynHue] = 0.95f; r.curves[pOpacity] = { { 0, 0, 1 }, { 16, 0.9f, 1 }, { 48, 0.2f, 0 } }; r.v[pPulseSize] = 0.3f; r.lfos.push_back ({ pSynHue, wDrift, 0.3f, 16, 0 }); p.add (1, r);
    auto t = makeClip (p, kText, 2, 14); t.text = "TWINLANE\nVIDEO"; t.v[pTextSize] = 0.2f; t.curves[pReveal] = { { 0, 0, 0 }, { 6, 1, 0 } }; t.fadeOut = 3; t.name = "TWINLANE"; p.add (0, t);
    auto u = makeClip (p, kText, 20, 16); u.text = "every layer has its own opacity and colour"; u.bold = false; u.v[pTextSize] = 0.075f; u.v[pY] = 0.7f; u.fadeIn = 2; u.fadeOut = 2; u.curves[pX] = { { 0, -0.3f, 1 }, { 16, 0.3f, 0 } }; u.name = u.text; p.add (0, u); return p;
}
} // namespace tv
