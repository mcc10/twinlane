#include "PatternText.h"
#include "MidiIn.h"
#include "Score.h"

namespace tl
{
using juce::String; using juce::StringArray;
static String plainName (const String& s) { return s.toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789#"); }
static String pitchText (int n) { static const char* k[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return String (k[n % 12]) + String (n / 12 - 1); }
static int letterOf (juce::juce_wchar c) { static const int k[] = { 9, 11, 0, 2, 4, 5, 7 }; c = juce::CharacterFunctions::toUpperCase (c); return c >= 'A' && c <= 'G' ? k[c - 'A'] : -1; }
// The pitch class at the start of s, and how many letters it took.
static int rootOf (const String& s, int& used) { used = 0; int n = s.isEmpty() ? -1 : letterOf (s[0]); if (n < 0) return -1; used = 1; if (s[1] == '#') { ++n; ++used; } else if (s[1] == 'b') { --n; ++used; } return n; }
int noteNamed (const String& in)
{
    const auto s = in.trim().replace ("-", in.trim().length() == 3 && in.trim()[1] == '-' ? "" : "-"); int used; const int n = rootOf (s, used); if (n < 0) return -1; const auto o = s.substring (used); if (o.isEmpty() || ! o.containsOnly ("-0123456789") || o.length() > 2) return -1; const int v = n + 12 * (o.getIntValue() + 1); return v >= 0 && v < 128 ? v : -1;
}
struct ChordKind { const char* name; std::vector<int> steps; };
static const std::vector<ChordKind>& chordKinds() { static const std::vector<ChordKind> k { { "maj7", { 0, 4, 7, 11 } }, { "maj9", { 0, 4, 7, 11, 14 } }, { "maj", { 0, 4, 7 } }, { "m7b5", { 0, 3, 6, 10 } }, { "m7", { 0, 3, 7, 10 } }, { "m9", { 0, 3, 7, 10, 14 } }, { "m6", { 0, 3, 7, 9 } }, { "m", { 0, 3, 7 } }, { "min", { 0, 3, 7 } }, { "dim7", { 0, 3, 6, 9 } }, { "dim", { 0, 3, 6 } }, { "aug", { 0, 4, 8 } }, { "sus2", { 0, 2, 7 } }, { "sus4", { 0, 5, 7 } }, { "add9", { 0, 4, 7, 14 } }, { "dom7", { 0, 4, 7, 10 } }, { "dom9", { 0, 4, 7, 10, 14 } }, { "power", { 0, 7 } } }; return k; }
// Cm7, F#maj7, Csus4, or with an octave in front of the kind: C3m7.
static std::vector<int> chordNamed (const String& s)
{
    int used; const int n = rootOf (s, used); if (n < 0) return {}; auto rest = s.substring (used); int oct = 3; if (rest.isNotEmpty() && juce::CharacterFunctions::isDigit (rest[0]) && rest.length() > 1) { oct = rest.substring (0, 1).getIntValue(); rest = rest.substring (1); }
    for (auto& k : chordKinds()) if (rest == k.name) { std::vector<int> v; for (int i : k.steps) if (const int x = 12 * (oct + 1) + n + i; x >= 0 && x < 128) v.push_back (x); return v; } return {};
}
struct ScaleKind { const char* name; std::vector<int> steps; };
static const std::vector<ScaleKind>& scales() { static const std::vector<ScaleKind> k { { "major", { 0, 2, 4, 5, 7, 9, 11 } }, { "minor", { 0, 2, 3, 5, 7, 8, 10 } }, { "harmonic", { 0, 2, 3, 5, 7, 8, 11 } }, { "dorian", { 0, 2, 3, 5, 7, 9, 10 } }, { "phrygian", { 0, 1, 3, 5, 7, 8, 10 } }, { "lydian", { 0, 2, 4, 6, 7, 9, 11 } }, { "mixolydian", { 0, 2, 4, 5, 7, 9, 10 } }, { "locrian", { 0, 1, 3, 5, 6, 8, 10 } }, { "pentatonic", { 0, 3, 5, 7, 10 } }, { "blues", { 0, 3, 5, 6, 7, 10 } }, { "chromatic", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } }; return k; }

const StringArray& textScales() { static const StringArray n = [] { StringArray v; for (auto& k : scales()) if (k.steps.size() < 12) v.add (k.name); return v; }(); return n; }
static int onScale (int n, const std::vector<int>& k) { const int z = (int) k.size(), oct = n >= 0 ? n / z : -((-n + z - 1) / z); return oct * 12 + k[(size_t) (n - oct * z)]; } // the nth step from the start, below it too
bool movePitches (Song& s, int pattern, int track, int by, int root, int scale)
{
    auto q = std::make_shared<Pattern> (*s.patterns[(size_t) pattern]); const std::vector<int>* k = nullptr; if (scale >= 0 && scale < textScales().size()) for (auto& x : scales()) if (textScales()[scale] == x.name) k = &x.steps; bool any = false;
    for (auto& c : q->tracks[(size_t) track].cells) if (c.note >= 0)
    {
        int n = c.note + by; if (k != nullptr) { const int from = c.note - root + 120, oct = from / 12, in = from % 12; int step = 0; while (step + 1 < (int) k->size() && (*k)[(size_t) step + 1] <= in) ++step; n = root - 120 + onScale (oct * (int) k->size() + step + by, *k) + in - (*k)[(size_t) step]; }
        if (n < 0 || n > 127) return false; any |= n != c.note; c.note = n;
    }
    if (any) s.patterns[(size_t) pattern] = q; return true;
}

// ---- what a channel plays
static int usedOn (const Song& s, int t) { std::map<int, int> n; for (auto& q : s.patterns) for (auto& c : q->tracks[(size_t) t].cells) if (c.note >= 0 && c.inst >= 0 && c.inst < (int) s.instruments.size() && s.instruments[(size_t) c.inst]) ++n[c.inst]; int best = -1, most = 0; for (auto& [i, k] : n) if (k > most) { most = k; best = i; } return best; }
static const Instrument* at (const Song& s, int i) { return i >= 0 && i < (int) s.instruments.size() ? s.instruments[(size_t) i].get() : nullptr; }
static bool drumPlug (const Instrument* i) { if (i == nullptr || ! i->plugin) return false; const auto n = (i->name + " " + i->plugin->name).toLowerCase(); return n.contains ("drum") || n.contains ("gizmo") || n.contains ("perc"); }
static bool drums (const Instrument* i) { return i != nullptr && (i->rack != nullptr || drumPlug (i)); }
static String padWord (const Pad& p) { return plainName (p.name.isNotEmpty() ? p.name : p.sample ? p.sample->name : p.lib ? p.lib->name : String()); }
static String wordFor (const Instrument* i, int note)
{
    if (i && i->rack) { const int k = i->rack->padFor (note); if (k >= 0) if (const auto w = padWord (i->rack->pads[(size_t) k]); w.isNotEmpty() && noteNamed (w) < 0 && w != "notes") { int same = 0; for (auto& p : i->rack->pads) same += padWord (p) == w; if (same == 1) return w; } }
    else if (drumPlug (i)) for (auto& k : drumKinds()) if (k.gm == note) return plainName (k.name);
    return pitchText (note);
}
static int noteFor (const Instrument* i, const String& word)
{
    if (const int n = noteNamed (word); n >= 0) return n; const auto w = plainName (word); if (w.isEmpty() || ! drums (i)) return -1;
    if (i->rack) { const auto& r = *i->rack; for (int k = 0; k < kPads; ++k) if (padWord (r.pads[(size_t) k]) == w) return r.notes[(size_t) k]; const int d = drumNamed (word); if (d >= 0) if (const int k = drumPad (r, drumKinds()[(size_t) d].gm); k >= 0) return r.notes[(size_t) k]; for (int k = 0; k < kPads; ++k) if (w.length() > 2 && padWord (r.pads[(size_t) k]).startsWith (w)) return r.notes[(size_t) k]; return -1; }
    for (auto& k : drumKinds()) if (plainName (k.name) == w) return k.gm; const int d = drumNamed (word); return d >= 0 ? drumKinds()[(size_t) d].gm : -1;
}
StringArray drumWords (const Song& s, int t, int selected)
{
    StringArray v; const int u = usedOn (s, t); const auto* i = at (s, u >= 0 ? u : selected); if (! drums (i)) return v; if (i->rack) { for (int k = 0; k < kPads; ++k) if (const auto& p = i->rack->pads[(size_t) k]; padWord (p).isNotEmpty()) v.addIfNotAlreadyThere (wordFor (i, i->rack->notes[(size_t) k])); } else for (auto& k : drumKinds()) v.add (plainName (k.name)); return v;
}

// ---- lines
struct Row { bool hits = false; int note = -1; String word; StringArray steps; }; // hits: one drum or pitch. steps: one word for each step, as in the text
static String hitText (int vol) { return vol < 0 || (vol >= 90 && vol < 112) ? "x" : vol >= 112 ? "X" : vol >= 42 && vol < 63 ? "o" : String (juce::jlimit (1, 9, juce::roundToInt (vol / 12.7))); }
static int hitVol (juce::juce_wchar c) { return c == 'x' ? 100 : c == 'X' ? 124 : c == 'o' || c == 'O' ? 52 : c >= '1' && c <= '9' ? juce::roundToInt ((c - '0') * 12.7) : -1; }
static String volText (int v) { return v < 0 || v == 100 ? String() : "@" + String (v); }
static double holdOf (const PatternTrack& t, int lines, int l, int c) // steps until the note is let go, by its length, an OFF, or the next one
{
    const auto& x = t.cell (l, c); int n = 1; while (l + n < lines && t.cell (l + n, c).note == kEmpty) ++n; return x.step.len > 0 ? std::min ((double) n, std::max (1.0, std::ceil ((double) x.step.len - 0.01))) : n;
}
static std::vector<Row> rowsOf (const Song& s, int pattern, int track)
{
    const auto& p = *s.patterns[(size_t) pattern]; const auto& t = p.tracks[(size_t) track]; const int cols = juce::jlimit (1, kCols, s.tracks[(size_t) track].cols), L = p.lines; std::map<int, int> count; const Instrument* inst = nullptr; int wide = 0;
    for (int l = 0; l < L; ++l) for (int c = 0; c < kCols; ++c) if (const auto& x = t.cell (l, c); x.note >= 0) { ++count[x.note]; wide = std::max (wide, c + 1); if (inst == nullptr) inst = at (s, x.inst); } juce::ignoreUnused (cols);
    std::vector<Row> v; if (count.empty()) return v; if (inst == nullptr) inst = at (s, usedOn (s, track));
    if (drums (inst) || count.size() == 1)
    {
        for (auto& [note, n] : count) { Row r; r.hits = true; r.note = note; r.word = wordFor (inst, note); for (int l = 0; l < L; ++l) { int vol = -2; for (int c = 0; c < kCols; ++c) if (t.cell (l, c).note == note) vol = std::max (vol, t.cell (l, c).vol); r.steps.add (vol == -2 ? "." : hitText (vol)); } v.push_back (std::move (r)); } return v;
    }
    // One line when everything that begins together also ends together, otherwise a line for each column.
    bool one = true; int until = 0; for (int l = 0; l < L && one; ++l) { double h = -1; for (int c = 0; c < wide && one; ++c) if (t.cell (l, c).note >= 0) { const double x = holdOf (t, L, l, c); double end = x; for (int n = 1; n < (int) x; ++n) for (int k = 0; k < wide; ++k) if (t.cell (l + n, k).note >= 0) { end = std::min (end, (double) n); break; } if (l < until || (end < x && t.cell (l, c).step.len > 0) || (h >= 0 && h != end)) one = false; h = end; } if (h > 0) until = l + (int) h; }
    for (int k = 0; k < (one ? 1 : wide); ++k)
    {
        Row r; r.word = "notes"; int held = 0; for (int l = 0; l < L; ++l)
        {
            StringArray in; int vol = -1, hold = 0; for (int c = one ? 0 : k; c < (one ? wide : k + 1); ++c) if (const auto& x = t.cell (l, c); x.note >= 0) { in.add (pitchText (x.note) + (in.isEmpty() ? String() : x.vol != vol ? volText (x.vol) : String())); if (in.size() == 1) { vol = x.vol; if (volText (vol).isNotEmpty()) in.set (0, in[0] + volText (vol)); } hold = std::max (hold, (int) holdOf (t, L, l, c)); }
            if (! in.isEmpty()) { r.steps.add (in.joinIntoString ("+")); held = hold - 1; } else if (held > 0) { r.steps.add ("-"); --held; } else r.steps.add (".");
        }
        v.push_back (std::move (r));
    }
    return v;
}
static String lineText (const Row& r, int lpb, int pad)
{
    const int bar = std::max (1, lpb * 4), n = r.steps.size(); int len = n; for (int p = bar; p < n; p += bar) if (n % p == 0) { bool same = true; for (int i = p; i < n && same; ++i) same = r.steps[i] == r.steps[i - p]; if (same) { len = p; break; } } // a line that is over sooner begins again
    int w = 1; if (! r.hits) for (auto& x : r.steps) w = std::max (w, std::min (5, x.length())); String o = r.word.paddedRight (' ', pad) + " "; for (int i = 0; i < len; ++i) { if (i > 0 && i % bar == 0) o << "| "; else if (i > 0 && r.hits && i % lpb == 0) o << " "; o << (r.hits ? r.steps[i] : r.steps[i].paddedRight (' ', w) + " "); if (r.hits && i + 1 < len && (i + 1) % bar == 0) o << " "; } return o.trimEnd();
}
String patternText (const Song& s, int pattern, int only)
{
    String o; for (int t : s.layout) { if (only >= 0 && t != only) continue; if (o.isNotEmpty()) o << "\n"; o << "[" << (s.posOf (t) + 1) << " " << s.tracks[(size_t) t].name.removeCharacters ("[]\n\r") << "]\n"; const auto v = rowsOf (s, pattern, t); int pad = 5; for (auto& r : v) pad = std::max (pad, r.word.length()); for (auto& r : v) o << lineText (r, s.lpb, pad) << "\n"; } return o;
}

// ---- reading
static StringArray words (const String& s) { auto w = StringArray::fromTokens (s, " \t,", ""); w.removeEmptyStrings(); return w; }
static bool range (const String& s, int& lo, int& hi) { const auto a = s.upToFirstOccurrenceOf ("-", false, false), b = s.contains ("-") ? s.fromFirstOccurrenceOf ("-", false, false) : a; if (a.isEmpty() || b.isEmpty() || ! (a + b).containsOnly ("0123456789")) return false; lo = a.getIntValue(); hi = b.getIntValue(); if (lo > hi) std::swap (lo, hi); return true; }
static String readRule (Row& r, const StringArray& w, int lines, int lpb, juce::Random& d) // gives what is wrong, or nothing
{
    int every = 0, hits = 0, of = 0, shift = 0, lo = 90, hi = 110, chance = 100, low = r.hits ? 0 : 3, high = 4; bool vel = false, fill = false, random = false; std::vector<int> scale; int root = 0, i = 0; auto num = [&] (int& to, int least, int most) { if (i + 1 >= w.size() || ! w[i + 1].containsOnly ("0123456789")) return false; to = w[++i].getIntValue(); return to >= least && to <= most; };
    for (; i < w.size(); ++i)
    {
        const auto x = w[i].toLowerCase(); if (x == "every") { if (! num (every, 1, 512)) return "every needs a number of steps, as in every 4"; }
        else if (x == "euclid") { if (! num (hits, 1, 256) || ! num (of, 1, 256) || hits > of) return "euclid needs hits and steps, as in euclid 5 16"; }
        else if (x == "random") { random = true; if (! r.hits) { int used; if (i + 1 >= w.size() || (root = rootOf (w[i + 1], used)) < 0 || used != w[i + 1].length()) return "random needs a key, as in random C minor"; ++i; for (auto& k : scales()) if (i + 1 < w.size() && w[i + 1].equalsIgnoreCase (k.name)) scale = k.steps; if (scale.empty()) { StringArray n; for (auto& k : scales()) n.add (k.name); return "The scales are " + n.joinIntoString (", "); } ++i; } }
        else if (x == "shift") { if (! num (shift, 0, 512)) return "shift needs a number of steps"; } else if (x == "vel") { if (i + 1 >= w.size() || ! range (w[++i], lo, hi) || hi > 127 || lo < 1) return "vel needs 1 to 127, or a range such as 60-100"; vel = true; }
        else if (x == "chance") { if (i + 1 >= w.size() || ! w[i + 1].trimCharactersAtEnd ("%").containsOnly ("0123456789")) return "chance needs a percentage, as in chance 60"; chance = juce::jlimit (0, 100, w[++i].getIntValue()); }
        else if (x == "octave" || x == "octaves") { if (i + 1 >= w.size() || ! range (w[++i], low, high) || high > 9) return "octave needs 0 to 9, or a range such as 2-4"; } else if (x == "fill") { fill = true; if (i + 1 < w.size() && w[i + 1].equalsIgnoreCase ("last")) ++i; }
        else return w[i].quoted() + " is not known here. A rule has every, euclid or random, then vel, chance, shift, octave or fill";
    }
    if (every == 0 && of == 0) every = random ? 1 : 0; if (every == 0 && of == 0) return "Say every, euclid or random"; if (! r.hits && scale.empty()) return "Notes need random with a key, as in random C minor every 2"; if (random && chance == 100 && r.hits) chance = 50;
    const int bar = std::max (1, lpb * 4); for (int l = 0; l < lines; ++l)
    {
        const int k = ((l - shift) % (of > 0 ? of : every) + (of > 0 ? of : every)) % (of > 0 ? of : every); bool on = of > 0 ? (k * hits) % of < hits : k == 0; on = on && d.nextInt (100) < chance; int v = lo + d.nextInt (hi - lo + 1); if (! vel) v = 100; if (fill && l >= lines - lpb && bar <= lines) { on = true; v = 60 + 64 * (l - (lines - lpb) + 1) / lpb; }
        if (! on) { r.steps.add ("."); continue; } if (r.hits) { r.steps.add ("=" + String (v)); continue; } const int n = 12 * (low + d.nextInt (high - low + 1) + 1) + root + scale[(size_t) d.nextInt ((int) scale.size())]; r.steps.add (pitchText (juce::jlimit (0, 127, n)) + volText (v));
    }
    return {};
}
// from C3  0 . +3 - -2@80 0+3+7: pitches counted from one, in semitones or, with a scale behind it, in steps of that scale. It becomes a line of notes.
static String readFrom (Row& r, const StringArray& w)
{
    const int start = w.size() > 1 ? noteNamed (w[1]) : -1; if (start < 0) return "from needs a pitch to count from, as in from C3  0 . +3 . +7 . -2 ."; int i = 2; const std::vector<int>* k = nullptr; bool named = false; if (i < w.size() && juce::CharacterFunctions::isLetter (w[i][0])) { for (auto& x : scales()) if (w[i].equalsIgnoreCase (x.name)) { named = true; if (x.steps.size() < 12) k = &x.steps; } if (! named) return w[i].quoted() + " is not a scale. The scales are " + textScales().joinIntoString (", "); ++i; }
    for (; i < w.size(); ++i)
    {
        const auto x = w[i]; if (x == "|") continue; if (x == "." || x == "-") { r.steps.add (x); continue; } StringArray notes; auto c = x.getCharPointer(); while (! c.isEmpty())
        {
            const int sign = *c == '-' ? -1 : 1; if (*c == '-' || *c == '+') ++c; String n, v; while (juce::CharacterFunctions::isDigit (*c) && n.length() < 4) { n << String::charToString (*c); ++c; } if (*c == '@') { ++c; while (juce::CharacterFunctions::isDigit (*c) && v.length() < 4) { v << String::charToString (*c); ++c; } if (v.isEmpty() || v.getIntValue() > 127) return x.quoted() + ": after @ comes a velocity from 1 to 127"; }
            if (n.isEmpty() || (! c.isEmpty() && *c != '+' && *c != '-')) return x.quoted() + " is not a step here. Say how far from the start: 0, +3, -2, 0+3+7, with . for a rest and - to hold"; const int d = sign * n.getIntValue(), to = start + (k != nullptr ? onScale (d, *k) : d); if (to < 0 || to > 127) return x.quoted() + " is out of range"; notes.add (pitchText (to) + (v.isEmpty() ? String() : "@" + v));
        }
        r.steps.add (notes.joinIntoString ("+"));
    }
    if (r.steps.isEmpty()) r.steps.add ("."); return {};
}
static bool isRule (const String& w) { for (auto* k : { "every", "euclid", "random" }) if (w.equalsIgnoreCase (k)) return true; return false; }
static std::vector<int> notesIn (const String& token, std::vector<int>& vols) // C4+E4@80, Cm7@90
{
    std::vector<int> v; int vol = 100; for (auto part : StringArray::fromTokens (token, "+", "")) { if (part.contains ("@")) { const auto n = part.fromFirstOccurrenceOf ("@", false, false); if (n.isEmpty() || ! n.containsOnly ("0123456789") || n.getIntValue() > 127) return {}; vol = std::max (1, n.getIntValue()); part = part.upToFirstOccurrenceOf ("@", false, false); } if (const int n = noteNamed (part); n >= 0) { v.push_back (n); vols.push_back (vol); continue; } const auto c = chordNamed (part); if (c.empty()) return {}; for (int n : c) { v.push_back (n); vols.push_back (vol); } } return v;
}

bool writePatternText (Song& s, int pattern, const String& text, const String& before, int selected, juce::uint32 dice, std::vector<TextError>& errors)
{
    struct Part { int track = -1, line = 0; StringArray lines; }; auto parts = [&] (const String& in, bool tell)
    {
        std::vector<Part> v; const auto all = StringArray::fromLines (in); for (int i = 0; i < all.size(); ++i)
        {
            const auto l = all[i].upToFirstOccurrenceOf ("//", false, false).trim(); if (! l.startsWithChar ('[')) { if (! v.empty()) v.back().lines.add (l); else if (l.isNotEmpty() && tell) errors.push_back ({ i, "Begin with the channel, such as [1 Drums]" }); continue; }
            Part p; p.line = i; p.lines.add (l.fromFirstOccurrenceOf ("]", false, false).trim()); const auto name = l.substring (1).upToFirstOccurrenceOf ("]", false, false).trim(); const int n = name.getIntValue(); if (n >= 1 && n <= (int) s.layout.size()) p.track = s.layout[(size_t) n - 1]; else for (int t : s.layout) if (s.tracks[(size_t) t].name.equalsIgnoreCase (name)) p.track = t; if (p.track < 0 && tell) errors.push_back ({ i, "There is no channel " + name.quoted() }); v.push_back (std::move (p));
        }
        return v;
    };
    const auto now = parts (text, true), was = parts (before, false); bool changed = false; const int L = s.patterns[(size_t) pattern]->lines; std::set<int> seen;
    for (auto& p : now)
    {
        if (p.track < 0) continue; if (! seen.insert (p.track).second) { errors.push_back ({ p.line, "This channel is in the text twice" }); continue; }
        const int u = usedOn (s, p.track), inst = u >= 0 ? u : selected; const auto* ins = at (s, inst); std::vector<Row> rows; bool bad = false; auto wrong = [&] (int k, const String& w) { errors.push_back ({ p.line + k, w }); bad = true; };
        bool same = false; for (auto& q : was) if (q.track == p.track) { auto a = p.lines, b = q.lines; a.removeEmptyStrings(); b.removeEmptyStrings(); same = a == b; }
        for (int k = 0; k < p.lines.size(); ++k)
        {
            const auto l = p.lines[k]; if (l.isEmpty()) continue; Row r; r.word = l.initialSectionNotContaining (" \t:"); const auto rest = l.substring (r.word.length()).trimCharactersAtStart (" \t:").trim(); const auto w = words (rest); const bool from = r.word.equalsIgnoreCase ("from") || (! w.isEmpty() && w[0].equalsIgnoreCase ("from")); if (from || r.word.equalsIgnoreCase ("notes") || r.word.equalsIgnoreCase ("chords")) r.hits = false; else { r.hits = true; r.note = noteFor (ins, r.word); if (r.note < 0) { wrong (k, drums (ins) ? "No drum is called " + r.word.quoted() + " here" : r.word.quoted() + " is not a note. Use notes, or a pitch such as C3"); continue; } for (auto& o : rows) if (o.hits && o.note == r.note) { wrong (k, r.word.quoted() + " has a line already"); break; } }
            if (w.isEmpty() && ! from) { r.steps.add ("."); rows.push_back (std::move (r)); continue; }
            if (from) { auto all = w; if (r.word.equalsIgnoreCase ("from")) all.insert (0, "from"); if (const auto e = readFrom (r, all); e.isNotEmpty()) { wrong (k, e); continue; } } else if (isRule (w[0])) { juce::Random d ((juce::int64) dice * 7919 + (r.word + rest).hashCode64()); if (const auto e = readRule (r, w, L, s.lpb, d); e.isNotEmpty()) { wrong (k, e); continue; } }
            else if (r.hits) { for (auto c = rest.getCharPointer(); ! c.isEmpty(); ++c) { const auto x = *c; if (x == ' ' || x == '\t' || x == '|') continue; if (x == '.' || x == '-' || x == '_') r.steps.add ("."); else if (hitVol (x) > 0) r.steps.add (String::charToString (x)); else { wrong (k, String::charToString (x).quoted() + " is not a step. Use x, X (loud), o (soft), 1 to 9, and . for nothing"); break; } } }
            else for (auto& x : w) { if (x == "|") continue; if (x == "." || x == "-") { r.steps.add (x); continue; } std::vector<int> vs; if (notesIn (x, vs).empty()) { wrong (k, x.quoted() + " is not a note or a chord. Try C4, Eb3@80, C4+E4+G4 or Cm7"); break; } r.steps.add (x); }
            if (r.steps.isEmpty()) r.steps.add ("."); if (r.steps.size() > L) { wrong (k, "This line has " + String (r.steps.size()) + " steps, and the pattern " + String (L)); continue; } rows.push_back (std::move (r));
        }
        if (bad || same || (rows.empty() && rowsOf (s, pattern, p.track).empty())) continue;

        for (auto& r : rows) { const int n = r.steps.size(); while (r.steps.size() < L) r.steps.add (r.steps[r.steps.size() - n]); } // over sooner: again from its start
        auto q = std::make_shared<Pattern> (*s.patterns[(size_t) pattern]); auto& t = q->tracks[(size_t) p.track]; auto& tr = s.tracks[(size_t) p.track]; const auto old = rowsOf (s, pattern, p.track); const bool wasHits = ! old.empty() && old[0].hits; bool any = false, hits = false, notes = false; for (auto& r : rows) (r.hits ? hits : notes) = true;
        auto wipe = [&] (Cell& c) { const float speed = c.step.speed; c = {}; c.step.speed = speed; }; auto write = [&] (Cell& c, int note, int vol, float len) { const float speed = c.step.speed; c = {}; c.note = note; c.inst = inst; c.vol = vol; c.step.len = len; c.step.speed = speed; };
        std::map<int, std::set<int>> mine; int wide = tr.cols; // which notes each step still has, by the lines with one pitch
        if (notes || ! wasHits) { bool keep = notes && ! hits && ! wasHits && old.size() == rows.size() && ! old.empty(); if (! keep) { for (auto& c : t.cells) if (c.note != kEmpty) { any = true; wipe (c); } } else // the same lines as before: only the steps that differ
            for (size_t k = 0; k < rows.size(); ++k) for (int l = 0; l < L; ++l)
            {
                auto held = [&] (const Row& r) { int n = 1; while (l + n < L && r.steps[l + n] == "-") ++n; return n; }; const auto &a = old[k].steps[l], &b = rows[k].steps[l]; const bool note = a != "." && a != "-"; if (a == b && (! note || held (old[k]) == held (rows[k]))) { if (note) rows[k].steps.set (l, "kept"); continue; }
                for (int c = rows.size() == 1 ? 0 : (int) k; c < (rows.size() == 1 ? kCols : (int) k + 1); ++c) if (t.cell (l, c).note != kEmpty) { any = true; wipe (t.cell (l, c)); }
            } }
        else for (int l = 0; l < L; ++l) for (int c = 0; c < kCols; ++c) if (auto& x = t.cell (l, c); x.note >= 0) // drums: what is still there is not touched
        {
            bool stay = false; for (auto& r : rows) if (r.hits && r.note == x.note && r.steps[l] != ".") { const auto& h = r.steps[l]; stay = h.startsWithChar ('=') ? x.vol == h.substring (1).getIntValue() : h == hitText (x.vol); } if (stay) mine[l].insert (x.note); else { any = true; wipe (x); }
        }
        for (auto& r : rows) if (r.hits) for (int l = 0; l < L; ++l)
        {
            const auto& h = r.steps[l]; if (h == "." || mine[l].count (r.note)) continue; int to = -1, home = -1; for (int m = 0; m < L && home < 0; ++m) for (int c = 0; c < kCols; ++c) if (t.cell (m, c).note == r.note) { home = c; break; }
            if (home < 0) { std::array<bool, kCols> used {}; for (int m = 0; m < L; ++m) for (int c = 0; c < kCols; ++c) used[(size_t) c] = used[(size_t) c] || t.cell (m, c).note != kEmpty; for (int c = 0; c < kCols && home < 0; ++c) if (! used[(size_t) c]) home = c; } // a drum keeps to a column of its own while there are any
            if (home >= 0 && t.cell (l, home).note == kEmpty) to = home; for (int c = 0; c < kCols && to < 0; ++c) if (t.cell (l, c).note == kEmpty) to = c; if (to < 0) continue;
            write (t.cell (l, to), r.note, h.startsWithChar ('=') ? h.substring (1).getIntValue() : hitVol (h[0]), 0); wide = std::max (wide, to + 1); any = true;
        }
        size_t line = 0; for (auto& r : rows) if (! r.hits) { const int col = (int) line++; for (int l = 0; l < L; ++l)
        {
            const auto& x = r.steps[l]; if (x == "." || x == "-" || x == "kept") continue; std::vector<int> vs; const auto ns = notesIn (x, vs); int hold = 1; while (l + hold < L && r.steps[l + hold] == "-") ++hold; const bool on = l + hold < L && r.steps[l + hold] != "."; int c = col; // held right up to the next note: that one ends it
            for (size_t k = 0; k < ns.size(); ++k) { while (c < kCols && t.cell (l, c).note != kEmpty) ++c; if (c >= kCols) break; write (t.cell (l, c), ns[k], vs[k], on && ns.size() == 1 ? 0.0f : (float) hold); wide = std::max (wide, c + 1); ++c; any = true; }
        } }
        if (! any) continue; tr.cols = juce::jlimit (1, kCols, wide); s.patterns[(size_t) pattern] = q; changed = true;
    }
    return changed;
}
}
