#include "Generators.h"
#include "PatternText.h"
#include <map>
#include <numeric>
#include <set>

namespace tl
{
using juce::String; using juce::StringArray;
namespace
{
struct Dice // the same on every computer
{
    juce::uint64 s; explicit Dice (juce::uint32 seed) : s ((juce::uint64) seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { for (int i = 0; i < 4; ++i) next(); }
    juce::uint32 next() { s += 0x9E3779B97F4A7C15ull; auto z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (juce::uint32) ((z ^ (z >> 31)) >> 32); }
    double unit() { return next() / 4294967296.0; } bool coin (double p) { return unit() < p; } double range (double a, double b) { return a + unit() * (b - a); } int below (int n) { return n <= 1 ? 0 : (int) (unit() * n); }
    template <typename T> T pick (const std::vector<T>& v) { return v[(size_t) below ((int) v.size())]; }
    int weighted (const std::vector<double>& w) { double sum = 0; for (double x : w) sum += x; double at = unit() * sum; for (size_t i = 0; i < w.size(); ++i) { at -= w[i]; if (at < 0) return (int) i; } return (int) w.size() - 1; }
};
enum Role { rKick, rKick2, rSnare, rHat, rHatO, rHatP, rTom1, rTom2, rTom3, rTom4, rCrashL, rCrashR, rChinaL, rChinaR, rSplash, rRide, rRim, kRoles };
constexpr int kNote[kRoles] { 36, 35, 38, 42, 46, 44, 48, 47, 43, 41, 49, 57, 54, 52, 55, 51, 37 }; // CrocellKit's midimap; the same as General MIDI but for the left china
struct Hit { int role; double at; float vel; };                      // at: in sixteenths from the start of its bar
using Bar = std::vector<Hit>;
struct Cycle { const char* name; int len; std::vector<std::tuple<Role, std::vector<int>, float>> ev; }; // a loop of its own length
std::vector<int> run (int n, int step) { std::vector<int> v; for (int i = 0; i < n; ++i) v.push_back (i * step); return v; }

// Hits of 0.7 and more are the break itself. The quiet ones may come, go and move.
const std::vector<Cycle>& breaks()
{
    static const std::vector<Cycle> v {
        { "Chopped break", 32, { { rKick, { 0,10,16,24 }, 1 }, { rKick, { 2,18,26 }, .85f }, { rSnare, { 4,12,20,28 }, 1 }, { rSnare, { 7,9,15,22,31 }, .35f } } },
        { "Chopped, funkier", 32, { { rKick, { 0,6,16,22 }, 1 }, { rKick, { 3,10,14,19,26 }, .8f }, { rSnare, { 4,12,20,28 }, 1 }, { rSnare, { 7,11,15,23,25,30 }, .35f }, { rSnare, { 2,18 }, .4f } } },
        { "Four-bar break", 64, { { rKick, { 0,2,10,16,18,32,42,48,50,58 }, 1 }, { rKick, { 26 }, .85f }, { rSnare, { 4,12,20,28,36,44,52,60 }, 1 }, { rSnare, { 7,9,15,23,25,31,39,41,47,55,57,63 }, .35f }, { rSnare, { 62 }, .8f } } },
        { "Drum and bass", 32, { { rKick, { 0,10,16,26 }, 1 }, { rSnare, { 4,12,20,28 }, 1 }, { rKick, { 7,23 }, .5f }, { rSnare, { 15,31 }, .35f } } },
        { "Trip-hop, heavy", 32, { { rKick, { 0,10,16,27 }, 1 }, { rKick, { 6,22 }, .55f }, { rSnare, { 8,24 }, 1 }, { rSnare, { 13,15,30 }, .3f } } },
        { "Trip-hop, lurching", 32, { { rKick, { 0,3,16,19 }, 1 }, { rKick, { 22 }, .8f }, { rKick, { 11 }, .55f }, { rSnare, { 8,24 }, 1 }, { rSnare, { 6,14,27,31 }, .3f } } },
        { "Machine gun", 32, { { rKick, { 0,8,16,24 }, 1 }, { rSnare, { 4,12,20,28 }, 1 }, { rSnare, { 13,29 }, .5f }, { rSnare, { 14,30 }, .65f }, { rSnare, { 15,31 }, .8f } } },
        { "Motorik", 32, { { rKick, { 0,6,8,16,22,24 }, 1 }, { rSnare, { 4,12,20,28 }, 1 }, { rSnare, { 15,31 }, .3f } } },
        { "Stomp", 32, { { rKick, { 0,4,8,12,16,20,24,28 }, 1 }, { rKick, { 6,14,22,30 }, .55f }, { rSnare, { 4,12,20,28 }, .95f } } },
        { "Bounce", 32, { { rKick, { 0,6,10,16,22,26 }, 1 }, { rKick, { 3,19 }, .6f }, { rSnare, { 4,12,20,28 }, 1 }, { rSnare, { 7,9,15,23,25,31 }, .35f } } },
        { "Seven", 14, { { rKick, { 0,8 }, 1 }, { rKick, { 10 }, .6f }, { rSnare, { 4,11 }, 1 }, { rSnare, { 13 }, .3f } } },
        { "Thirteen", 13, { { rKick, { 0,6 }, 1 }, { rKick, { 9 }, .7f }, { rSnare, { 3,10 }, 1 }, { rSnare, { 12 }, .3f } } },
        { "Five", 20, { { rKick, { 0,12 }, 1 }, { rKick, { 6 }, .7f }, { rSnare, { 8,16 }, 1 }, { rSnare, { 10,19 }, .3f } } },
        { "Six-eight", 24, { { rKick, { 0,12,15 }, 1 }, { rKick, { 3 }, .5f }, { rSnare, { 6,18 }, 1 }, { rSnare, { 9,21,23 }, .3f } } },
        { "Sparse", 32, { { rKick, { 0,16 }, 1 }, { rKick, { 10 }, .85f }, { rSnare, { 12,28 }, 1 }, { rSnare, { 7 }, .35f } } },
        { "Ambient, four to the floor", 16, { { rKick, { 0,4,8,12 }, .9f } } },
        { "Ambient, soft backbeat", 16, { { rKick, { 0,4,8,12 }, .9f }, { rSnare, { 4,12 }, .72f } } },
        { "Ambient, half time", 32, { { rKick, { 0,16 }, .9f }, { rKick, { 11,27 }, .75f }, { rSnare, { 8,24 }, .72f }, { rSnare, { 14,30 }, .3f } } },
        { "Ambient, broken", 32, { { rKick, { 0,10,16,26 }, .9f }, { rKick, { 6,22 }, .6f }, { rSnare, { 12,28 }, .72f }, { rSnare, { 15,31 }, .3f } } },
        { "Ambient, drifting", 28, { { rKick, { 0,8,16,22 }, .9f }, { rSnare, { 12,26 }, .72f }, { rSnare, { 5,19 }, .3f } } } }; return v;
}
const std::vector<Cycle>& hats()
{
    static const std::vector<Cycle> v {
        { "None", 16, {} }, { "Quarters", 16, { { rHat, { 0,4,8,12 }, .6f } } }, { "Off the beat", 16, { { rHat, { 2,6,10,14 }, .55f }, { rHat, { 0,8 }, .4f } } }, { "Eighths", 16, { { rHat, run (8, 2), .6f } } }, { "Sixteenths", 16, { { rHat, run (16, 1), .45f }, { rHat, run (8, 2), .6f } } },
        { "Open on the off beat", 16, { { rHat, { 0,4,8,12 }, .65f }, { rHatO, { 2,6,10,14 }, .7f } } }, { "Ride, eighths", 16, { { rRide, run (8, 2), .7f } } }, { "Ride, sixteenths", 16, { { rRide, run (16, 1), .5f }, { rRide, run (8, 2), .65f } } },
        { "Loop of 14", 14, { { rHat, run (7, 2), .6f }, { rHat, { 0,4,8 }, .75f } } }, { "Loop of 13", 13, { { rHat, run (13, 1), .45f }, { rHat, { 0,3,6,9 }, .7f } } }, { "Loop of 20", 20, { { rHat, run (10, 2), .6f }, { rHat, { 0,12 }, .75f } } }, { "Loop of 24", 24, { { rHat, { 0,3,6,12,15,18 }, .6f }, { rHatO, { 9,21 }, .65f } } }, { "Ride in threes", 24, { { rRide, run (8, 3), .65f }, { rRide, { 0,12 }, .8f } } },
        { "Soft shaker", 16, { { rHat, run (16, 1), .32f }, { rHat, { 2,6,10,14 }, .48f } } }, { "Soft ride", 16, { { rRide, { 0,4,8,12 }, .5f } } } }; return v;
}
int hatFor (int brk) { static const int k[] { 4, 4, 3, 3, 2, 3, 3, 3, 3, 4, 8, 9, 10, 11, 1, 5, 5, 3, 13, 8 }; return k[std::clamp (brk, 0, 19)]; }
void once (Bar& b) { std::map<std::pair<int, int>, Hit> best; for (auto& h : b) { auto& x = best.try_emplace ({ h.role, (int) std::lround (h.at * 64) }, h).first->second; if (x.vel < h.vel) x = h; } b.clear(); for (auto& [k, h] : best) b.push_back (h); }
void cut (Bar& b, double lo, double hi) { std::erase_if (b, [&] (auto& h) { return h.at >= lo && h.at < hi; }); }

// ---------------------------------------------------------------- progcore: a break and hats that go round by themselves, changed bar by bar
std::vector<Bar> breakcore (const GenSettings& g, Dice& d)
{
    const auto& br = breaks()[(size_t) std::clamp (g.style, 0, (int) breaks().size() - 1)]; const auto& ht = hats()[(size_t) (g.hats <= 0 ? hatFor (g.style) : std::min (g.hats - 1, (int) hats().size() - 1))];
    struct E { Role role; int step; float vel; }; std::vector<E> cur; for (auto& [r, st, v] : br.ev) for (int s : st) cur.push_back ({ r, s, v }); std::vector<std::vector<std::pair<Role, float>>> hidx ((size_t) ht.len); for (auto& [r, st, v] : ht.ev) for (int s : st) hidx[(size_t) (s % ht.len)].push_back ({ r, v });
    double cyc = 0; int hcyc = 0; const double rate = g.feel == 1 ? 0.5 : g.feel == 2 ? 2 : 1; std::vector<Bar> out;
    for (int bar = 0; bar < g.bars; ++bar)
    {
        const bool lastBar = bar == g.bars - 1; Bar ev;
        if (d.coin (g.change)) // ghost notes appear, vanish and slide
        {
            std::vector<size_t> ghosts; for (size_t i = 0; i < cur.size(); ++i) if (cur[i].vel < 0.7f) ghosts.push_back (i); const double c = d.unit();
            if (ghosts.size() < 6 || (c < 0.45 && ghosts.size() < 18)) { const Role r = d.coin (0.78) ? rSnare : rKick; const int st = d.below (br.len); bool there = false; for (auto& e : cur) there |= e.role == r && e.step == st; const float v = (float) d.range (0.25, 0.6); if (! there) cur.push_back ({ r, st, v }); }
            else { const auto k = ghosts[(size_t) d.below ((int) ghosts.size())]; if (c < 0.75) cur.erase (cur.begin() + (long) k); else cur[k].step = (cur[k].step + d.pick (std::vector<int> { -2, -1, 1, 2 }) + br.len) % br.len; }
        }
        for (int s = 0; s < 16; ++s) { if (cyc == std::floor (cyc)) for (auto& e : cur) if (e.step == (int) cyc % br.len) ev.push_back ({ e.role, (double) s, e.vel }); cyc += rate; for (auto& [r, v] : hidx[(size_t) (hcyc % ht.len)]) ev.push_back ({ r, (double) s, v }); ++hcyc; }
        cyc = std::fmod (cyc, br.len); hcyc %= ht.len;
        for (int s = 1; s < 16; s += 2) if (d.coin (g.busy * 0.22)) ev.push_back ({ rSnare, (double) s, (float) d.range (0.25, 0.5) });
        for (int s : { 3, 6, 7, 11, 13, 14, 15 }) if (d.coin (g.busy * 0.12)) ev.push_back ({ d.coin (0.5) ? rKick : rKick2, (double) s, (float) d.range (0.6, 0.85) });
        if (d.coin (g.chop)) { const int l = std::array { 4, 2, 1 }[(size_t) d.weighted ({ .5, .35, .15 })], from = d.below (16 / l) * l, to = std::array { 8, 12, 4, 0 }[(size_t) d.weighted ({ .4, .3, .2, .1 })]; Bar slice; for (auto& e : ev) if (e.at >= from && e.at < from + l) slice.push_back ({ e.role, e.at - from, e.vel }); cut (ev, to, 16); for (int r = 0; r < (16 - to) / l; ++r) for (auto& e : slice) ev.push_back ({ e.role, to + r * l + e.at, e.vel }); }
        const float odd = std::max (0.0f, g.chop - 0.4f) * 0.4f; if (d.coin (odd)) for (auto& e : ev) e.at = 15 - e.at; if (d.coin (odd)) { const int k = d.pick (std::vector<int> { 2, 4, 6 }); for (auto& e : ev) e.at = std::fmod (e.at + k, 16); }
        int f = lastBar ? g.fill : 0; if (f == 1) f = d.coin (.34) ? 2 : d.coin (.5) ? 3 : 4;
        if (f == 2 || d.coin (g.rolls)) { const int len = f == 2 ? 8 : d.pick (std::vector<int> { 4, 6, 8 }), st = 16 - len; cut (ev, st, 16); for (int k = 0; k < len; ++k) ev.push_back ({ rSnare, (double) st + k, 0.5f + 0.5f * (float) k / (float) (len - 1) }); }
        if (f == 5 || d.coin (g.kicks)) { const int len = f == 5 ? 8 : d.pick (std::vector<int> { 4, 6, 8 }), st = f == 5 ? 8 : std::min (d.pick (std::vector<int> { 0, 4, 8 }), 16 - len); std::erase_if (ev, [&] (auto& e) { return (e.role == rKick || e.role == rKick2) && e.at >= st && e.at < st + len; }); for (int k = 0; k < len; ++k) ev.push_back ({ k % 2 == 0 ? rKick : rKick2, (double) st + k, k % 2 == 0 ? 0.8f : 0.9f }); }
        if (f == 3 || d.coin (g.toms)) { const int len = f == 3 ? 8 : d.pick (std::vector<int> { 4, 6, 8 }), st = 16 - len; cut (ev, st, 16); for (int k = 0; k < len; ++k) { ev.push_back ({ rTom1 + std::min (3, k * 4 / len), (double) st + k, 0.8f + 0.02f * (float) k }); if (k % 4 == 0) ev.push_back ({ rKick, (double) st + k, 0.9f }); } }
        if (f == 4) { cut (ev, 1, 16); ev.push_back ({ rKick, 0, 1 }); const int seq[] { rSnare, rTom1, rTom2, rTom3, rTom4 }; for (int k = 0; k < 5; ++k) { ev.push_back ({ seq[k], 1.0 + k * 3, 0.9f + 0.02f * (float) k }); ev.push_back ({ rSnare, 2.0 + k * 3, 0.45f }); ev.push_back ({ rSnare, 3.0 + k * 3, 0.55f }); } }
        if (f == 6) for (int k = 0, n = d.coin (0.5) ? 3 : 4; k < n; ++k) ev.push_back ({ d.coin (0.7) ? rTom1 + std::min (3, k) : (int) rSnare, 16.0 - n * 2 + k * 2 + (d.coin (0.2) ? 1 : 0), 0.4f + 0.05f * (float) k });
        if (d.coin (g.gaps)) { const int from = d.pick (std::vector<int> { 4, 8, 12 }), len = d.pick (std::vector<int> { 2, 4 }); cut (ev, from, std::min (16, from + len)); }
        if (d.coin (g.cymbals)) ev.push_back ({ d.pick (std::vector<int> { rCrashR, rChinaL, rChinaR, rSplash, rCrashL }), (double) d.below (8) * 2, (float) d.range (0.75, 1) }); if (d.coin (g.cymbals * 0.7)) ev.push_back ({ rRide, (double) d.pick (std::vector<int> { 2, 6, 10, 14, 3, 11 }), (float) d.range (0.55, 0.8) });
        if (bar == 0 && g.crash) ev.push_back ({ rCrashL, 0, 1 }); else if (bar > 0 && bar % 4 == 0 && g.crash && d.coin (0.35)) ev.push_back ({ rCrashR, 0, 0.8f }); once (ev); out.push_back (ev);
    }
    return out;
}

// ---------------------------------------------------------------- drumgen: chains that learn from grooves what tends to follow what
const StringArray kStyles { "Rock", "Punk", "Funk", "Half time", "Metal", "Disco", "Breakbeat" };
const std::vector<Groove>& corpus()
{
    static const std::vector<Groove> v = []
    {
        std::vector<Groove> g; auto add = [&] (const char* n, int e, std::vector<std::array<String, 3>> b) { g.push_back ({ n, e, std::move (b) }); }; const String h ("x.x.x.x.x.x.x.x."), o ("o.x.x.x.o.x.x.x."), s ("....x.......x..."), a ("xxxxxxxxxxxxxxxx"), e ("x.x.x.x.x.x.x.xo"), half ("........x......."), four ("x...x...x...x...");
        add ("Rock", 0, { { h, s, "x.......x.x....." } }); add ("Rock", 0, { { h, s, "x.....x.x......." } }); add ("Rock", 0, { { h, s, "x.......x.x....." }, { h, s, "x.....x.x.x....." } }); add ("Rock", 0, { { h, s, "x..x....x......." } }); add ("Rock", 1, { { o, s, "x.x.....x.x....." } }); add ("Rock", 1, { { h, s, "x.x.....x.x...x." } }); add ("Rock", 1, { { o, s, "x.x.....x.x....." }, { o, s, "x.x.....x.x...x." } }); add ("Rock", 1, { { e, s, "x..x..x.x..x..x." } });
        add ("Punk", 0, { { h, s, "x.x...x.x.x...x." } }); add ("Punk", 0, { { h, s, "x.x.....x.x....." } }); add ("Punk", 0, { { h, s, "x.x...x.x.x....x" } }); add ("Punk", 1, { { o, s, h } }); add ("Punk", 1, { { h, s, h } }); add ("Punk", 1, { { h, four, h } });
        add ("Funk", 0, { { h, "....x..g.g..x...", "x..x....x.x....." } }); add ("Funk", 0, { { a, "....x..g.g..x..g", "x.....x...x....." } }); add ("Funk", 0, { { "x.xxx.xxx.xxx.xx", "....x..g.g..x...", "x..x..x...x....." } }); add ("Funk", 1, { { "xxxoxxxxxxxoxxxx", "..g.x..g.g..x.g.", "x..x..x...x..x.." } }); add ("Funk", 1, { { a, "....x..g.g..x..g", "x..x.xx...x..x.." } });
        add ("Half time", 0, { { h, half, "x.....x........." } }); add ("Half time", 0, { { h, half, "x..x.....x......" } }); add ("Half time", 0, { { h, half, "x.....x........." }, { h, half, "x.....x.....x..." } }); add ("Half time", 1, { { o, half, "x.x...x.x.x....." } }); add ("Half time", 1, { { h, "........x...g...", "x.x.....x......." } }); add ("Half time", 1, { { e, half, "x.....x..x.x...." } });
        add ("Metal", 0, { { h, s, "x..x..x.x..x..x." } }); add ("Metal", 0, { { h, s, "x.xxx.xxx.xxx.xx" } }); add ("Metal", 0, { { h, s, "x.x.x...x.x.x..." } }); add ("Metal", 1, { { h, s, a } }); add ("Metal", 1, { { e, s, a } }); add ("Metal", 1, { { h, s, "xxx.xxx.xxx.xxx." } });
        add ("Disco", 0, { { "..o...o...o...o.", s, four } }); add ("Disco", 0, { { "x.o.x.o.x.o.x.o.", s, four } }); add ("Disco", 1, { { "x.o.x.o.x.o.x.o.", "....x..g....x..g", four } }); add ("Disco", 1, { { "x.o.xxo.x.o.xxo.", s, four } });
        add ("Breakbeat", 0, { { h, "....x..g.g..x..g", "x.x.......x....." } }); add ("Breakbeat", 0, { { h, "....x.g...g.x...", "x.....x..x......" } }); add ("Breakbeat", 1, { { h, "....x..g.g..x..g", "x.x.......x....." }, { h, "....x.g...g.xg..", "x.....x..x.x...." } }); add ("Breakbeat", 1, { { a, "....x..g.g..x..g", "x.x...x...x....x" } }); return g;
    }(); return v;
}
constexpr int kSnareStates = 4, kKickStates = 2, kHatStates = 5; const char* const kAlpha[3] { ".xorp", ".xgr", ".x" }; // hat, snare, kick
struct Chains
{
    std::map<int, std::array<double, 8>> counts; std::vector<int> backbeat; double wild = 0.01;
    static int kind (int p) { return p == 0 ? 0 : p % 4 == 0 ? 1 : p % 2 == 0 ? 2 : 3; } static int key (int lvl, int ly, int p, int p1, int p2, int c) { return (((((lvl * 4 + ly) * 16 + p) * 8 + p1) * 8 + p2)) * 64 + c; }
    static std::array<std::array<int, 4>, 4> levels (int p, int p1, int p2) { return { { { 3, p, p1, p2 }, { 2, p, p1, 0 }, { 1, p, 0, 0 }, { 0, kind (p), p1, 0 } } }; }
    explicit Chains (const std::vector<Groove>& from)
    {
        std::array<int, 16> on {}; int bars = 0; auto state = [] (const char* a, juce::juce_wchar c) { for (int i = 0; a[i]; ++i) if ((juce::juce_wchar) a[i] == c) return i; return 0; };
        for (auto& g : from)
        {
            std::array<std::vector<int>, 3> q; for (auto& b : g.bars) { for (int p = 0; p < 16; ++p) { for (int l = 0; l < 3; ++l) q[(size_t) l].push_back (state (kAlpha[l], b[(size_t) l][p])); if (b[1][p] == 'x') ++on[(size_t) p]; } ++bars; } const int n = (int) q[0].size(); if (n == 0) continue; auto at = [&] (int l, int i) { return q[(size_t) l][(size_t) ((i % n + n) % n)]; };
            auto add = [&] (int ly, int p, int p1, int p2, int c, int x) { for (auto& lv : levels (p, p1, p2)) counts[key (lv[0], ly, lv[1], lv[2], lv[3], c)][(size_t) x] += 1; };
            for (int i = 0; i < n; ++i) { const int p = i % 16; add (0, p, at (1, i - 1), at (1, i - 2), 0, at (1, i)); add (1, p, at (2, i - 1), at (2, i - 2), at (1, i), at (2, i)); add (2, p, at (0, i - 1), at (0, i - 2), at (2, i) * 4 + at (1, i), at (0, i)); }
        }
        for (int p = 0; p < 16; ++p) if (bars > 0 && on[(size_t) p] >= 0.6 * bars) backbeat.push_back (p);
    }
    int next (Dice& d, int ly, int p, int p1, int p2, int c, int n, double temp) const
    {
        const double w[] { 0.45, 0.32, 0.2, wild }; std::vector<double> dist ((size_t) n, 0); double sum = 0; int i = 0; for (auto& lv : levels (p, p1, p2)) { if (const auto it = counts.find (key (lv[0], ly, lv[1], lv[2], lv[3], c)); it != counts.end()) { const double tot = std::accumulate (it->second.begin(), it->second.end(), 0.0) + 0.01 * n; for (int x = 0; x < n; ++x) dist[(size_t) x] += w[i] * (it->second[(size_t) x] + 0.01) / tot; sum += w[i]; } ++i; }
        if (sum <= 0) dist[0] = 1; for (auto& x : dist) x = std::pow (x, 1 / temp); return d.weighted (dist);
    }
};
using States = std::array<std::array<int, 16>, 3>; // snare, kick, hat
States chainBar (const Chains& m, Dice& d, const States& before, const States* keep, int from, double temp)
{
    States b {}; auto prev = [&] (int l, int i) { return i >= 0 ? b[(size_t) l][(size_t) i] : before[(size_t) l][(size_t) (16 + i)]; };
    for (int p = 0; p < 16; ++p) { const auto q = (size_t) p; if (keep != nullptr && p < from) { for (size_t l = 0; l < 3; ++l) b[l][q] = (*keep)[l][q]; continue; } b[0][q] = m.next (d, 0, p, prev (0, p - 1), prev (0, p - 2), 0, kSnareStates, temp); b[1][q] = m.next (d, 1, p, prev (1, p - 1), prev (1, p - 2), b[0][q], kKickStates, temp); b[2][q] = m.next (d, 2, p, prev (2, p - 1), prev (2, p - 2), b[1][q] * 4 + b[0][q], kHatStates, temp); }
    if (std::accumulate (b[1].begin(), b[1].end(), 0) == 0) b[1][0] = 1; if (std::none_of (b[0].begin(), b[0].end(), [] (int x) { return x == 1 || x == 3; })) for (int p : m.backbeat) b[0][(size_t) p] = 1; return b;
}
void tomChain (Bar& ev, Dice& d, int from, int grid) // travels down the toms and lands on its last step
{
    static const std::vector<std::vector<double>> t { { .05,.4,.2,.15,.05,.05,.1 }, { .08,.3,.25,.12,.05,.05,.15 }, { .05,.12,.2,.38,.12,.05,.08 }, { .05,.08,.05,.22,.38,.12,.1 }, { .05,.08,.02,.05,.25,.45,.1 }, { .05,.1,.03,.05,.07,.55,.15 }, { .1,.45,.15,.1,.05,.05,.1 } }; const int role[] { -1, rSnare, rTom1, rTom2, rTom3, rTom4, rKick };
    cut (ev, from, 16); Bar f; for (int tries = 0; tries < 30 && f.size() < 3; ++tries) { f.clear(); int cur = -1; const int n = (16 - from + grid - 1) / grid; for (int j = 0; j < n; ++j) { cur = cur < 0 ? d.weighted ({ .05,.4,.25,.1,.05,.05,.1 }) : d.weighted (t[(size_t) cur]); if (j == n - 1 && cur == 0) cur = 1; if (cur > 0) f.push_back ({ role[cur], (double) from + j * grid, 0.7f + 0.3f * (float) j / (float) std::max (1, n - 1) }); } } ev.insert (ev.end(), f.begin(), f.end());
}
std::vector<Bar> learned (const GenSettings& g, Dice& d, const std::vector<Groove>* mine)
{
    std::vector<Groove> pool; if (mine != nullptr && ! mine->empty()) pool = *mine; else { const int style = std::clamp (g.style / 2, 0, kStyles.size() - 1), energy = g.style % 2; for (auto& x : corpus()) if (x.name == kStyles[style] && x.energy == energy) pool.push_back (x); }
    Chains m (pool); m.wild = 0.002 + g.wild * g.wild * 0.3; const double temp = 0.6 + g.wild * 1.4; States zero {}; auto a = chainBar (m, d, zero, nullptr, 0, temp); a = chainBar (m, d, a, nullptr, 0, temp); auto vary = [&] (int from) { auto v = chainBar (m, d, a, &a, from, temp); for (int i = 0; i < 8 && v == a; ++i) v = chainBar (m, d, a, &a, std::max (4, from - 2), temp * 1.2); return v; }; const std::array<States, 2> var { vary (8), vary (12) };
    const int hatMode = g.hats; std::vector<Bar> out; bool filled = false;
    for (int i = 0; i < g.bars; ++i)
    {
        const int q = i % 4; const bool last = i == g.bars - 1; int kind = 0; if (last && g.fill > 0) kind = 2; else if (i > 0) { const double fill = g.fill > 0 && ! filled && q == 3 ? 0.2 + g.rolls : 0, v = g.change * (q == 0 ? 0.5 : 1) * 1.3; kind = d.weighted ({ 1 - std::min (0.9, v), v, fill }); }
        const auto& b = kind == 1 ? var[(size_t) d.below (2)] : a; Bar ev;
        for (int p = 0; p < 16; ++p)
        {
            const auto k = (size_t) p; const double at = p; if (b[0][k] == 1) ev.push_back ({ rSnare, at, 1 }); if (b[0][k] == 2) ev.push_back ({ rSnare, at, 0.28f }); if (b[0][k] == 3) ev.push_back ({ rRim, at, 0.8f }); if (b[1][k]) ev.push_back ({ rKick, at, p % 4 == 0 ? 1.0f : 0.88f }); const float accent = p % 4 == 0 ? 0.18f : p % 2 == 0 ? 0.08f : 0; if (const int h = b[2][k]; h > 0) ev.push_back (hatMode == 2 ? Hit { rRide, at, (h == 2 ? 0.8f : 0.62f) + accent } : hatMode == 3 && h == 1 && p % 8 == 6 ? Hit { rHatO, at, 0.7f } : Hit { h == 1 ? rHat : h == 2 ? rHatO : h == 3 ? rRide : rHatP, at, (h == 2 ? 0.72f : h == 3 ? 0.6f : 0.5f) + accent });
            if (p % 2 == 1 && b[0][k] == 0 && d.coin (g.busy * 0.12)) ev.push_back ({ rSnare, at, (float) d.range (0.22, 0.4) });
        }
        filled = kind == 2; if (filled) { const int from = last ? std::array { 12, 8, 4 }[(size_t) d.weighted ({ .2, .8 - .5 * g.toms, .5 * g.toms })] : d.coin (.55) ? 12 : 8; tomChain (ev, d, from, from == 12 ? 1 : d.coin (.7) ? 1 : 2); }
        if (g.crash && (i == 0 || (i % 4 == 0 && d.coin (g.cymbals)))) { std::erase_if (ev, [] (auto& h) { return h.at == 0 && (h.role == rHat || h.role == rHatO || h.role == rRide || h.role == rHatP); }); ev.push_back ({ rCrashL, 0, 1 }); } if (d.coin (g.gaps)) cut (ev, 12, 15); out.push_back (ev);
    }
    return out;
}

// ---------------------------------------------------------------- drumengine: a weighted breakbeat, cut up; two hands and two feet can play it
std::vector<Bar> chopped (const GenSettings& g, Dice& d)
{
    static const double wk[] { 1,0,.1,.05,0,0,.25,.1,.45,0,.3,.1,0,.05,.2,.3 }, wg[] { 0,.3,.1,.35,0,.3,.1,.35,0,.3,.1,.35,0,.3,.1,.35 }, wh[] { 1,.5,.8,.5,.9,.5,.8,.5,.9,.5,.8,.5,.9,.5,.8,.6 }; std::vector<Bar> out; const int every = g.bars >= 8 ? 4 : std::max (2, g.bars); const double dens = 0.2 + g.busy * 0.8;
    for (int bar = 0; bar < g.bars; ++bar)
    {
        std::array<Bar, 16> st; for (int s = 0; s < 16; ++s) { auto& x = st[(size_t) s]; const double at = s; if (s == 0 || d.coin (std::min (1.0, wk[s] * (0.5 + dens)))) x.push_back ({ rKick, at, s == 0 ? 1.0f : 0.88f }); if (s == 4 || s == 12) x.push_back ({ rSnare, at, 1 }); else if (d.coin (wg[s] * dens)) x.push_back ({ rSnare, at, 0.32f }); if (s % 4 == 2 && d.coin (0.15 * dens)) x.push_back ({ rHatO, at, 0.8f }); else if (d.coin (std::min (1.0, wh[s] * (0.7 + dens * 0.3)))) x.push_back ({ rHat, at, (float) d.range (0.55, 0.8) }); }
        if (d.coin (0.3 + g.chop)) { auto was = st; for (int i = 0; i < 16;) { const int len = std::min (d.pick (std::vector<int> { 1, 2, 2, 4 }), 16 - i); if (d.coin (g.chop)) { const int src = d.below (16); const bool stut = d.coin (0.25); for (int j = 0; j < len; ++j) { st[(size_t) (i + j)] = was[(size_t) (stut ? src : (src + j) % 16)]; for (auto& h : st[(size_t) (i + j)]) h.at = i + j; } } i += len; } }
        Bar ev; for (auto& x : st) ev.insert (ev.end(), x.begin(), x.end()); if (g.fill > 0 && (bar % every == every - 1 || bar == g.bars - 1)) { cut (ev, 8, 16); for (int s = 8; s < 16; ++s) { const float t = (float) (s - 8) / 8; if (d.coin (.85)) ev.push_back ({ std::array { rSnare, rTom1, rTom2, rTom4 }[(size_t) d.weighted ({ .4, .25, .2, .15 })], (double) s, 0.5f + t * 0.5f }); if (d.coin (.35)) ev.push_back ({ rKick, (double) s, 0.9f }); } }
        if (g.crash && bar % (every * 2) == 0) ev.push_back ({ rCrashL, 0, 1 }); once (ev); for (int s = 0; s < 16; ++s) { int hands = 0; for (int r : { rCrashL, rChinaR, rSnare, rTom1, rTom2, rTom4, rHatO, rRide, rHat }) for (size_t i = 0; i < ev.size(); ++i) if (ev[i].role == r && ev[i].at == s && ++hands > 2) { ev.erase (ev.begin() + (long) i); --i; } } out.push_back (ev);
    }
    return out;
}

// ---------------------------------------------------------------- nu metal: the parts of the song
const StringArray kNu { "Verse", "Pre-chorus", "Chorus", "Breakdown", "Last chorus", "Intro" };
std::vector<Bar> nuMetal (const GenSettings& g, Dice& d)
{
    std::vector<Bar> out; const int n = g.bars; for (int i = 0; i < n; ++i)
    {
        Bar b; const bool last = i == n - 1; auto add = [&] (int r, double s, int v) { b.push_back ({ r, s, (float) v / 118 }); }; auto hat = [&] (int v, int count) { for (int k = 0; k < count; ++k) add (g.hats == 2 ? rRide : rHat, k * 2, k % 2 == 0 ? v + 14 : v); }; auto fill = [&] { if (g.fill == 0) return; const int t[] { rTom1, rTom1, rTom2, rTom3 }; for (int k = 0; k < 4; ++k) add (t[k], 12 + k, 90 + k * 9); }; const int room = last && g.fill > 0 ? 6 : 8;
        switch (std::clamp (g.style, 0, 5))
        {
            case 0: hat (74, room); add (rKick, 0, 108); add (rKick, 3, 90); add (rKick, 6, 96); add (rKick, i % 2 ? 11 : 10, 100); add (rSnare, 8, 112); if (d.coin (0.25 + g.busy)) add (rSnare, 7, 32); if (last) fill(); else if (d.coin (0.25 + g.busy)) add (rSnare, 15, 30); if (i == 0 && g.crash) add (rCrashL, 0, 100); break;
            case 1: if (! last) { hat (80, 8); for (int s : { 0, 4, 8, 12 }) add (rKick, s, 104); add (rSnare, 8, 115); add (rHatO, 14, 90); } else { for (int s = 0; s < 16; ++s) add (rSnare, s, 45 + s * 5); add (rKick, 0, 110); } break;
            case 2: case 4: hat (88, room); if (g.style == 4) for (int k = 0; k < 8; ++k) add (rKick, k * 2, 98); else { for (int s : { 0, 2, 6, 8, 10 }) add (rKick, s, 104); if (i % 2) add (rKick, 14, 96); } add (rSnare, 4, 118); if (last && g.fill > 0) fill(); else add (rSnare, 12, 118); if (i % 4 == 0 && g.crash) add (rCrashL, 0, 112); break;
            case 3: { const int k = i % 8; if (k < 4) { if (k % 2 == 0) { add (rKick, 0, 124); add (rCrashL, 0, 118); add (rKick, 2, 100); add (rKick, 3, 100); } else for (int s : { 0, 2, 3, 6, 10, 11 }) add (rKick, s, 108); add (rKick, 8, 120); add (rSnare, 8, 124); } else if (k < 6) { const int t[] { rTom1, rTom2, rTom3, rTom4 }; for (int q = 0; q < 4; ++q) { add (t[q], q * 4, 118); add (rKick, q * 4, 118); } if (k == 4) add (rCrashL, 0, 120); } else if (k == 6) { for (int s = 0; s < 16; ++s) if (s != 8) add (s % 2 ? rKick2 : rKick, s, s % 2 ? 96 : 118); add (rSnare, 8, 124); } else { add (rKick, 0, 124); add (rKick, 2, 104); add (rSnare, 8, 120); fill(); } break; }
            default: hat (70, room); add (rKick, 0, 100); if (last) { add (rSnare, 8, 105); fill(); } break;
        }
        if (d.coin (g.kicks * 0.6)) for (int k = 0; k < 4; ++k) add (k % 2 ? rKick2 : rKick, 12 + k, 96); if (d.coin (g.gaps)) cut (b, 12, 16); once (b); out.push_back (b);
    }
    return out;
}

// ---------------------------------------------------------------- Euclid's rhythms, a chain chooses the next one each time a voice comes round
std::vector<Bar> euclid (const GenSettings& g, Dice& d)
{
    struct Voice { int role; std::array<std::pair<int, int>, 3> pats; std::array<std::array<double, 3>, 3> chain; float vel; int state = 0, at = 0; }; std::vector<Voice> v { { rKick, { { { 3, 8 }, { 4, 12 }, { 5, 16 } } }, { { { .5, .3, .2 }, { .4, .4, .2 }, { .2, .5, .3 } } }, 1 }, { rSnare, { { { 2, 8 }, { 3, 8 }, { 4, 8 } } }, { { { .6, .3, .1 }, { .3, .6, .1 }, { .1, .3, .6 } } }, .85f }, { rHat, { { { 5, 16 }, { 7, 16 }, { 9, 16 } } }, { { { .4, .4, .2 }, { .3, .5, .2 }, { .2, .3, .5 } } }, .6f } };
    if (g.style >= 1) { v.push_back ({ rTom3, { { { 2, 13 }, { 3, 13 }, { 5, 13 } } }, { { { .5, .3, .2 }, { .4, .4, .2 }, { .3, .4, .3 } } }, .75f }); v.push_back ({ rRide, { { { 3, 10 }, { 4, 10 }, { 7, 10 } } }, { { { .5, .3, .2 }, { .3, .5, .2 }, { .2, .4, .4 } } }, .55f }); } if (g.style == 2) { v[0].pats = { { { 4, 16 }, { 5, 14 }, { 7, 15 } } }; v[2].pats = { { { 11, 16 }, { 9, 14 }, { 13, 16 } } }; }
    std::vector<Bar> out; for (int bar = 0; bar < g.bars; ++bar) { Bar b; for (int s = 0; s < 16; ++s) for (auto& x : v) { if (x.at == 0 && (bar + s > 0) && d.coin (0.15 + g.change * 0.85)) x.state = d.weighted ({ x.chain[(size_t) x.state][0], x.chain[(size_t) x.state][1], x.chain[(size_t) x.state][2] }); const auto [k, n] = x.pats[(size_t) x.state]; const int busy = std::min (n, k + (int) std::lround (g.busy * 2 * k * 0.5)); if ((x.at * busy) % n < busy) b.push_back ({ x.role, (double) s, x.vel * (s % 4 == 0 ? 1.0f : 0.88f) }); x.at = (x.at + 1) % n; } if (bar == 0 && g.crash) b.push_back ({ rCrashL, 0, .9f }); if (g.fill > 0 && bar == g.bars - 1) tomChain (b, d, 8, 1); if (d.coin (g.gaps)) cut (b, 8, 12); once (b); out.push_back (b); } return out;
}

// ---------------------------------------------------------------- the noise album's machine: odd cells that mutate, ratchets that bend
std::vector<Bar> machine (const GenSettings& g, Dice& d)
{
    const std::vector<double> w { .17, .12, .28, .13, .3 }; const std::array<std::vector<int>, 4> kit { { { rKick, rKick2 }, { rSnare, rRim }, { rHat, rHatP }, { rChinaR, rRide, rSplash, rTom1, rTom3 } } }; std::vector<int> cell ((size_t) std::array { 5, 7, 9, 11, 13, 16 }[(size_t) (g.style > 0 ? std::min (g.style, 6) - 1 : d.below (6))]); for (auto& x : cell) x = d.weighted (w); cell[0] = 0; const int metal = d.pick (kit[3]);
    std::vector<Bar> out ((size_t) g.bars); const double end = g.bars * 16.0; double time = 0; while (time < end)
    {
        double step = d.coin (g.wild) ? d.pick (std::vector<double> { 0.75, 1.25, 2.0 / 3 }) : 1; const double bend = d.coin (g.wild * 0.5) ? d.range (0.85, 1.18) : 1; if (d.coin (0.2 + g.change * 0.8)) cell[(size_t) d.below ((int) cell.size())] = d.weighted (w);
        for (size_t i = 0; i < cell.size() && time < end; ++i)
        {
            const int v = cell[i]; if (v < 4 && d.coin (0.75 + g.busy * 0.25)) { const int hits = d.coin (0.04 + g.rolls * 0.4) ? d.pick (std::vector<int> { 2, 3, 4, 5, 6, 8 }) : 1; const double curve = d.pick (std::vector<double> { .75, 1, 1, 1.35 }), span = step * (hits > 4 ? 2 : 1); const bool up = d.coin (.5); double sum = 0; for (int h = 0; h < hits; ++h) sum += std::pow (curve, h); double t = time; for (int h = 0; h < hits; ++h) { if (t >= end) break; double ramp = hits == 1 ? 1 : 0.35 + 0.65 * (h + 1) / hits; if (! up && hits > 1) ramp = 1.35 - ramp; const int bar = (int) (t / 16); out[(size_t) bar].push_back ({ v == 3 ? metal : kit[(size_t) v][(size_t) (h % 2 && hits > 2 ? 1 : 0)], t - bar * 16, (float) (ramp * d.range (.7, 1) * (i == 0 ? 1.15 : 1) * (v == 2 ? .7 : 1)) }); t += std::pow (curve, h) / sum * span; } }
            time += step; step *= std::pow (bend, 1.0 / (double) cell.size());
        }
    }
    if (g.crash) out[0].push_back ({ rCrashL, 0, 1 }); return out;
}

// ---------------------------------------------------------------- the rest of the band
const std::vector<std::pair<const char*, std::vector<int>>>& scaleList()
{
    static const std::vector<std::pair<const char*, std::vector<int>>> v { { "Minor", { 0,2,3,5,7,8,10 } }, { "Major", { 0,2,4,5,7,9,11 } }, { "Dorian", { 0,2,3,5,7,9,10 } }, { "Phrygian", { 0,1,3,5,7,8,10 } }, { "Lydian", { 0,2,4,6,7,9,11 } }, { "Mixolydian", { 0,2,4,5,7,9,10 } }, { "Locrian", { 0,1,3,5,6,8,10 } }, { "Harmonic minor", { 0,2,3,5,7,8,11 } }, { "Melodic minor", { 0,2,3,5,7,9,11 } }, { "Phrygian dominant", { 0,1,4,5,7,8,10 } }, { "Hungarian minor", { 0,2,3,6,7,8,11 } }, { "Bhairav", { 0,1,4,5,7,8,11 } }, { "Todi", { 0,1,3,6,7,8,11 } }, { "Yaman", { 0,2,4,6,7,9,11 } }, { "Marwa", { 0,1,4,6,7,9,11 } } }; return v;
}
const char* const kNames[12] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
struct Chord { int root = 0; std::vector<int> iv { 0, 4, 7 }; int bass = -1; String name; int fifth() const { for (int x : iv) if (x >= 6 && x <= 8) return x; return 7; } bool has (int pc) const { for (int x : iv) if (((root + x - pc) % 12 + 12) % 12 == 0) return true; return false; } }; // root: 0 to 11
const std::vector<std::pair<const char*, std::vector<int>>>& qualities()
{
    static const std::vector<std::pair<const char*, std::vector<int>>> v { { "", { 0,4,7 } }, { "m", { 0,3,7 } }, { "7", { 0,4,7,10 } }, { "maj7", { 0,4,7,11 } }, { "m7", { 0,3,7,10 } }, { "m7b5", { 0,3,6,10 } }, { "dim", { 0,3,6 } }, { "dim7", { 0,3,6,9 } }, { "aug", { 0,4,8 } }, { "sus2", { 0,2,7 } }, { "sus4", { 0,5,7 } }, { "5", { 0,7 } }, { "6", { 0,4,7,9 } }, { "m6", { 0,3,7,9 } }, { "9", { 0,4,7,10,14 } }, { "maj9", { 0,4,7,11,14 } }, { "m9", { 0,3,7,10,14 } }, { "add9", { 0,4,7,14 } }, { "madd9", { 0,3,7,14 } }, { "7sus4", { 0,5,7,10 } }, { "9sus4", { 0,5,7,10,14 } }, { "7b9", { 0,4,7,10,13 } }, { "7#9", { 0,4,7,10,15 } }, { "7b5", { 0,4,6,10 } }, { "7#5", { 0,4,8,10 } }, { "7#11", { 0,4,7,10,18 } }, { "maj7#11", { 0,4,7,11,18 } }, { "11", { 0,7,10,14,17 } }, { "m11", { 0,3,7,10,17 } }, { "13", { 0,4,10,14,21 } }, { "maj13", { 0,4,11,14,21 } }, { "m13", { 0,3,10,14,21 } }, { "mmaj7", { 0,3,7,11 } }, { "aug7", { 0,4,8,10 } }, { "6/9", { 0,4,7,9,14 } } }; return v;
}
Chord named (int root, const String& q, int bass = -1) { Chord c; c.root = ((root % 12) + 12) % 12; c.bass = bass; for (auto& [n, iv] : qualities()) if (q == n) c.iv = iv; c.name = kNames[c.root] + q + (bass >= 0 && bass != c.root ? "/" + String (kNames[bass]) : String()); return c; }
String nameOf (std::vector<int> iv) { for (auto& x : iv) x = x > 24 ? x - 12 : x; for (auto& [n, v] : qualities()) if (v == iv) return n; return iv.size() > 1 && iv[1] == 3 ? "m" : ""; }
bool readChord (String t, Chord& c)
{
    auto note = [] (String& x) { static const int at[] { 9, 11, 0, 2, 4, 5, 7 }; const auto l = juce::CharacterFunctions::toUpperCase (x[0]); if (l < 'A' || l > 'G') return -1; int n = at[l - 'A']; x = x.substring (1); while (x.startsWithChar ('#') || x.startsWithChar ('b')) { n += x[0] == '#' ? 1 : -1; x = x.substring (1); } return (n + 12) % 12; };
    t = t.trim(); const int root = note (t); if (root < 0) return false; int bass = -1; if (t != "6/9" && t.containsChar ('/')) { auto b = t.fromLastOccurrenceOf ("/", false, false); t = t.upToLastOccurrenceOf ("/", false, false); bass = note (b); if (bass < 0 || b.isNotEmpty()) return false; }
    t = t.removeCharacters ("()"); static const std::pair<const char*, const char*> same[] { { "min", "m" }, { "-7b5", "m7b5" }, { "-7", "m7" }, { "-", "m" }, { "maj", "" }, { "M7", "maj7" }, { "M9", "maj9" }, { "M", "" }, { "min7", "m7" }, { "min9", "m9" }, { "min6", "m6" }, { "min7b5", "m7b5" }, { "o", "dim" }, { "o7", "dim7" }, { "+", "aug" }, { "+7", "aug7" }, { "sus", "sus4" }, { "7sus", "7sus4" }, { "mM7", "mmaj7" }, { "mMaj7", "mmaj7" }, { "minmaj7", "mmaj7" }, { "69", "6/9" }, { "2", "add9" } }; for (auto& [a, b] : same) if (t == a) { t = b; break; }
    for (auto& [n, iv] : qualities()) if (t == n) { c = named (root, t, bass); return true; } return false;
}
struct Slot { double at, len; Chord c; }; // in beats of its bar of four
struct Harmony
{
    std::vector<std::vector<Slot>> bars; std::vector<int> sc; int key = 0;
    const std::vector<Slot>& bar (int b) const { return bars[(size_t) b % bars.size()]; } const Chord& at (int b, double beat) const { const auto& v = bar (b); for (size_t i = v.size(); --i > 0;) if (beat >= v[i].at - 1.0e-6) return v[i].c; return v[0].c; }
    // The seven notes that go with a chord: the scale, but what the chord has and the scale has not takes the place of its neighbour.
    std::array<int, 7> ladder (const Chord& c) const { std::array<int, 7> l {}; for (size_t i = 0; i < 7; ++i) l[i] = sc[i]; for (int x : c.iv) { const int pc = ((c.root + x - key) % 12 + 12) % 12; if (std::find (l.begin(), l.end(), pc) != l.end()) continue; int best = -1, far = 99; for (int i = 0; i < 7; ++i) { if (c.has (key + l[(size_t) i])) continue; const int d = std::abs (l[(size_t) i] - pc); if (d < far) { far = d; best = i; } } if (best >= 0) l[(size_t) best] = pc; } std::sort (l.begin(), l.end()); return l; }
    int tone (const Chord& c, int deg) const { const auto l = ladder (c); const int o = (int) std::floor (deg / 7.0); return key + 12 * o + l[(size_t) (deg - o * 7)]; }
    int degree (const Chord& c) const { const auto l = ladder (c); for (int i = 0; i < 7; ++i) if ((key + l[(size_t) i] - c.root) % 12 == 0) return i; return 0; } // of its root
};
Chord ofScale (const std::vector<int>& sc, int key, int deg, int colour, Dice& d)
{
    auto t = [&] (int k) { const int o = (int) std::floor (k / 7.0); return 12 * o + sc[(size_t) (k - o * 7)]; }; const int r = t (deg); std::vector<int> iv { 0, t (deg + 2) - r, t (deg + 4) - r }; int k = colour; if (k == 5) k = d.weighted ({ .25, .35, .2, .1, .1 });
    if (k == 1 || k == 2) iv.push_back (t (deg + 6) - r); if (k == 2 && t (deg + 8) - r == 14) iv.push_back (14); if (k == 3 && t (deg + 3) - r == 5 && iv[2] == 7) iv[1] = 5; else if (k == 3 && t (deg + 1) - r == 2 && iv[2] == 7) iv[1] = 2; if (k == 4 && t (deg + 1) - r == 2) iv.push_back (14);
    Chord c; c.root = ((key + r) % 12 + 12) % 12; c.iv = iv; c.name = kNames[c.root] + nameOf (iv); return c;
}
Harmony progression (const GenSettings& g, Dice& d, int bars) // chains of chord moves, made to end on the dominant, and other ways to go
{
    static const std::vector<std::vector<std::pair<int, double>>> major { { { 3,.25 },{ 4,.2 },{ 5,.2 },{ 1,.2 },{ 2,.15 } }, { { 4,.55 },{ 3,.2 },{ 5,.1 },{ 0,.1 },{ 2,.05 } }, { { 5,.4 },{ 3,.3 },{ 1,.2 },{ 4,.1 } }, { { 4,.35 },{ 0,.25 },{ 1,.25 },{ 5,.1 },{ 2,.05 } }, { { 0,.55 },{ 5,.25 },{ 3,.1 },{ 2,.1 } }, { { 3,.35 },{ 1,.3 },{ 4,.2 },{ 2,.15 } }, { { 0,1 } } }, minor { { { 3,.2 },{ 4,.15 },{ 5,.2 },{ 2,.15 },{ 6,.2 },{ 1,.1 } }, { { 4,.7 },{ 3,.15 },{ 0,.15 } }, { { 5,.3 },{ 3,.25 },{ 6,.25 },{ 0,.1 },{ 4,.1 } }, { { 4,.3 },{ 0,.2 },{ 6,.15 },{ 5,.2 },{ 1,.15 } }, { { 0,.6 },{ 5,.3 },{ 3,.1 } }, { { 6,.25 },{ 3,.25 },{ 2,.15 },{ 4,.2 },{ 0,.15 } }, { { 2,.35 },{ 0,.3 },{ 5,.2 },{ 3,.15 } } };
    Harmony h; h.sc = scaleList()[(size_t) std::clamp (g.scale, 0, (int) scaleList().size() - 1)].second; h.key = g.key; const bool big = h.sc[2] == 4; auto put = [&] (std::vector<Chord> c) { std::vector<Slot> v; const double n = (double) c.size(); for (size_t i = 0; i < c.size(); ++i) v.push_back ({ 4.0 * (double) i / n, 4.0 / n, c[i] }); h.bars.push_back (v); };
    if (g.typed.trim().isNotEmpty())
    {
        const bool lined = g.typed.containsChar ('|'); auto rows = StringArray::fromTokens (g.typed, "|", {}); for (auto& row : rows) { std::vector<Chord> v; for (auto& w : StringArray::fromTokens (row, " ,;\t\n", {})) { Chord c; if (w.isNotEmpty() && readChord (w, c)) { if (lined) v.push_back (c); else put ({ c }); } } if (lined && ! v.empty()) put (v); else if (lined && ! h.bars.empty() && row.trim() == "%") { auto again = h.bars.back(); h.bars.push_back (again); } }
        if (! h.bars.empty()) return h;
    }
    const int n = std::clamp (bars, 1, 8), key = g.key; auto deg = [&] (int k) { return ofScale (h.sc, key, k, g.colour, d); }; const bool rich = g.colour != 0;
    switch (g.moves)
    {
        case 1: { static const std::vector<std::vector<int>> loops { { 0,4,5,3 }, { 5,3,0,4 }, { 0,5,3,4 }, { 0,3,4,3 }, { 0,2,3,4 } }, dark { { 0,5,2,6 }, { 0,6,5,6 }, { 0,3,6,2 }, { 0,5,3,4 }, { 0,2,6,3 } }; for (int k : d.pick (big ? loops : dark)) put ({ deg (k) }); break; } // four chords that go round
        case 2: for (int i = 0, k = 0; i < std::max (4, n); ++i, k = (k + 3) % 7) put ({ deg (k) }); break; // down in fifths
        case 3: // jazz: two, five, one
            for (int i = 0; i < std::max (1, (n + 3) / 4); ++i)
            {
                const int to = i == 0 || d.coin (.4) ? 0 : d.pick (big ? std::vector<int> { 5, 2, -2 } : std::vector<int> { 3, 5, 8 }), k = key + to; const bool major = big ? to != 2 && to != 9 : to != 0 && to != 5; const bool sub = d.coin (.25), quick = d.coin (.4);
                const auto two = named (k + 2, major ? "m7" : "m7b5"), five = sub ? named (k + 1, "7") : named (k + 7, major ? (d.coin (.5) ? "9" : "7") : "7b9"), one = named (k, major ? (d.coin (.5) ? "maj7" : "6") : (d.coin (.6) ? "m7" : "m6"));
                if (quick) { put ({ two, five }); put ({ one }); put ({ named (k + (major ? 4 : 3), major ? "m7" : "maj7"), named (k + 9, "7b9") }); put ({ two, five }); } else { put ({ two }); put ({ five }); put ({ one }); put ({ one, named (k + 9, "7b9") }); }
            } break;
        case 4: { const String q = big ? "7" : "m7"; const int r[] { 0,5,0,0,5,5,0,0,7,5,0,7 }; for (int i = 0; i < 12; ++i) put ({ named (key + r[i], ! big && (i == 8 || i == 11) ? String ("7#9") : ! big && i == 9 ? String ("7") : q) }); break; } // twelve bars of blues
        case 5: { int cur = 0; for (int i = 0; i < std::max (4, n); ++i) { if (i == 0) { put ({ deg (0) }); continue; } if (d.coin (.45)) { const auto k = d.pick (big ? std::vector<int> { 8, 10, 5, 3 } : std::vector<int> { 5, 1, 7, 9 }); const String q = big ? (k == 5 ? (rich ? "m6" : "m") : k == 10 ? (rich ? "9" : "") : (rich ? "maj7" : "")) : (k == 7 ? "7" : k == 9 ? "m7b5" : rich ? (k == 5 ? "9" : "maj7") : ""); put ({ named (key + k, q) }); } else { cur = d.pick (std::vector<int> { 3, 4, 5, 0, 1 }); put ({ deg (cur) }); } } break; } // borrowed from the other mode
        case 6: { int r = key; bool m = ! big; for (int i = 0; i < std::max (4, n); ++i) { put ({ named (r, m ? (rich ? "madd9" : "m") : (rich ? "maj7" : "")) }); r += d.pick (std::vector<int> { 3, 4, -3, -4 }); if (d.coin (.5)) m = ! m; } break; } // thirds apart, as in films
        case 7: { const std::vector<int> up = big ? std::vector<int> { 0, 10, 5, 2 } : std::vector<int> { 0, 8, 10, 5 }; for (int i = 0; i < std::max (4, n); ++i) { const int k = i == 0 ? 0 : d.pick (up); put ({ named (key + k, ! big && (k == 0 || k == 5) ? (rich ? "m7" : "m") : rich ? "add9" : "", key) }); } break; } // over one bass note
        default: { int cur = 0; for (int i = 0; i < n; ++i) { const auto& t = big ? major : minor; if (i > 0) { std::vector<double> w; for (auto& x : t[(size_t) cur]) w.push_back (x.second); cur = t[(size_t) cur][(size_t) d.weighted (w)].first; } if (n >= 4 && i == n - 2) cur = d.pick (std::vector<int> { 3, 1, 5 }); if (n >= 4 && i == n - 1) cur = 4; put ({ deg (cur) }); } }
    }
    return h;
}
// How long the bars are, in sixteenths; they go round.
const std::vector<std::pair<const char*, std::vector<int>>>& meters() { static const std::vector<std::pair<const char*, std::vector<int>>> v { { "4/4", { 16 } }, { "3/4", { 12 } }, { "5/4", { 20 } }, { "6/4", { 24 } }, { "5/8", { 10 } }, { "7/8", { 14 } }, { "9/8", { 18 } }, { "11/8", { 22 } }, { "13/16", { 13 } }, { "15/16", { 15 } }, { "7/8 three times, then 4/4", { 14, 14, 14, 16 } }, { "4/4 three times, then 7/8", { 16, 16, 16, 14 } }, { "4/4 and 5/8", { 16, 10 } }, { "7/8, 6/8, 7/8, 9/8", { 14, 12, 14, 18 } } }; return v; }
int meterLen (int meter, int bar) { const auto& v = meters()[(size_t) std::clamp (meter, 0, (int) meters().size() - 1)].second; return v[(size_t) bar % v.size()]; }
void fit (MidiPart& p, int meter, int bars) // bars of sixteen become bars of the right length: cut short, or with some of it once more
{
    if (meter <= 0) return; std::vector<MidiPart::Note> out; double start = 0; for (int b = 0; b < bars; ++b)
    {
        const double len = meterLen (meter, b) / 4.0; for (auto& n : p.notes) if (const double at = n.at - b * 4; at >= -1.0e-6 && at < 4 - 1.0e-6) for (double x : { at, at + 4 - (at < 1 - 1.0e-6 ? 0 : 1) }) { if (x != at && (at < 1 - 1.0e-6 || x < 4 - 1.0e-6)) continue; if (x < len - 1.0e-6) { auto k = n; k.at = start + x; k.len = std::min (k.len, len - x); out.push_back (k); } } start += len;
    }
    std::stable_sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.at < b.at; }); p.notes = std::move (out);
}
int above (int note, int lo) { while (note < lo) note += 12; while (note >= lo + 12) note -= 12; return note; }
}

