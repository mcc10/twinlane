#include "Webcam.h"
namespace tv
{
struct Webcams::Cam : juce::Thread
{
    Cam (Webcams& q, String n) : juce::Thread ("webcam"), w (q), name (std::move (n)) {} ~Cam() override { stopThread (6000); }
    bool idle() const { return juce::Time::getMillisecondCounter() - wanted > 4000; }
    void run() override
    {
        ComThread com;
        while (! threadShouldExit())
        {
            if (idle()) { { const std::lock_guard<std::mutex> l (lock); info.state = off; info.rate = 0; frame.reset(); flipped.reset(); } wait (200); continue; }
            { const std::lock_guard<std::mutex> l (lock); if (info.state != failed) info.state = starting; } again = false; String e; auto r = openWebcam (name, tall, e); int misses = 0; double last = juce::Time::getMillisecondCounterHiRes();
            while (r && ! again && ! idle() && ! threadShouldExit())
            {
                if (const auto f = r->next()) { misses = 0; const double now = juce::Time::getMillisecondCounterHiRes(); { const std::lock_guard<std::mutex> l (lock); frame = f; flipped.reset(); info.state = on; info.error = {}; info.w = f->w; info.h = f->h; const double q = 1000 / std::max (1.0, now - last); info.rate = info.rate <= 0 ? q : info.rate * 0.9 + 0.1 * q; } last = now; ++w.count; }
                else if (++misses > 3) { e = r->error.isNotEmpty() ? r->error : String ("The webcam stopped sending"); break; }
            }
            if (e.isNotEmpty()) { r.reset(); { const std::lock_guard<std::mutex> l (lock); info.state = failed; info.error = e; info.rate = 0; frame.reset(); flipped.reset(); } ++w.count; for (int i = 0; i < 20 && ! again && ! threadShouldExit() && ! idle(); ++i) wait (100); }
        }
    }
    FramePtr take (bool mirror)
    {
        const std::lock_guard<std::mutex> l (lock); if (! mirror || ! frame) return frame; if (! flipped) { auto o = std::make_shared<Frame> (frame->w, frame->h); for (int y = 0; y < o->h; ++y) { const auto* s = (const juce::uint32*) frame->row (y); std::reverse_copy (s, s + o->w, (juce::uint32*) o->row (y)); } flipped = o; } return flipped;
    }
    Webcams& w; const String name; mutable std::mutex lock; FramePtr frame, flipped; Info info; std::atomic<juce::uint32> wanted { juce::Time::getMillisecondCounter() }; std::atomic<int> tall { 720 }; std::atomic<bool> again { false };
};
struct Webcams::Looker : juce::Thread // finding them can take a moment, so nobody waits for it
{
    Looker() : juce::Thread ("find webcams") {} ~Looker() override { stopThread (6000); }
    void run() override { ComThread com; while (! threadShouldExit()) { if (juce::Time::getMillisecondCounter() - asked > 3000) { wait (300); continue; } auto n = webcamNames(); { const std::lock_guard<std::mutex> l (lock); names = std::move (n); } wait (1500); } }
    std::mutex lock; juce::StringArray names; std::atomic<juce::uint32> asked { 0 };
};
Webcams::Webcams() : looker (std::make_unique<Looker>()) {}
Webcams::~Webcams() { looker.reset(); std::map<String, std::shared_ptr<Cam>> l; { const std::lock_guard<std::mutex> g (lock); l.swap (cams); } for (auto& [n, c] : l) c->signalThreadShouldExit(); }
juce::StringArray Webcams::found() { looker->asked = juce::Time::getMillisecondCounter(); if (! looker->isThreadRunning()) looker->startThread(); const std::lock_guard<std::mutex> l (looker->lock); return looker->names; }
std::shared_ptr<Webcams::Cam> Webcams::cam (const String& n, bool make) { const std::lock_guard<std::mutex> l (lock); if (const auto i = cams.find (n); i != cams.end()) return i->second; if (! make || n.isEmpty()) return nullptr; auto c = std::make_shared<Cam> (*this, n); c->startThread(); return cams[n] = c; }
FramePtr Webcams::picture (const String& id) { const auto c = cam (name (id), true); if (! c) return nullptr; c->wanted = juce::Time::getMillisecondCounter(); return c->take (mirrored (id)); }
Webcams::Info Webcams::info (const String& id) const { const auto c = const_cast<Webcams*> (this)->cam (name (id), false); if (! c) return {}; const std::lock_guard<std::mutex> l (c->lock); auto i = c->info; i.height = c->tall; return i; }
void Webcams::height (const String& id, int h) { if (const auto c = cam (name (id), true)) { c->tall = h; c->again = true; } }
bool Webcams::any() const { const std::lock_guard<std::mutex> l (lock); return ! cams.empty(); }
} // namespace tv
