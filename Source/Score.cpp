#include "Score.h"
#include <map>
#include <set>
namespace tl
{
using juce::String; using juce::StringArray;
constexpr int Q = Score::kQ;

const StringArray& partNames() { static const StringArray n { "Work it out", "Treble clef", "Bass clef", "Piano, two staves", "Guitar: notes and tab", "Guitar: notes only", "Guitar: tab only", "Bass guitar: notes and tab", "Drums", "Viola (alto clef)", "In Bb: trumpet, clarinet, soprano sax", "In Bb: tenor sax", "In Eb: alto sax", "In F: horn", "Leave out" }; return n; }
const std::vector<Tuning>& tunings (bool bass)
{
    static const std::vector<Tuning> g { { "Standard", { 40, 45, 50, 55, 59, 64 } }, { "Drop D", { 38, 45, 50, 55, 59, 64 } }, { "Half step down (Eb)", { 39, 44, 49, 54, 58, 63 } }, { "Whole step down (D)", { 38, 43, 48, 53, 57, 62 } }, { "Drop C", { 36, 43, 48, 53, 57, 62 } }, { "Open G", { 38, 43, 50, 55, 59, 62 } }, { "DADGAD", { 38, 45, 50, 55, 57, 62 } }, { "Open D", { 38, 45, 50, 54, 57, 62 } }, { "7 strings", { 35, 40, 45, 50, 55, 59, 64 } }, { "8 strings", { 30, 35, 40, 45, 50, 55, 59, 64 } } },
                                     b { { "4 strings", { 28, 33, 38, 43 } }, { "Drop D", { 26, 33, 38, 43 } }, { "5 strings", { 23, 28, 33, 38, 43 } }, { "6 strings", { 23, 28, 33, 38, 43, 48 } }, { "Half step down", { 27, 32, 37, 42 } } };
    return bass ? b : g;
}
std::vector<int> readTuning (const String& s)
{
    std::vector<int> v; static const int pc[] = { 9, 11, 0, 2, 4, 5, 7 }; for (auto w : StringArray::fromTokens (s, " ,", "")) { w = w.trim(); if (w.isEmpty()) continue; const auto c = juce::CharacterFunctions::toUpperCase (w[0]); if (c < 'A' || c > 'G') return {}; int n = pc[c - 'A'], k = 1; if (w[1] == '#') { ++n; ++k; } else if (w[1] == 'b') { --n; ++k; } const auto o = w.substring (k); if (! o.containsOnly ("0123456789") || o.isEmpty()) return {}; v.push_back (n + 12 * (o.getIntValue() + 1)); }
    return v.size() >= 3 && v.size() <= 12 ? v : std::vector<int>();
}

// ---------------------------------------------------------------- drums
const std::vector<DrumKind>& drumKinds()
{
    static const std::vector<DrumKind> d { { "Kick", "bd", 'F', 4, "normal", true, 36 }, { "Snare", "sn", 'C', 5, "normal", false, 38 }, { "Rim", "ss", 'C', 5, "x", false, 37 }, { "Clap", "hc", 'C', 5, "diamond", false, 39 }, { "Closed hat", "hh", 'G', 5, "x", false, 42 }, { "Open hat", "hho", 'G', 5, "circle-x", false, 46 }, { "Pedal hat", "hhp", 'D', 4, "x", true, 44 },
        { "Crash", "cymc", 'A', 5, "x", false, 49 }, { "Ride", "cymr", 'F', 5, "x", false, 51 }, { "China", "cymch", 'B', 5, "x", false, 52 }, { "Splash", "cyms", 'B', 5, "diamond", false, 55 }, { "High tom", "tomh", 'E', 5, "normal", false, 50 }, { "Mid tom", "tomml", 'D', 5, "normal", false, 47 }, { "Low tom", "tomfh", 'A', 4, "normal", false, 43 }, { "Cowbell", "cb", 'E', 5, "triangle", false, 56 }, { "Tambourine", "tamb", 'B', 4, "x", false, 54 }, { "Shaker", "mar", 'B', 4, "diamond", false, 70 } }; return d;
}
int drumNamed (const String& s)
{
    const auto n = " " + s.toLowerCase() + " "; auto has = [&] (std::initializer_list<const char*> ws) { for (auto* w : ws) if (n.contains (w)) return true; return false; }; const bool hat = has ({ "hat", " hh", "hihat", "hi-hat" });
    if (hat && has ({ "open", " oh", "hho" })) return 5; if (hat && has ({ "pedal", "foot" })) return 6; if (hat || has ({ " ch " })) return 4; if (has ({ "kick", "bass drum", " bd", "bassdrum" })) return 0; if (has ({ "rim", "side stick", "sidestick" })) return 2; if (has ({ "snare", " sd", " sn " })) return 1; if (has ({ "clap" })) return 3;
    if (has ({ "crash" })) return 7; if (has ({ "ride" })) return 8; if (has ({ "china" })) return 9; if (has ({ "splash" })) return 10; if (has ({ "tom" })) return has ({ "high", "hi ", " 1" }) ? 11 : has ({ "low", "floor", " 3" }) ? 13 : 12; if (has ({ "cowbell" })) return 14; if (has ({ "tamb" })) return 15; if (has ({ "shaker", "maraca" })) return 16; if (has ({ "cymbal" })) return 7; return -1;
}
int drumOfNote (int n) { const auto& k = drumKinds(); for (size_t q = 0; q < k.size(); ++q) if (k[q].gm == n) return (int) q; static const std::map<int, int> more { { 35, 0 }, { 40, 1 }, { 41, 13 }, { 43, 13 }, { 45, 13 }, { 48, 11 }, { 53, 8 }, { 57, 7 }, { 59, 8 }, { 70, 16 }, { 82, 16 } }; const auto m = more.find (n); return m == more.end() ? -1 : m->second; }
int drumFor (const Song& s, const Played& n, const String& trackName)
{
    const auto* i = n.inst >= 0 && n.inst < (int) s.instruments.size() ? s.instruments[(size_t) n.inst].get() : nullptr;
    if (i && i->rack) { if (const int p = i->rack->padFor (n.note); p >= 0) { const auto& x = i->rack->pads[(size_t) p]; if (const int d = drumNamed (x.name.isNotEmpty() ? x.name : x.sample ? x.sample->name : String()); d >= 0) return d; static const int usual[] = { 0, 1, 3, 2, 4, 6, 5, 16, 13, 12, 11, 14, 7, 8, 0, 9 }; return usual[p % 16]; } }
    else { if (i) if (const int d = drumNamed (i->name); d >= 0) return d; if (const int d = drumNamed (trackName); d >= 0) return d; }
    const auto& k = drumKinds(); for (size_t q = 0; q < k.size(); ++q) if (k[q].gm == n.note) return (int) q; static const std::map<int, int> more { { 35, 0 }, { 40, 1 }, { 41, 13 }, { 45, 13 }, { 48, 11 }, { 53, 8 }, { 57, 7 }, { 59, 8 } }; const auto m = more.find (n.note); return m == more.end() ? 1 : m->second;
}
static bool isDrumTrack (const Song& s, int t, const std::vector<Played>& ns)
{
    int racks = 0, named = 0; for (auto& n : ns) if (n.inst >= 0 && n.inst < (int) s.instruments.size() && s.instruments[(size_t) n.inst]) { racks += s.instruments[(size_t) n.inst]->rack != nullptr; named += drumNamed (s.instruments[(size_t) n.inst]->name) >= 0; }
    const auto name = s.tracks[(size_t) t].name.toLowerCase(); if (ns.empty()) return false; return racks * 2 > (int) ns.size() || named * 2 > (int) ns.size() || name.contains ("drum") || name.contains ("perc") || drumNamed (name) >= 0;
}
int partFor (const Song& s, int t)
{
    const auto& tr = s.tracks[(size_t) t]; if (tr.part.as != partAuto) return tr.part.as; const auto ns = playedNotes (s, t); if (isDrumTrack (s, t, ns)) return partDrums; String n = " " + tr.name.toLowerCase(); std::vector<int> ps; bool piano = false;
    for (auto& x : ns) { ps.push_back (x.note); if (x.inst >= 0 && x.inst < (int) s.instruments.size() && s.instruments[(size_t) x.inst]) { piano |= s.instruments[(size_t) x.inst]->piano; if (ps.size() == 1) n << " " << s.instruments[(size_t) x.inst]->name.toLowerCase(); } } if (ps.empty()) return partTreble; std::sort (ps.begin(), ps.end()); const int mid = ps[ps.size() / 2], lo = ps[ps.size() / 10], hi = ps[ps.size() * 9 / 10];
    const bool gtr = n.contains ("guitar") || n.contains ("gtr"); if (gtr && n.contains ("bass")) return partBassGuitar; if (gtr) return partGuitar; if (piano || n.contains ("piano") || n.contains (" keys") || (lo < 53 && hi > 67)) return partPiano; return mid >= 58 ? partTreble : partBass;
}

// ---------------------------------------------------------------- key and spelling
static void findKey (const std::vector<Played>& ns, int& key, bool& minor)
{
    static const double maj[] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 }, mnr[] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 }; std::array<double, 12> w {}; for (auto& n : ns) w[(size_t) (n.note % 12)] += std::min (4.0, n.end - n.at) + 0.1;
    double sum = 0; for (double x : w) sum += x; if (sum <= 0) { key = 0; minor = false; return; } double best = -2; for (int m = 0; m < 2; ++m) for (int k = 0; k < 12; ++k) { const double* p = m ? mnr : maj; double pm = 0; for (int i = 0; i < 12; ++i) pm += p[i] / 12; double a = 0, b = 0, c = 0; for (int i = 0; i < 12; ++i) { const double x = w[(size_t) ((k + i) % 12)] - sum / 12, y = p[i] - pm; a += x * y; b += x * x; c += y * y; } const double r = b > 0 ? a / std::sqrt (b * c) : 0; if (r > best + 1e-9) { best = r; int f = ((m ? k + 3 : k) * 7) % 12; if (f > 6) f -= 12; key = f; minor = m; } }
}
// Notes on the line of fifths (F -1, C 0, G 1...), as close to the key as they get.
static void spell (Score::Note& n, int key, bool minor)
{
    static const int majorSet[] = { 0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5 }, minorSet[] = { 0, 7, 2, -3, 4, -1, 6, 1, 8, 3, -2, 5 }; // by semitones above the major tonic of the key; in minor, its raised sixth and seventh
    const int tonic = ((key * 7) % 12 + 12) % 12, up = ((n.midi - tonic) % 12 + 12) % 12, f = key + (minor ? minorSet : majorSet)[up]; const int idx = f + 1, letter = ((idx % 7) + 7) % 7; n.alter = (int) std::floor (idx / 7.0); n.step = "FCGDAEB"[letter]; static const int pcs[] = { 5, 0, 7, 2, 9, 4, 11 }; if (n.alter > 1 || n.alter < -1) { static const char ns[] = "CCDDEFFGGAAB"; static const int as[] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 }; n.step = ns[n.midi % 12]; n.alter = as[n.midi % 12]; n.octave = n.midi / 12 - 1; return; } n.octave = (n.midi - n.alter - pcs[letter]) / 12 - 1;
}