static GenResult makeBars (const GenSettings& in, int count, const std::vector<Groove>* mine, const MidiPart* line) // that many bars, of the meter's own lengths
{
    auto g = in; g.bars = std::clamp (count, 1, 512); GenResult r; Dice d (g.dice), band ((g.dice + 0x9e3779b9u) * 0x85ebca6bu ^ (g.dice * 0xc2b2ae35u >> 13)) /* neighbours would otherwise run through the same numbers, one apart */, touch (g.dice + 77); std::vector<Bar> bars; switch (g.drums) { case genLearned: bars = learned (g, d, mine); break; case genChopped: bars = chopped (g, d); break; case genNuMetal: bars = nuMetal (g, d); break; case genEuclid: bars = euclid (g, d); break; case genMachine: bars = machine (g, d); break; default: bars = breakcore (g, d); break; }
    r.drums.name = "Drums"; r.drums.drums = true; for (size_t b = 0; b < bars.size(); ++b) for (auto& h : bars[b]) { const double raw = 112.0 * h.vel * g.loud + touch.range (-14, 14) * g.human, v = 108 + (raw - 108) * (1 - 0.9 * g.squash); r.drums.notes.push_back ({ (double) b * 4 + h.at / 4, 0.2, kNote[h.role], std::clamp ((int) std::lround (v), 1, 127) }); }
    const auto h = progression (g, band, g.bars); auto loud = [&] (double base) { return std::clamp ((int) std::lround (base * g.loud + touch.range (-12, 12) * g.human), 1, 127); }; std::vector<double> kicks; for (auto& n : r.drums.notes) if (n.note == 36 || n.note == 35) kicks.push_back (n.at);
    r.bass.name = "Bass"; r.bass.program = 34; r.chords.name = "Chords"; r.chords.program = 30; r.melody.name = "Melody"; r.melody.program = 80; const int B = g.bars;
    struct P { int at, len, up; }; static const std::vector<std::vector<P>> basses { { { 0,16,0 } }, { { 0,4,0 },{ 4,4,0 },{ 8,4,0 },{ 12,4,0 } }, { { 0,2,0 },{ 2,2,0 },{ 4,2,0 },{ 6,2,0 },{ 8,2,0 },{ 10,2,0 },{ 12,2,0 },{ 14,2,0 } }, { { 0,2,0 },{ 2,2,12 },{ 4,2,0 },{ 6,2,12 },{ 8,2,0 },{ 10,2,12 },{ 12,2,0 },{ 14,2,12 } }, { { 0,2,0 },{ 2,1,0 },{ 3,1,0 },{ 4,2,0 },{ 6,1,0 },{ 7,1,0 },{ 8,2,0 },{ 10,1,0 },{ 11,1,0 },{ 12,2,0 },{ 14,1,0 },{ 15,1,0 } }, { { 0,3,0 },{ 3,3,0 },{ 6,2,0 },{ 8,3,0 },{ 11,3,0 },{ 14,2,12 } }, { { 0,4,0 },{ 4,4,0 },{ 8,4,7 },{ 12,4,0 } } };
    auto low = [&] (const Chord& c) { return above (c.bass >= 0 ? c.bass : c.root, 28); };
    if (g.bass == 9) // walking: the root, a way there through the chord and the scale, and a step beside the next root
    {
        int at = low (h.at (0, 0)); for (int q = 0; q < B * 4; ++q)
        {
            const auto& c = h.at (q / 4, q % 4); const bool fresh = q == 0 || &c != &h.at ((q - 1) / 4, (q - 1) % 4) || q % 4 == 0; const auto& nextC = q + 1 < B * 4 ? h.at ((q + 1) / 4, (q + 1) % 4) : h.at (0, 0); const bool turns = q % 4 == 3 || &nextC != &c; int n = at;
            auto near = [&] (int pc) { int x = above (pc, 28); while (x + 12 <= 52 && std::abs (x + 12 - at) < std::abs (x - at)) x += 12; return x; };
            if (fresh) n = near (c.bass >= 0 ? c.bass : c.root); else if (turns) { const int to = near (nextC.bass >= 0 ? nextC.bass : nextC.root); n = to + (to > at ? -1 : to < at ? 1 : band.coin (.5) ? 1 : -1); if (n < 26) n += 12; } else { std::vector<int> can; const auto l = h.ladder (c); for (int x = at - 5; x <= at + 5; ++x) if (x != at && x >= 28 && x <= 52) { const int pc = ((x - g.key) % 12 + 12) % 12; if (c.has (x)) { can.push_back (x); can.push_back (x); } else if (std::abs (x - at) <= 2 && std::find (l.begin(), l.end(), pc) != l.end()) can.push_back (x); } if (! can.empty()) n = band.pick (can); }
            r.bass.notes.push_back ({ (double) q, 0.92, n, loud (q % 4 == 0 ? 102 : 94) }); if (band.coin (.12) && ! turns) r.bass.notes.push_back ({ q + 2.0 / 3, 0.25, n, loud (70) }); at = n;
        }
    }
    else if (g.bass > 0) for (int b = 0; b < B; ++b)
    {
        if (g.bass == 1) { std::vector<double> k; for (double x : kicks) if (x >= b * 4 && x < b * 4 + 4 && (k.empty() || x - k.back() > 0.2)) k.push_back (x); if (k.empty()) k = { b * 4.0 }; for (size_t i = 0; i < k.size(); ++i) { const double end = i + 1 < k.size() ? k[i + 1] : b * 4.0 + 4; const auto& c = h.at (b, k[i] - b * 4); const int up = i + 1 == k.size() && k.size() > 2 && band.coin (.35) ? 12 : band.coin (.1) ? c.fifth() : 0; r.bass.notes.push_back ({ k[i], std::min (1.0, (end - k[i]) * 0.95), low (c) + up, loud (100) }); } }
        else for (auto& x : basses[(size_t) std::min (g.bass - 2, (int) basses.size() - 1)]) { const auto& c = h.at (b, x.at / 4.0); double len = x.len / 4.0; for (auto& q : h.bar (b)) if (q.at > x.at / 4.0 + 0.01) len = std::min (len, q.at - x.at / 4.0); r.bass.notes.push_back ({ b * 4 + x.at / 4.0, len * 0.95, low (c) + (x.up == 7 ? c.fifth() : x.up), loud (98) }); if (x.len == 16) for (auto& q : h.bar (b)) if (q.at > 0) r.bass.notes.push_back ({ b * 4 + q.at, q.len * 0.95, low (q.c), loud (98) }); }
    }
    // The chords. The notes of one move to the nearest of the next, as a hand does.
    std::vector<int> held; const Chord* before = nullptr; auto voiced = [&] (const Chord& c) -> const std::vector<int>&
    {
        if (&c == before) return held; before = &c; std::vector<int> pcs; for (int x : c.iv) pcs.push_back (((c.root + x) % 12 + 12) % 12); if (pcs.size() > 4) pcs.erase (pcs.begin()); // the bass has the root
        const int middle = held.empty() ? 60 : 0; std::vector<int> best; double cost = 1.0e9; for (size_t turn = 0; turn < pcs.size(); ++turn) for (int from : { 48, 52, 55, 60 }) { std::vector<int> v; int at = above (pcs[turn], from); v.push_back (at); for (size_t i = 1; i < pcs.size(); ++i) { at = above (pcs[(turn + i) % pcs.size()], at + 1); v.push_back (at); } if (v.back() > 77) continue; double x = 0; if (middle) x = std::abs (std::accumulate (v.begin(), v.end(), 0.0) / (double) v.size() - middle) + (turn == 0 ? 0 : 2); else for (int n : v) { int near = 99; for (int m : held) near = std::min (near, std::abs (n - m)); x += near; } x += std::abs (std::accumulate (v.begin(), v.end(), 0.0) / (double) v.size() - 61) * 0.25; if (v[1] - v[0] < 2) x += 2; if (x < cost) { cost = x; best = v; } } held = best; return held;
    };
    if (g.chords > 0) for (int b = 0; b < B; ++b)
    {
        auto put = [&] (double at, double len, const std::vector<int>& n, double v = 92) { for (int x : n) r.chords.notes.push_back ({ b * 4 + at / 4.0, len / 4.0 * 0.95, x, loud (v) }); }; auto power = [&] (double at, bool three) { const auto& c = h.at (b, at / 4.0); const int x = above (c.bass >= 0 && c.has (c.bass) ? c.bass : c.root, 40), f = c.bass >= 0 && c.bass != c.root ? 7 : c.fifth(); return three ? std::vector<int> { x, x + f, x + 12 } : std::vector<int> { x, x + f }; }; auto full = [&] (double at) { return voiced (h.at (b, at / 4.0)); };
        switch (g.chords)
        {
            case 1: for (auto& q : h.bar (b)) put (q.at * 4, q.len * 4, voiced (q.c), 80); break; case 2: for (int s = 0; s < 16; s += 2) put (s, 2, power (s, true)); break; case 3: for (int s = 0; s < 16; s += 4) { put (s, 2, power (s, true)); put (s + 2, 1, power (s, true)); put (s + 3, 1, power (s, true)); } break; case 4: for (int s = 0; s < 16; ++s) put (s, 1, power (s, false), s % 4 == 0 ? 100 : 82); break; case 5: for (int s = 2; s < 16; s += 4) put (s, 2, full (s)); break;
            case 6: { const int o[] { 0, 1, 2, 3, 2, 1, 2, 1 }; for (int k = 0; k < 8; ++k) { const auto v = full (k * 2); put (k * 2, 2, { o[k] < (int) v.size() ? v[(size_t) o[k]] : v[0] + 12 }, 84); } break; }
            case 8: for (int s : b % 2 == 0 ? std::vector<int> { 0, 6 } : std::vector<int> { 2, 8 }) // jazz guitar: the root on a low string, the third and the seventh in the middle
            {
                const auto& c = h.at (b, s / 4.0); const int root = above (c.root, 40); int third = 0, seventh = 0; for (int x : c.iv) { if (x >= 2 && x <= 5 && third == 0) third = x; if (x >= 9 && x <= 11) seventh = x; } std::vector<int> v { root }; if (seventh > 0) v.push_back (above (c.root + seventh, 50)); if (third > 0) v.push_back (above (c.root + third, 52)); if (seventh == 0) v.push_back (above (c.root + c.fifth(), 50)); for (int x : c.iv) if (x > 12) { v.push_back (above (c.root + x, 57)); break; } std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end()); put (s, s % 4 == 0 ? 3 : 2, v, s == 0 ? 92 : 82);
            } break;
            case 9: { const int turn = (b % 2) * 2; for (int k = 0; k < 5; ++k) { const int s = (k * 16 / 5 + turn) % 16; put (s, 1.5, full (s), k == 0 ? 100 : 84); } break; } // five stabs over sixteen
            case 10: for (auto& q : h.bar (b)) { const auto& c = q.c; const int root = above (c.root, 40); std::vector<int> wide { root, root + c.fifth(), root + 12 + (c.iv.size() > 1 ? c.iv[1] : 4) }; if (c.iv.size() > 3) wide.push_back (root + 12 + c.iv[3] % 12); wide.push_back (root + 24); const int n = (int) std::lround (q.len * 2); for (int k = 0; k < n; ++k) { const int m = (int) wide.size(), z = k % (2 * m - 2); put (q.at * 4 + k * 2, std::min (6.0, (q.len * 2 - k) * 2), { wide[(size_t) (z < m ? z : 2 * m - 2 - z)] }, 80); } } break; // spread over two octaves, left to ring
            default: { double last = -1; for (double x : kicks) if (x >= b * 4 && x < b * 4 + 4 && x - last > 0.2) { for (int n : power ((x - b * 4) * 4, false)) r.chords.notes.push_back ({ x, 0.22, n, loud (98) }); last = x; } }
        }
    }
    const double end = B * 4.0; auto pitch = [&] (double t, int deg) { const auto& c = h.at ((int) (t / 4 + 1.0e-6), std::fmod (t + 1.0e-6, 4)); return above (h.key, 60) + h.tone (c, deg) - h.key; }; auto home = [&] (double t) { return h.degree (h.at ((int) (t / 4 + 1.0e-6), std::fmod (t + 1.0e-6, 4))); };
    auto inChord = [&] (double t, int deg) { return h.at ((int) (t / 4 + 1.0e-6), std::fmod (t + 1.0e-6, 4)).has (pitch (t, deg)); }; auto settle = [&] (double t, int deg) { for (int k = 0; k < 4; ++k) for (int x : { deg + k, deg - k }) if (inChord (t, x)) return x; return deg; }; // the nearest note of the chord
    struct M { double at, len; int deg; }; auto say = [&] (const M& m, double v = 90, int down = 0) { if (m.at < end - 0.01) r.melody.notes.push_back ({ m.at, std::min (m.len, end - m.at) * 0.92, pitch (m.at, m.deg - down), loud (v) }); };
    if (g.melody >= 1 && g.melody <= 3)
    {
        auto cell = std::vector<int> ((size_t) (3 + band.below (5))); for (auto& x : cell) x = band.below (7); double t = 0; int i = 0, now = 4; const std::vector<double> lens = g.melody == 1 ? std::vector<double> { .5, .5, 1, 1, 1.5, 2 } : g.melody == 2 ? std::vector<double> { .25, .5, .5, .75, 1, 1.5 } : std::vector<double> { .25 };
        while (t < end - 0.01)
        {
            const int c = home (t); double len = std::min (band.pick (lens), end - t); int deg; const bool strong = std::fmod (t, 1) < 0.01;
            if (g.melody == 1) { if (strong) { const int k[] { c, c + 2, c + 4, c + 7, c - 3 }; deg = k[0]; for (int x : k) if (std::abs (x - now) < std::abs (deg - now) || (std::abs (x - now) == std::abs (deg - now) && band.coin (.5))) deg = x; if (deg == now && band.coin (.6)) deg = now + (now > c + 4 ? -2 : 2); } else deg = now + (band.coin (.8) ? (band.coin (.5) ? 1 : -1) : (band.coin (.5) ? 2 : -2)); deg = std::clamp (deg, -2, 11); now = deg; if (band.coin (0.12)) { t += len; continue; } }
            else if (g.melody == 2) { deg = cell[(size_t) i % cell.size()] + 7 * band.pick (std::vector<int> { 0, 0, 1, 1, 2 }); if (band.coin (.1)) cell[(size_t) band.below ((int) cell.size())] = band.below (7); ++i; if (! band.coin (.72)) { t += len; continue; } }
            else { const int o[] { 0, 2, 4, 7, 4, 2, 9, 7 }; deg = c + o[(i + (int) (cell[0] > 3)) % 8]; ++i; }
            r.melody.notes.push_back ({ t, len * (g.melody == 3 ? 0.6 : 0.92), pitch (t, deg), loud (strong ? 100 : 86) }); t += len;
        }
    }
    else if (g.melody >= 4 && g.melody <= 6)
    {
        // A theme of a bar or two: a rhythm, and a line that rises to one highest note and comes down. Then what composers do with one.
        const double L = band.coin (.6) ? 8 : 4; std::vector<M> theme; { static const std::vector<std::vector<double>> beats { { 1 }, { .5, .5 }, { .75, .25 }, { .25, .25, .5 }, { 1.5, .5 }, { 2 }, { .5, 1, .5 }, { 1.0 / 3, 1.0 / 3, 1.0 / 3 } }; std::vector<double> rhythm; double t = 0; const auto favourite = band.pick (beats); while (t < L - 1.01) { auto k = band.coin (.45) ? favourite : band.pick (beats); double sum = std::accumulate (k.begin(), k.end(), 0.0); if (t + sum > L - 1 + .01) { k = { std::min (1.0, L - 1 - t) }; sum = k[0]; } rhythm.insert (rhythm.end(), k.begin(), k.end()); t += sum; }
            const int n = (int) rhythm.size(), top = std::clamp ((int) (n * band.range (.4, .75)), 1, std::max (1, n - 1)), high = 4 + band.below (4); int deg = band.pick (std::vector<int> { 0, 0, 2, 4 }); t = 0; for (int i = 0; i < n; ++i) { theme.push_back ({ t, rhythm[(size_t) i], deg }); t += rhythm[(size_t) i]; if (i + 1 == top) deg = high; else if (i < top) deg += band.pick (std::vector<int> { 1, 1, 2, -1, high > deg + 3 ? 2 : 1 }); else deg += band.pick (std::vector<int> { -1, -1, -2, 1, -1 }); deg = std::clamp (deg, -3, high); } }
        auto play = [&] (double at, std::vector<M> m, int shift, bool closes, double v) { for (size_t i = 0; i < m.size(); ++i) { auto x = m[i]; const bool last = i + 1 == m.size(); x.at += at; if (x.at >= end - .01) return; x.deg += shift; while (x.deg > 11) x.deg -= 7; const bool strong = std::fmod (x.at + .001, 1) < .01; if (last && closes) { x.deg = settle (x.at, home (x.at) + 7 * (int) std::lround ((x.deg - home (x.at)) / 7.0)); x.len += .75; } else if (strong && x.len >= .5) x.deg = settle (x.at, x.deg); say (x, v + (strong ? 6 : 0)); } };
        auto turned = [&] (std::vector<M> m) { const int k = m[0].deg; for (auto& x : m) x.deg = 2 * k - x.deg + 4; return m; }; auto backwards = [&] (std::vector<M> m) { std::vector<int> q; for (auto& x : m) q.push_back (x.deg); std::reverse (q.begin(), q.end()); for (size_t i = 0; i < m.size(); ++i) m[i].deg = q[i]; return m; }; auto part = [&] (const std::vector<M>& m) { std::vector<M> o; const double half = L / 2; for (int k = 0; k < 2; ++k) for (auto& x : m) if (x.at < half - .01) o.push_back ({ x.at + k * half, std::min (x.len, half - x.at), x.deg + k * 2 }); return o; }; auto decorated = [&] (const std::vector<M>& m) { std::vector<M> o; for (auto& x : m) if (x.len >= .99 && band.coin (.6)) { o.push_back ({ x.at, x.len / 2, x.deg }); o.push_back ({ x.at + x.len / 2, x.len / 2, x.deg + (band.coin (.5) ? 1 : -1) }); } else o.push_back (x); return o; };
        int k = 0; for (double at = 0; at < end - .01; at += L, ++k)
        {
            const bool finish = at + L >= end - .01; if (g.melody == 5) { auto m = theme; if (k % 2 == 1) { m.back().deg = 0; if (k % 4 == 3) m = decorated (m); } else { m.back().deg = band.coin (.5) ? 1 : 4; } if (k % 2 == 0) { for (size_t i = 0; i < m.size(); ++i) { auto x = m[i]; x.at += at; if (i + 1 < m.size() && std::fmod (x.at + .001, 1) < .01) x.deg = settle (x.at, x.deg); say (x, 92); } } else play (at, m, 0, true, 88); continue; } // asks, and stops on a note that wants to go on; answers, and comes home
            switch (k % 8) { case 0: play (at, theme, 0, false, 92); break; case 1: play (at, theme, band.pick (std::vector<int> { 1, 2, -1 }), finish, 90); break; case 2: play (at, part (theme), 2, false, 94); break; case 3: play (at, theme, 0, true, 90); break; case 4: play (at, turned (theme), 0, false, 88); break; case 5: play (at, backwards (theme), 1, false, 88); break; case 6: play (at, part (turned (theme)), 3, false, 98); break; default: play (at, decorated (theme), 0, true, 96); }
        }
        if (g.melody == 6) // a second voice under it, slower, that goes the other way and meets it in thirds and sixths
        {
            const auto upper = r.melody.notes; int now = -5, was = 0; for (double t = 0; t < end - .01; t += 2) { int over = -1; for (auto& n : upper) if (n.at <= t + .01 && n.at + n.len + .3 > t) over = n.note; if (over < 0) for (auto& n : upper) if (n.at > t && n.at < t + 2) { over = n.note; break; } int best = now; double cost = 1.0e9; for (int q = now - 3; q <= now + 3; ++q) { if (q < -10 || q > 0) continue; const int note = pitch (t, q); if (over >= 0 && note >= over - 2) continue; double x = std::abs (q - now) * .6 + band.unit() * .4; if (! inChord (t, q)) x += 3; if (over >= 0) { const int i = (over - note) % 12; x += i == 3 || i == 4 || i == 8 || i == 9 ? 0 : i == 7 || i == 0 ? 1.5 : 4; if ((over - was) * (q - now) > 0) x += .8; } if (q == now) x += .7; if (x < cost) { cost = x; best = q; } } now = best; was = over; say ({ t, 2, now }, 76); }
            std::stable_sort (r.melody.notes.begin(), r.melody.notes.end(), [] (auto& a, auto& b) { return a.at < b.at; });
        }
    }
    else if (g.melody >= 7) // chains that learn from a line: which step and which length tend to follow the two before
    {
        std::vector<std::pair<int, int>> q; if (line != nullptr && line->notes.size() >= 4) { auto degOf = [&] (int note) { const int x = note - h.key, o = (int) std::floor (x / 12.0), pc = x - o * 12; int best = 0; for (int i = 0; i < 7; ++i) if (std::abs (h.sc[(size_t) i] - pc) < std::abs (h.sc[(size_t) best] - pc)) best = i; return o * 7 + best; }; const auto& n = line->notes; for (size_t i = 0; i + 1 < n.size(); ++i) q.push_back ({ std::clamp (degOf (n[i + 1].note) - degOf (n[i].note), -9, 9), std::clamp ((int) std::lround ((n[i + 1].at - n[i].at) * 12), 1, 96) }); } else q = { { 1, 6 }, { 1, 6 }, { 2, 12 }, { -1, 6 }, { -1, 6 }, { -2, 12 }, { 4, 6 }, { -1, 6 }, { -1, 12 } };
        std::map<std::vector<std::pair<int, int>>, std::vector<std::pair<int, int>>> after; const int n = (int) q.size(); for (int i = 0; i < n; ++i) { const auto a1 = q[(size_t) ((i + n - 1) % n)], a2 = q[(size_t) ((i + n - 2) % n)]; after[{ a2, a1 }].push_back (q[(size_t) i]); after[{ a1 }].push_back (q[(size_t) i]); }
        const int first = band.below (n); auto a2 = q[(size_t) first], a1 = q[(size_t) ((first + 1) % n)]; double t = 0; int deg = band.pick (std::vector<int> { 0, 2, 4 }); while (t < end - .01) { const auto two = after.find ({ a2, a1 }), one = after.find ({ a1 }); auto x = two != after.end() && ! band.coin (.15 + g.wild * .5) ? band.pick (two->second) : one != after.end() ? band.pick (one->second) : q[(size_t) band.below (n)]; const double len = std::min (x.second / 12.0, end - t); const bool strong = std::fmod (t + .001, 1) < .01; if (strong && len >= .5) deg = settle (t, deg); say ({ t, std::min (len, 2.0), deg }, strong ? 98 : 86); int step = x.first; if (deg + step > 10 || deg + step < -4) step = -step; deg = std::clamp (deg + step, -4, 10); t += x.second / 12.0; a2 = a1; a1 = x; }
    }
    StringArray q; for (int b = 0; b < std::min (B, (int) h.bars.size()); ++b) { StringArray w; for (auto& x : h.bar (b)) w.add (x.c.name); q.add (w.joinIntoString (" ")); } r.about = q.joinIntoString (h.bars.size() > 1 && std::any_of (h.bars.begin(), h.bars.end(), [] (auto& b) { return b.size() > 1; }) ? " | " : "  "); for (auto* p : { &r.drums, &r.bass, &r.chords, &r.melody }) fit (*p, g.meter, B); return r;
}
GenResult generate (const GenSettings& g, const std::vector<Groove>* mine, const MidiPart* line)
{
    const double all = std::clamp (g.bars, 1, 256) * 4.0; int count = 0; for (double t = 0; t < all - 0.001; ++count) t += meterLen (g.meter, count) / 4.0; auto r = makeBars (g, count, mine, line);
    if (g.meter > 0) for (auto* p : { &r.drums, &r.bass, &r.chords, &r.melody }) { std::erase_if (p->notes, [all] (auto& n) { return n.at >= all - 0.001; }); for (auto& n : p->notes) n.len = std::min (n.len, all - n.at); } return r;
}
String chordsWrong (const String& t) { Chord c; for (auto& w : StringArray::fromTokens (t, " ,;|\t\n", {})) if (w.isNotEmpty() && w != "%" && ! readChord (w, c)) return w; return {}; }
MidiPart lineIn (const Song& s, int track, const std::vector<int>& patterns)
{
    MidiPart p; double start = 0; for (int pi : patterns) { if (pi < 0 || pi >= (int) s.patterns.size()) continue; const auto& q = *s.patterns[(size_t) pi]; const auto& t = q.tracks[(size_t) track]; for (int l = 0; l < q.lines; ++l) { int top = -1; bool ends = false; for (int c = 0; c < kCols; ++c) { const int n = t.cell (l, c).note; top = std::max (top, n); ends |= n == kOff; } const double at = start + (double) l / s.lpb; if ((top >= 0 || ends) && ! p.notes.empty() && p.notes.back().len <= 0) p.notes.back().len = at - p.notes.back().at; if (top >= 0) p.notes.push_back ({ at, 0, top, 100 }); } start += (double) q.lines / s.lpb; }
    if (! p.notes.empty() && p.notes.back().len <= 0) p.notes.back().len = std::max (0.25, start - p.notes.back().at); return p;
}

