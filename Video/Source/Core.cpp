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
        { "opacity", "Opacity", 0, 1, 1, "%", 1 }, { "x", "Across", -1.5f, 1.5f, 0, "%", 1 }, { "y", "Down", -1.5f, 1.5f, 0, "%", 1 }, { "size", "Size", 0, 4, 1, "%", 2 }, { "rotate", "Turn", -360, 360, 0, "deg", 1 },
        { "hue", "Hue", -180, 180, 0, "deg", 1 }, { "saturation", "Saturation", 0, 3, 1, "%", 1 }, { "brightness", "Brightness", -1, 1, 0, "%", 1 }, { "contrast", "Contrast", 0, 3, 1, "%", 1 }, { "tint", "Tint", 0, 1, 0, "%", 1 }, { "key", "Colour key", 0, 1, 0, "%", 1 },
        { "pulseSize", "Pulse size", 0, 1, 0, "%", 1 }, { "pulseLight", "Pulse light", 0, 1, 0, "%", 1 }, { "pulseWarp", "Pulse warp", 0, 1, 0, "%", 1 }, { "sound", "Volume", 0, 1.5f, 1, "%", 1 },
        { "textSize", "Text size", 0.02f, 0.6f, 0.14f, "%", 1 }, { "reveal", "Type on", 0, 1, 1, "%", 1 }, { "outline", "Outline", 0, 1, 0, "%", 1 },
        { "freqX", "Shapes across", 0, 24, 2.5f, "", 2 }, { "freqY", "Shapes down", 0, 24, 2, "", 2 }, { "warp", "Warp", 0, 2, 0.35f, "%", 1 }, { "rate", "Rate", -4, 4, 0.25f, "/beat", 1 },
        { "synHue", "Colour", 0, 1, 0.55f, "%", 1 }, { "spread", "Colour spread", 0, 2, 0.35f, "%", 1 }, { "synSat", "Colour depth", 0, 1, 0.85f, "%", 1 }, { "fold", "Fold", 1, 8, 1, "x", 1 }, { "mirror", "Mirrors", 1, 12, 1, "int", 1 }, { "pixel", "Pixels", 0, 1, 0, "%", 1 } };
    return all[p];
}
String paramText (int p, float v)
{
    const String u (info (p).unit); if (u == "%") return String (juce::roundToInt (v * 100)) + "%"; if (u == "deg") return String (juce::roundToInt (v)) + juce::String::charToString (0xb0); if (u == "int") return String (juce::roundToInt (v)); if (u == "/beat") return String (v, 2) + " a beat"; return String (v, 2) + (u == "x" ? "x" : "");
}
const char* const blendNames[kBlends] = { "Normal", "Add", "Screen", "Multiply", "Difference", "Lighten" };
const char* const shapeNames[kShapes] = { "Bars", "Rings", "Plasma", "Tunnel", "Weave", "Moire", "Scope", "Clouds" };
const char* const bandNames[4] = { "Everything", "Bass", "Middle", "Treble" };