// ---------------------------------------------------------------- rhythm
// For each beat, the coarsest grid that explains where its notes start: straight, triplet, or with enough notes five or seven.
static void chooseGrids (std::vector<Score::Bar::Cell>& cells, const std::vector<double>& on)
{
    static const std::pair<int, double> grids[] = { { 1, 0 }, { 2, 0.5 }, { 4, 1 }, { 3, 1.2 }, { 8, 2.5 }, { 6, 2.4 }, { 5, 4 }, { 7, 5 } }; size_t i = 0;
    for (auto& c : cells)
    {
        const double early = Q / 32.0; while (i < on.size() && on[i] < c.at - early) ++i; std::vector<double> x; for (size_t k = i; k < on.size() && on[k] < c.at + c.len - early; ++k) if (x.empty() || on[k] - x.back() > 1) x.push_back (on[k]); double best = 1e18;
        for (auto [n, pen] : grids) { if (n >= 5 && n != 6 && n != 8 && (int) x.size() < n - 1) continue; if (n % 2 && n > 1 && c.len < Q) continue; if (n == 6 && c.len < Q) continue; const double u = (double) Q / n; double cost = pen; int last = -1; for (double v : x) { const double g = (v - c.at) / u; const int r = std::max (0, juce::roundToInt (g)); cost += std::pow ((g - r) * u / (0.02 * Q), 2); if (r == last) cost += 6; last = r; } if (cost < best - 1e-9) { best = cost; c.sub = n; } }
    }
}
struct Chord { int at, end; std::vector<Score::Note> notes; bool accent = false; };
static const Score::Bar::Cell& cellAt (const std::vector<Score::Bar::Cell>& cs, double t) { size_t a = 0, b = cs.size(); while (b - a > 1) { const auto m = (a + b) / 2; if (cs[m].at <= t) a = m; else b = m; } return cs[a]; }
static int snap (const std::vector<Score::Bar::Cell>& cs, double t, bool ending)
{
    const auto& c = cellAt (cs, t + Q / 32.0); int n = c.sub; if (ending && n == 1) n = 2; const double u = (double) Q / n; const int r = std::max (0, juce::roundToInt ((t - c.at) / u)); return std::min (c.at + c.len, c.at + (int) std::lround (r * u));
}
// Cuts one sound, or a rest, into note values that show where the beats are.
static void write (std::vector<std::array<Score::Voice, 2>>& out, int voice, const Score& s, const std::vector<Score::Bar::Cell>& cells, int from, int to, const Chord* c)
{
    int pos = from; bool first = true; size_t bar = 0; { size_t a = 0, b = s.bars.size(); while (b - a > 1) { const auto m = (a + b) / 2; if (s.bars[m].at <= pos) a = m; else b = m; } bar = a; }
    while (pos < to && bar < s.bars.size())
    {
        const auto& B = s.bars[bar]; if (pos >= B.at + B.len) { ++bar; continue; } const int end = std::min (to, B.at + B.len); const auto& e = cellAt (cells, pos); const int off = pos - e.at, left = end - pos, i = (e.at - B.at) / Q; const bool rest = c == nullptr, tup = (e.sub == 3 || e.sub >= 5) && e.sub != 8 && ! (off == 0 && left >= e.len);
        Score::Event v; v.at = pos - B.at; auto put = [&] (int len, int type, int dots) { v.len = len; v.type = type; v.dots = dots; };
        if (rest && pos == B.at && end == B.at + B.len) { v.whole = true; put (B.len, 0, 0); }
        else if (tup)
        {
            const int u = Q / e.sub, n = std::max (1, (std::min (end, e.at + e.len) - pos + u / 2) / u); v.tupN = e.sub; v.tupM = e.sub == 3 ? 2 : 4; const int t1 = e.sub == 3 ? 3 : 4; if (n >= 4 && t1 == 4) put (4 * u, 2, 0); else if (n == 3 && t1 == 4 && ! rest) put (3 * u, 3, 1); else if (n >= 2) put (2 * u, t1 - 1, 0); else put (u, t1, 0);
            v.tupStart = off == 0; v.tupEnd = off + v.len >= Q;
        }
        else if (! rest && off == 0 && left == Q * 3 / 2 && e.len == Q && i % 2 == 0 && e.at + Q < B.at + B.len && cellAt (cells, e.at + Q).sub <= 2) put (Q * 3 / 2, 2, 1);
        else if (off == 0 && left >= Q && e.len == Q)
        {
            int k = std::min (left / Q, 4); const bool four = B.len == 4 * Q; if (i > 0) k = std::min (k, 2); if (four && i == 2) k = std::min (k, 2); if (four && i == 3) k = 1; if (rest) { if (k == 3) k = 2; if (k == 2 && i % 2 == 1) k = 1; } if (k == 4 && B.len < 4 * Q) k = 3; if (k == 4) put (4 * Q, 0, 0); else if (k == 3) put (3 * Q, 1, 1); else if (k == 2) put (2 * Q, 1, 0); else put (Q, 2, 0);
        }
        else
        {
            const int seg = std::min (end, e.at + e.len) - pos; const auto& nx = cellAt (cells, e.at + e.len); const bool half = i % 2 == 0 || B.len % (2 * Q) != 0;
            if (! rest && off == Q / 2 && left >= Q && left < Q * 3 / 2 && half && e.at + e.len < B.at + B.len && (nx.sub <= 2)) put (Q, 2, 0); // the off-beat quarter everybody knows
            else if (off == 0 && ! rest && seg >= Q * 3 / 4) put (Q * 3 / 4, 3, 1); else if (off == Q / 4 && ! rest && seg >= Q * 3 / 4) put (Q * 3 / 4, 3, 1); else if (off % (Q / 2) == 0 && seg >= Q / 2) put (Q / 2, 3, 0); else if (off == Q / 4 && seg >= Q / 2 && ! rest) put (Q / 2, 3, 0); else if (off % (Q / 4) == 0 && seg >= Q / 4) put (Q / 4, 4, 0); else put (std::min (seg, Q / 8), 5, 0);
        }
        if (c) { v.notes = c->notes; v.accent = c->accent && first; for (auto& n : v.notes) { n.tieIn = ! first; n.tieOut = pos + v.len < to; } if (! v.notes.empty() && v.notes[0].drum >= 0) { if (! first) v.notes.clear(); else for (auto& n : v.notes) n.tieOut = false; } } /* a drum is hit once: what is left over is a rest, not a tie */ out[bar][(size_t) voice].push_back (v); first = false; pos += v.len;
    }
}
static Score::Staff layOut (const Score& s, const std::vector<Score::Bar::Cell>& cells, std::vector<Chord> cs, bool drums, const std::vector<Score::Bar::Cell>* feet = nullptr)
{
    std::array<std::vector<Chord>, 2> v; std::stable_sort (cs.begin(), cs.end(), [] (auto& a, auto& b) { return a.at != b.at ? a.at < b.at : a.end < b.end; }); auto mean = [] (const Chord& c) { double m = 0; for (auto& n : c.notes) m += n.midi; return m / std::max<size_t> (1, c.notes.size()); };
    for (auto& c : cs)
    {
        if (drums) { v[c.notes[0].drum >= 0 && drumKinds()[(size_t) c.notes[0].drum].foot ? 1 : 0].push_back (c); continue; }
        auto free = [&] (int k) { return v[(size_t) k].empty() || v[(size_t) k].back().end <= c.at; }; if (free (0)) { v[0].push_back (c); continue; }
        if (free (1)) { auto& h = v[0].back(); if (mean (c) > mean (h) && (v[1].empty() || v[1].back().end <= h.at)) { v[1].push_back (h); v[0].back() = c; } else v[1].push_back (c); continue; }
        const int k = v[0].back().end <= v[1].back().end ? 0 : 1; auto& h = v[(size_t) k].back(); if (h.at == c.at) { h.notes.insert (h.notes.end(), c.notes.begin(), c.notes.end()); h.end = std::max (h.end, c.end); } else { h.end = c.at; v[(size_t) k].push_back (c); } // no more than two at once: the older one gives way
    }
    Score::Staff f; f.bars.resize (s.bars.size()); const int end = s.bars.empty() ? 0 : s.bars.back().at + s.bars.back().len;
    for (int k = 0; k < 2; ++k) { const auto& grid = k == 1 && feet ? *feet : cells; int at = 0; for (auto& c : v[(size_t) k]) { if (c.at > at) write (f.bars, k, s, grid, at, c.at, nullptr); write (f.bars, k, s, grid, c.at, std::min (end, c.end), &c); at = std::max (at, c.end); } if (at < end) write (f.bars, k, s, grid, at, end, nullptr); }
    for (auto& b : f.bars) { bool any = false; for (auto& e : b[1]) any |= ! e.notes.empty(); if (! any) b[1].clear(); }
    if (drums) for (auto& b : f.bars) { bool any = false; for (auto& e : b[0]) any |= ! e.notes.empty(); if (! any && ! b[1].empty()) { std::swap (b[0], b[1]); b[1].clear(); } else for (auto& e : b[1]) e.hidden = e.notes.empty() && (e.whole || (e.type <= 2 && e.tupN == 1)); } return f; // no rests for the feet while the hands are busy
}