// ---------------------------------------------------------------- names for the window
StringArray genDrumNames() { return { "Prog breakcore", "Learned grooves", "Chopped breakbeat", "Nu metal", "Euclid, changing", "Broken machine" }; }
StringArray genStyles (int k) { StringArray n; if (k == genBreakcore) for (auto& b : breaks()) n.add (b.name); else if (k == genLearned) for (auto& s : kStyles) { n.add (s + ", calm"); n.add (s + ", full on"); } else if (k == genNuMetal) return kNu; else if (k == genEuclid) return { "Three voices", "Five voices", "Five, denser" }; else if (k == genMachine) return { "Any length", "Cell of 5", "Cell of 7", "Cell of 9", "Cell of 11", "Cell of 13", "Cell of 16" }; else n.add ("Breakbeat"); return n; }
StringArray genHats() { StringArray n { "What suits it" }; for (auto& h : hats()) n.add (h.name); return n; }
StringArray genFills() { return { "No fill", "Any fill", "Snare roll", "Toms", "Groups of three", "Double kick", "Gentle" }; }
StringArray genScales() { StringArray n; for (auto& s : scaleList()) n.add (s.first); return n; }
const std::vector<int>& genScale (int k) { return scaleList()[(size_t) std::clamp (k, 0, (int) scaleList().size() - 1)].second; }
StringArray genBasses() { return { "Nothing", "With the kick", "One long note", "Quarters", "Eighths", "Octaves", "Gallop", "Off the beat", "Root and fifth", "Walking" }; }
StringArray genChordParts() { return { "Nothing", "Held chords", "Power chords, eighths", "Power chords, gallop", "Chugging sixteenths", "Off the beat", "Arpeggio", "Chugs with the kick", "Jazz guitar, shells", "Stabs, five over sixteen", "Wide arpeggio, left to ring" }; }
StringArray genMelodies() { return { "Nothing", "A line that follows the chords", "A motif that wanders", "Running sixteenths", "A theme, developed", "Question and answer", "A theme with a second voice", "Like a line of mine" }; }
StringArray genMoves() { return { "Chords that lead on", "Four that go round", "Down in fifths", "Jazz: two, five, one", "Twelve-bar blues", "Borrowed from the other mode", "Thirds apart, as in films", "Over one bass note" }; }
StringArray genColours() { return { "Plain", "Sevenths", "Ninths", "Suspended", "Added ninths", "Mixed" }; }
StringArray genMeters() { StringArray n; for (auto& m : meters()) n.add (m.first); return n; }
bool genUses (int k, const String& w)
{
    static const std::map<String, StringArray> m { { "0", { "busy", "chop", "rolls", "kicks", "toms", "cymbals", "gaps", "change", "hats", "feel", "fill" } }, { "1", { "busy", "wild", "change", "rolls", "toms", "cymbals", "gaps", "hats", "fill" } }, { "2", { "busy", "chop", "fill" } }, { "3", { "busy", "kicks", "gaps", "fill" } }, { "4", { "busy", "change", "gaps", "fill" } }, { "5", { "busy", "wild", "change", "rolls" } } }; return w == "squash" || w == "human" || w == "loud" || m.at (String (k)).contains (w);
}
int roleOfNote (int n) { switch (n) { case 35: case 36: return 0; case 38: case 40: return 1; case 42: case 78: return 2; case 44: case 73: return 5; case 46: case 80: return 3; case 51: case 53: case 59: return 4; case 37: case 39: return 6; default: return -1; } }
std::vector<Groove> groovesIn (const Song& s, int track, const std::vector<int>& patterns)
{
    std::vector<Groove> out; const double per = s.lpb / 4.0; for (int pi : patterns)
    {
        if (pi < 0 || pi >= (int) s.patterns.size()) continue; const auto& p = *s.patterns[(size_t) pi]; const auto& t = p.tracks[(size_t) track]; const int bars = std::max (1, (int) std::ceil (p.lines / (per * 16) - 0.01)); Groove g; g.name = "Yours"; bool any = false;
        for (int b = 0; b < bars; ++b) { std::array<String, 3> x; for (auto& q : x) q = String::repeatedString (".", 16); auto set = [&] (int lane, int step, char c) { x[(size_t) lane] = x[(size_t) lane].substring (0, step) + String::charToString ((juce::juce_wchar) c) + x[(size_t) lane].substring (step + 1); any = true; }; for (int l = (int) (b * 16 * per); l < std::min (p.lines, (int) ((b + 1) * 16 * per)); ++l) for (int c = 0; c < kCols; ++c) { const auto& e = t.cell (l, c); if (e.note < 0) continue; int note = e.note; if (e.inst >= 0 && e.inst < (int) s.instruments.size() && s.instruments[(size_t) e.inst] && s.instruments[(size_t) e.inst]->rack) { const auto& rk = *s.instruments[(size_t) e.inst]->rack; for (int gm : { 36, 38, 42, 46, 51, 44, 37 }) if (const int k = drumPad (rk, gm); k >= 0 && rk.notes[(size_t) k] == e.note) { note = gm; break; } } const int st = std::min (15, (int) std::floor ((l + e.delay / 256.0) / per - b * 16 + 0.5)); if (st < 0) continue; const int v = e.vol < 0 ? 127 : e.vol; switch (roleOfNote (note)) { case 0: set (2, st, 'x'); break; case 1: set (1, st, v < 60 ? 'g' : 'x'); break; case 6: set (1, st, 'r'); break; case 2: set (0, st, 'x'); break; case 3: set (0, st, 'o'); break; case 4: set (0, st, 'r'); break; case 5: set (0, st, 'p'); break; default: break; } } g.bars.push_back (x); }
        if (any) out.push_back (g);
    }
    return out;
}

