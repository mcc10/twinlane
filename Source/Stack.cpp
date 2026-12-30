#include "Stack.h"
#include "Roll.h"
#include <map>

namespace tl
{
// ---------------------------------------------------------------- how they play. All of this on the audio thread
// A clip takes over at the start of a stretch of samples, so everything inside one stretch belongs to the same clip.
static double slackOf (double linc) { return linc * 2.0e-4 + 1.0e-9; }

void Engine::changePart (int t, int row, double start)
{
    auto& ts = tracks[(size_t) t]; auto& now = ts.part; const auto* p = partOf (t, row); if (p == nullptr) row = -1; const auto* was = partOf (t, now.row); if (now.row < 0 && row < 0) return;
    const bool notes = was != nullptr && ! was->sound, notesNow = p != nullptr && ! p->sound; if (was != nullptr && was->sound) ts.partOld = now; if (notes || notesNow) ts.partTurn = true;
    if (notes && ! notesNow) ts.scan = std::min (ts.scan, std::max (0.0, ts.local + start - ts.run - 1.0e-6)); // the grid goes on from this step
    ts.partSkip = -1; now = {}; now.row = row; now.start = start; now.scan = 0; now.gain = song->plays (t, Song::code, currentPattern()) && ! partsHushed ? 1.0f : 0.0f; partRow[(size_t) t] = row; if (row < 0) partPos[(size_t) t] = 0;
}
// Lets clips start and stop that are due now. Returns how many samples it is until the next one is.
int Engine::cueParts (int t, bool turning)
{
    if (lead > 0) return 1 << 30; auto& ts = tracks[(size_t) t]; const double linc = laneInc (t), slack = slackOf (linc);
    if (const int a = partAsk[(size_t) t].exchange (0); a != 0)
    {
        const int row = (a & 255) - 2, bars = (a >> 8) - 1; double at = ts.run; if (playing && bars >= 0) { const double each = bars > 0 ? bars * song->lpb * 4.0 : 1.0; at = std::ceil ((ts.run - slack) / each) * each; }
        ts.partWant = row; ts.partAt = at;
    }
    if (ts.partWant != kNoPart && ts.run >= ts.partAt - slack) { changePart (t, ts.partWant, ts.partAt); ts.partWant = kNoPart; }
    if (ts.part.row >= 0) { const auto* p = partOf (t, ts.part.row); if (p == nullptr || (p->once && ts.run - ts.part.start >= p->lines - slack)) changePart (t, -1, p ? ts.part.start + p->lines : ts.run); }
    double next = ts.partWant != kNoPart ? ts.partAt - ts.run : 1.0e9, left = 1.0e9; int comes = ts.partWant;
    if (playing)
    {
        const auto& pat = *song->patterns[(size_t) currentPattern()]; const auto& steps = pat.tracks[(size_t) t].code; const long here = (long) std::floor (ts.local + slack);
        left = std::max (0.0, (pat.lines - free) / inc * linc); // the next pattern may have a step on its first line
        if (! turning)
        {
            if (! steps.empty() && ts.partScan > here - 64) for (long k = (long) std::ceil (std::max (0.0, ts.partScan - 1.0e-9)); k <= here; ++k) for (auto& s : steps) if (s.line == (int) (k % pat.lines)) { changePart (t, s.clip, ts.run + (double) k - ts.local); ts.partWant = kNoPart; next = 1.0e9; comes = kNoPart; }
            ts.partScan = (double) (here + 1);
        }
        for (auto& s : steps) { double k = s.line + std::ceil ((ts.partScan - s.line) / pat.lines - 1.0e-9) * pat.lines; if (k - ts.local < next) { next = k - ts.local; comes = s.clip; } }
    }
    if (const auto* p = partOf (t, ts.part.row); p != nullptr && p->once && ts.part.start + p->lines - ts.run < next) { next = ts.part.start + p->lines - ts.run; comes = -1; }
    ts.partEnd = ts.run + std::min (left, next); partNext[(size_t) t] = ts.partWant; partPos[(size_t) t] = 0; if (const auto* p = partOf (t, ts.part.row)) partPos[(size_t) t] = std::fmod (std::max (0.0, ts.run - ts.part.start), (double) p->lines);
    ts.partSoon = comes; return comes == kNoPart || linc <= 0 ? 1 << 30 : std::max (1, (int) std::ceil (std::min (1.0e9, next / linc) - 1.0e-4));
}
// The song starts or jumps: which clip would be playing here, and where in it, had it come all the way? The last step before this place says so; without one it is what was started by hand.
void Engine::chasePart (int t, double lines)
{
    auto& ts = tracks[(size_t) t]; const auto& tr = song->tracks[(size_t) t]; const auto& cells = tr.code; ts.run = ts.local; ts.partScan = ts.scan; ts.partWant = kNoPart; ts.partEnd = 1.0e18; partNext[(size_t) t] = kNoPart; if (! song->has (t)) return;
    int row = kNoPart; double start = 0;
    auto last = [&] (const Pattern& p, double end, double from) // the last step of this pattern before `end`, which stands `from` lines away from here
    {
        double best = -1; for (auto& s : p.tracks[(size_t) t].code) { const double k = s.line + std::floor ((end - 1.0e-6 - s.line) / p.lines) * p.lines; if (k >= 0 && k > best) { best = k; row = s.clip; start = ts.local + from + k; } } return best >= 0;
    };
    bool found = last (*song->patterns[(size_t) currentPattern()], ts.partScan, -ts.local);
    if (! found && songMode && tr.sync && ! song->order.empty()) { double back = -ts.local; for (int i = std::min ((int) seqPos, (int) song->order.size()) - 1; i >= 0 && ! found; --i) { const auto& p = *song->patterns[(size_t) song->order[(size_t) i]]; const double long_ = p.lines * tr.ratio (master()); back -= long_; found = last (p, long_, back); } }
    if (! found && cells.part (cells.playing) != nullptr) { row = cells.playing; start = ts.local - lines * tr.ratio (master()); }
    changePart (t, row, start); if (const auto* p = partOf (t, ts.part.row)) { const double q = ts.run - ts.part.start; ts.part.scan = std::max (0.0, q - std::max (0.0, ts.local - ts.scan)); if (p->once && q >= p->lines) changePart (t, -1, ts.run); }
}
void Engine::collectPart (int t, double linc, int n)
{
    auto& ts = tracks[(size_t) t]; const auto& p = *partOf (t, ts.part.row); const bool on = song->plays (t, Song::code, currentPattern()) && ! partsHushed; if (! on && ts.partOn) for (int c = 0; c < kCols; ++c) addEvent (t, { 0, 1, c, 0, -1, 0, 0, 0, false }); ts.partOn = on;
    const double at = ts.run - ts.part.start; double end = std::min (at + linc * n, ts.partEnd - ts.part.start - 1.0e-9); if (p.once) end = std::min (end, (double) p.lines);
    if (on && end > ts.part.scan) { const double local = std::exchange (ts.local, at), scan = std::exchange (ts.scan, ts.part.scan); const long skip = std::exchange (ts.skipLine, ts.partSkip); std::swap (ts.skipNotes, ts.partSkips); collect (t, p.body, p.lines, end, linc, n, kCols); std::swap (ts.skipNotes, ts.partSkips); ts.local = local; ts.scan = scan; ts.skipLine = skip; }
    ts.part.scan = std::max (ts.part.scan, end);
}
void Engine::playPart (int t, const StackClip& p, double q, double linc, float* l, float* r, int n, float& gain, float to)
{
    const auto* c = p.audio(); const float by = 1.0f / (0.004f * (float) rate); if (c == nullptr) { gain = to; return; } const double len = p.lines; const bool over = c->endLine() > len + 1.0e-6;
    for (int done = 0; done < n;)
    {
        if (p.once && q >= len) return; double pos = p.once ? q : std::fmod (std::max (0.0, q), len); if (! p.once && len - pos < linc * 1.0e-3) pos = 0;
        const int m = juce::jlimit (1, std::min (kChunk, n - done), (int) std::min (1.0e9, std::ceil ((len - pos) / linc - 1.0e-4)));
        if (pos < c->endLine() || song->tracks[(size_t) t].twinStay)
        {
            float bl[kChunk], br[kChunk]; double at[kChunk]; readClip (t, *c, pos, linc, bl, br, at, m);
            for (int i = 0; i < m; ++i)
            {
                gain = gain < to ? std::min (to, gain + by) : std::max (to, gain - by); const double k = std::abs (at[i]) < 1.0e-4 ? 0.0 : at[i]; if (k < 0 || k >= c->length) continue; float g = clipGain (*c, k) * gain;
                if (over) g *= (float) juce::jlimit (0.0, 1.0, (len - pos - linc * i) / linc / 96.0); l[done + i] += g * bl[i]; r[done + i] += g * br[i];
            }
        }
        else gain = to; done += m; q += linc * m;
    }
}
void Engine::renderPart (int t, double linc, float* l, float* r, int n)
{
    auto& ts = tracks[(size_t) t]; if (lead > 0) return; if (ts.partOld.row >= 0) { const auto* p = partOf (t, ts.partOld.row); if (p != nullptr && p->sound) playPart (t, *p, ts.run - ts.partOld.start, linc, l, r, n, ts.partOld.gain, 0); if (p == nullptr || ts.partOld.gain <= 0 || ! p->sound) ts.partOld = {}; }
    if (const auto* p = partOf (t, ts.part.row); p != nullptr && p->sound) playPart (t, *p, ts.run - ts.part.start, linc, l, r, n, ts.part.gain, song->plays (t, Song::code, currentPattern()) && ! partsHushed ? 1.0f : 0.0f);
}

// ---------------------------------------------------------------- to and from the grid and the twinlane
namespace stack
{
double linesPerSecond (const Song& s, int t) { return s.bpm * s.lpb / 60.0 * s.tracks[(size_t) t].ratio (s.bpm); }
static double twinToLane (const Song& s, int t) { const auto& tr = s.tracks[(size_t) t]; return tr.ratio (s.bpm) / std::max (1.0e-9, tr.twinRatio (s.bpm)); } // lines of the lane for one of its twinlane
StackClipPtr emptyNotes (int n) { return std::make_shared<StackClip> (n, false); } StackClipPtr emptySound (int n) { return std::make_shared<StackClip> (n, true); }
StackClipPtr notesFrom (const Song& s, Place a, int from, int to)
{
    const auto& p = *s.patterns[(size_t) a.pattern]; const auto& t = p.tracks[(size_t) a.track]; from = juce::jlimit (0, p.lines - 1, from); to = juce::jlimit (from, p.lines - 1, to); auto c = std::make_shared<StackClip> (to - from + 1); int notes = 0; std::map<std::pair<int, int>, int> inst; for (auto& n : roll::notes (t, p.lines)) inst[{ n.line, n.col }] = n.inst;
    std::array<bool, kCols> begun {}; for (int l = from; l <= to; ++l) { for (int k = 0; k < kCols; ++k) { auto x = t.played (l, k); if (x.note >= 0) { ++notes; if (! std::exchange (begun[(size_t) k], true) && x.inst < 0) x.inst = inst[{ t.source (l, k), k }]; } x.step.speed = 0; c->body.cell (l - from, k) = x; } c->body.fx[(size_t) (l - from)] = t.fx[(size_t) l]; }
    if (notes == 0) return nullptr; return c;
}
static void beats (const Song& s, StackClip& c, double lines) { const int b = std::max (1, s.lpb); c.resize (std::max (1, (int) std::lround (lines / b)) * b); }
StackClipPtr soundFrom (const Song& s, int t, const Clip& from)
{
    auto c = std::make_shared<StackClip> (16, true); auto x = from; moveClip (x, 0); const double f = twinToLane (s, t); if (std::abs (f - 1) > 1.0e-9) { x.warp = nullptr; x.origin = 0; x.samplesPerLine /= f; } x.mute = false; const double lines = x.endLine(), whole = std::round (lines); c->resize (std::max (1, (int) (std::abs (lines - whole) < 0.06 ? whole : std::ceil (lines)))); c->body.clips = { x }; return c;
}
StackClipPtr soundFrom (const Song& s, int t, SamplePtr d)
{
    auto c = std::make_shared<StackClip> (16, true); Clip x; x.sample = d; x.length = d->length(); x.samplesPerLine = std::max (1.0, d->rate / linesPerSecond (s, t)); c->body.clips = { x }; beats (s, *c, x.endLine()); return c;
}
static void change (Song& s, Place a, const std::function<void (PatternTrack&, int)>& f) { auto q = std::make_shared<Pattern> (*s.patterns[(size_t) a.pattern]); f (q->tracks[(size_t) a.track], q->lines); s.patterns[(size_t) a.pattern] = q; }
int toGrid (Song& s, Place a, int line, const StackClip& c, bool repeat)
{
    int notes = 0, wide = s.tracks[(size_t) a.track].cols;
    change (s, a, [&] (PatternTrack& t, int lines)
    {
        const int end = std::min (lines, repeat ? lines : line + c.lines); t.loop = {}; // what goes over them is as long as the pattern
        for (int l = line; l < end; ++l) { const int from = (l - line) % c.lines; for (int k = 0; k < kCols; ++k) { auto x = c.body.cell (from, k); x.step.speed = t.cell (l, k).step.speed; notes += x.note >= 0; if (x.note != kEmpty) wide = std::max (wide, k + 1); t.cell (l, k) = x; } t.fx[(size_t) l] = c.body.fx[(size_t) from]; }
    });
    s.tracks[(size_t) a.track].cols = wide; for (auto& f : c.body.fx) if (f.cmd2 != 0) s.tracks[(size_t) a.track].twoFx = true; return notes;
}
int toTwinlane (Song& s, Place a, double line, const StackClip& c, bool repeat)
{
    const auto* from = c.audio(); if (from == nullptr) return 0; int made = 0; const double f = twinToLane (s, a.track), each = c.lines / f;
    change (s, a, [&] (PatternTrack& t, int lines) { for (double at = line; at < lines - 1.0e-6; at += each) { auto x = *from; if (std::abs (f - 1) > 1.0e-9) { x.warp = nullptr; x.samplesPerLine *= f; } moveClip (x, at); x.id = newClipId(); x.speed = 0; if (x.endLine() > at + each) cutEnd (x, at + each); t.overlay (x); ++made; if (! repeat) break; } });
    s.tracks[(size_t) a.track].audio = true; return made;
}
std::shared_ptr<StackClip> resized (const StackClip& c, int lines) { auto n = std::make_shared<StackClip> (c); n->resize (lines); return n; }
std::shared_ptr<StackClip> doubled (const StackClip& c)
{
    auto n = resized (c, c.lines * 2); if (n->lines != c.lines * 2) return nullptr; for (int l = 0; l < c.lines; ++l) { for (int k = 0; k < kCols; ++k) n->body.cell (l + c.lines, k) = c.body.cell (l, k); n->body.fx[(size_t) (l + c.lines)] = c.body.fx[(size_t) l]; } return n;
}
void fitSound (StackClip& c) { if (c.audio() != nullptr) stretchClip (c.body.clips[0], c.lines); }
void settle (Song& s)
{
    for (int t : s.layout)
    {
        auto& tr = s.tracks[(size_t) t]; for (auto& ref : tr.code.parts)
        {
            const auto* a = ref ? ref->audio() : nullptr; if (a == nullptr) continue; const double k = tr.twinPart() * a->sample->rate / linesPerSecond (s, t); const bool wrong = tr.twinStay ? a->speed <= 0 || a->warp || std::abs (a->speed * k / a->samplesPerLine - 1) > 1.0e-9 : a->speed != 0; if (! wrong) continue;
            auto n = std::make_shared<StackClip> (*ref); auto& c = n->body.clips[0]; if (! tr.twinStay) c.speed = 0; else { if (c.speed <= 0) c.speed = c.warp ? 1.0 : c.samplesPerLine / k; c.warp = nullptr; c.samplesPerLine = std::max (1.0e-6, c.speed * k); } ref = n;
        }
    }
}
} // namespace stack
} // namespace tl