// ---------------------------------------------------------------- where a guitarist would play it
static void finger (std::vector<Chord>& cs, const std::vector<int>& strings, int& below)
{
    struct Way { std::vector<int> str; double pos = 0, cost = 0; int back = -1; double total = 0; }; const int S = (int) strings.size(); std::vector<std::vector<Way>> ways (cs.size());
    for (size_t i = 0; i < cs.size(); ++i)
    {
        auto& c = cs[i]; std::sort (c.notes.begin(), c.notes.end(), [] (auto& a, auto& b) { return a.midi < b.midi; }); auto& w = ways[i]; std::vector<int> pick (c.notes.size(), -1); std::vector<bool> used ((size_t) S);
        std::function<void (size_t, int)> go = [&] (size_t n, int misses)
        {
            if (w.size() > 4000) return; if (n == c.notes.size()) { int lo = 99, hi = 0; double m = 0; int k = 0; for (size_t q = 0; q < n; ++q) if (pick[q] >= 0) { const int f = c.notes[q].midi - strings[(size_t) pick[q]]; if (f > 0) { lo = std::min (lo, f); hi = std::max (hi, f); m += f; ++k; } } Way x; x.str = pick; x.pos = k ? lo : 0; const int span = k ? hi - lo : 0; x.cost = misses * 60 + (span > 3 ? (span - 3) * (span - 3) * 4 : 0) + (k ? lo * 0.18 : 0) + (hi > 15 ? (hi - 15) * 0.6 : 0); w.push_back (x); return; }
            bool any = false; for (int q = 0; q < S; ++q) if (const int f = c.notes[n].midi - strings[(size_t) q]; ! used[(size_t) q] && f >= 0 && f <= 24) { any = true; used[(size_t) q] = true; pick[n] = q; go (n + 1, misses); used[(size_t) q] = false; } if (! any) { pick[n] = -1; go (n + 1, misses + 1); }
        }; go (0, 0); std::stable_sort (w.begin(), w.end(), [] (auto& a, auto& b) { return a.cost < b.cost; }); if (w.size() > 48) w.resize (48);
        for (auto& x : w) { if (i == 0) { x.total = x.cost; continue; } x.total = 1e18; for (size_t p = 0; p < ways[i - 1].size(); ++p) { const auto& y = ways[i - 1][p]; double move = x.pos > 0 && y.pos > 0 ? std::abs (x.pos - y.pos) : 0; move = move <= 2 ? move * 0.25 : move * 0.8; if (cs[i - 1].end > c.at) for (int a : y.str) for (int b : x.str) if (a >= 0 && a == b) move += 12; if (y.total + move + x.cost < x.total) { x.total = y.total + move + x.cost; x.back = (int) p; } } if (x.pos == 0 && x.back >= 0) x.pos = ways[i - 1][(size_t) x.back].pos; } // open strings leave the hand where it is
    }
    if (cs.empty()) return; int k = 0; for (size_t p = 0; p < ways.back().size(); ++p) if (ways.back()[p].total < ways.back()[(size_t) k].total) k = (int) p;
    for (size_t i = cs.size(); i-- > 0 && k >= 0;) { const auto& x = ways[i][(size_t) k]; for (size_t n = 0; n < cs[i].notes.size(); ++n) { auto& o = cs[i].notes[n]; if (x.str[n] < 0) { ++below; o.string = S; o.fret = std::max (0, o.midi - strings[0]); if (o.midi >= strings[0]) o.string = 1, o.fret = o.midi - strings.back(); } else { o.string = S - x.str[n]; o.fret = o.midi - strings[(size_t) x.str[n]]; } } k = x.back; }
}