// ---------------------------------------------------------------- a whole song
const MidiPart& genPart (const GenResult& r, int k) { return k == 0 ? r.drums : k == 1 ? r.bass : k == 2 ? r.chords : r.melody; }
StringArray genForms() { return { "Verse and chorus", "Breakcore build", "Nu metal", "Rondo", "Short" }; }
std::vector<GenSection> genForm (int k)
{
    switch (k) { case 1: return { { "Intro", 8 }, { "Verse", 16 }, { "Chorus", 16 }, { "Verse", 16 }, { "Breakdown", 8 }, { "Peak", 16 }, { "Outro", 8 } }; case 2: return { { "Intro", 4 }, { "Verse", 8 }, { "Pre-chorus", 4 }, { "Chorus", 8 }, { "Verse", 8 }, { "Pre-chorus", 4 }, { "Chorus", 8 }, { "Breakdown", 8 }, { "Peak", 8 } }; case 3: return { { "Verse", 8 }, { "Chorus", 8 }, { "Verse", 8 }, { "Bridge", 8 }, { "Verse", 8 } }; case 4: return { { "Intro", 4 }, { "Verse", 8 }, { "Chorus", 8 }, { "Outro", 4 } }; default: return { { "Intro", 4 }, { "Verse", 8 }, { "Chorus", 8 }, { "Verse", 8 }, { "Chorus", 8 }, { "Bridge", 8 }, { "Chorus", 8 }, { "Outro", 4 } }; }
}
static GenSettings toned (GenSettings g, const String& part) // how each part differs from what the window says
{
    auto more = [] (float& x, float k, float plus) { x = juce::jlimit (0.0f, 1.0f, x * k + plus); }; int seed = 0; for (int i = 0; i < part.length(); ++i) seed = seed * 31 + (int) part[i]; g.dice = g.dice * 7919u + (juce::uint32) seed; const bool full = part == "Chorus" || part == "Peak";
    if (part == "Intro" || part == "Outro") { more (g.busy, .3f, 0); more (g.chop, .2f, 0); more (g.rolls, .3f, 0); g.kicks = 0; g.loud *= .8f; g.melody = 0; g.crash = part == "Outro"; } else if (part == "Verse") { more (g.busy, .8f, 0); more (g.chop, .5f, 0); g.crash = false; g.loud *= .93f; } else if (part == "Pre-chorus") more (g.rolls, 1, .15f); else if (full) { more (g.busy, 1.3f, .15f); more (g.cymbals, 1.3f, .1f); more (g.kicks, 1.2f, part == "Peak" ? .3f : .05f); more (g.chop, part == "Peak" ? 1.8f : 1.1f, part == "Peak" ? .2f : 0); g.loud = std::min (1.0f, g.loud * 1.06f); } else if (part == "Breakdown") { more (g.gaps, 1, .15f); g.feel = 1; g.melody = 0; more (g.busy, .5f, 0); } else if (part == "Bridge") { more (g.toms, 1, .2f); g.loud *= .85f; }
    if (g.drums == genBreakcore && g.hats == 0) { if (part == "Intro") g.hats = 2; if (part == "Bridge") g.hats = 7; if (full && hatFor (g.style) < 8) g.hats = 5; } if (g.drums == genLearned) g.style = g.style / 2 * 2 + (full ? 1 : 0); if (g.drums == genNuMetal) g.style = part == "Intro" ? 5 : part == "Pre-chorus" ? 1 : part == "Chorus" ? 2 : part == "Breakdown" ? 3 : part == "Peak" || part == "Outro" ? 4 : part == "Bridge" ? 3 : 0;
    if (g.chords > 0 && full && g.chords == 1) g.chords = 3; if (part == "Breakdown" && g.chords > 0 && g.chords <= 7) g.chords = 7; return g;
}
int writeSong (Song& s, const GenSettings& in, const GenTargets& to, const std::vector<GenSection>& form, const std::vector<Groove>* mine, const MidiPart* line)
{
    int six = 0; for (int b = 0; b < 4; ++b) six += meterLen (in.meter, b); const double all = six / 4.0, tail = all - meterLen (in.meter, 3) / 4.0; const int start = (int) s.order.size(), lines = juce::roundToInt (all * s.lpb); if (lines < 1 || lines > 512) return -1; std::map<String, std::array<int, 2>> made; // its four bars, and the same with the ending
    for (auto& sec : form)
    {
        auto& two = made.try_emplace (sec.name, std::array { -1, -1 }).first->second; const int blocks = std::max (1, sec.bars / 4); auto pattern = [&] (bool ending)
        {
            auto& k = two[ending ? 1 : 0]; if (k >= 0) return k; auto g = toned (in, sec.name); g.bars = 4; const int fill = std::max (1, in.fill); g.fill = 0; auto r = makeBars (g, 4, mine, line); auto p = std::make_shared<Pattern> (lines);
            if (ending) { auto e = g; e.fill = fill; e.drums = g.drums; auto x = makeBars (e, 4, mine, line); std::erase_if (r.drums.notes, [tail] (auto& n) { return n.at >= tail - 0.001; }); for (auto& n : x.drums.notes) if (n.at >= tail - 0.001) r.drums.notes.push_back (n); std::stable_sort (r.drums.notes.begin(), r.drums.notes.end(), [] (auto& a, auto& b) { return a.at < b.at; }); }
            s.patterns.push_back (p); k = (int) s.patterns.size() - 1; auto trial = s; trial.order = { k }; for (int q = 0; q < 4; ++q) if (to.part (q) >= 0) { auto part = genPart (r, q); std::erase_if (part.notes, [all] (auto& n) { return n.at >= all - 0.001; }); placeMidi (trial, part, to.part (q), k, to.voice[q]); } s.patterns[(size_t) k] = trial.patterns[(size_t) k]; for (int q = 0; q < 4; ++q) if (to.part (q) >= 0) s.tracks[(size_t) to.part (q)].cols = std::max (s.tracks[(size_t) to.part (q)].cols, trial.tracks[(size_t) to.part (q)].cols); return k;
        };
        for (int b = 0; b < blocks; ++b) s.order.push_back (pattern (b == blocks - 1));
    }
    return start;
}
}