float curveAt (const Curve& c, double b)
{
    if (c.empty()) return 0; if (b <= c.front().beat) return c.front().v; if (b >= c.back().beat) return c.back().v;
    const auto i = std::upper_bound (c.begin(), c.end(), b, [] (double x, const Key& k) { return x < k.beat; }); const auto& n = *i; const auto& a = *(i - 1);
    float t = (float) ((b - a.beat) / std::max (1.0e-9, n.beat - a.beat)); if (a.kind == 2) return a.v; if (a.kind == 1) t = t * t * (3 - 2 * t); return a.v + (n.v - a.v) * t;
}
Clip::Clip() { for (int p = 0; p < kParams; ++p) v[(size_t) p] = info (p).def; }
double Clip::turns (double beat) const
{
    const auto i = curves.find (pRate); const double to = beat - start, was = kind == kSynth ? in : 0; if (i == curves.end() || i->second.empty()) return was + to * v[pRate];
    double sum = was; const double step = 0.125; const int n = (int) std::floor (std::max (0.0, to) / step); for (int k = 0; k < n; ++k) sum += curveAt (i->second, (k + 0.5) * step) * step; const double rest = to - n * step; return sum + rest * curveAt (i->second, n * step + rest / 2);
}
float Clip::fade (double b) const
{
    double g = 1; if (fadeIn > 0 && b < start + fadeIn) g = std::max (0.0, (b - start) / fadeIn); if (fadeOut > 0 && b > end() - fadeOut) g = std::min (g, std::max (0.0, (end() - b) / fadeOut)); return (float) g;
}
bool Clip::has (int p) const
{
    if (p == pSound) return sounds(); if (kind == kAudio) return false; if (p == pKey) return kind == kVideo || kind == kPicture || kind == kCamera; if (p >= pTextSize && p <= pOutline) return kind == kText; if (p >= pFreqX) return kind == kSynth && source == 0; if (p == pPulseWarp) return kind == kSynth; return true;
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
Clip* Project::find (int id) { for (auto& t : tracks) for (auto& c : t.clips) if (c.id == id) return &c; return nullptr; }
int Project::trackOf (int id) const { for (size_t i = 0; i < tracks.size(); ++i) for (auto& c : tracks[i].clips) if (c.id == id) return (int) i; return -1; }
bool Project::shown (const Track& t) const { bool solo = false; for (auto& x : tracks) solo |= x.solo; return ! t.mute && (! solo || t.solo); }
Clip& Project::add (int t, Clip c) { if (c.id == 0) c.id = newId(); auto& v = tracks[(size_t) t].clips; v.push_back (std::move (c)); return v.back(); }
int Project::freeTrack (double a, double b, const String& name)
{
    for (size_t i = 0; i < tracks.size(); ++i) if (tracks[i].name == name) { bool ok = true; for (auto& c : tracks[i].clips) ok &= c.end() <= a + 1.0e-6 || c.start >= b - 1.0e-6; if (ok) return (int) i; }
    Track t; t.id = newId(); t.name = name; tracks.insert (tracks.begin(), t); return 0;
}
const SynthState* SynthTake::find (int ch, double b) const
{
    auto i = std::upper_bound (all.begin(), all.end(), b, [] (double x, const At& a) { return x < a.beat; }); while (i != all.begin()) { --i; if (i->channel == ch) return b - i->beat < 1 ? &i->s : nullptr; } return nullptr;
}
const std::array<float, 16>* SynthTake::knobsAt (double b) const
{
    if (knobs.empty()) return nullptr; auto i = std::upper_bound (knobs.begin(), knobs.end(), b, [] (double x, const Knobs& k) { return x < k.beat; }); if (i != knobs.begin()) --i; return &i->v;
}

// ---------------------------------------------------------------- saving
static String hex (juce::uint32 c) { return juce::String::toHexString ((int) c); }
static juce::uint32 unhex (const juce::XmlElement& e, const char* n, juce::uint32 other) { return e.hasAttribute (n) ? (juce::uint32) e.getStringAttribute (n).getHexValue32() : other; }
String Project::toXml() const
{
    juce::XmlElement x ("TWINLANEVIDEO"); x.setAttribute ("version", 1); x.setAttribute ("bpm", bpm); x.setAttribute ("w", w); x.setAttribute ("h", h); x.setAttribute ("fps", fps); x.setAttribute ("next", nextId);
    if (! timing.empty()) { String s; for (auto& t : timing) s << String (t.first, 6) << "," << String (t.second, 6) << " "; x.setAttribute ("timing", s.trim()); }
    for (auto& t : tracks)
    {
        auto* e = x.createNewChildElement ("TRACK"); e->setAttribute ("id", t.id); e->setAttribute ("name", t.name); e->setAttribute ("mute", t.mute); e->setAttribute ("solo", t.solo); e->setAttribute ("opacity", t.opacity); e->setAttribute ("tintBy", t.tintBy); e->setAttribute ("tint", hex (t.tint)); e->setAttribute ("blend", t.blend);
        for (auto& c : t.clips)
        {
            auto* k = e->createNewChildElement ("CLIP"); k->setAttribute ("id", c.id); k->setAttribute ("kind", (int) c.kind); k->setAttribute ("name", c.name); if (c.file.isNotEmpty()) k->setAttribute ("file", c.file); k->setAttribute ("start", c.start); k->setAttribute ("len", c.len); k->setAttribute ("in", c.in); k->setAttribute ("speed", c.speed); k->setAttribute ("spb", c.spb); k->setAttribute ("media", c.media);
            k->setAttribute ("fadeIn", c.fadeIn); k->setAttribute ("fadeOut", c.fadeOut); k->setAttribute ("follow", c.follow); k->setAttribute ("loop", c.loop); k->setAttribute ("fill", c.fill); k->setAttribute ("guide", c.guide); k->setAttribute ("band", c.band); k->setAttribute ("colour", hex (c.colour)); k->setAttribute ("tint", hex (c.tint)); k->setAttribute ("key", hex (c.key));
            if (c.kind == kText) { k->setAttribute ("font", c.font); k->setAttribute ("bold", c.bold); k->setAttribute ("italic", c.italic); k->setAttribute ("align", c.align); k->createNewChildElement ("TEXT")->addTextElement (c.text); } if (c.kind == kSynth) { k->setAttribute ("shape", c.shape); k->setAttribute ("source", c.source); }
            for (int p = 0; p < kParams; ++p) if (c.v[(size_t) p] != info (p).def) k->setAttribute (String ("p_") + info (p).id, c.v[(size_t) p]);
            for (auto& [p, q] : c.curves) { String s; for (auto& a : q) s << String (a.beat, 5) << "," << String (a.v, 5) << "," << a.kind << " "; auto* u = k->createNewChildElement ("CURVE"); u->setAttribute ("p", info (p).id); u->setAttribute ("points", s.trim()); }
        }
    }
    if (take && ! take->knobs.empty()) { String s; for (auto& k : take->knobs) { s << String (k.beat, 5); for (float f : k.v) s << "," << String (f, 4); s << " "; } x.createNewChildElement ("KNOBTAKE")->addTextElement (s.trim()); }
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
        Track t; t.id = e->getIntAttribute ("id"); t.name = e->getStringAttribute ("name"); t.mute = e->getBoolAttribute ("mute"); t.solo = e->getBoolAttribute ("solo"); t.opacity = (float) num (e->getDoubleAttribute ("opacity", 1), 0, 1, 1); t.tintBy = (float) num (e->getDoubleAttribute ("tintBy"), 0, 1, 0); t.tint = unhex (*e, "tint", t.tint); t.blend = juce::jlimit (0, kBlends - 1, e->getIntAttribute ("blend"));
        for (auto* k : e->getChildWithTagNameIterator ("CLIP"))
        {
            Clip c; c.id = k->getIntAttribute ("id"); c.kind = (Kind) juce::jlimit (0, (int) kCamera, k->getIntAttribute ("kind")); c.name = k->getStringAttribute ("name"); c.file = k->getStringAttribute ("file"); c.start = num (k->getDoubleAttribute ("start"), 0, 1.0e6, 0); c.len = num (k->getDoubleAttribute ("len", 16), 0.01, 1.0e6, 16); c.in = num (k->getDoubleAttribute ("in"), 0, 1.0e7, 0); c.speed = num (k->getDoubleAttribute ("speed", 1), -16, 16, 1); c.spb = num (k->getDoubleAttribute ("spb", 0.5), 0.01, 60, 0.5); c.media = num (k->getDoubleAttribute ("media"), 0, 1.0e7, 0);
            c.fadeIn = num (k->getDoubleAttribute ("fadeIn"), 0, c.len, 0); c.fadeOut = num (k->getDoubleAttribute ("fadeOut"), 0, c.len, 0); c.follow = k->getBoolAttribute ("follow"); c.loop = k->getBoolAttribute ("loop"); c.fill = k->getBoolAttribute ("fill"); c.guide = k->getBoolAttribute ("guide"); c.band = juce::jlimit (0, 3, k->getIntAttribute ("band", 1)); c.colour = unhex (*k, "colour", c.colour); c.tint = unhex (*k, "tint", c.tint); c.key = unhex (*k, "key", c.key);
            c.font = k->getStringAttribute ("font"); c.bold = k->getBoolAttribute ("bold", true); c.italic = k->getBoolAttribute ("italic"); c.align = juce::jlimit (0, 2, k->getIntAttribute ("align", 1)); if (auto* q = k->getChildByName ("TEXT")) c.text = q->getAllSubText(); c.shape = juce::jlimit (0, kShapes - 1, k->getIntAttribute ("shape", sPlasma)); c.source = juce::jlimit (0, 8, k->getIntAttribute ("source"));
            for (int i = 0; i < kParams; ++i) { const auto& n = info (i); c.v[(size_t) i] = (float) num (k->getDoubleAttribute (String ("p_") + n.id, n.def), n.lo, n.hi, n.def); }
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
    p = std::move (o); return true;
}

// ---------------------------------------------------------------- making and cutting
Clip makeClip (Project& p, Kind k, double start, double len)
{
    static const char* names[] = { "Video", "Picture", "Text", "Synth", "Colour", "Sound", "Camera" }; Clip c; c.id = p.newId(); c.kind = k; c.name = names[k]; c.start = start; c.len = len; c.spb = 60 / p.bpm; if (k == kText) c.v[pTint] = 0; if (k == kColour) c.colour = 0xff000000; return c;
}
static void shiftCurves (Clip& c, double by) { for (auto& [p, q] : c.curves) for (auto& k : q) k.beat += by; }
void trimLeft (const Project& p, Clip& c, double to)
{
    to = juce::jlimit (0.0, c.end() - 0.0625, to); if (c.sounds()) { double s = c.in + (c.follow ? (to - c.start) * c.spb : p.secAt (to) - p.secAt (c.start)) * c.speed; if (c.loop && c.media > 0) { s = std::fmod (s, c.media); if (s < 0) s += c.media; } else if (s < 0 && c.speed > 0) { const double back = -s / c.speed; to = c.follow ? to + back / c.spb : p.beatAt (p.secAt (to) + back); s = 0; } c.in = std::max (0.0, s); }
    if (c.kind == kSynth) { const double q = std::fmod (c.turns (to), 1000.0); c.in = q < 0 ? q + 1000 : q; } // it goes on where it was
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
    auto a = makeClip (p, kSynth, 0, 64); a.shape = sWeave; a.name = "Weave"; a.v[pFreqX] = 3; a.v[pFreqY] = 1.5f; a.v[pSynHue] = 0.6f; a.v[pPulseWarp] = 0.4f; a.curves[pWarp] = { { 0, 0.1f, 1 }, { 32, 1.1f, 1 }, { 64, 0.1f, 0 } }; a.fadeIn = 4; a.fadeOut = 8; p.add (3, a);
    auto w = makeClip (p, kColour, 16, 48); w.colour = 0xffff6a3d; w.v[pOpacity] = 0.6f; w.curves[pHue] = { { 0, 0, 0 }, { 48, 180, 0 } }; w.fadeIn = 8; w.fadeOut = 8; p.add (2, w);
    auto r = makeClip (p, kSynth, 8, 48); r.shape = sRings; r.name = "Rings"; r.v[pFreqX] = 4; r.v[pFreqY] = 6; r.v[pWarp] = 0.2f; r.v[pMirror] = 6; r.v[pSynHue] = 0.95f; r.curves[pOpacity] = { { 0, 0, 1 }, { 16, 0.9f, 1 }, { 48, 0.2f, 0 } }; r.v[pPulseSize] = 0.3f; p.add (1, r);
    auto t = makeClip (p, kText, 2, 14); t.text = "TWINLANE\nVIDEO"; t.v[pTextSize] = 0.2f; t.curves[pReveal] = { { 0, 0, 0 }, { 6, 1, 0 } }; t.fadeOut = 3; t.name = "TWINLANE"; p.add (0, t);
    auto u = makeClip (p, kText, 20, 16); u.text = "every layer has its own opacity and colour"; u.bold = false; u.v[pTextSize] = 0.075f; u.v[pY] = 0.7f; u.fadeIn = 2; u.fadeOut = 2; u.curves[pX] = { { 0, -0.3f, 1 }, { 16, 0.3f, 0 } }; u.name = u.text; p.add (0, u); return p;
}
} // namespace tv
