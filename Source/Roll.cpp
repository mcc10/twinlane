#include "Roll.h"
namespace tl::roll
{
static double timeOf (const PatternTrack& t, int line, int col) { return line + juce::jlimit (0, 255, t.cell (line, col).delay) / 256.0; }
static int nextIn (const PatternTrack& t, int lines, int line, int col) { for (int l = line + 1; l < lines; ++l) if (t.cell (l, col).note != kEmpty) return l; return -1; }
static int lastIn (const PatternTrack& t, int line, int col) { for (int l = line - 1; l >= 0; --l) if (t.cell (l, col).note != kEmpty) return l; return -1; }
static Note noteAt (const PatternTrack& t, int lines, int line, int col)
{
    Note n; n.line = line; n.col = col; n.cell = t.cell (line, col); n.at = timeOf (t, line, col); const int next = nextIn (t, lines, line, col); const float len = n.cell.step.len;
    n.end = next < 0 ? std::max ((double) lines, n.at + 1.0 / 256) : timeOf (t, next, col); if (len > 0) n.end = next < 0 ? n.at + len : std::min (n.end, n.at + len); n.open = next < 0 && len <= 0;
    n.inst = n.cell.inst; for (int l = line - 1; n.inst < 0 && l >= 0; --l) n.inst = t.cell (l, col).inst; return n;
}
static void keepInst (PatternTrack& t, int lines, int line, int col) // the next note goes on with the instrument it had
{
    for (int l = line + 1; l < lines; ++l) { auto& c = t.cell (l, col); if (c.inst >= 0) return; if (c.note >= 0) { c.inst = noteAt (t, lines, l, col).inst; return; } }
}
std::vector<Note> notes (const PatternTrack& t, int lines)
{
    std::vector<Note> v; for (int l = 0; l < lines; ++l) for (int c = 0; c < kCols; ++c) if (t.cell (l, c).note >= 0) v.push_back (noteAt (t, lines, l, c)); return v;
}
Cell take (PatternTrack& t, int lines, int line, int col)
{
    if (t.cell (line, col).note < 0) return {}; const auto me = noteAt (t, lines, line, col); Cell out = me.cell; out.inst = me.inst; out.step.speed = 0;
    if (const int b = lastIn (t, line, col); b >= 0 && t.cell (b, col).note >= 0) if (const auto was = noteAt (t, lines, b, col); was.cell.step.len <= 0 || was.at + was.cell.step.len > me.at) t.cell (b, col).step.len = (float) (me.at - was.at); // this note was its end
    keepInst (t, lines, line, col); const int next = nextIn (t, lines, line, col);
    if (next >= 0 && t.cell (next, col).note == kOff) { const float s = t.cell (next, col).step.speed; t.cell (next, col) = {}; t.cell (next, col).step.speed = s; }
    const float speed = t.cell (line, col).step.speed; t.cell (line, col) = {}; t.cell (line, col).step.speed = speed; return out; // a speed belongs to the lane
}
int put (PatternTrack& t, int lines, double at, double length, Cell c, int want)
{
    long ticks = std::lround (at * 256); if (ticks < 0) ticks = 0; const int line = (int) (ticks / 256); if (line >= lines) return -1; c.delay = (int) (ticks % 256); at = ticks / 256.0; const double slack = 1.0 / 512;
    auto fits = [&] (int col, bool cut)
    {
        const auto& here = t.cell (line, col); if (here.note != kEmpty || t.loop[(size_t) col] > 0) return false;
        if (const int b = lastIn (t, line, col); b >= 0 && t.cell (b, col).note >= 0) { const auto was = noteAt (t, lines, b, col); if (was.end > at + slack && ! (cut && was.open)) return false; }
        const int next = nextIn (t, lines, line, col); if (next < 0) return true; if (length <= 0) return t.cell (next, col).note != kOff; return timeOf (t, next, col) >= at + length - slack;
    };
    int col = -1; for (const bool cut : { false, true }) { if (want >= 0 && want < kCols && fits (want, cut)) col = want; for (int k = 0; k < kCols && col < 0; ++k) if (fits (k, cut)) col = k; if (col >= 0) break; } if (col < 0) return -1; keepInst (t, lines, line, col);
    const float speed = t.cell (line, col).step.speed; c.step.len = (float) std::max (0.0, length); c.step.speed = speed; t.cell (line, col) = c; return col;
}
}
