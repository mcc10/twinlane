#include "Obs.h"
#include "Phones.h"
#include "VideoProcessor.h"
namespace tv
{
struct ObsFeed::Guest : juce::Thread // one browser source. It gets the newest picture, never a queue of old ones
{
    Guest (std::unique_ptr<juce::StreamingSocket> x, std::atomic<int>& c) : juce::Thread ("OBS source"), s (std::move (x)), count (c) { ++count; startThread(); } ~Guest() override { signalThreadShouldExit(); s->close(); { const std::lock_guard<std::mutex> l (lock); } wake.notify_all(); stopThread (4000); --count; }
    void offer (std::shared_ptr<const juce::MemoryBlock> j) { { const std::lock_guard<std::mutex> l (lock); next = std::move (j); } wake.notify_all(); }
    bool put (const void* d, int n) { auto* p = (const char*) d; while (n > 0) { if (threadShouldExit() || s->waitUntilReady (false, 3000) <= 0) return false; const int k = s->write (p, std::min (n, 65536)); if (k <= 0) return false; p += k; n -= k; } return true; }
    void run() override
    {
        const String h ("HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=twinlane\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"); if (put (h.toRawUTF8(), (int) h.getNumBytesAsUTF8())) while (! threadShouldExit()) { std::shared_ptr<const juce::MemoryBlock> j; { std::unique_lock<std::mutex> l (lock); wake.wait_for (l, std::chrono::milliseconds (200), [this] { return next != nullptr || threadShouldExit(); }); j.swap (next); } if (! j) { char c; if (s->waitUntilReady (true, 0) == 1 && s->read (&c, 1, false) <= 0) break; continue; } const String t = "--twinlane\r\nContent-Type: image/jpeg\r\nContent-Length: " + String ((int) j->getSize()) + "\r\n\r\n"; if (! put (t.toRawUTF8(), (int) t.getNumBytesAsUTF8()) || ! put (j->getData(), (int) j->getSize()) || ! put ("\r\n", 2)) break; } over = true;
    }
    std::unique_ptr<juce::StreamingSocket> s; std::atomic<int>& count; std::mutex lock; std::condition_variable wake; std::shared_ptr<const juce::MemoryBlock> next; std::atomic<bool> over { false };
};
struct ObsFeed::Hearer : juce::Thread // the mixer's sound, as 16-bit numbers
{
    Hearer (std::unique_ptr<juce::StreamingSocket> x, VideoProcessor& q) : juce::Thread ("OBS sound"), s (std::move (x)), p (q), t (q.desk.listen()) { startThread(); } ~Hearer() override { signalThreadShouldExit(); s->close(); stopThread (4000); }
    void run() override
    {
        const String h ("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"); s->write (h.toRawUTF8(), (int) h.getNumBytesAsUTF8()); float a[960], b[960]; juce::int16 o[1920];
        while (! threadShouldExit() && p.obsSound) { if (t->ready() < 960) { wait (4); continue; } std::fill_n (a, 960, 0.0f); std::fill_n (b, 960, 0.0f); t->take (a, b, 960); for (int i = 0; i < 960; ++i) { o[i * 2] = (juce::int16) (a[i] * 32767); o[i * 2 + 1] = (juce::int16) (b[i] * 32767); } const auto* d = (const char*) o; int n = sizeof o; while (n > 0) { if (threadShouldExit() || s->waitUntilReady (false, 2000) <= 0) { over = true; return; } const int k = s->write (d, n); if (k <= 0) { over = true; return; } d += k; n -= k; } } over = true;
    }
    std::unique_ptr<juce::StreamingSocket> s; VideoProcessor& p; std::shared_ptr<SoundTap> t; std::atomic<bool> over { false };
};
struct ObsFeed::Drawer : juce::Thread
{
    Drawer (ObsFeed& q) : juce::Thread ("OBS picture"), o (q) { startThread(); } ~Drawer() override { stopThread (8000); }
    void run() override { ComThread com; Renderer r; while (! threadShouldExit()) { const double t0 = juce::Time::getMillisecondCounterHiRes(); { std::vector<std::unique_ptr<Guest>> gone; std::vector<std::unique_ptr<Hearer>> gone2; const std::lock_guard<std::mutex> l (o.lock); for (auto i = o.guests.begin(); i != o.guests.end();) if ((*i)->over) { gone.push_back (std::move (*i)); i = o.guests.erase (i); } else ++i; for (auto i = o.listeners.begin(); i != o.listeners.end();) if ((*i)->over) { gone2.push_back (std::move (*i)); i = o.listeners.erase (i); } else ++i; } if (o.count == 0) { wait (100); continue; }
            const auto p = o.p.project(); const float k = std::min (1.0f, 720.0f / (float) std::min (p->w, p->h)); const int w = juce::roundToInt ((float) p->w * k) & ~1, h = juce::roundToInt ((float) p->h * k) & ~1; const double b = o.p.beat(); const auto f = r.render (*p, b, w, h, o.p.ears.hear(), o.p.live()); const auto j = std::make_shared<const juce::MemoryBlock> (toJpeg (*f, 0.88f)); { const std::lock_guard<std::mutex> l (o.lock); for (auto& g : o.guests) g->offer (j); } if (o.p.playing()) r.prepare (*p, b, h); const double left = 1000.0 / juce::jlimit (24, 60, p->fps) - (juce::Time::getMillisecondCounterHiRes() - t0); wait (std::max (1, (int) left)); } }
    ObsFeed& o;
};
ObsFeed::ObsFeed (VideoProcessor& q) : juce::Thread ("OBS door"), p (q)
{
    const auto f = Phones::settings().getChildFile ("obs-key.txt"); key = f.loadFileAsString().trim(); if (key.length() != 24) { key = juce::Uuid().toString().substring (0, 24); f.replaceWithText (key); } // stays the same, so that a scene in OBS goes on working
    for (int i = kFirst; i < kFirst + 8 && port == 0; ++i) if (door.createListener (i, "127.0.0.1")) port = i; if (port) { drawer = std::make_unique<Drawer> (*this); startThread(); }
}
ObsFeed::~ObsFeed() { signalThreadShouldExit(); door.close(); stopThread (4000); drawer.reset(); const std::lock_guard<std::mutex> l (lock); guests.clear(); listeners.clear(); }
String ObsFeed::address() const { return "http://127.0.0.1:" + String (port) + "/" + key; }
void ObsFeed::run() { while (! threadShouldExit()) { if (door.waitUntilReady (true, 250) <= 0) continue; std::unique_ptr<juce::StreamingSocket> s (door.waitForNextConnection()); if (s) greet (std::move (s)); else wait (50); } }
void ObsFeed::greet (std::unique_ptr<juce::StreamingSocket> s)
{
    String q; char c; const auto t0 = juce::Time::getMillisecondCounter(); while (q.length() < 8000 && ! q.endsWith ("\r\n\r\n") && juce::Time::getMillisecondCounter() - t0 < 2000) { if (s->waitUntilReady (true, 200) <= 0) continue; if (s->read (&c, 1, false) <= 0) return; q << c; } const auto path = q.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf ("?", false, false); auto say = [&] (const char* head, const char* type, const String& b) { const String t = "HTTP/1.1 " + String (head) + "\r\nContent-Type: " + type + "\r\nContent-Length: " + String ((int) b.getNumBytesAsUTF8()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n" + b; s->write (t.toRawUTF8(), (int) t.getNumBytesAsUTF8()); };
    if (! q.startsWith ("GET ")) return; if (path == "/" + key) { say ("200 OK", "text/html; charset=utf-8", "<!doctype html><title>Twinlane Video</title><style>html,body{margin:0;height:100%;background:transparent;overflow:hidden}img{position:absolute;width:100%;height:100%;object-fit:contain}</style><img id=p><script>const p=document.getElementById('p');function go(){p.src='/" + key + "/video?n='+Date.now()}p.onerror=()=>setTimeout(go,1500);go();" + soundScript ("/" + key + "/sound", 2) + "</script>"); return; }
    if (path == "/" + key + "/sound") { if (! p.obsSound) { say ("503 Service Unavailable", "text/plain", "The sound is off"); return; } const std::lock_guard<std::mutex> l (lock); if (listeners.size() < 6) listeners.push_back (std::make_unique<Hearer> (std::move (s), p)); return; }
    if (path != "/" + key + "/video") { say ("404 Not Found", "text/plain", "Twinlane Video"); return; } const std::lock_guard<std::mutex> l (lock); if (guests.size() < 6) guests.push_back (std::make_unique<Guest> (std::move (s), count));
}
} // namespace tv
