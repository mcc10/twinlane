#include "MidiIn.h"
#include "Score.h"
#include <set>

namespace tl
{
using juce::String;
static bool saysDrums (const String& s) { const auto n = s.toLowerCase(); for (auto* w : { "drum", "perc", "kit", "gizmo", "beat" }) if (n.contains (w)) return true; return false; }

bool readMidi (juce::InputStream& in, MidiSong& out)
{
    juce::MidiFile f; if (! f.readFrom (in) || f.getNumTracks() == 0) return false; const int format = f.getTimeFormat(); double unit = 1;
    if (format > 0) unit = 1.0 / format; else { const int fps = -(format >> 8), sub = format & 0xff; if (fps <= 0 || sub <= 0) return false; unit = 2.0 / (fps * sub); } // frames: taken as 120 beats a minute
    double first = 1.0e18; std::set<int> tempos; out = {};
    for (int t = 0; t < f.getNumTracks(); ++t) for (auto* e : *f.getTrack (t)) if (e->message.isTempoMetaEvent()) if (const double s = e->message.getTempoSecondsPerQuarterNote(); s > 0) { tempos.insert (juce::roundToInt (60 / s * 100)); if (e->message.getTimeStamp() < first) { first = e->message.getTimeStamp(); out.bpm = juce::jlimit (20.0, 999.0, std::round (6000 / s) / 100); } }
    out.changes = tempos.size() > 1;
    for (int t = 0; t < f.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence q (*f.getTrack (t)); q.updateMatchedPairs(); String name; std::map<int, MidiPart> by; std::array<int, 17> program; program.fill (-1);
        for (auto* e : q) { const auto& m = e->message; if (m.isTrackNameEvent() && name.isEmpty()) name = m.getTextFromTextMetaEvent().trim(); if (m.isProgramChange() && program[(size_t) m.getChannel()] < 0) program[(size_t) m.getChannel()] = m.getProgramChangeNumber(); }
        for (auto* e : q) if (e->message.isNoteOn()) { const double at = e->message.getTimeStamp() * unit; by[e->message.getChannel()].notes.push_back ({ at, e->noteOffObject != nullptr ? std::max (0.02, e->noteOffObject->message.getTimeStamp() * unit - at) : 0.25, e->message.getNoteNumber(), e->message.getVelocity() }); }
        for (auto& [ch, p] : by)
        {
            p.program = program[(size_t) ch]; p.drums = ch == 10 || saysDrums (name); p.name = name; if (by.size() > 1 || name.isEmpty()) { const String kind = p.drums ? String ("Drums") : p.program >= 0 ? String (juce::MidiMessage::getGMInstrumentName (p.program)) : "Channel " + String (ch); p.name = name.isEmpty() || f.getNumTracks() == 1 ? kind : name + ", " + kind; }
            out.parts.push_back (std::move (p));
        }
    }
    return ! out.parts.empty();
}
MidiPart together (const std::vector<MidiPart>& v) { MidiPart a; if (v.empty()) return a; a = v[0]; for (size_t i = 1; i < v.size(); ++i) { a.notes.insert (a.notes.end(), v[i].notes.begin(), v[i].notes.end()); a.drums &= v[i].drums; } return a; }

int drumsIn (const Song& s, int selected)
{
    auto ok = [&] (int i) { return i >= 0 && i < (int) s.instruments.size() && s.instruments[(size_t) i] && ((s.instruments[(size_t) i]->rack && std::any_of (s.instruments[(size_t) i]->rack->pads.begin(), s.instruments[(size_t) i]->rack->pads.end(), [] (auto& x) { return x.sounds(); })) || s.instruments[(size_t) i]->plugin); }; // not a rack without sounds
    auto named = [&] (int i) { return ok (i) && s.instruments[(size_t) i]->plugin && saysDrums (s.instruments[(size_t) i]->name + " " + s.instruments[(size_t) i]->plugin->name); };
    if (ok (selected) && (s.instruments[(size_t) selected]->rack || named (selected))) return selected; const int n = (int) s.instruments.size(); for (int i = 0; i < n; ++i) if (named (i)) return i; for (int i = 0; i < n; ++i) if (ok (i) && s.instruments[(size_t) i]->rack) return i; return -1;
}
String drumShort (const Instrument& i, int note)
{
    if (i.rack) { const int k = i.rack->padFor (note); if (k < 0) return {}; const auto& p = i.rack->pads[(size_t) k]; String n = p.name.isNotEmpty() ? p.name : p.sample ? p.sample->name : p.lib ? p.lib->name : String(); n = n.fromLastOccurrenceOf ("/", false, false); static const std::vector<std::pair<const char*, const char*>> known { { "closed", "HHc" }, { "open", "HHo" }, { "pedal", "HHp" }, { "kick", "Kck" }, { "snare", "Snr" }, { "clap", "Clp" }, { "rim", "Rim" }, { "crash", "Crs" }, { "ride", "Rid" }, { "cow", "Cow" }, { "hat", "Hat" }, { "shaker", "Shk" }, { "tamb", "Tmb" } }; for (auto& [w, s] : known) if (n.containsIgnoreCase (w)) return s; n = n.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"); return n.isEmpty() ? String() : (n.substring (0, 1).toUpperCase() + n.substring (1, 3)).paddedRight (' ', 3); }
    if (! i.plugin || ! saysDrums (i.name + " " + i.plugin->name)) return {}; static const std::map<int, const char*> k { { 35, "KkL" }, { 36, "Kck" }, { 37, "Rim" }, { 38, "Snr" }, { 39, "Sn2" }, { 40, "SnR" }, { 41, "FT2" }, { 42, "HHc" }, { 43, "FT1" }, { 44, "HHp" }, { 46, "HHo" }, { 47, "Tm2" }, { 48, "Tm1" }, { 49, "CrL" }, { 51, "Rid" }, { 52, "ChR" }, { 53, "Bel" }, { 54, "ChL" }, { 55, "SpL" }, { 56, "CLx" }, { 57, "CrR" }, { 58, "SpR" }, { 59, "Cr3" }, { 73, "HHf" }, { 75, "CRx" }, { 78, "HHn" }, { 80, "HHs" } }; const auto it = k.find (note); return it == k.end() ? String() : String (it->second); // as in CrocellKit's own midimap, and most kits
}
int drumPad (const Rack& r, int note)
{
    auto kindOf = [&] (int k) { const auto& p = r.pads[(size_t) k]; return drumNamed (p.name.isNotEmpty() ? p.name : p.sample ? p.sample->name : p.lib ? p.lib->name : String()); }; const int want = drumOfNote (note); if (want < 0) return -1;
    static const std::map<int, std::vector<int>> close { { 2, { 1 } }, { 3, { 1 } }, { 5, { 4 } }, { 6, { 4 } }, { 9, { 7 } }, { 10, { 7 } }, { 7, { 10, 9, 8 } }, { 8, { 7 } }, { 11, { 12, 13 } }, { 12, { 11, 13 } }, { 13, { 12, 11 } }, { 4, { 6, 5 } }, { 15, { 16 } }, { 16, { 15 } } }; // the next best thing
    for (int k = 0; k < kPads; ++k) if (kindOf (k) == want) return k; if (const auto it = close.find (want); it != close.end()) for (int o : it->second) for (int k = 0; k < kPads; ++k) if (kindOf (k) == o) return k; return -1;
}

MidiPlaced placeMidi (Song& s, const MidiPart& part, int track, int pattern, int inst)
{
    MidiPlaced r; if (part.notes.empty() || pattern < 0 || pattern >= (int) s.patterns.size()) return r; auto& tr = s.tracks[(size_t) track];
    const Rack* rack = inst >= 0 && inst < (int) s.instruments.size() && s.instruments[(size_t) inst] ? s.instruments[(size_t) inst]->rack.get() : nullptr;
    struct At { int line, delay, note, vel, col; double from, len; }; std::vector<At> v; std::map<int, int> count;
    for (auto& n : part.notes)
    {
        const double from = n.at * s.lpb; int line = (int) std::floor (from + 1.0 / 512), delay = std::max (0, juce::roundToInt ((from - line) * 256)); if (delay > 255) { ++line; delay = 0; }
        int note = n.note; if (rack != nullptr && part.drums) if (const int k = drumPad (*rack, note); k >= 0) note = rack->notes[(size_t) k]; v.push_back ({ line, delay, note, juce::jlimit (1, 127, n.vel), -1, from, rack ? 0.0 : std::max (0.1, n.len * s.lpb) }); ++count[note];
    }
    std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.line != b.line ? a.line < b.line : a.delay != b.delay ? a.delay < b.delay : a.note < b.note; });

