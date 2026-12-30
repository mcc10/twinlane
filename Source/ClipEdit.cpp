#include <atomic>
#include "ClipEdit.h"

namespace tl
{
static void even (Clip& c) { if (! c.warp) return; const double lines = std::max (1.0e-6, c.endLine() - c.startLine); c.samplesPerLine = std::max (1.0e-6, c.length / lines); c.warp = nullptr; c.origin = c.startLine; } // forget how the tempo moved while it was recorded
static void trimFades (Clip& c) { c.fadeIn = juce::jlimit (0, c.length, c.fadeIn); c.fadeOut = juce::jlimit (0, c.length - c.fadeIn, c.fadeOut); }

void cutStart (Clip& c, double line)
{
    const int end = c.offset + c.length, at = juce::jlimit (0, std::max (0, end - kLeastClip), (int) std::llround (c.frameAt (std::max (0.0, line)))); if (at == c.offset) return;
    const double begins = c.lineAt (at); if (begins < -1.0e-6) return; c.startLine = std::max (0.0, begins); c.offset = at; c.length = end - at; trimFades (c);
}
void cutEnd (Clip& c, double line) { const int most = c.sample->length() - c.offset; c.length = juce::jlimit (std::min (kLeastClip, most), most, (int) std::llround (c.frameAt (line)) - c.offset); trimFades (c); }
bool splitClip (const Clip& c, double line, Clip& a, Clip& b)
{
    if (line <= c.startLine || line >= c.endLine()) return false; const int cut = (int) std::llround (c.frameAt (line)) - c.offset; if (cut < kLeastClip || c.length - cut < kLeastClip) return false;
    a = b = c; a.length = cut; a.fadeOut = 0; b.offset += cut; b.length -= cut; b.startLine = line; b.fadeIn = 0; b.id = 0; trimFades (a); trimFades (b); return true;
}
bool joinClips (Clip& a, const Clip& b)
{
    if (a.sample != b.sample || a.warp != b.warp || std::abs (a.offset + a.length - b.offset) > 2 || std::abs (a.endLine() - b.startLine) > 0.01 || std::abs (a.samplesPerLine / b.samplesPerLine - 1) > 1.0e-6 || a.pitch != b.pitch) return false;
    a.length = b.offset + b.length - a.offset; a.fadeOut = b.fadeOut; return true;
}
void moveClip (Clip& c, double line) { c.origin += line - c.startLine; c.startLine = line; }
void stretchClip (Clip& c, double end)
{
    even (c); const double was = c.samplesPerLine; c.samplesPerLine = juce::jlimit (was / 64, was * 64, c.length / std::max (0.05, end - c.startLine)); if (c.speed > 0) c.speed *= c.samplesPerLine / was;
}
void turnClip (Clip& c)
{
    even (c); auto d = std::make_shared<SampleData> (*c.sample); for (int ch = 0; ch < d->audio.getNumChannels(); ++ch) d->audio.reverse (ch, 0, d->length()); d->buildPeaks();
    d->name = d->name.endsWith (" backwards") ? d->name.dropLastCharacters (10) : d->name + " backwards"; c.offset = d->length() - c.offset - c.length; c.sample = d; std::swap (c.fadeIn, c.fadeOut);
}
void levelClip (Clip& c, float peak) { const int n = std::min (c.length, c.sample->length() - c.offset); if (n <= 0) return; if (const float m = c.sample->audio.getMagnitude (c.offset, n); m > 1.0e-5f) c.gain = juce::jlimit (0.0f, 16.0f, peak / m); }

static double linesPerSecond (const Song& s, int t) { return s.bpm * s.lpb / 60.0 * s.tracks[(size_t) t].twinRatio (s.bpm); }
double clipSpeed (const Clip& c, const Song& s, int t) { const double spl = c.warp ? c.length / std::max (1.0e-6, c.endLine() - c.startLine) : c.samplesPerLine; return spl * linesPerSecond (s, t) / c.sample->rate; }
void setClipSpeed (Clip& c, const Song& s, int t, double v) { even (c); v = juce::jlimit (0.05, 8.0, v); c.samplesPerLine = v * c.sample->rate / linesPerSecond (s, t); if (c.speed > 0) c.speed = v / s.tracks[(size_t) t].twinPart(); }
void clipToTrack (Clip& c, const Song& s, int from, int to)
{
    if (from == to) return; const double v = clipSpeed (c, s, from), a = linesPerSecond (s, from), b = linesPerSecond (s, to); if (std::abs (a / b - 1) > 1.0e-9) { even (c); c.samplesPerLine = v * c.sample->rate / b; } c.speed = 0; // counted again where it lands
}
SamplePtr clipSample (const Clip& c)
{
    auto d = std::make_shared<SampleData>(); d->rate = c.sample->rate; d->name = c.sample->name; const int n = std::max (0, std::min (c.length, c.sample->length() - c.offset)); d->audio.setSize (c.sample->audio.getNumChannels(), n);
    Clip whole = c; whole.offset = 0; for (int ch = 0; ch < d->audio.getNumChannels(); ++ch) { auto* to = d->audio.getWritePointer (ch); const auto* from = c.sample->audio.getReadPointer (ch, c.offset); for (int i = 0; i < n; ++i) to[i] = from[i] * clipGain (whole, i); }
    d->buildPeaks(); return d;
}
void changeClips (Pattern& p, const std::set<int>& ids, const std::function<void (Clip&, int)>& f) { for (int t = 0; t < kTracks; ++t) for (auto& c : p.tracks[(size_t) t].clips) if (ids.count (c.id)) { f (c, t); trimFades (c); } }
void takeClips (Pattern& p, const std::set<int>& ids) { for (auto& t : p.tracks) std::erase_if (t.clips, [&] (const Clip& c) { return ids.count (c.id) > 0; }); }

static bool there (const Song& s, Place a) { return a.pattern >= 0 && a.pattern < (int) s.patterns.size() && a.track >= 0 && a.track < kTracks; }
static void changeLane (Song& s, Place a, const std::function<void (PatternTrack&, int)>& f) { if (! there (s, a)) return; auto q = std::make_shared<Pattern> (*s.patterns[(size_t) a.pattern]); f (q->tracks[(size_t) a.track], q->lines); s.patterns[(size_t) a.pattern] = q; }
int notesOn (const Song& s, Place a) { int n = 0; if (there (s, a)) for (auto& c : s.patterns[(size_t) a.pattern]->tracks[(size_t) a.track].cells) n += c.note >= 0; return n; }
int clipsOn (const Song& s, Place a) { return there (s, a) ? (int) s.patterns[(size_t) a.pattern]->tracks[(size_t) a.track].clips.size() : 0; }
void clearNotes (Song& s, Place a) { changeLane (s, a, [] (PatternTrack& t, int) { std::fill (t.cells.begin(), t.cells.end(), Cell()); std::fill (t.fx.begin(), t.fx.end(), Fx()); }); }
static bool gridOn (const PatternTrack& t) { for (auto& c : t.cells) if (! c.empty()) return true; for (auto& f : t.fx) if (f.any()) return true; return false; }
bool gridAnywhere (const Song& s, int track) { for (auto& p : s.patterns) if (gridOn (p->tracks[(size_t) track])) return true; return false; }
int clearNotesEverywhere (Song& s, int track) { int n = 0; for (int k = 0; k < (int) s.patterns.size(); ++k) if (gridOn (s.patterns[(size_t) k]->tracks[(size_t) track])) { clearNotes (s, { k, track }); ++n; } return n; }
void clearClips (Song& s, Place a) { changeLane (s, a, [] (PatternTrack& t, int) { t.clips.clear(); }); }

int sendNotes (Song& s, Place from, Place to, bool add, bool keep)
{
    if (from == to || ! there (s, from) || ! there (s, to)) return 0; const auto source = s.patterns[(size_t) from.pattern]; const auto& a = source->tracks[(size_t) from.track]; int n = 0, wide = 1; bool two = false;
    if (! add) clearNotes (s, to);
    changeLane (s, to, [&] (PatternTrack& b, int lines)
    {
        int first = 0; for (int l = 0; l < lines; ++l) for (int c = first; c < kCols; ++c) if (! b.cell (l, c).empty()) first = c + 1; // the columns that are in use there
        wide = std::max (1, first);
        for (int l = 0; l < std::min (lines, source->lines); ++l)
        {
            for (int c = 0; c < kCols; ++c)
            {
                const auto& x = a.cell (l, c); if (x.empty()) continue; int at = first + c;
                if (at >= kCols) { for (at = 0; at < kCols && ! b.cell (l, at).empty(); ++at) {} if (at == kCols) continue; } // no columns left: wherever this step has room
                b.cell (l, at) = x; wide = std::max (wide, at + 1); n += x.note >= 0;
            }
            if (const auto& x = a.fx[(size_t) l]; x.any() && ! b.fx[(size_t) l].any()) { b.fx[(size_t) l] = x; two |= x.cmd2 != 0; }
        }
    });
    auto& tr = s.tracks[(size_t) to.track]; tr.cols = std::max (tr.cols, wide); tr.twoFx |= two; if (! keep && n == notesOn (s, from)) clearNotes (s, from); // what found no room is not thrown away
    return n;
}
int sendClips (Song& s, Place from, Place to, bool add, bool keep)
{
    if (from == to || ! there (s, from) || ! there (s, to)) return 0; const auto source = s.patterns[(size_t) from.pattern]; int n = 0; if (! add) clearClips (s, to);
    changeLane (s, to, [&] (PatternTrack& b, int lines) { for (auto c : source->tracks[(size_t) from.track].clips) { if (c.startLine >= lines || c.sample == nullptr) continue; clipToTrack (c, s, from.track, to.track); c.id = newClipId(); b.overlay (c); ++n; } });
    if (! keep && n == clipsOn (s, from)) clearClips (s, from); return n;
}

std::set<int> clipsEverywhere (const Song& s, int t, int* patterns, const std::set<int>& in)
{
    std::set<int> v; if (patterns) *patterns = 0; int k = -1; for (auto& p : s.patterns) { ++k; if (! in.empty() && ! in.count (k)) continue; const auto& c = p->tracks[(size_t) t].clips; for (auto& x : c) v.insert (x.id); if (patterns) *patterns += ! c.empty(); } return v;
}
static bool hasAny (const Pattern& p, const std::set<int>& ids, int t) { for (auto& c : p.tracks[(size_t) t].clips) if (ids.count (c.id)) return true; return false; }
void moveEverywhere (Song& s, std::set<int>& ids, int from, int to, double lines, bool copy, const std::set<int>& in)
{
    std::set<int> now; int k = -1; for (auto& p : s.patterns)
    {
        ++k; if (! in.empty() && ! in.count (k)) continue; if (! hasAny (*p, ids, from)) continue; auto q = std::make_shared<Pattern> (*p); std::vector<Clip> v; double first = 1.0e9, last = 0; for (auto& c : q->tracks[(size_t) from].clips) if (ids.count (c.id)) { v.push_back (c); first = std::min (first, c.startLine); last = std::max (last, c.startLine); }
        if (! copy) std::erase_if (q->tracks[(size_t) from].clips, [&] (auto& c) { return ids.count (c.id) > 0; }); const double by = juce::jlimit (-first, std::max (-first, q->lines - 0.25 - last), lines);
        for (auto& c : v) { clipToTrack (c, s, from, to); moveClip (c, c.startLine + by); if (copy) c.id = newClipId(); now.insert (c.id); q->tracks[(size_t) to].overlay (c); } p = q;
    }
    ids = now;
}
void changeEverywhere (Song& s, const std::set<int>& ids, int t, const std::function<void (Clip&, int)>& f, const std::set<int>& in) { int k = -1; for (auto& p : s.patterns) if (++k, (in.empty() || in.count (k)) && hasAny (*p, ids, t)) { auto q = std::make_shared<Pattern> (*p); for (auto& c : q->tracks[(size_t) t].clips) if (ids.count (c.id)) { f (c, t); trimFades (c); } p = q; } }
void takeEverywhere (Song& s, const std::set<int>& ids, int t, const std::set<int>& in) { int k = -1; for (auto& p : s.patterns) if (++k, (in.empty() || in.count (k)) && hasAny (*p, ids, t)) { auto q = std::make_shared<Pattern> (*p); std::erase_if (q->tracks[(size_t) t].clips, [&] (auto& c) { return ids.count (c.id) > 0; }); p = q; } }

void moveInstrument (Song& s, int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= kMaxInst || to >= kMaxInst) return; { static std::atomic<int> ids { 0 }; s.moved = { ++ids, s.moved.id, from, to }; } if ((int) s.instruments.size() <= std::max (from, to)) s.instruments.resize ((size_t) std::max (from, to) + 1); auto now = [=] (int i) { return movedSlot (i, from, to); }; auto key = [&] (int k) { return isSynKey (k) ? synKey (now (synInst (k)), synMod (k), synKnob (k)) : k; };
    { auto x = s.instruments[(size_t) from]; s.instruments.erase (s.instruments.begin() + from); s.instruments.insert (s.instruments.begin() + to, x); }
    for (auto& i : s.instruments) if (i) { bool racks = false; if (i->rack) for (auto& p : i->rack->pads) racks |= p.via >= 0 || p.keys >= 0; if (i->fromRack < 0 && ! racks) continue; auto n = std::make_shared<Instrument> (*i); n->fromRack = now (n->fromRack); if (racks) { auto r = std::make_shared<Rack> (*n->rack); for (auto& p : r->pads) { p.via = now (p.via); p.keys = now (p.keys); } n->rack = r; } i = n; }
    for (auto& p : s.patterns)
    {
        bool touched = false; for (auto& t : p->tracks) { for (auto& c : t.cells) if (c.inst >= 0 && now (c.inst) != c.inst) { touched = true; break; } if (t.curves.hasSynth()) touched = true; if (touched) break; } if (! touched) continue; auto n = std::make_shared<Pattern> (*p);
        for (auto& t : n->tracks) { for (auto& c : t.cells) c.inst = now (c.inst); if (t.curves.hasSynth()) { CurveSet moved; for (auto& [k, v] : t.curves) moved[key (k)] = v; t.curves = moved; } } p = n;
    }
    for (auto& m : s.ccMap) m.param = key (m.param); for (auto& t : s.tracks) for (auto& x : t.code.parts) if (x && std::any_of (x->body.cells.begin(), x->body.cells.end(), [&] (auto& c) { return now (c.inst) != c.inst; })) { auto n = std::make_shared<StackClip> (*x); for (auto& c : n->body.cells) c.inst = now (c.inst); x = n; } for (auto& l : s.lfos) for (auto& x : l.to) x.key = key (x.key); for (auto& t : s.tracks) { t.synth.inst = now (t.synth.inst); t.synth.plays = now (t.synth.plays); } for (auto& b : s.boards) b.inst = now (b.inst); for (auto& d : s.master.patterns) d.setup.inst = now (d.setup.inst);
    decltype (s.padFx) fx; for (auto& [c, x] : s.padFx) { const int slot = (c - kPadChain) / 64, pad = (c - kPadChain) % 64; fx[padChain (now (slot), pad)] = x; } s.padFx = fx; s.eachChain ([&] (int, int, FxChain& c) { for (auto& x : c) if (x.ear >= kEarPad) x.ear = earPad (now ((x.ear - kEarPad) / 64), (x.ear - kEarPad) % 64); });
}
}
