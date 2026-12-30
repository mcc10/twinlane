#include "Phones.h"
#include "Render.h"
namespace tv
{
FramePtr fromJpeg (const void* d, size_t n) { juce::MemoryInputStream i (d, n, false); juce::JPEGImageFormat f; return f.canUnderstand (i) && i.setPosition (0) ? fromImage (f.decodeImage (i)) : nullptr; }
juce::MemoryBlock toJpeg (const Frame& f, float q)
{
    juce::Image i (juce::Image::RGB, f.w, f.h, false, juce::SoftwareImageType()); { juce::Image::BitmapData d (i, juce::Image::BitmapData::writeOnly); for (int y = 0; y < f.h; ++y) { const auto* s = f.row (y); auto* o = d.getLinePointer (y); for (int x = 0; x < f.w; ++x, s += 4, o += d.pixelStride) { auto* p = (juce::PixelRGB*) o; p->setARGB (255, s[2], s[1], s[0]); } } } juce::MemoryOutputStream o; juce::JPEGImageFormat j; j.setQuality (q); j.writeImageToStream (i, o); return o.getMemoryBlock();
}
FramePtr turned (const FramePtr& f, int deg)
{
    deg = ((deg % 360) + 360) % 360; if (! f || deg % 90 != 0 || deg == 0) return f; const int w = f->w, h = f->h; auto o = deg == 180 ? std::make_shared<Frame> (w, h) : std::make_shared<Frame> (h, w); for (int y = 0; y < h; ++y) { const auto* s = (const juce::uint32*) f->row (y); for (int x = 0; x < w; ++x) { if (deg == 90) ((juce::uint32*) o->row (x))[h - 1 - y] = s[x]; else if (deg == 180) ((juce::uint32*) o->row (h - 1 - y))[w - 1 - x] = s[x]; else ((juce::uint32*) o->row (w - 1 - x))[y] = s[x]; } } return o;
}
static Phones::Known read (const juce::var& v, const String& host) { Phones::Known k; k.id = v["id"].toString().substring (0, 80); k.name = v["name"].toString().substring (0, 60); k.host = host; k.port = juce::jlimit (1, 65535, (int) v.getProperty ("port", 47801)); return k; }

struct Phones::Finder : juce::Thread
{
    Finder (Phones& q) : juce::Thread ("find phones"), p (q), s (true) { s.bindToPort (0); startThread(); } ~Finder() override { signalThreadShouldExit(); notify(); s.shutdown(); stopThread (4000); }
    void run() override
    {
        juce::uint32 last = 0; while (! threadShouldExit())
        {
            const auto now = juce::Time::getMillisecondCounter(); if (now - asked > 3000) { wait (300); continue; }
            if (now - last > 1200) { last = now; const String q ("TWINLANE-CAMERA?1"); juce::StringArray to { "255.255.255.255" }; for (auto& a : juce::IPAddress::getAllAddresses()) if (! a.isIPv6 && a != juce::IPAddress::local()) to.addIfNotAlreadyThere (juce::IPAddress::getInterfaceBroadcastAddress (a).toString()); { const std::lock_guard<std::mutex> l (p.lock); for (auto& [id, k] : p.all) to.addIfNotAlreadyThere (k.host); } for (auto& t : to) if (t.isNotEmpty() && t != "0.0.0.0") s.write (t, 47800, q.toRawUTF8(), (int) q.getNumBytesAsUTF8()); }
            if (s.waitUntilReady (true, 200) <= 0) continue; char b[1024]; String from; int port = 0; const int n = s.read (b, sizeof b, false, from, port); if (n <= 0) { wait (50); continue; } const auto v = juce::JSON::parse (String::fromUTF8 (b, n)); if (v["app"].toString() != "twinlane-camera") continue; const auto k = read (v, from); if (k.id.isEmpty()) continue; const std::lock_guard<std::mutex> l (p.lock); p.seen[k.id] = { k, juce::Time::getMillisecondCounter() }; if (const auto i = p.all.find (k.id); i != p.all.end()) { i->second.host = k.host; i->second.port = k.port; i->second.name = k.name; }
        }
    }
    Phones& p; juce::DatagramSocket s; std::atomic<juce::uint32> asked { 0 };
};
struct Phones::Link : juce::Thread
{
    Link (Phones& q, String i) : juce::Thread ("phone"), p (q), id (std::move (i)) {} ~Link() override { signalThreadShouldExit(); notify(); stopThread (6000); }
    bool take (juce::StreamingSocket& s, void* d, int n) { auto* o = (char*) d; auto since = juce::Time::getMillisecondCounter(); while (n > 0) { if (threadShouldExit() || again || juce::Time::getMillisecondCounter() - wanted > 10000) return false; send (s); const int r = s.waitUntilReady (true, 50); if (r < 0 || (r == 0 && juce::Time::getMillisecondCounter() - since > 8000)) return false; if (r == 0) continue; const int k = s.read (o, n, false); if (k <= 0) return false; o += k; n -= k; since = juce::Time::getMillisecondCounter(); } return true; }
    void send (juce::StreamingSocket& s) { juce::StringArray c; { const std::lock_guard<std::mutex> l (lock); if (commands.isEmpty()) return; c.swapWith (commands); } const auto t = c.joinIntoString ("\n") + "\n"; s.write (t.toRawUTF8(), (int) t.getNumBytesAsUTF8()); }
    void status (const juce::var& v) { const std::lock_guard<std::mutex> l (lock); info.lenses.clear(); if (auto* a = v["lenses"].getArray()) for (auto& x : *a) info.lenses.add (x.toString().substring (0, 30)); info.lens = v["lens"]; info.height = v.getProperty ("height", 720); info.hasLight = v["hasLight"]; info.light = v["light"]; info.hasMic = v.hasProperty ("mic"); info.mic = v["mic"]; info.zoom = v.getProperty ("zoom", 1.0); info.zoomMin = v.getProperty ("zoomMin", 1.0); info.zoomMax = v.getProperty ("zoomMax", 1.0); }
    void state (State s) { const std::lock_guard<std::mutex> l (lock); info.state = s; }
    void run() override
    {
        while (! threadShouldExit())
        {
            if (juce::Time::getMillisecondCounter() - wanted > 10000) { state (away); wait (300); continue; } Known k; { const std::lock_guard<std::mutex> l (p.lock); const auto i = p.all.find (id); if (i != p.all.end()) k = i->second; } if (k.host.isEmpty() || k.code.isEmpty()) { state (away); wait (300); continue; } again = false; { const std::lock_guard<std::mutex> l (lock); if (info.state != on) info.state = joining; info.name = k.name; }
            juce::StreamingSocket s; State then = away; if (s.connect (k.host, k.port, 2500))
            {
                const auto hello = "TLCAM1 " + k.code + " sound\n"; s.write (hello.toRawUTF8(), (int) hello.getNumBytesAsUTF8()); String line; char c = 0; while (line.length() < 4000 && take (s, &c, 1) && c != '\n') line << c;
                if (line == "NO code") then = wrongCode; else if (line == "NO wait") then = Phones::wait; else if (line == "NO busy") then = busy; else if (line.startsWith ("OK ")) { status (juce::JSON::parse (line.substring (3))); state (on); pump (s); }
            }
            { const std::lock_guard<std::mutex> l (lock); info.state = then; info.rate = 0; frame.reset(); } ++p.count; const int rest = then == wrongCode ? 600000 : then == Phones::wait ? 31000 : 1500; for (int t = 0; t < rest && ! again && ! threadShouldExit() && juce::Time::getMillisecondCounter() - wanted < 10000; t += 100) wait (100);
        }
    }
    void pump (juce::StreamingSocket& s)
    {
        juce::MemoryBlock b; double last = juce::Time::getMillisecondCounterHiRes(); for (;;)
        {
            juce::uint8 h[20]; if (! take (s, h, 20)) return; const int n = (int) juce::ByteOrder::bigEndianInt (h + 4), turn = (int) juce::ByteOrder::bigEndianInt (h + 8); if (n < 0 || n > 20000000) return; b.setSize ((size_t) n); if (! take (s, b.getData(), n)) return;
            if (std::memcmp (h, "TLJS", 4) == 0) { status (juce::JSON::parse (b.toString())); ++p.count; continue; } if (std::memcmp (h, "TLJA", 4) == 0) { hear (b, turn); continue; } if (std::memcmp (h, "TLJF", 4) != 0) return; if (! watched()) continue; if (const auto f = turned (fromJpeg (b.getData(), b.getSize()), turn)) { const double now = juce::Time::getMillisecondCounterHiRes(); const std::lock_guard<std::mutex> l (lock); frame = f; info.rate = info.rate * 0.9 + 0.1 * 1000 / std::max (1.0, now - last); last = now; } ++p.count;
        }
    }
    void hear (const juce::MemoryBlock& b, int rate) // 16-bit numbers, one channel
    {
        if (rate < 8000 || rate > 192000) return; std::vector<std::shared_ptr<SoundTap>> to; { const std::lock_guard<std::mutex> l (lock); for (auto i = ears.begin(); i != ears.end();) if (auto e = i->lock()) { to.push_back (std::move (e)); ++i; } else i = ears.erase (i); } const int n = (int) b.getSize() / 2; std::vector<float> x ((size_t) n); const auto* d = (const juce::uint8*) b.getData(); for (int i = 0; i < n; ++i) x[(size_t) i] = (float) (juce::int16) juce::ByteOrder::littleEndianShort (d + i * 2) / 32768; for (auto& e : to) e->put (x.data(), x.data(), n, rate);
    }
    std::vector<std::weak_ptr<SoundTap>> ears; Phones& p; const String id; mutable std::mutex lock; FramePtr frame; Info info; juce::StringArray commands; std::atomic<juce::uint32> wanted { 0 }, seen { 0 }; /* seen: when somebody last looked at its picture */ bool watched() const { return seen != 0 && juce::Time::getMillisecondCounter() - seen <= 10000; } std::atomic<bool> again { false };
};
Phones::Phones() { load(); finder = std::make_unique<Finder> (*this); }
Phones::~Phones() { finder.reset(); std::map<String, std::shared_ptr<Link>> l; { const std::lock_guard<std::mutex> g (lock); l.swap (links); } for (auto& [i, k] : l) k->signalThreadShouldExit(); l.clear(); }
File Phones::settings() { auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane Video"); f.createDirectory(); return f; }
void Phones::load() { if (const auto x = juce::parseXML (settings().getChildFile ("phones.xml"))) for (auto* e : x->getChildIterator()) { Known k; k.id = e->getStringAttribute ("id"); k.name = e->getStringAttribute ("name"); k.host = e->getStringAttribute ("host"); k.code = e->getStringAttribute ("code"); k.port = e->getIntAttribute ("port", 47801); if (k.id.isNotEmpty()) all[k.id] = k; } }
void Phones::save() { juce::XmlElement x ("PHONES"); { const std::lock_guard<std::mutex> l (lock); for (auto& [i, k] : all) { auto* e = x.createNewChildElement ("PHONE"); e->setAttribute ("id", k.id); e->setAttribute ("name", k.name); e->setAttribute ("host", k.host); e->setAttribute ("code", k.code); e->setAttribute ("port", k.port); } } x.writeTo (settings().getChildFile ("phones.xml")); }
void Phones::look() { finder->asked = juce::Time::getMillisecondCounter(); finder->notify(); }
std::vector<Phones::Known> Phones::found() const { std::vector<Known> v; const auto now = juce::Time::getMillisecondCounter(); const std::lock_guard<std::mutex> l (lock); for (auto& [i, k] : seen) if (now - k.second < 6000) v.push_back (k.first); return v; }
void Phones::join (const Known& k) { { const std::lock_guard<std::mutex> l (lock); all[k.id] = k; } save(); if (const auto l = link (k.id, true)) { l->wanted = juce::Time::getMillisecondCounter(); l->again = true; l->state (joining); l->notify(); } }
std::shared_ptr<Phones::Link> Phones::link (const String& id, bool make) { const std::lock_guard<std::mutex> l (lock); if (const auto i = links.find (id); i != links.end()) return i->second; if (! make || ! all.count (id)) return nullptr; auto k = std::make_shared<Link> (*this, id); k->wanted = juce::Time::getMillisecondCounter(); k->startThread(); return links[id] = k; }
FramePtr Phones::picture (const String& id) { if (Webcams::is (id)) return webcams.picture (id); if (Programs::is (id)) return programs.picture (id); const auto l = link (id, true); if (! l) return nullptr; const auto now = juce::Time::getMillisecondCounter(); l->wanted = l->seen = now; const std::lock_guard<std::mutex> g (l->lock); if (l->info.state == away) finder->asked = now; return l->frame; }
void Phones::keep (const String& id) { if (const auto l = link (id, true)) { const auto now = juce::Time::getMillisecondCounter(); l->wanted = now; const std::lock_guard<std::mutex> g (l->lock); if (l->info.state == away) finder->asked = now; } }
std::vector<Phones::Known> Phones::remembered() const { std::vector<Known> v; const std::lock_guard<std::mutex> l (lock); for (auto& [i, k] : all) v.push_back (k); return v; }
Phones::Info Phones::info (const String& id) const { const auto l = const_cast<Phones*> (this)->link (id, false); if (! l) return {}; const std::lock_guard<std::mutex> g (l->lock); return l->info; }
void Phones::tell (const String& id, const String& c) { if (const auto l = link (id, false)) { const std::lock_guard<std::mutex> g (l->lock); const auto kind = c.upToFirstOccurrenceOf (" ", true, false); for (int i = l->commands.size(); --i >= 0;) if (l->commands[i].startsWith (kind)) l->commands.remove (i); l->commands.add (c); } }
std::vector<std::pair<String, Phones::Info>> Phones::connected() const { std::vector<std::shared_ptr<Link>> l; { const std::lock_guard<std::mutex> g (lock); for (auto& [i, k] : links) l.push_back (k); } std::vector<std::pair<String, Info>> v; for (auto& k : l) { const std::lock_guard<std::mutex> g (k->lock); if (k->info.state == on && k->watched()) v.push_back ({ k->id, k->info }); } return v; }
void Phones::listen (const String& id, std::shared_ptr<SoundTap> t) { if (const auto l = link (id, true)) { const std::lock_guard<std::mutex> g (l->lock); l->ears.push_back (t); } }
bool Phones::any() const { if (webcams.any() || programs.any()) return true; const std::lock_guard<std::mutex> l (lock); return ! links.empty(); }
bool Phones::knows (const String& id) const { const std::lock_guard<std::mutex> l (lock); return all.count (id) > 0; }
Phones::Known Phones::known (const String& id) const { if (Webcams::is (id)) { Known k; k.id = id; k.name = Webcams::name (id); return k; } if (Programs::is (id)) { Known k; k.id = id; k.name = Programs::name (id); return k; } const std::lock_guard<std::mutex> l (lock); const auto i = all.find (id); return i == all.end() ? Known() : i->second; }
std::shared_ptr<const Frame> PhoneGrabber::grab()
{
    FramePtr f; for (int i = 0; i < 40 && ! (f = phones->picture (id)); ++i) { if (w > 0) break; juce::Thread::sleep (100); } if (! f) return nullptr; if (w == 0) { w = f->w & ~1; h = f->h & ~1; } if (f->w == w && f->h == h) return f; auto o = std::make_shared<Frame> (w, h); for (size_t i = 3; i < o->px.size(); i += 4) o->px[i] = 255; Paint q; q.scale = std::min ((float) w / (float) f->w, (float) h / (float) f->h); q.cx = (float) w / 2; q.cy = (float) h / 2; draw (*o, *f, q, *pool); return o; // the phone was turned: the recording keeps its size
}
} // namespace tv