// ---------------------------------------------------------------- the whole score
Score makeScore (const Song& given)
{
    Song s (given); for (auto& q : s.patterns) if (std::any_of (q->tracks.begin(), q->tracks.end(), [] (auto& t) { return t.loops(); })) { auto n = std::make_shared<Pattern> (*q); for (auto& t : n->tracks) if (t.loops()) { const auto was = t; for (int l = 0; l < n->lines; ++l) for (int c = 0; c < kCols; ++c) t.cell (l, c) = was.played (l, c); t.loop = {}; } q = n; }
    Score o; o.title = s.sheet.title.isNotEmpty() ? s.sheet.title : String ("Untitled"); o.composer = s.sheet.composer; o.bpm = s.bpm; o.swing = s.sheet.swing; const int full = Q * 4 * s.sheet.beats / s.sheet.unit; int at = 0; std::map<int, String> marks; std::vector<Score::Bar::Cell> cells;
    for (int b : s.order)
    {
        const int len = (int) std::lround ((double) s.patterns[(size_t) b]->lines * Q / s.lpb); auto& m = marks[b]; if (m.isEmpty()) { const int k = (int) marks.size() - 1; m = String::charToString ((juce::juce_wchar) ('A' + k % 26)) + (k >= 26 ? String (k / 26 + 1) : String()); } // the same block, the same letter
        int one = full; if (full == 4 * Q && len > full && len % full != 0) for (int n = full / (Q / 2) - 1; n * Q > full; --n) if (len % (n * (Q / 2)) == 0) { one = n * (Q / 2); break; } if (const int own = s.patterns[(size_t) b]->bar; own > 0) one = std::max (Q / 8, (int) std::lround ((double) own * Q / s.lpb)); // a block that is no whole number of bars but divides into equal shorter ones, such as four of 7/8
        for (int q = 0; q < len;) { Score::Bar r; r.at = at + q; r.len = std::min (one, len - q); r.num = s.sheet.beats; r.den = s.sheet.unit; if (r.len != full) { int den = 32, num = (int) std::lround ((double) r.len * 8 / Q); while (den > 4 && num % 2 == 0) { den /= 2; num /= 2; } r.num = std::max (1, num); r.den = den; } if (q == 0) r.mark = m; for (int c = 0; c < r.len; c += Q) cells.push_back ({ r.at + c, std::min (Q, r.len - c), 1 }); o.bars.push_back (r); q += r.len; } at += len;
    }
    if (cells.empty()) return o; std::map<int, std::vector<Played>> by; std::vector<Played> tonal; std::vector<std::pair<int, int>> order; std::vector<int> drumTracks;
    for (int t : s.layout) { const int k = partFor (s, t); if (k == partOut) continue; auto ns = playedNotes (s, t); if (ns.empty()) continue; if (k == partDrums) drumTracks.push_back (t); else { tonal.insert (tonal.end(), ns.begin(), ns.end()); order.push_back ({ t, k }); } for (auto& n : ns) { n.track = t; n.was = n.note; } by[t] = std::move (ns); }
    if (s.sheet.key == 99) findKey (tonal, o.key, o.minor); else { o.key = s.sheet.key; o.minor = s.sheet.minor; }
    auto time = [&] (double beats) { double f = beats - std::floor (beats); if (o.swing) f = f < 2.0 / 3 ? f * 0.75 : 0.5 + (f - 2.0 / 3) * 1.5; return (std::floor (beats) + f) * Q; };
    auto chords = [&] (const std::vector<Played>& ns, bool drums, const String& track, std::vector<Score::Bar::Cell>& mine)
    {
        std::vector<double> on; for (auto& n : ns) on.push_back (time (n.at)); std::sort (on.begin(), on.end()); mine = cells; chooseGrids (mine, on); std::set<int> starts; for (double x : on) starts.insert (snap (mine, x, false)); double loud = 0; for (auto& n : ns) loud += n.vel; loud /= (double) std::max<size_t> (1, ns.size()); std::map<std::pair<int, int>, Chord> made;
        for (auto& n : ns)
        {
            const int a = snap (mine, time (n.at), false); if (a >= at) continue; const auto nx = starts.upper_bound (a); const int next = nx == starts.end() ? at : *nx; const double gap = next - a, len = time (n.end) - time (n.at); const auto& c = cellAt (mine, a); int e; const int unit = std::max (Q / 8, Q / (c.sub == 1 ? 2 : c.sub));
            if (drums) e = std::min (next, c.at + c.len); else if (len >= gap * 0.45 && len <= gap + Q * 0.12) e = next; else { e = snap (mine, time (n.end), true); if (e < a + unit) e = a + unit; if (e > next && len <= gap) e = next; } if (e <= a) e = std::min (next, a + unit); e = std::min (e, at);
            Score::Note k; k.midi = n.note; k.from = { n.track, n.was, (int) std::llround (n.at * NoteRef::kTicks) }; int voice = 0; if (drums) { k.drum = drumFor (s, n, track); voice = drumKinds()[(size_t) k.drum].foot; } auto& h = made[{ a * 2 + voice, e }]; h.at = a; h.end = e; h.accent |= n.vel >= 118 && loud < 105; bool twice = false; for (auto& q : h.notes) twice |= drums ? q.drum == k.drum : q.midi == k.midi; if (! twice) h.notes.push_back (k);
        }
        std::vector<Chord> v; for (auto& m : made) v.push_back (m.second); return v;
    };
    for (auto [t, k] : order)
    {
        const auto& tr = s.tracks[(size_t) t]; Score::Part p; p.name = tr.name; p.kind = k; p.track = t; p.up = k == partBb ? 2 : k == partTenor ? 14 : k == partAlto ? 9 : k == partHorn ? 7 : 0; const auto& ns = by[t]; { std::vector<int> ps; for (auto& n : ns) ps.push_back (n.note); std::sort (ps.begin(), ps.end()); p.low = k == partBass && ps[ps.size() / 2] < 40; }
        const int key = o.key + (p.up ? (p.up * 7 % 12 > 6 ? p.up * 7 % 12 - 12 : p.up * 7 % 12) : 0); auto finish = [&] (std::vector<Chord>& cs) { for (auto& c : cs) { std::sort (c.notes.begin(), c.notes.end(), [] (auto& a, auto& b) { return a.midi < b.midi; }); for (auto& n : c.notes) { n.midi += p.up; spell (n, key > 7 ? key - 12 : key < -7 ? key + 12 : key, o.minor); } } };
        if (k == partPiano) for (int h = 0; h < 2; ++h) { std::vector<Played> half; for (auto& n : ns) if ((n.note >= 60) == (h == 0)) half.push_back (n); std::vector<Score::Bar::Cell> mine; auto cs = chords (half, false, {}, mine); finish (cs); p.staves.push_back (layOut (o, mine, cs, false)); }
        else
        {
            std::vector<Score::Bar::Cell> mine; auto cs = chords (ns, false, {}, mine); if (hasStrings (k)) { p.strings = readTuning (tr.part.strings); const auto& ts = tunings (k == partBassGuitar); if (p.strings.empty()) p.strings = ts[(size_t) juce::jlimit (0, (int) ts.size() - 1, tr.part.tuning)].notes; int below = 0; finger (cs, p.strings, below); if (below > 0 && k != partGuitarNotes) o.notes.add (tr.name + ": " + String (below) + (below == 1 ? " note does" : " notes do") + " not fit on the guitar in this tuning. Check the tab, or choose another tuning."); }
            finish (cs); p.staves.push_back (layOut (o, mine, cs, false));
        }
        o.parts.push_back (std::move (p));
    }
    if (! drumTracks.empty())
    {
        Score::Part p; p.kind = partDrums; p.name = drumTracks.size() == 1 ? s.tracks[(size_t) drumTracks[0]].name : String ("Drums"); std::vector<Played> ns; for (int t : drumTracks) for (auto n : by[t]) { n.note = 1000 + drumFor (s, n, s.tracks[(size_t) t].name); ns.push_back (n); } // told apart here, because each track has names of its own
        std::array<std::vector<Score::Bar::Cell>, 2> grids { cells, cells }; for (int v = 0; v < 2; ++v) { std::vector<double> on; for (auto& n : ns) if (drumKinds()[(size_t) (n.note - 1000)].foot == (v == 1)) on.push_back (time (n.at)); std::sort (on.begin(), on.end()); chooseGrids (grids[(size_t) v], on); } std::map<std::pair<int, int>, Chord> made; std::array<std::set<int>, 2> starts; for (auto& n : ns) { const int v = drumKinds()[(size_t) (n.note - 1000)].foot; starts[(size_t) v].insert (snap (grids[(size_t) v], time (n.at), false)); } double loud = 0; for (auto& n : ns) loud += n.vel; loud /= (double) ns.size();
        for (auto& n : ns) { const int d = n.note - 1000, v = drumKinds()[(size_t) d].foot; const auto& mine = grids[(size_t) v]; const int a = snap (mine, time (n.at), false); if (a >= at) continue; const auto nx = starts[(size_t) v].upper_bound (a); const auto& c = cellAt (mine, a); auto& h = made[{ a, v }]; h.at = a; h.end = std::min (nx == starts[(size_t) v].end() ? at : *nx, c.at + c.len); h.accent |= n.vel >= 118 && loud < 105; bool twice = false; for (auto& q : h.notes) twice |= q.drum == d; if (! twice) { Score::Note k; k.drum = d; k.from = { n.track, n.was, (int) std::llround (n.at * NoteRef::kTicks) }; k.midi = drumKinds()[(size_t) d].gm; k.step = drumKinds()[(size_t) d].step; k.octave = drumKinds()[(size_t) d].octave; h.notes.push_back (k); } }
        std::vector<Chord> cs; for (auto& m : made) cs.push_back (m.second); p.staves.push_back (layOut (o, grids[0], cs, true, &grids[1])); o.parts.push_back (std::move (p));
    }
    std::map<String, int> seen; for (auto& p : o.parts) { if (p.name.isEmpty()) p.name = "Track"; if (const int n = ++seen[p.name]; n > 1) p.name << " " << n; p.brief = p.name.replace ("Guitar", "Gtr.", true).replace ("Lead", "Ld.", true).replace ("Rhythm", "Rh.", true); if (p.brief.length() > 9) p.brief = p.brief.substring (0, 5).trim() + "."; } return o;
}

