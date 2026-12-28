#include "Bridge.h"
#include "Processor.h"
#include "BinaryData.h"
#include "ProjectIO.h"
#include "Signals.h"
#include <juce_osc/juce_osc.h>
using juce::String; using juce::var;
using namespace tl;

static var object (std::initializer_list<std::pair<const char*, var>> x) { auto* o = new juce::DynamicObject(); for (auto& [k, v] : x) o->setProperty (k, v); return var (o); }
static double linesIn (Processor& p) { return 60.0 / std::max (1.0, (double) p.song().bpm) / std::max (1, p.song().lpb); } // seconds of one line
static double goThere (Processor& p, double seconds) // the line of its pattern
{
    const auto& s = p.song(); if (s.order.empty() || ! std::isfinite (seconds)) return 0; p.engine.songMode = true; double line = std::fmod (std::max (0.0, seconds / linesIn (p)), std::max (1.0, songLines (s))); int k = 0;
    while (k + 1 < (int) s.order.size() && line >= s.patterns[(size_t) s.order[(size_t) k]]->lines) line -= s.patterns[(size_t) s.order[(size_t) k++]]->lines; p.goTo (k, line); return line;
}
void songGoTo (Processor& p, double seconds) { goThere (p, seconds); }
void songPlay (Processor& p, double seconds) { const bool on = p.engine.playing || p.engine.waiting; double from = p.engine.songMode ? (double) p.ui.line : 0.0; if (seconds >= 0) from = goThere (p, seconds); if (! on) p.togglePlay (from); }
void songStop (Processor& p) { if (p.engine.playing || p.engine.waiting) p.togglePlay(); }
struct Bridge::Inside : juce::Thread, juce::Timer
{
    struct Friend { std::unique_ptr<juce::StreamingSocket> s; std::string got; bool known = false, gone = false; String names; }; // known: it said hello. Anything else, a web page for instance, is shown the door
    Processor& p; juce::StreamingSocket door; std::atomic<bool> open { false }; std::atomic<int> count { 0 }; juce::CriticalSection lock; std::vector<std::shared_ptr<Friend>> all; juce::WaitableEvent stop;
    Inside (Processor& q, int port) : juce::Thread ("Blender"), p (q) { open = door.createListener (port, "127.0.0.1"); if (open) { startThread(); startTimerHz (50); } }
    ~Inside() override { stopTimer(); signalThreadShouldExit(); door.close(); { const juce::ScopedLock l (lock); for (auto& f : all) f->s->close(); } stopThread (3000); }
    void run() override
    {
        while (! threadShouldExit())
        {
            const int r = door.waitUntilReady (true, 15); if (r < 0) break;
            if (r > 0) if (std::unique_ptr<juce::StreamingSocket> s { door.waitForNextConnection() }) { auto f = std::make_shared<Friend>(); f->s = std::move (s); const juce::ScopedLock l (lock); if (all.size() < 8) all.push_back (f); }
            std::vector<std::shared_ptr<Friend>> now; { const juce::ScopedLock l (lock); now = all; }
            for (auto& f : now) while (! f->gone && f->s->waitUntilReady (true, 0) == 1)
            {
                char b[4096]; const int n = f->s->read (b, sizeof b, false); if (n <= 0) { f->gone = true; break; } f->got.append (b, (size_t) n); if (f->got.size() > 65536) { f->gone = true; break; }
                for (size_t e; ! f->gone && (e = f->got.find ('\n')) != std::string::npos;) { const auto line = String::fromUTF8 (f->got.data(), (int) e); f->got.erase (0, e + 1); hear (f, line); }
            }
            { const juce::ScopedLock l (lock); std::erase_if (all, [] (auto& f) { return f->gone; }); count = (int) std::count_if (all.begin(), all.end(), [] (auto& f) { return f->known; }); }
        }
        open = false;
    }
    void hear (const std::shared_ptr<Friend>& f, const String& line)
    {
        const auto v = juce::JSON::parse (line); if (! f->known) { if (v["hello"].toString() != "twinlane") f->gone = true; else { const juce::ScopedLock l (lock); f->known = true; } return; }
        juce::MessageManager::callAsync ([w = std::weak_ptr<int> (alive), this, f, v] { if (w.lock()) obey (*f, v); });
    }
    std::shared_ptr<int> alive = std::make_shared<int> (0);
    void send (Friend& f, const var& v)
    {
        const auto t = juce::JSON::toString (v, true) + "\n"; const auto* d = t.toRawUTF8(); int left = (int) t.getNumBytesAsUTF8(); if (f.gone) return;
        while (left > 0) { if (f.s->waitUntilReady (false, 200) != 1) { f.gone = true; return; } const int n = f.s->write (d, std::min (left, 16384)); if (n <= 0) { f.gone = true; return; } d += n; left -= n; }
    }
    double perLine() const { return linesIn (p); }
    void obey (Friend& f, const var& v)
    {
        const auto what = v["do"].toString();
        if (what == "play") songPlay (p, v.hasProperty ("seconds") ? (double) v["seconds"] : -1);
        else if (what == "stop") songStop (p);
        else if (what == "seek") songGoTo (p, v["seconds"]);
        else if (what == "song")
        {
            const auto& s = p.song(); const double beat = 60.0 / std::max (1.0, (double) s.bpm); juce::Array<var> channels;
            for (int t : s.layout) { juce::Array<var> notes; for (auto& n : playedNotes (s, t)) notes.add (juce::Array<var> { n.at * beat, (n.end - n.at) * beat, n.note, n.vel / 127.0 }); channels.add (object ({ { "name", s.tracks[(size_t) t].name }, { "notes", notes } })); }
            send (f, object ({ { "song", object ({ { "bpm", s.bpm }, { "seconds", songLines (s) * perLine() }, { "channels", channels } }) } }));
        }
    }
    void timerCallback() override
    {
        std::vector<std::shared_ptr<Friend>> now; { const juce::ScopedLock l (lock); for (auto& f : all) if (f->known && ! f->gone) now.push_back (f); } if (now.empty()) return;
        const auto& s = p.song(); juce::Array<var> levels, hits, names; for (int t : s.layout) { levels.add (juce::roundToInt (p.engine.level[(size_t) t] * 10000) / 10000.0); const auto x = p.engine.strikes[(size_t) t].load(); hits.add (juce::Array<var> { (int) (x >> 16), (int) (x >> 8 & 255), (int) (x & 255) / 127.0 }); names.add (s.tracks[(size_t) t].name); }
        const auto v = object ({ { "playing", p.engine.playing.load() }, { "seconds", p.engine.songLine * perLine() }, { "beat", p.engine.songLine / std::max (1, s.lpb) }, { "bpm", s.bpm }, { "length", songLines (s) * perLine() }, { "master", p.engine.masterLevel.load() }, { "levels", levels }, { "hits", hits } });
        const auto n = juce::JSON::toString (names, true); for (auto& f : now) { if (f->names != n) { f->names = n; send (*f, object ({ { "names", names } })); } send (*f, v); }
    }
};
Bridge::Bridge (Processor& p, int port) : in (std::make_unique<Inside> (p, port)) {}
Bridge::~Bridge() = default;
bool Bridge::listening() const { return in->open; } int Bridge::friends() const { return in->count; }
bool Bridge::saveAddOn (const juce::File& f) { return f.replaceWithData (BinaryData::twinlane_blender_py, (size_t) BinaryData::twinlane_blender_pySize); }