    // Which column. Drums keep one each, the busiest first, so that a hit does not cut off another drum. Other notes go where nothing sounds any more.
    std::map<int, int> home; if (part.drums) { std::vector<std::pair<int, int>> by; for (auto& [note, n] : count) by.push_back ({ -n, note }); std::sort (by.begin(), by.end()); for (int i = 0; i < std::min ((int) by.size(), kCols - 1); ++i) home[by[(size_t) i].second] = i; if ((int) by.size() == kCols) home[by.back().second] = kCols - 1; }
    std::array<double, kCols> busy; busy.fill (-1); std::array<int, kCols> last; last.fill (-1); int wide = 1; const int homes = part.drums ? std::min ((int) count.size(), kCols) : 0;
    for (auto& x : v)
    {
        if (const auto it = home.find (x.note); it != home.end() && last[(size_t) it->second] < x.line) x.col = it->second;
        for (int k = part.drums ? kCols - 1 : 0; x.col < 0 && k >= 0 && k < kCols; k += part.drums ? -1 : 1) if (last[(size_t) k] < x.line && busy[(size_t) k] <= x.from + 0.25 && (! part.drums || k >= homes || homes == kCols)) x.col = k;
        if (x.col < 0) for (int k = 0; k < kCols; ++k) if (last[(size_t) k] < x.line && (x.col < 0 || busy[(size_t) k] < busy[(size_t) x.col])) x.col = k;
        if (x.col < 0) { ++r.lost; continue; } busy[(size_t) x.col] = x.from + x.len; last[(size_t) x.col] = x.line;
    }
    { std::array<int, kCols> to; to.fill (-1); int n = 0; std::array<bool, kCols> used {}; for (auto& x : v) if (x.col >= 0) used[(size_t) x.col] = true; for (int k = 0; k < kCols; ++k) if (used[(size_t) k]) to[(size_t) k] = n++; for (auto& x : v) if (x.col >= 0) x.col = to[(size_t) x.col]; wide = std::max (1, n); } // no empty columns between them

