#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace tl
{
// Events with a name that any code can fire and any code can wait for, whatever language it is in. Each keeps the sample it happened on.
// Every language keeps a clock of its own: this only says what happened when. All of it on the audio thread, but for names, which any thread may claim.
//
// Time is counted as it is heard. A piece of code that runs in this block of 64 samples is heard `ahead` samples after the block began. Who listens may
// have run before who fires did, so a signal can come too late to be exact. Then it is late by the same amount every time (at most two blocks), never now and then.
class Signals
{
public:
    static constexpr int kNames = 64, kName = 32, kRing = 1024, kBlock = 64; static Signals& all() { static Signals s; return s; }
    struct Signal { int64_t base = 0; int ahead = 0, at = 0, name = -1; float value = 1; const void* from = nullptr; };
    int find (const char* name) // -1: there is no room
    {
        char n[kName] {}; for (int i = 0; i < kName - 1 && name[i] != 0; ++i) n[i] = name[i]; if (n[0] == 0) return -1;
        for (int i = 0; i < kNames; ++i) { auto& x = names[(size_t) i]; int was = 0; if (x.state == 0 && x.state.compare_exchange_strong (was, 1)) { std::memcpy (x.name, n, kName); x.state = 2; return i; } while (x.state == 1) {} if (std::memcmp (x.name, n, kName) == 0) return i; } return -1;
    }
    int known (const char* name) const { for (int i = 0; i < kNames; ++i) { const auto& x = names[(size_t) i]; if (x.state == 2 && std::strncmp (x.name, name, kName - 1) == 0) return i; } return -1; } // -1: no code has asked for it
    int taken() const { int n = 0; for (auto& x : names) n += x.state == 2; return n; }
    void next() { base += kBlock; } int64_t now() const { return base; } // at the start of every block
    void fire (int name, int ahead, int at, float value, const void* from) { if (name < 0) return; ring[(size_t) (count % kRing)] = { base, ahead, at, name, value, from }; ++count; ++lit[(size_t) name]; }
    std::array<std::atomic<uint32_t>, (size_t) kNames> lit {}; // goes up with each, for lights and tests
private:
    friend struct SignalEar; struct Name { std::atomic<int> state { 0 }; char name[kName] {}; }; std::array<Name, (size_t) kNames> names; std::array<Signal, (size_t) kRing> ring; int64_t count = 0, base = 0;
};
// One listener.
struct SignalEar
{
    struct Due { int64_t at; int which; float value; }; std::vector<int> names; int64_t seen = -1; std::array<Due, 128> held {}; int num = 0;
    // Calls f (which of its names, sample 0 to n - 1, value) for all that come in this run, in their order.
    template <typename F> void hear (const void* me, int ahead, int n, F&& f)
    {
        if (names.empty()) return; auto& s = Signals::all(); const bool fresh = seen < 0; if (fresh) { seen = s.count; while (seen > 0 && s.count - seen < Signals::kRing && s.ring[(size_t) ((seen - 1) % Signals::kRing)].base >= s.base - Signals::kBlock) --seen; } /* code that begins together with a signal hears it */ if (s.count - seen > Signals::kRing) seen = s.count; const int64_t zero = s.base + ahead;
        for (; seen < s.count; ++seen) { const auto& x = s.ring[(size_t) (seen % Signals::kRing)]; if (x.from == me || (fresh && x.base + x.ahead + x.at < zero)) continue; for (size_t k = 0; k < names.size(); ++k) if (names[k] == x.name && num < (int) held.size()) { const int64_t first = x.base + x.ahead - zero; held[(size_t) num++] = { x.base + x.ahead + x.at + (first < 0 ? -first : 0), (int) k, x.value }; } }
        std::stable_sort (held.begin(), held.begin() + num, [] (auto& a, auto& b) { return a.at < b.at; }); int done = 0; while (done < num && held[(size_t) done].at < zero + n) { const auto d = held[(size_t) done++]; f (d.which, (int) std::max<int64_t> (0, d.at - zero), d.value); } std::copy (held.begin() + done, held.begin() + num, held.begin()); num -= done;
    }
};
inline bool signalLetter (char c) { return std::isalnum ((unsigned char) c) || c == '_'; }
inline std::vector<std::string> signalNames (const std::string& t, const std::string& before) // the names that follow this in a text
{
    std::vector<std::string> v; for (size_t i = t.find (before); i != std::string::npos; i = t.find (before, i + 1)) { size_t j = i + before.size(), k = j; while (k < t.size() && signalLetter (t[k])) ++k; const auto n = t.substr (j, k - j); if (! n.empty() && n.size() < Signals::kName && std::find (v.begin(), v.end(), n) == v.end()) v.push_back (n); } return v;
}
} // namespace tl