struct OscBridge::Inside : juce::Timer, juce::OSCReceiver::Listener<juce::OSCReceiver::MessageLoopCallback>
{
    Processor& p; std::vector<std::unique_ptr<juce::OSCSender>> out; juce::DatagramSocket door { false }; juce::OSCReceiver in; bool hears = false, sends = false, played = false; double bpm = -1; juce::int64 beat = -1; int turn = 0; std::array<juce::uint32, kTracks> seen {}; std::array<String, kTracks> names; std::array<float, kTracks> was {}; std::vector<int> order;
    Inside (Processor& q, const String& to, int take) : p (q)
    {
        sends = true; for (auto& one : juce::StringArray::fromTokens (to, ",; ", {})) if (one.isNotEmpty()) { const auto host = one.upToLastOccurrenceOf (":", false, false); const int port = one.fromLastOccurrenceOf (":", false, false).getIntValue(); auto o = std::make_unique<juce::OSCSender>(); if (port > 0 && port < 65536 && o->connect (host.isEmpty() ? "127.0.0.1" : host, port)) out.push_back (std::move (o)); else sends = false; } sends &= ! out.empty();
        hears = door.bindToPort (take, "127.0.0.1") && in.connectToSocket (door); in.addListener (this); for (int t = 0; t < kTracks; ++t) seen[(size_t) t] = p.engine.strikes[(size_t) t]; startTimerHz (100);
    }
    ~Inside() override { stopTimer(); in.removeListener (this); in.disconnect(); door.shutdown(); }
    void oscMessageReceived (const juce::OSCMessage& m) override
    {
        const auto a = m.getAddressPattern().toString(); auto num = [&] (float other) { return m.isEmpty() ? other : m[0].isFloat32() ? m[0].getFloat32() : m[0].isInt32() ? (float) m[0].getInt32() : other; };
        if (a == "/twinlane/play") { if (num (1) != 0) songPlay (p); else songStop (p); } else if (a == "/twinlane/stop") { if (num (1) != 0) songStop (p); } else if (a == "/twinlane/seek") songGoTo (p, num (0));
        else if (a.startsWith ("/twinlane/fire/")) { const auto n = a.substring (15); if (n.isNotEmpty() && n.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")) if (const int id = Signals::all().known (n.toRawUTF8()); id >= 0) p.engine.fireSignal (id, num (1)); }
    }
    void oscBundleReceived (const juce::OSCBundle& b) override { for (auto& e : b) if (e.isMessage()) oscMessageReceived (e.getMessage()); else oscBundleReceived (e.getBundle()); }
    void timerCallback() override
    {
        const auto& s = p.song(); const bool all = turn % 100 == 0, slow = turn % 4 == 0; ++turn; auto say = [&] (const String& a, auto... v) { if (out.empty()) return; const juce::OSCMessage m (juce::OSCAddressPattern ("/twinlane/" + a), v...); for (auto& o : out) o->send (m); };
        const bool on = p.engine.playing; if (on != played || all) say ("playing", (int) on); if (on != played) beat = -1; played = on; if (s.bpm != bpm || all) say ("bpm", (float) (bpm = s.bpm));
        if (slow) { say ("seconds", (float) (p.engine.songLine * linesIn (p))); say ("level", p.engine.masterLevel.load()); }
        if (on) { double line = p.engine.songLine; for (int k : s.order) { const double n = s.patterns[(size_t) k]->lines; if (line < n) break; line -= n; } if (const auto b = (juce::int64) std::floor (line / std::max (1, s.lpb) + 1.0e-6); b != beat) { beat = b; if (b % 4 == 0) say ("bar", (int) (b / 4 + 1)); say ("beat", (int) (b % 4 + 1)); } }
        if (order != s.layout) { order = s.layout; names.fill ({}); }
        for (int i = 0; i < (int) s.layout.size(); ++i)
        {
            const auto t = (size_t) s.layout[(size_t) i]; const String c = "channel/" + String (i + 1) + "/"; if (names[t] != s.tracks[t].name || all) { names[t] = s.tracks[t].name; say (c + "name", names[t]); }
            if (const auto x = p.engine.strikes[t].load(); x != seen[t]) { seen[t] = x; say (c + "note", (int) (x >> 8 & 255), (float) (x & 255) / 127.0f); } if (slow) if (const float l = p.engine.level[t]; std::abs (l - was[t]) > 0.0005f || all) { was[t] = l; say (c + "level", l); }
        }
    }
};
OscBridge::OscBridge (Processor& p, const String& to, int take) : in (std::make_unique<Inside> (p, to, take)) {}
OscBridge::~OscBridge() = default;
bool OscBridge::listening() const { return in->hears; } bool OscBridge::sending() const { return in->sends; }
bool OscBridge::saveScript (const juce::File& f) { return f.replaceWithData (BinaryData::twinlane_gd, (size_t) BinaryData::twinlane_gdSize); }
bool OscBridge::saveSketch (const juce::File& f) { return f.replaceWithData (BinaryData::Twinlane_pde, (size_t) BinaryData::Twinlane_pdeSize); }
