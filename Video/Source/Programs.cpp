#include "Programs.h"
namespace tv
{
struct Programs::Source
{
    virtual ~Source() = default; mutable std::mutex lock; FramePtr frame; Info info; double last = 0; std::atomic<juce::uint32> wanted { juce::Time::getMillisecondCounter() };
    void took (FramePtr f) { const double now = juce::Time::getMillisecondCounterHiRes(); const std::lock_guard<std::mutex> l (lock); info.state = on; info.error = {}; info.w = f->w; info.h = f->h; const double q = 1000 / std::max (1.0, now - last); info.rate = info.rate <= 0 || last == 0 ? 0.001 : info.rate < 0.01 ? q : info.rate * 0.9 + 0.1 * q; last = now; frame = std::move (f); }
    void ended (State s, const String& why) { const std::lock_guard<std::mutex> l (lock); info.state = s; info.error = why; info.rate = 0; last = 0; frame.reset(); }
};
struct Programs::Window : Source, juce::Thread
{
    Window (Programs& q, String t) : juce::Thread ("window as a layer"), p (q), title (std::move (t)) { startThread(); } ~Window() override { stopThread (6000); } Programs& p; const String title;
    bool idle() const { return juce::Time::getMillisecondCounter() - wanted > 4000; }
    void run() override
    {
        ComThread com;
        while (! threadShouldExit())
        {
            if (idle()) { ended (off, {}); wait (200); continue; } { const std::lock_guard<std::mutex> l (lock); if (info.state != failed) info.state = starting; }
            String e; auto g = ScreenGrabber::window (title, nullptr, e, true); double due = juce::Time::getMillisecondCounterHiRes();
            while (g && ! idle() && ! threadShouldExit()) { auto f = g->grab(); if (! f || g->gone()) { e = "That window was closed"; break; } took (std::move (f)); ++p.count; due = std::max (due + 1000.0 / 30, juce::Time::getMillisecondCounterHiRes()); if (const int ms = (int) (due - juce::Time::getMillisecondCounterHiRes()); ms > 0) wait (ms); }
            if (e.isNotEmpty()) { g.reset(); ended (failed, e); ++p.count; for (int i = 0; i < 10 && ! threadShouldExit() && ! idle(); ++i) wait (100); } // it may be opened again
        }
    }
};
struct Programs::Guest : juce::Thread // one program that sends
{
    Guest (Programs& q, std::unique_ptr<juce::StreamingSocket> x) : juce::Thread ("pictures from a program"), p (q), s (std::move (x)) { startThread(); } ~Guest() override { signalThreadShouldExit(); s->close(); stopThread (4000); } Programs& p; std::unique_ptr<juce::StreamingSocket> s; std::atomic<bool> done { false };
    bool all (void* to, int n) { auto* d = (char*) to; while (n > 0 && ! threadShouldExit()) { const int r = s->waitUntilReady (true, 200); if (r < 0) return false; if (r == 0) continue; const int k = s->read (d, n, false); if (k <= 0) return false; d += k; n -= k; } return n == 0; }
    static juce::uint32 number (const juce::uint8* b) { return (juce::uint32) b[0] | (juce::uint32) b[1] << 8 | (juce::uint32) b[2] << 16 | (juce::uint32) b[3] << 24; }
    void run() override { read(); done = true; }
    void read()
    {
        char hello[8]; juce::uint8 b[12]; if (! all (hello, 8) || std::memcmp (hello, "TWINPIC1", 8) != 0 || ! all (b, 4)) return; const auto n = number (b); if (n < 1 || n > 200) return; std::vector<char> t (n); if (! all (t.data(), (int) n)) return;
        const auto name = String::fromUTF8 (t.data(), (int) n).replaceCharacter ('|', '/').trim(); if (name.isEmpty()) return; const auto src = p.source (sends (name), true);
        while (! threadShouldExit() && all (b, 12))
        {
            const auto w = number (b), h = number (b + 4), kind = number (b + 8); if (w < 1 || h < 1 || w > 8192 || h > 8192 || kind > 1) break; auto f = std::make_shared<Frame> ((int) w, (int) h); if (! all (f->px.data(), (int) f->px.size())) break;
            auto* o = f->px.data(); for (size_t i = 0; i < f->px.size(); i += 4, o += 4) { if (kind == 1) std::swap (o[0], o[2]); if (const int a = o[3]; a != 255) for (int c = 0; c < 3; ++c) o[c] = (juce::uint8) ((o[c] * a + 127) / 255); }
            src->took (std::move (f)); ++p.count; const char got = 1; if (s->write (&got, 1) != 1) break;
        }
        src->ended (off, name + " stopped sending"); ++p.count;
    }
};
struct Programs::Door : juce::Thread
{
    explicit Door (Programs& q, int port) : juce::Thread ("programs that send pictures"), p (q) { open = s.createListener (port, "127.0.0.1"); if (open) startThread(); } ~Door() override { signalThreadShouldExit(); s.close(); stopThread (4000); guests.clear(); }
    void run() override { while (! threadShouldExit()) { const int r = s.waitUntilReady (true, 200); if (r < 0) break; if (r > 0) if (std::unique_ptr<juce::StreamingSocket> x { s.waitForNextConnection() }; x && guests.size() < 8) guests.push_back (std::make_unique<Guest> (p, std::move (x))); std::erase_if (guests, [] (auto& g) { return g->done.load(); }); } open = false; }
    Programs& p; juce::StreamingSocket s; std::atomic<bool> open { false }; std::vector<std::unique_ptr<Guest>> guests;
};
Programs::Programs (int n) : port (n) {}
Programs::~Programs() { door.reset(); std::map<String, std::shared_ptr<Source>> l; { const std::lock_guard<std::mutex> g (lock); l.swap (all); } }
void Programs::listen() { const std::lock_guard<std::mutex> l (lock); if (! door || ! door->open) { door.reset(); door = std::make_unique<Door> (*this, port); } }
bool Programs::listening() const { const std::lock_guard<std::mutex> l (lock); return door && door->open; }
juce::StringArray Programs::senders() const { juce::StringArray n; const std::lock_guard<std::mutex> l (lock); for (auto& [id, s] : all) if (! ofWindow (id)) { const std::lock_guard<std::mutex> k (s->lock); if (s->info.state == on) n.add (name (id)); } return n; }
std::shared_ptr<Programs::Source> Programs::source (const String& id, bool make)
{
    const std::lock_guard<std::mutex> l (lock); if (const auto i = all.find (id); i != all.end()) return i->second; if (! make || name (id).isEmpty()) return nullptr; if (ofWindow (id)) return all[id] = std::make_shared<Window> (*this, name (id)); return all[id] = std::make_shared<Source>();
}
FramePtr Programs::picture (const String& id) { if (! ofWindow (id) && ! listening()) { static std::atomic<juce::uint32> tried { 0 }; const auto now = juce::Time::getMillisecondCounter(); if (now - tried > 2000) { tried = now; listen(); } } const auto s = source (id, true); if (! s) return nullptr; s->wanted = juce::Time::getMillisecondCounter(); const std::lock_guard<std::mutex> l (s->lock); return s->frame; }
Programs::Info Programs::info (const String& id) const { const auto s = const_cast<Programs*> (this)->source (id, false); if (! s) return {}; const std::lock_guard<std::mutex> l (s->lock); return s->info; }
bool Programs::any() const { const std::lock_guard<std::mutex> l (lock); return ! all.empty(); }
} // namespace tv