    // Where in the song. A block that repeats, or whose pattern comes back elsewhere, cannot hold something that goes on.
    int pos = -1; for (auto& b : s.runs()) if (s.order[(size_t) b.at] == pattern) { pos = b.end(); r.block = b.at; break; } if (pos < 0) { s.order.push_back (pattern); pos = (int) s.order.size(); r.block = pos - 1; }
    int begin = 0; size_t i = 0; const int L = s.patterns[(size_t) pattern]->lines;
    for (int now = pattern; ;)
    {
        auto q = std::make_shared<Pattern> (*s.patterns[(size_t) now]); auto& t = q->tracks[(size_t) track]; std::fill (t.cells.begin(), t.cells.end(), Cell()); std::fill (t.fx.begin(), t.fx.end(), Fx());
        for (; i < v.size() && v[i].line < begin + q->lines; ++i) { const auto& x = v[i]; if (x.col < 0) continue; auto& c = t.cell (x.line - begin, x.col); c.note = x.note; c.inst = inst; c.vol = x.vel; c.delay = x.delay; c.step.len = (float) x.len; ++r.notes; }
        begin += q->lines; s.patterns[(size_t) now] = q; r.patterns.push_back (now); if (i >= v.size()) break;
        int next = -1; if (pos < (int) s.order.size()) { const int k = s.order[(size_t) pos]; if (std::count (s.order.begin(), s.order.end(), k) == 1) next = k; }
        if (next < 0) { if (s.order.size() >= 999 || s.patterns.size() >= 999) { for (; i < v.size(); ++i) ++r.lost; break; } s.patterns.push_back (std::make_shared<Pattern> (L)); next = (int) s.patterns.size() - 1; s.order.insert (s.order.begin() + pos, next); ++r.added; }
        now = next; ++pos;
    }
    tr.cols = std::max (wide, columnsUsed (s.patterns, track)); tr.num = tr.den = 1; tr.ownBpm = false; tr.sync = true; tr.triggers = true; tr.params[pTempo] = 0.5f; return r; // on the song's own clock, or it would drift from the rest
}
}