// ---------------------------------------------------------------- lines and spaces
static int keyOf (const Score& s, const Score::Part& p) { int k = s.key; if (p.up) { const int f = p.up * 7 % 12; k += f > 6 ? f - 12 : f; } return k > 7 ? k - 12 : k < -7 ? k + 12 : k; }
int staffPlace (int sounding, const Score& s, const Score::Part& p) { Score::Note n; n.midi = sounding + p.up; spell (n, keyOf (s, p), s.minor); return n.octave * 7 + juce::String ("CDEFGAB").indexOfChar ((juce::juce_wchar) n.step); }
int pitchAtPlace (int place, const Score& s, const Score::Part& p)
{
    static const int pcs[] = { 0, 2, 4, 5, 7, 9, 11 }, order[] = { 3, 0, 4, 1, 5, 2, 6 }; place = std::max (0, place); const int l = place % 7, k = keyOf (s, p); int n = 12 * (place / 7 + 1) + pcs[l]; for (int i = 0; i < std::abs (k); ++i) if (order[k > 0 ? i : 6 - i] == l) n += k > 0 ? 1 : -1; return juce::jlimit (0, 127, n - p.up);
}
int topPlace (const Score::Part& p, int staff)
{
    if (p.kind == partDrums || p.kind == partGuitarTab) return -1; if (p.kind == partPiano) return staff == 0 ? 38 : 26; if (staff > 0) return -1; if (p.kind == partBassGuitar || p.low) return 19; if (p.kind == partBass) return 26; if (p.kind == partViola) return 32; return hasStrings (p.kind) ? 31 : 38;
}

