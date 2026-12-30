#include "Score.h"
#include "Roll.h"

// Writing on the page of sheet music. The grid stays the only place where notes are kept: what is moved, added or taken out here is moved, added or taken out there.
namespace tl
{
using juce::String;
NoteRef NoteRef::read (const String& id) { NoteRef r; if (! id.startsWith ("tw")) return r; const auto w = juce::StringArray::fromTokens (id.substring (2), "_", ""); if (w.size() < 3) return r; r.track = w[0].getIntValue(); r.pitch = w[1].getIntValue(); r.tick = w[2].getIntValue(); return r; }
struct Spot { int pattern = -1, block = 0; double line = 0, start = 0; }; // start: of the block, in lines from the start of the song
static Spot spotAt (const Song& s, double quarters)
{
    Spot p; double l = quarters * s.lpb; for (size_t i = 0; i < s.order.size(); ++i) { const int n = s.patterns[(size_t) s.order[i]]->lines; if (l < n - 1.0 / 512) { p.pattern = s.order[i]; p.block = (int) i; p.line = std::max (0.0, l); return p; } l -= n; p.start += n; } return p;
}
static bool ownTime (const Song& s, int t) { return ! s.tracks[(size_t) t].sync || std::abs (s.tracks[(size_t) t].ratio (s.bpm) - 1) > 1.0e-6; }
static const char* const kOwnTime = "This channel has a tempo of its own, so its notes can only be changed in the grid", *const kGone = "This note is made by a repeat or an effect. Change it in the grid", *const kFull = "There is no room for it: every note column is taken there";
static bool find (const Song& s, const NoteRef& r, Spot& p, roll::Note& out)
{
    if (! s.has (r.track)) return false; p = spotAt (s, r.at()); if (p.pattern < 0) return false; const auto& q = *s.patterns[(size_t) p.pattern]; int best = 1000; for (auto& n : roll::notes (q.tracks[(size_t) r.track], q.lines)) if (std::abs (n.at - p.line) < 0.02) if (const int d = std::abs (n.cell.note - r.pitch); d < best) { best = d; out = n; } return best < 1000;
}
static std::shared_ptr<Pattern> open (Song& s, int pattern) { auto n = std::make_shared<Pattern> (*s.patterns[(size_t) pattern]); s.patterns[(size_t) pattern] = n; return n; }
static bool place (Song& s, int t, const Spot& p, double lines, const Cell& c, int want)
{
    auto q = open (s, p.pattern); const int col = roll::put (q->tracks[(size_t) t], q->lines, p.line, lines <= 0 ? 0 : std::min (lines, q->lines - p.line), c, want); if (col < 0) return false; auto& cols = s.tracks[(size_t) t].cols; cols = std::max (cols, col + 1); return true;
}
double noteLength (const Song& s, const NoteRef& r) { Spot p; roll::Note n; return find (s, r, p, n) ? n.length() / s.lpb : 0; }
String moveNote (Song& s, NoteRef& r, int pitch, double at, double length)
{
    if (s.has (r.track) && ownTime (s, r.track)) return kOwnTime; Spot from; roll::Note n; if (! find (s, r, from, n)) return kGone; const Spot to = std::abs (at - r.at()) < 1.0e-6 ? from : spotAt (s, std::max (0.0, at)); if (to.pattern < 0) return "That is after the end of the song"; Song trial (s);
    auto c = roll::take (open (trial, from.pattern)->tracks[(size_t) r.track], trial.patterns[(size_t) from.pattern]->lines, n.line, n.col); c.note = juce::jlimit (0, 127, c.note + pitch - r.pitch); const int moved = c.note - n.cell.note; if (! place (trial, r.track, to, length < 0 ? (n.open ? 0.0 : n.length()) : length * s.lpb, c, n.col)) return kFull;
    s = std::move (trial); r.pitch += moved; r.tick = (int) std::llround ((to.start + std::round (to.line * 256) / 256) / s.lpb * NoteRef::kTicks); return {};
}
String removeNote (Song& s, const NoteRef& r)
{
    if (s.has (r.track) && ownTime (s, r.track)) return kOwnTime; Spot p; roll::Note n; if (! find (s, r, p, n)) return kGone; auto q = open (s, p.pattern); roll::take (q->tracks[(size_t) r.track], q->lines, n.line, n.col); return {};
}
String addNote (Song& s, NoteRef& r, double length, int selected)
{
    if (! s.has (r.track)) return "Which channel?"; if (ownTime (s, r.track)) return kOwnTime; const auto p = spotAt (s, r.at()); if (p.pattern < 0) return "That is after the end of the song"; int inst = -1; double near = 1.0e9;
    for (size_t k = 0; k < s.patterns.size(); ++k) for (auto& n : roll::notes (s.patterns[k]->tracks[(size_t) r.track], s.patterns[k]->lines)) if (const double d = std::abs (n.at - p.line) + ((int) k == p.pattern ? 0 : 10000); n.inst >= 0 && d < near) { near = d; inst = n.inst; } // what plays closest to it
    Cell c; c.note = juce::jlimit (0, 127, r.pitch); c.inst = inst >= 0 ? inst : selected; c.vol = 100; Song trial (s); if (! place (trial, r.track, p, std::max (1.0 / 8, length * s.lpb), c, 0)) return kFull; s = std::move (trial); r.pitch = c.note; r.tick = (int) std::llround ((p.start + std::round (p.line * 256) / 256) / s.lpb * NoteRef::kTicks); return {};
}
}
