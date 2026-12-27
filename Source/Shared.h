#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <vector>

namespace tl
{
// Values with a name that every block of code can set and read, whatever language it is in. In Csound and Pure Data their names begin with @.
// Any thread may use this: a name is claimed once and stays, and nothing here waits.
class Shared
{
public:
    static constexpr int kSize = 64, kName = 32; static Shared& all() { static Shared s; return s; }
    int find (const char* name) // -1: there is no room
    {
        char n[kName] {}; for (int i = 0; i < kName - 1 && name[i] != 0; ++i) n[i] = name[i]; if (n[0] == 0) return -1;
        for (int i = 0; i < kSize; ++i) { auto& x = slots[(size_t) i]; int was = 0; if (x.state == 0 && x.state.compare_exchange_strong (was, 1)) { std::memcpy (x.name, n, kName); x.state = 2; return i; } while (x.state == 1) {} if (std::memcmp (x.name, n, kName) == 0) return i; } return -1;
    }
    void set (int i, float v) { if (i < 0 || ! std::isfinite (v)) return; auto& x = slots[(size_t) i]; x.value = v; x.known = true; } bool known (int i) const { return i >= 0 && slots[(size_t) i].known; } float get (int i, float other = 0) const { return known (i) ? slots[(size_t) i].value.load() : other; } juce::String name (int i) const { return slots[(size_t) i].state == 2 ? juce::String (slots[(size_t) i].name) : juce::String(); }
    void forget() { for (auto& x : slots) x.known = false; } // another song
private:
    struct Slot { std::atomic<int> state { 0 }; char name[kName] {}; std::atomic<float> value { 0 }; std::atomic<bool> known { false }; }; std::array<Slot, (size_t) kSize> slots;
};
// One side of it: remembers what it last saw, so that it notices who changed something.
struct SharedLink
{
    int slot = -1; float last = 0; bool any = false; bool news (float& v) { auto& s = Shared::all(); if (! s.known (slot)) return false; v = s.get (slot); if (any && v == last) return false; any = true; last = v; return true; } void tell (float v) { if (any && v == last) return; any = true; last = v; Shared::all().set (slot, v); }
};
inline std::vector<std::string> sharedNames (const juce::String& text) // the @names in it
{
    std::vector<std::string> v; const auto t = text.toStdString(); for (size_t i = 0; i < t.size(); ++i) if (t[i] == '@' && (i == 0 || t[i - 1] == '"' || t[i - 1] == ' ')) { size_t j = i + 1; while (j < t.size() && (std::isalnum ((unsigned char) t[j]) || t[j] == '_' || t[j] == '-')) ++j; auto n = t.substr (i, j - i); if (n.size() > 1 && std::find (v.begin(), v.end(), n) == v.end()) v.push_back (n); } return v;
}
} // namespace tl