// ---------------------------------------------------------------- MusicXML
static String esc (const String& s) { return s.replace ("&", "&amp;").replace ("<", "&lt;").replace (">", "&gt;").replace ("\"", "&quot;"); }
static void noteName (int midi, char& step, int& alter, int& oct) { static const char n[] = "CCDDEFFGGAAB"; static const int a[] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 }; step = n[midi % 12]; alter = a[midi % 12]; oct = midi / 12 - 1; }
static const char* const typeNames[] = { "whole", "half", "quarter", "eighth", "16th", "32nd" };
String toMusicXml (const Score& s, int only)
{
    juce::MemoryOutputStream o; o << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" \"http://www.musicxml.org/dtds/partwise.dtd\">\n<score-partwise version=\"4.0\">\n  <work><work-title>" << esc (s.title) << "</work-title></work>\n  <identification>"; if (s.composer.isNotEmpty()) o << "<creator type=\"composer\">" << esc (s.composer) << "</creator>"; o << "<encoding><software>Twinlane</software></encoding></identification>\n  <part-list>\n";
    int ids = 0; std::vector<int> ps; for (int i = 0; i < (int) s.parts.size(); ++i) if (only < 0 || i == only) ps.push_back (i);
    for (int i : ps)
    {
        const auto& p = s.parts[(size_t) i]; o << "    <score-part id=\"P" << i + 1 << "\"><part-name>" << esc (p.name) << "</part-name><part-abbreviation>" << esc (p.brief) << "</part-abbreviation>";
        if (p.kind == partDrums) { std::set<int> used; for (auto& b : p.staves[0].bars) for (auto& v : b) for (auto& e : v) for (auto& n : e.notes) used.insert (n.drum); for (int d : used) o << "<score-instrument id=\"P" << i + 1 << "-I" << d + 1 << "\"><instrument-name>" << drumKinds()[(size_t) d].name << "</instrument-name></score-instrument>"; for (int d : used) o << "<midi-instrument id=\"P" << i + 1 << "-I" << d + 1 << "\"><midi-channel>10</midi-channel><midi-unpitched>" << drumKinds()[(size_t) d].gm + 1 << "</midi-unpitched></midi-instrument>"; }
        else { const int prog = hasStrings (p.kind) ? p.kind == partBassGuitar ? 34 : 28 : p.kind == partPiano ? 1 : p.kind == partBb ? 57 : p.kind == partTenor ? 67 : p.kind == partAlto ? 66 : p.kind == partHorn ? 61 : p.kind == partViola ? 42 : p.kind == partBass ? 39 : 82; o << "<score-instrument id=\"P" << i + 1 << "-I1\"><instrument-name>" << esc (p.name) << "</instrument-name></score-instrument><midi-instrument id=\"P" << i + 1 << "-I1\"><midi-channel>" << i % 9 + 1 << "</midi-channel><midi-program>" << prog << "</midi-program></midi-instrument>"; }
        o << "</score-part>\n";
    }
    o << "  </part-list>\n";
    for (int i : ps)
    {
        const auto& p = s.parts[(size_t) i]; const bool tabToo = p.kind == partGuitar || p.kind == partBassGuitar, tabOnly = p.kind == partGuitarTab, drums = p.kind == partDrums; const int staves = tabToo ? 2 : (int) p.staves.size(); int key = s.key + (p.up ? (p.up * 7 % 12 > 6 ? p.up * 7 % 12 - 12 : p.up * 7 % 12) : 0); key = key > 7 ? key - 12 : key < -7 ? key + 12 : key;
        o << "  <part id=\"P" << i + 1 << "\">\n"; int num = 0, den = 0;
        for (size_t b = 0; b < s.bars.size(); ++b)
        {
            const auto& B = s.bars[b]; o << "    <measure number=\"" << (int) b + 1 << "\">\n";
            if (b == 0 || B.num != num || B.den != den)
            {
                o << "      <attributes>"; if (b == 0) o << "<divisions>" << Q << "</divisions><key><fifths>" << (drums ? 0 : key) << "</fifths>" << (s.minor && ! drums ? "<mode>minor</mode>" : "<mode>major</mode>") << "</key>"; o << "<time><beats>" << B.num << "</beats><beat-type>" << B.den << "</beat-type></time>"; num = B.num; den = B.den;
                if (b == 0)
                {
                    if (staves > 1) o << "<staves>" << staves << "</staves>"; const String no = staves > 1 ? " number=\"1\"" : "";
                    auto clef = [&] (const String& n, const char* sign, int line, int oct) { o << "<clef" << n << "><sign>" << sign << "</sign>"; if (line) o << "<line>" << line << "</line>"; if (oct) o << "<clef-octave-change>" << oct << "</clef-octave-change>"; o << "</clef>"; };
                    if (drums) clef (no, "percussion", 0, 0); else if (tabOnly) clef (no, "TAB", 5, 0); else if (p.kind == partPiano) { clef (" number=\"1\"", "G", 2, 0); clef (" number=\"2\"", "F", 4, 0); } else if (p.kind == partBassGuitar || p.low) clef (no, "F", 4, -1); else if (p.kind == partBass) clef (no, "F", 4, 0); else if (p.kind == partViola) clef (no, "C", 3, 0); else if (hasStrings (p.kind)) clef (no, "G", 2, -1); else clef (no, "G", 2, 0); if (tabToo) clef (" number=\"2\"", "TAB", 5, 0);
                    if (tabToo || tabOnly) { o << "<staff-details" << (tabToo ? " number=\"2\"" : "") << "><staff-lines>" << (int) p.strings.size() << "</staff-lines>"; for (size_t q = 0; q < p.strings.size(); ++q) { char st; int al, oc; noteName (p.strings[q], st, al, oc); o << "<staff-tuning line=\"" << (int) q + 1 << "\"><tuning-step>" << String::charToString ((juce::juce_wchar) st) << "</tuning-step>"; if (al) o << "<tuning-alter>" << al << "</tuning-alter>"; o << "<tuning-octave>" << oc << "</tuning-octave></staff-tuning>"; } o << "</staff-details>"; }
                    if (p.up) { const int oct = p.up / 12, chrom = -(p.up % 12), dia = -(p.up % 12 == 2 ? 1 : p.up % 12 == 9 ? 5 : 4); o << "<transpose><diatonic>" << dia << "</diatonic><chromatic>" << chrom << "</chromatic>"; if (oct) o << "<octave-change>" << -oct << "</octave-change>"; o << "</transpose>"; }
                }
                o << "</attributes>\n";
            }
            if (i == ps[0] || only >= 0) { if (B.mark.isNotEmpty()) o << "      <direction placement=\"above\"><direction-type><rehearsal enclosure=\"square\">" << B.mark << "</rehearsal></direction-type></direction>\n"; if (b == 0) { o << "      <direction placement=\"above\"><direction-type><metronome><beat-unit>quarter</beat-unit><per-minute>" << String (s.bpm, s.bpm == std::floor (s.bpm) ? 0 : 1) << "</per-minute></metronome></direction-type>"; if (s.swing) o << "<direction-type><words>Swing</words></direction-type>"; o << "<sound tempo=\"" << s.bpm << "\"/></direction>\n"; } }
            bool begun = false; for (int st = 0; st < staves; ++st)
            {
                const bool tab = tabOnly || (tabToo && st == 1); const auto& vs = p.staves[tabToo ? 0 : (size_t) st].bars[b];
                for (int v = 0; v < 2; ++v)
                {
                    const auto& es = vs[(size_t) v]; if (es.empty()) continue; if (begun) o << "      <backup><duration>" << B.len << "</duration></backup>\n"; begun = true; const bool two = ! vs[1].empty();
                    std::vector<std::array<int, 4>> beam (es.size(), { 0, 0, 0, 0 }); // 1 begin, 2 continue, 3 end, 4 forward hook, 5 backward hook
                    for (size_t a = 0; a < es.size();) { auto on = [&] (size_t q) { return ! es[q].notes.empty() && es[q].type >= 3; }; if (! on (a)) { ++a; continue; } size_t z = a + 1; while (z < es.size() && on (z) && es[z].at / Q == es[a].at / Q) ++z; if (z - a > 1) for (int lv = 0; lv < 3; ++lv) for (size_t q = a; q < z;) { if (es[q].type < 3 + lv) { ++q; continue; } size_t r = q + 1; while (r < z && es[r].type >= 3 + lv) ++r; if (r - q == 1) beam[q][(size_t) lv] = q > a ? 5 : 4; else for (size_t k = q; k < r; ++k) beam[k][(size_t) lv] = k == q ? 1 : k == r - 1 ? 3 : 2; q = r; } a = z; }
                    for (size_t ei = 0; ei < es.size(); ++ei)
                    {
                        const auto& e = es[ei]; const size_t count = std::max<size_t> (1, e.notes.size());
                        for (size_t k = 0; k < count; ++k)
                        {
                            const auto* n = e.notes.empty() ? nullptr : &e.notes[k]; o << (e.hidden ? "      <note print-object=\"no\">" : n && n->from.track >= 0 ? "      <note id=\"" + n->from.id() + "_" + String (++ids) + "\">" : String ("      <note>")); if (k > 0) o << "<chord/>"; if (n == nullptr) o << (e.whole ? "<rest measure=\"yes\"/>" : "<rest/>"); else if (drums) o << "<unpitched><display-step>" << String::charToString ((juce::juce_wchar) n->step) << "</display-step><display-octave>" << n->octave << "</display-octave></unpitched>"; else { o << "<pitch><step>" << String::charToString ((juce::juce_wchar) n->step) << "</step>"; if (n->alter) o << "<alter>" << n->alter << "</alter>"; o << "<octave>" << n->octave << "</octave></pitch>"; }
                            o << "<duration>" << e.len << "</duration>"; if (n && n->tieIn) o << "<tie type=\"stop\"/>"; if (n && n->tieOut) o << "<tie type=\"start\"/>"; if (n && drums) o << "<instrument id=\"P" << i + 1 << "-I" << n->drum + 1 << "\"/>"; o << "<voice>" << st * 4 + v + 1 << "</voice>"; if (! e.whole) { o << "<type>" << typeNames[e.type] << "</type>"; for (int d = 0; d < e.dots; ++d) o << "<dot/>"; }
                            if (e.tupN > 1) o << "<time-modification><actual-notes>" << e.tupN << "</actual-notes><normal-notes>" << e.tupM << "</normal-notes></time-modification>"; if (n && (two || drums)) o << "<stem>" << (v == 1 || (drums && drumKinds()[(size_t) n->drum].foot) ? "down" : "up") << "</stem>"; if (n && drums && String (drumKinds()[(size_t) n->drum].head) != "normal") o << "<notehead>" << drumKinds()[(size_t) n->drum].head << "</notehead>"; if (staves > 1) o << "<staff>" << st + 1 << "</staff>";
                            if (n && k == 0) for (int lv = 0; lv < 3; ++lv) if (const int m = beam[ei][(size_t) lv]) o << "<beam number=\"" << lv + 1 << "\">" << (m == 1 ? "begin" : m == 2 ? "continue" : m == 3 ? "end" : m == 4 ? "forward hook" : "backward hook") << "</beam>";
                            juce::MemoryOutputStream x; if (n && n->tieIn) x << "<tied type=\"stop\"/>"; if (n && n->tieOut) x << "<tied type=\"start\"/>"; if (k == 0 && e.tupStart && e.tupEnd) {} else if (k == 0 && e.tupStart) x << "<tuplet type=\"start\" bracket=\"yes\"/>"; else if (k == 0 && e.tupEnd) x << "<tuplet type=\"stop\"/>"; if (n && n->string > 0 && tab) x << "<technical><string>" << n->string << "</string><fret>" << n->fret << "</fret></technical>"; if (e.accent && k == 0 && ! tab) x << "<articulations><accent/></articulations>"; if (x.getDataSize() > 0) o << "<notations>" << x.toString() << "</notations>"; o << "</note>\n";
                        }
                    }
                }
            }
            if (b + 1 == s.bars.size()) o << "      <barline location=\"right\"><bar-style>light-heavy</bar-style></barline>\n"; else if (s.bars[b + 1].mark.isNotEmpty()) o << "      <barline location=\"right\"><bar-style>light-light</bar-style></barline>\n"; o << "    </measure>\n";
        }
        o << "  </part>\n";
    }
    o << "</score-partwise>\n"; return o.toString();
}

