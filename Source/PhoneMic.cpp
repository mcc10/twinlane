#include "PhoneMic.h"
#include "../Video/Source/Phones.h"
using juce::String;

struct PhoneMic::Impl { juce::SharedResourcePointer<tv::Phones> phones; std::shared_ptr<tv::SoundTap> tap; };
PhoneMic::PhoneMic() = default;
PhoneMic::~PhoneMic() = default;
void PhoneMic::look() { if (! in) in = std::make_unique<Impl>(); in->phones->look(); }
std::vector<PhoneMic::Phone> PhoneMic::phones() const
{
    std::vector<Phone> v; if (! in) return v; for (auto& k : in->phones->remembered()) if (k.code.isNotEmpty()) v.push_back ({ k.id, k.name.isEmpty() ? k.host : k.name, true });
    for (auto& k : in->phones->found()) if (std::none_of (v.begin(), v.end(), [&] (auto& x) { return x.id == k.id; })) v.push_back ({ k.id, k.name.isEmpty() ? k.host : k.name, false }); return v;
}
void PhoneMic::use (const Phone& w, const String& code)
{
    look(); auto k = in->phones->known (w.id); if (k.id.isEmpty() || code.isNotEmpty()) for (auto& f : in->phones->found()) if (f.id == w.id) { const auto old = k.code; k = f; k.code = old; }
    if (k.id.isEmpty()) return; if (code.isNotEmpty()) k.code = code.retainCharacters ("0123456789"); in->phones->join (k); join (k.id);
}
void PhoneMic::useAddress (const String& address, const String& code) { look(); tv::Phones::Known k; k.id = k.host = k.name = address.trim().upToFirstOccurrenceOf (":", false, false); if (const int port = address.fromFirstOccurrenceOf (":", false, false).getIntValue(); port > 0 && port < 65536) k.port = port; k.code = code.retainCharacters ("0123456789"); if (k.id.isEmpty()) return; in->phones->join (k); join (k.id); }
void PhoneMic::join (const String& w) { id = w; in->tap = std::make_shared<tv::SoundTap>(); in->phones->listen (id, in->tap); in->phones->tell (id, "MIC 1"); heard = 0; asked = juce::Time::getMillisecondCounter(); clear(); }
void PhoneMic::leave() { id = {}; level = 0; if (in) in->tap.reset(); clear(); }
String PhoneMic::name() const { if (! in || id.isEmpty()) return {}; const auto n = in->phones->known (id).name; return n.isEmpty() ? String ("Phone") : n; }
bool PhoneMic::ready() const { return in && id.isNotEmpty() && in->phones->info (id).state == tv::Phones::on && heard != 0 && juce::Time::getMillisecondCounter() - heard < 1500; }
String PhoneMic::says() const
{
    if (! in || id.isEmpty()) return "No phone chosen"; const auto i = in->phones->info (id);
    switch (i.state)
    {
        case tv::Phones::wrongCode: return "The code is not right. Choose the phone again"; case tv::Phones::wait: return "Too many wrong codes. Wait half a minute"; case tv::Phones::busy: return "Too many are connected to the phone";
        case tv::Phones::on: return ready() ? String() : ! i.hasMic ? String ("This Twinlane Camera is too old to send sound") : ! i.mic ? String ("Turn on Mic on the phone") : juce::Time::getMillisecondCounter() - asked < 3000 ? String ("Connecting...") : String ("Connected, but no sound comes. Is Mic on?");
        default: return juce::Time::getMillisecondCounter() - asked < 6000 ? "Connecting..." : "Open Twinlane Camera on the phone, on the same Wi-Fi";
    }
}
void PhoneMic::clear() { for (auto& k : kept) k.clear(); if (in && in->tap) in->tap->skip (in->tap->ready()); }
void PhoneMic::tick()
{
    if (! in || id.isEmpty() || ! in->tap) return; in->phones->keep (id); level *= 0.9f; const int n = in->tap->ready(); if (n <= 0) return; heard = juce::Time::getMillisecondCounter();
    const auto at = kept[0].size(); for (auto& k : kept) k.resize (at + (size_t) n); in->tap->take (kept[0].data() + at, kept[1].data() + at, n); for (size_t i = at; i < kept[0].size(); ++i) level = std::max (level, std::abs (kept[0][i]));
    if (kept[0].size() > (size_t) rate) for (auto& k : kept) k.erase (k.begin(), k.end() - (long) (rate / 2)); // nobody is recording
}
void PhoneMic::read (std::vector<float>& l, std::vector<float>& r) { tick(); l.insert (l.end(), kept[0].begin(), kept[0].end()); r.insert (r.end(), kept[1].begin(), kept[1].end()); for (auto& k : kept) k.clear(); }