// ---------------------------------------------------------------- LilyPond
static String lyName (char step, int alter, int oct) { String s = String::charToString ((juce::juce_wchar) (step - 'A' + 'a')) + (alter == 1 ? "s" : alter == -1 ? "f" : alter == 2 ? "ss" : alter == -2 ? "ff" : ""); for (int o = oct; o > 3; --o) s << "'"; for (int o = oct; o < 3; ++o) s << ","; return s; }
static String lyText (const String& s) { return "\"" + s.replace ("\\", "\\\\").replace ("\"", "\\\"") + "\""; }
static String lyLength (const Score::Event& e) { static const int d[] = { 1, 2, 4, 8, 16, 32 }; return String (d[e.type]) + String::repeatedString (".", e.dots); }
static String lyVoice (const Score::Voice& v, const Score::Bar& B, bool drums, bool strings)
{
    String o; bool in = false; for (auto& e : v)
    {
        if (e.tupN > 1 && ! in) { o << "\\tuplet " << e.tupN << "/" << e.tupM << " { "; in = true; }
        if (e.whole && e.hidden) o << "s1*" << B.num << "/" << B.den; else if (e.whole) o << "R1*" << B.num << "/" << B.den; else if (e.notes.empty()) o << (e.hidden ? "s" : "r") << lyLength (e); else
        {
            const bool many = e.notes.size() > 1; if (many) o << "<"; for (size_t k = 0; k < e.notes.size(); ++k) { const auto& n = e.notes[k]; if (k) o << " "; o << (drums ? String (drumKinds()[(size_t) n.drum].lily) : lyName (n.step, n.alter, n.octave)); if (many && strings && n.string > 0) o << "\\" << n.string; } if (many) o << ">"; o << lyLength (e); if (! many && strings && e.notes[0].string > 0) o << "\\" << e.notes[0].string; bool tie = false; for (auto& n : e.notes) tie |= n.tieOut; if (tie && ! drums) o << "~"; if (e.accent) o << "->";
        }
        o << " "; if (in && e.tupEnd) { o << "} "; in = false; }
    }
    return o;
}
String toLilyPond (const Score& s, int only)
{
    juce::MemoryOutputStream o; o << "\\version \"2.24.0\"\n\\language \"english\"\n% Made by Twinlane. Open it in Frescobaldi or run LilyPond on it to get a PDF.\n\n\\header {\n  title = " << lyText (s.title) << "\n"; if (s.composer.isNotEmpty()) o << "  composer = " << lyText (s.composer) << "\n"; if (only >= 0) o << "  instrument = " << lyText (s.parts[(size_t) only].name) << "\n"; o << "  tagline = ##f\n}\n\n"; if (only < 0 && s.parts.size() > 3) o << "#(set-global-staff-size " << (s.parts.size() > 7 ? 13 : 16) << ")\n\n";
    std::vector<int> ps; for (int i = 0; i < (int) s.parts.size(); ++i) if (only < 0 || i == only) ps.push_back (i); auto var = [] (int i, size_t st) { String n = "music"; for (int k = i; k >= 0; k = k / 26 - 1) n << String::charToString ((juce::juce_wchar) ('A' + k % 26)); return n + (st == 0 ? "" : "Left"); };
    o << "marks = {\n  \\tempo " << (s.swing ? "\"Swing\" " : "") << "4 = " << juce::roundToInt (s.bpm) << "\n"; { int num = 0, den = 0; for (size_t b = 0; b < s.bars.size(); ++b) { const auto& B = s.bars[b]; if (B.num != num || B.den != den) { o << "  \\time " << B.num << "/" << B.den << "\n"; num = B.num; den = B.den; } if (B.mark.isNotEmpty()) o << (b ? "  \\bar \"||\"" : " ") << " \\mark \\markup \\box " << lyText (B.mark) << "\n"; o << "  s1*" << B.num << "/" << B.den << "\n"; } } o << "  \\bar \"|.\"\n}\n\n";
    for (int i : ps)
    {
        const auto& p = s.parts[(size_t) i]; const bool drums = p.kind == partDrums, str = p.kind == partGuitar || p.kind == partGuitarTab || p.kind == partBassGuitar; int key = s.key + (p.up ? (p.up * 7 % 12 > 6 ? p.up * 7 % 12 - 12 : p.up * 7 % 12) : 0); key = key > 7 ? key - 12 : key < -7 ? key + 12 : key; static const char* const tonics[] = { "cf", "gf", "df", "af", "ef", "bf", "f", "c", "g", "d", "a", "e", "b", "fs", "cs", "gs", "ds", "as" };
        const bool both = p.kind == partGuitar || p.kind == partBassGuitar; for (int tab = both || p.kind == partGuitarTab ? both ? 0 : 1 : 0; tab <= (both || p.kind == partGuitarTab ? 1 : 0); ++tab) for (size_t st = 0; st < p.staves.size(); ++st)
        {
            o << "% " << p.name << "\n" << var (i, st) << (tab && both ? "Tab" : "") << " = " << (drums ? "\\drummode {\n" : "{\n"); if (! drums) o << "  \\key " << tonics[key + 7 + (s.minor ? 3 : 0)] << (s.minor ? " \\minor\n" : " \\major\n");
            for (size_t b = 0; b < s.bars.size(); ++b) { const auto& v = p.staves[st].bars[b]; o << "  "; if (v[1].empty()) o << lyVoice (v[0], s.bars[b], drums, str && tab); else o << "<< { \\voiceOne " << lyVoice (v[0], s.bars[b], drums, str && tab) << "} \\new " << (drums ? "DrumVoice" : tab ? "TabVoice" : "Voice") << " { \\voiceTwo " << lyVoice (v[1], s.bars[b], drums, str && tab) << "} >> \\oneVoice "; o << "| % " << (int) b + 1 << "\n"; } o << "}\n\n";
        }
    }
    o << "\\score {\n  <<\n"; bool first = true;
    for (int i : ps)
    {
        const auto& p = s.parts[(size_t) i]; const String with = " \\with { instrumentName = " + lyText (p.name) + " shortInstrumentName = " + lyText (p.brief) + " }", top = first ? "\\marks " : ""; first = false; auto staff = [&] (const char* clef, size_t st, const String& w, const String& t) { return "\\new Staff" + w + " << " + t + "{ \\clef \"" + clef + "\" \\" + var (i, st) + " } >>\n"; };
        String tune = "\\stringTuning <"; for (int n : p.strings) { char a; int b, c; noteName (n, a, b, c); tune << lyName (a, b, c) << " "; } tune = tune.trimEnd() + ">"; const String tabs = "\\new TabStaff \\with { stringTunings = " + tune + " } { \\clef \"moderntab\" \\" + var (i, 0) + (p.kind == partGuitarTab ? "" : "Tab") + " }\n";
        if (p.kind == partDrums) o << "    \\new DrumStaff" << with << " << " << top << "\\" << var (i, 0) << " >>\n"; else if (p.kind == partPiano) o << "    \\new PianoStaff" << with << " <<\n      " << staff ("treble", 0, {}, top) << "      " << staff ("bass", 1, {}, {}) << "    >>\n";
        else if (p.kind == partGuitarTab) o << "    \\new TabStaff \\with { instrumentName = " << lyText (p.name) << " stringTunings = " << tune << " } << " << top << "{ \\clef \"moderntab\" \\tabFullNotation \\" << var (i, 0) << " } >>\n"; else if (p.kind == partGuitar || p.kind == partBassGuitar) o << "    \\new StaffGroup" << with << " <<\n      " << staff (p.kind == partGuitar ? "treble_8" : "bass_8", 0, " \\with { \\omit StringNumber }", top) << "      " << tabs << "    >>\n";
        else o << "    " << staff (p.kind == partGuitarNotes ? "treble_8" : p.low ? "bass_8" : p.kind == partBass ? "bass" : p.kind == partViola ? "alto" : "treble", 0, with, top);
    }
    o << "  >>\n  \\layout { indent = 22\\mm short-indent = 12\\mm }\n}\n"; return o.toString();
}

int exportScore (const Song& song, const juce::File& folder, bool xml, bool lily, bool parts, StringArray& notes)
{
    const auto s = makeScore (song); notes = s.notes; if (s.parts.empty()) return 0; folder.createDirectory(); int n = 0; const auto name = juce::File::createLegalFileName (s.title).trim(); auto put = [&] (const juce::File& f, const String& t) { f.getParentDirectory().createDirectory(); n += f.replaceWithText (t, false, false, "\n"); };
    if (xml) put (folder.getChildFile (name + ".musicxml"), toMusicXml (s)); if (lily) put (folder.getChildFile (name + ".ly"), toLilyPond (s));
    if (parts && s.parts.size() > 1) for (int i = 0; i < (int) s.parts.size(); ++i) { const auto f = folder.getChildFile ("Parts").getChildFile (name + " - " + juce::File::createLegalFileName (s.parts[(size_t) i].name)); if (xml) put (juce::File (f.getFullPathName() + ".musicxml"), toMusicXml (s, i)); if (lily) put (juce::File (f.getFullPathName() + ".ly"), toLilyPond (s, i)); } return n;
}
} // namespace tl
