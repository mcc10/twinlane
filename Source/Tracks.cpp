#include "Tracks.h"
#include "SynthLibrary.h"
#include "PatternText.h"
#include <map>
#include <numeric>

namespace tl
{
using juce::String; using juce::StringArray;
static String bare (const String& s) { return s.toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789"); }
static String noComment (const String& l) { const int a = l.indexOf ("//"); return a < 0 ? l : l.substring (0, a); }
bool isTracks (const String& code)
{
    for (auto& l : StringArray::fromLines (code)) { const auto t = noComment (l).trim(); if (t.isNotEmpty()) return t == "tracks" || t.startsWith ("tracks "); } return false;
}

// ---------------------------------------------------------------- the sounds
static double number (const String& code, const String& name, double other) // the start value of an argument
{
    for (int at = 0; (at = code.indexOf (at, name)) >= 0; at += name.length())
    {
        if (at > 0 && (juce::CharacterFunctions::isLetterOrDigit (code[at - 1]) || code[at - 1] == '_')) continue; auto r = code.substring (at + name.length()).trimStart();
        if (r.startsWithChar ('=')) r = r.substring (1).trimStart(); else if (r.startsWith (".kr(") || r.startsWith (".ar(")) r = r.substring (4).trimStart(); else continue; if (r.isNotEmpty() && (juce::CharacterFunctions::isDigit (r[0]) || r[0] == '.')) return r.getDoubleValue();
    }
    return other;
}
static StringArray defNames (const String& code) { StringArray n; for (int at = 0; (at = code.indexOf (at, "SynthDef")) >= 0; at += 8) { auto r = code.substring (at + 8).trimStart(); if (r.startsWith (".new")) r = r.substring (4).trimStart(); if (! r.startsWithChar ('(')) continue; r = r.substring (1).trimStart(); if (r.startsWithChar ('\\')) n.add (r.substring (1).initialSectionContainingOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")); else if (r.startsWithChar ('"')) n.add (r.substring (1).upToFirstOccurrenceOf ("\"", false, false)); else if (r.startsWithChar ('\'')) n.add (r.substring (1).upToFirstOccurrenceOf ("'", false, false)); } return n; }
static bool ours (const String& want, TrackSound& out)
{
    const auto& l = synthLibrary(); const auto w = bare (want); if (w.isEmpty()) return false;
    for (int pass = 0; pass < 2; ++pass) for (auto& s : l) if (! s.hidden && (pass == 0) == (s.source == "Twinlane") && (bare (s.label) == w || bare (s.name) == w)) { const auto c = libraryCode (s.name); if (c.isEmpty()) continue; out.synth = s.name; out.code = c; out.freq = number (c, "freq", 220); out.level = juce::jlimit (0.02, 4.0, (double) s.gain * 0.5); return true; } return false;
}
StringArray trackSounds() { StringArray n; for (auto& s : synthLibrary()) if (s.source == "Twinlane") n.add (bare (s.label)); return n; }

// ---------------------------------------------------------------- reading a lane
struct TrackStep { double amp = 0, chance = 1; std::vector<double> notes; bool bareHit = false, degree = false; int hits = 1, hold = 0; };
struct TrackLane { String name; std::vector<TrackStep> steps; double speed = 1, chance = 1, vol = 1, gate = 0.9, per = 0, oct = 4, swing = 0, mutate = 0; int rotate = 0, root = -1; std::vector<int> scale; std::vector<std::pair<String, String>> set; double note = -1; };
struct TrackBad { String what; };

static bool isNumber (const String& s) { return s.isNotEmpty() && s.containsOnly ("0123456789.-") && s.containsAnyOf ("0123456789") && s.lastIndexOfChar ('-') <= 0; }
static const std::map<String, std::vector<int>>& scales()
{
    static const std::map<String, std::vector<int>> m { { "major", { 0,2,4,5,7,9,11 } }, { "minor", { 0,2,3,5,7,8,10 } }, { "dorian", { 0,2,3,5,7,9,10 } }, { "phrygian", { 0,1,3,5,7,8,10 } }, { "lydian", { 0,2,4,6,7,9,11 } }, { "mixolydian", { 0,2,4,5,7,9,10 } }, { "locrian", { 0,1,3,5,6,8,10 } }, { "harmonic", { 0,2,3,5,7,8,11 } }, { "melodic", { 0,2,3,5,7,9,11 } }, { "pentatonic", { 0,3,5,7,10 } }, { "blues", { 0,3,5,6,7,10 } }, { "wholetone", { 0,2,4,6,8,10 } }, { "diminished", { 0,2,3,5,6,8,9,11 } }, { "chromatic", { 0,1,2,3,4,5,6,7,8,9,10,11 } }, { "hijaz", { 0,1,4,5,7,8,10 } }, { "hirajoshi", { 0,2,3,7,8 } }, { "insen", { 0,1,5,7,10 } }, { "pelog", { 0,1,3,7,8 } }, { "bhairav", { 0,1,4,5,7,8,11 } }, { "todi", { 0,1,3,6,7,8,11 } }, { "yaman", { 0,2,4,6,7,9,11 } }, { "malkauns", { 0,3,5,8,10 } } }; return m;
}
static double toNote (const TrackLane& l, double degree) { const int n = (int) l.scale.size(), d = (int) std::floor (degree), o = (int) std::floor ((double) d / n); return l.root + 12 * (l.oct + 1 + o) + l.scale[(size_t) (d - o * n)] + (degree - d); }

static bool drumWord (const String& w) { return w.containsOnly ("xXo.-|123456789?=#%") && ! isNumber (w); }
static void addDrums (std::vector<TrackStep>& v, const String& w)
{
    for (int i = 0; i < w.length(); ++i)
    {
        const auto c = w[i]; TrackStep s; s.bareHit = true; if (c == '|') continue; if (c == '-' && ! v.empty()) { ++v.back().hold; v.push_back (TrackStep()); continue; }
        if (c == 'x') s.amp = 0.75; else if (c == 'X') s.amp = 1; else if (c == 'o') s.amp = 0.4; else if (c >= '1' && c <= '9') s.amp = (c - '0') / 9.0; else if (c == '?') { s.amp = 0.75; s.chance = 0.5; } else if (c == '=') { s.amp = 0.75; s.hits = 2; } else if (c == '#') { s.amp = 0.75; s.hits = 3; } else if (c == '%') { s.amp = 0.75; s.hits = 4; } v.push_back (s);
    }
}
// C3, 4 (a degree), [C3 E3 G3], each with an optional @volume, ?chance and :hits
static bool addNote (TrackLane& l, String w)
{
    if (w == "|") return true; if (w == ".") { l.steps.push_back (TrackStep()); return true; } if (w == "-") { int k = (int) l.steps.size(); while (--k >= 0 && l.steps[(size_t) k].amp <= 0) ++l.steps[(size_t) k].hold; if (k >= 0) l.steps[(size_t) k].hold = (int) l.steps.size() - k; l.steps.push_back (TrackStep()); return true; }
    TrackStep s; s.amp = 0.75; auto take = [&] (char mark, double other) { const int at = w.lastIndexOfChar (mark); if (at < 0) return -1.0; const auto r = w.substring (at + 1); w = w.substring (0, at); return r.isEmpty() ? other : r.getDoubleValue(); };
    if (const double x = take (':', 2); x > 0) s.hits = juce::jlimit (1, 16, (int) x); if (const double x = take ('?', 50); x >= 0) s.chance = juce::jlimit (0.0, 1.0, x / 100); if (const double x = take ('@', 100); x >= 0) s.amp = juce::jlimit (0.0, 1.0, x / 100);
    if (w.startsWithChar ('[')) w = w.substring (1, w.endsWithChar (']') ? w.length() - 1 : w.length()); auto parts = StringArray::fromTokens (w, " ,", ""); parts.removeEmptyStrings(); if (parts.isEmpty()) return false;
    for (auto& q : parts) { if (const int n = noteNamed (q); n >= 0) s.notes.push_back (n); else if (isNumber (q)) { if (l.root < 0) { l.root = 0; if (l.scale.empty()) l.scale = scales().at ("minor"); } s.degree = true; s.notes.push_back (q.getDoubleValue()); } else return false; } l.steps.push_back (s); return true;
}
static std::vector<String> words (const String& line) // what stands in [ ] is one word
{
    std::vector<String> v; String w; int deep = 0; for (int i = 0; i < line.length(); ++i) { const auto c = line[i]; if (c == '[') ++deep; if (c == ']') deep = std::max (0, deep - 1); if (juce::CharacterFunctions::isWhitespace (c) && deep == 0) { if (w.isNotEmpty()) v.push_back (w); w = {}; } else w += c; } if (w.isNotEmpty()) v.push_back (w); return v;
}
static double ratioOf (const String& s) { const double a = s.upToFirstOccurrenceOf ("/", false, false).getDoubleValue(), b = s.contains ("/") ? s.fromFirstOccurrenceOf ("/", false, false).getDoubleValue() : 1; if (a <= 0 || b <= 0 || a / b > 64 || a / b < 1.0 / 64) throw TrackBad { "\"" + s + "\" is not a speed. Try x2, x3/2 or x1/2" }; return a / b; }

static bool setting (TrackLane& l, const std::vector<String>& w, size_t& i) // one of the words that every lane knows
{
    const auto k = w[i]; if (k.length() > 1 && k[0] == 'x' && juce::CharacterFunctions::isDigit (k[1])) { l.speed = ratioOf (k.substring (1)); return true; }
    auto next = [&] () -> String { if (i + 1 >= w.size()) throw TrackBad { "a number is missing after \"" + k + "\"" }; return w[++i]; }; auto num = [&] (double lo, double hi) { const auto s = next(); if (! isNumber (s)) throw TrackBad { "\"" + k + "\" needs a number, not \"" + s + "\"" }; return juce::jlimit (lo, hi, s.getDoubleValue()); };
    if (k == "speed") { l.speed = ratioOf (next()); return true; } if (k == "chance") { l.chance = num (0, 100) / 100; return true; } if (k == "vol") { l.vol = num (0, 400) / 100; return true; } if (k == "gate") { l.gate = num (1, 3200) / 100; return true; } if (k == "steps") { l.per = num (0.25, 64); return true; } if (k == "swing") { l.swing = num (0, 90) / 100; return true; } if (k == "mutate") { l.mutate = num (0, 100) / 100; return true; } if (k == "rotate") { l.rotate = (int) num (-256, 256); return true; } if (k == "oct") { l.oct = num (-1, 9); return true; }
    if (k == "note") { const auto s = next(); const int n = noteNamed (s); if (n < 0 && ! isNumber (s)) throw TrackBad { "\"" + s + "\" is not a note" }; l.note = n >= 0 ? n : s.getDoubleValue(); return true; }
    if (k == "key") { const auto r = next(), c = next().toLowerCase(); const int n = noteNamed (r + "4"); const auto it = scales().find (c); if (n < 0) throw TrackBad { "\"" + r + "\" is not a key" }; if (it == scales().end()) throw TrackBad { "there is no scale called \"" + c + "\"" }; l.root = n % 12; l.scale = it->second; return true; }
    return false;
}
static String num (double v) // always with a point, so that a range is not one of whole numbers
{ String s (v, 5); while (s.contains (".") && s.endsWithChar ('0')) s = s.dropLastCharacters (1); if (s.endsWithChar ('.')) s << "0"; return s; }
static void readLane (TrackLane& l, const std::vector<String>& w)
{
    auto count = [&] (size_t& i, const String& k) { if (i + 1 >= w.size() || ! isNumber (w[i + 1])) throw TrackBad { "a number is missing after \"" + k + "\"" }; return w[++i].getDoubleValue(); }; bool closed = false;
    for (size_t i = 1; i < w.size(); ++i)
    {
        const auto& k = w[i]; if (setting (l, w, i)) { closed = true; continue; }
        if (k == "euclid") { const int n = (int) count (i, k), m = (int) count (i, k); if (m < 1 || m > 256 || n < 0 || n > m) throw TrackBad { "euclid needs hits and steps, such as euclid 5 16" }; for (int q = 0; q < m; ++q) { TrackStep s; s.bareHit = true; s.amp = n > 0 && (q * n) % m < n ? 0.75 : 0; l.steps.push_back (s); } continue; }
        if (k == "every") { const int n = (int) count (i, k); if (n < 1 || n > 256) throw TrackBad { "every needs a number of steps from 1 to 256" }; for (int q = 0; q < n; ++q) { TrackStep s; s.bareHit = true; s.amp = q == 0 ? 0.75 : 0; l.steps.push_back (s); } continue; }
        if (k == "random") { const double c = juce::jlimit (0.0, 100.0, count (i, k)); for (int q = 0; q < 16; ++q) { TrackStep s; s.bareHit = true; s.amp = 0.75; s.chance = c / 100; l.steps.push_back (s); } continue; }
        const bool wordy = k == "." || k == "-" || k == "|"; if (! closed && ! wordy && drumWord (k)) { addDrums (l.steps, k); continue; }
        if (! closed && (wordy || k[0] == '[' || isNumber (k.initialSectionContainingOnly ("0123456789.-")) || noteNamed (k.upToFirstOccurrenceOf ("@", false, false).upToFirstOccurrenceOf ("?", false, false).upToFirstOccurrenceOf (":", false, false)) >= 0)) { if (! addNote (l, k)) throw TrackBad { "\"" + k + "\" is not a note" }; continue; }
        if (! k.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") || i + 1 >= w.size()) throw TrackBad { "\"" + k + "\" is not a step, a note or a setting" };
        const auto v = w[++i]; closed = true; String out;
        if (isNumber (v)) out = v; else if (v.contains (",")) { auto q = StringArray::fromTokens (v, ",", ""); for (auto& x : q) if (! isNumber (x)) throw TrackBad { "\"" + v + "\" should be numbers, such as 1,2,3" }; out = "Pseq([" + q.joinIntoString (", ") + "], inf)"; }
        else { const int at = v.indexOfChar (1, '-'); const auto a = v.substring (0, at), b = v.substring (at + 1); if (at < 1 || ! isNumber (a) || ! isNumber (b)) throw TrackBad { "\"" + k + "\" needs a number, a range such as 200-2000, or a list such as 1,2,3" }; const double x = a.getDoubleValue(), y = b.getDoubleValue(); out = (x > 0 && y > 0 && (x > 20 || y > 20) ? "Pexprand(" : "Pwhite(") + num (x) + ", " + num (y) + ")"; }
        l.set.push_back ({ k, out });
    }
    if (l.steps.empty()) throw TrackBad { "no steps. Write some behind the name, such as x...x..." }; bool any = false; for (auto& s : l.steps) any |= s.amp > 0; if (! any) l.steps = {};
}

static String symbol (const String& s) { return s.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") ? "\\" + s : "'" + s + "'"; }

static String build (const String& code)
{
    auto lines = StringArray::fromLines (code); String extra; int cut = lines.size(); for (int i = 0; i < lines.size(); ++i) if (lines[i].trim().length() >= 3 && lines[i].trim().containsOnly ("-")) { cut = i; for (int k = i + 1; k < lines.size(); ++k) extra << lines[k] << "\n"; break; }
    const auto own = defNames (extra); TrackLane all; all.per = 4; bool started = false; std::vector<String> lanes; std::map<String, String> defs;
    for (int i = 0; i < cut; ++i)
    {
        auto w = words (noComment (lines[i])); if (w.empty()) continue;
        try
        {
            if (! started) { started = true; for (size_t k = 1; k < w.size(); ++k) if (! setting (all, w, k)) throw TrackBad { "\"" + w[k] + "\" is not a setting for all lanes. Try steps 4, swing 20 or key C minor" }; continue; }
            TrackLane l = all; l.steps.clear(); l.name = w[0]; const bool off = l.name.startsWithChar ('#'); if (off) continue; // a lane that is switched off
            String head; TrackSound snd; bool freq = true, vel = false; const auto low = l.name.toLowerCase();
            if (own.contains (l.name)) { snd.synth = l.name; const int at = extra.indexOf (l.name); snd.freq = number (extra.substring (at), "freq", 220); snd.level = 0.5; head = "\\instrument, " + symbol (l.name); }
            else if (low.startsWith ("pad") && low.substring (3).containsOnly ("0123456789") && low.length() > 3) { const int k = low.substring (3).getIntValue(); if (k < 1 || k > 64) throw TrackBad { "pads go from pad1 to pad64" }; head = "\\type, \\pad, \\pad, " + String (k); freq = false; vel = true; }
            else if (low.startsWith ("sample:")) { head = "\\type, \\sample, \\sample, " + symbol (l.name.substring (7)); freq = false; snd.level = 0.8; }
            else if (ours (l.name, snd)) { head = "\\instrument, " + symbol (snd.synth); defs[snd.synth] = snd.code; }
            else throw TrackBad { "there is no sound called \"" + l.name + "\". There are " + trackSounds().joinIntoString (", ") + ", any synth of the library, pad1 to pad64, sample:name, and your own SynthDefs under a line of ---" };
            readLane (l, w); if (l.steps.empty()) continue; const int n = (int) l.steps.size(); if (l.rotate != 0) { const int r = ((l.rotate % n) + n) % n; std::rotate (l.steps.rbegin(), l.steps.rbegin() + r, l.steps.rend()); }
            const double beat = 1 / (l.per * l.speed); String rows;
            for (int k = 0; k < n; ++k)
            {
                const auto& s = l.steps[(size_t) k]; const double shift = l.swing * beat * 0.5, len = beat + (n % 2 == 0 ? (k % 2 == 0 ? shift : -shift) : 0); const double sus = s.hits > 1 ? len / s.hits * std::min (0.95, l.gate) : beat * (s.hold + 1) * l.gate; String note = "\\r";
                if (s.amp > 0) { if (s.bareHit || s.notes.empty()) note = l.note >= 0 ? num (l.note) : "nil"; else { StringArray q; for (double x : s.notes) q.add (num (s.degree ? toNote (l, x) : x)); note = q.size() == 1 ? q[0] : "[" + q.joinIntoString (", ") + "]"; } }
                rows << (k > 0 ? ", " : "") << "[" << num (len) << ", " << num (s.amp * l.vol * snd.level) << ", " << note << ", " << num (sus) << ", " << num (s.chance * l.chance) << ", " << s.hits << "]";
            }
            String p; p << "\tPbind(" << head << ",\n\t\t[\\dur, \\amp, \\midinote, \\sustain], lane.([" << rows << "], " << num (l.mutate) << ", " << (freq ? num (69 + 12 * std::log2 (std::max (1.0, snd.freq) / 440)) : String ("60")) << ")"; if (vel) p << ",\n\t\t\\velocity, Pkey(\\amp) * 200"; for (auto& [a, b] : l.set) p << ",\n\t\t\\" << (a == "slice" ? String ("slice") : a) << ", " << b; p << ")"; lanes.push_back (p);
        }
        catch (const TrackBad& b) { return "Error(\"line " + String (i + 1) + ": " + b.what.replace ("\\", "\\\\").replace ("\"", "\\\"") + "\").throw;"; }
    }
    if (lanes.empty()) return "Error(\"no lanes yet. Write one, such as   kick x...x...\").throw;";
    String o; o << "var lane = { |rows, mutate, base| Pn(Plazy({\n\tvar a = rows.copy, out = List.new;\n\tif(mutate > 0) { a.size.do { |i| if(mutate.coin) { var k = a.size.rand, x = a[i], y = a[k]; a[i] = [x[0]] ++ y[1..]; a[k] = [y[0]] ++ x[1..] } } };\n\ta.do { |r|\n\t\tif((r[2] == \\r) or: { r[4].coin.not }) { out.add([r[0], 0, Rest(1), r[3]]) } {\n\t\t\tr[5].do { |i| out.add([r[0] / r[5], r[1] * if(r[5] > 1) { i.linlin(0, r[5] - 1, 0.6, 1) } { 1 }, r[2] ? base, r[3]]) }\n\t\t}\n\t};\n\tPseq(out, 1)\n}), inf) };\n";
    for (auto& [n, c] : defs) o << "(" << c << ").add;\n"; if (extra.trim().isNotEmpty()) { auto x = extra.trimEnd(); while (x.endsWithChar (';')) x = x.dropLastCharacters (1).trimEnd(); String fixed = x; o << "{\n" << fixed << "\n}.value.tryPerform(\\add);\n"; }
    o << "Ppar([\n"; for (size_t i = 0; i < lanes.size(); ++i) o << lanes[i] << (i + 1 < lanes.size() ? ",\n" : "\n"); return o << "], inf)\n";
}
String tracksToCode (const String& code) { return isTracks (code) ? build (code) : code; }

const std::vector<TracksExample>& tracksExamples()
{
    static const std::vector<TracksExample> v {
        { "Start here", "tracks\n// each line is a lane:  a sound, then its steps. They all play at once\n// x hit   X loud   o soft   . nothing   = two quick   # three quick   ? maybe\nkick    x...x...x..x....\nsnare   ....X.......X..o\nhat     x.x.xx.            // seven steps, so it drifts against the rest\nacid    C2 . C2 Eb2 - . G1 .   cutoff 200-1500\n" },
        { "Drifting breaks", "tracks\nkick     x.....x...          // 10 steps\nsnare    ....X.........X..o.  // 18\nhat      x.o.                chance 85  decay 0.03-0.12\nhat      ..x.                x3/2  vol 50  tone 12000\nshaker   euclid 7 16         vol 60\nclick    random 25           pan -0.8-0.8  freq 1500-8000\nwub      C1 - - . | Eb1 - . .   rate 2,3,6,4\n" },
        { "Broken machine", "tracks swing 15\nbrokenkick    X..x.=..x.%      mutate 15\nsnare         ....X..?..#      decay 0.05-0.2\nbrokenmetal   euclid 5 13      freq 180-1400  decay 0.05-0.4\nclick         xx.x=x.x?x.      freq 2500-9000\nbell          0 . . 3 . 1 .    key D phrygian  oct 4  chance 70  index 1-6\nscrapmetal    every 32         vol 60  gate 800\n" },
        { "Harsh", "tracks\nmerzsynth   C3 - - - - - - -  - - - - - - . .   gate 100  motion 0.5-6  harsh 0.4-1  screech 0-0.3\nbrokenkick  X...x...X..x..#.\nbrokenmetal ..?...=.?         freq 200-2000\n" },
        { "FM percussion", "tracks steps 4\nfmpercussion   x..x..x.x..x.   freq 90-240   ratio 1.41  decay 0.1-0.5\nfmpercussion   euclid 5 16     freq 400-900  ratio 2-7   index 1-9  vol 60\nfmpercussion   ..x...x         x2  freq 1200-3000  decay 0.03-0.1  vol 40\ntom            x......x..      freq 80,110,140\n808            C1 . . . . . C1 .  | . . Eb1 . . . . .\n" },
        { "Your own synth", "tracks\nkick   x...x...x...x...\nzap    x..x..x.   freq 200-900\nchord  [C3 Eb3 G3] . . . | . . [Ab2 C3 Eb3] .\n---\n// your own SynthDefs go under the line. Each one is a sound for the lanes above\nSynthDef(\\zap, { |out = 0, freq = 400, amp = 0.3, pan = 0|\n\tvar e = EnvGen.ar(Env.perc(0.001, 0.2), doneAction: 2);\n\tOut.ar(out, Pan2.ar(Saw.ar(freq * (1 + (e * 4))) * e, pan, amp));\n}).add;\nSynthDef(\\chord, { |out = 0, freq = 220, amp = 0.2, gate = 1, pan = 0|\n\tvar e = EnvGen.kr(Env.adsr(0.01, 0.2, 0.5, 0.4), gate, doneAction: 2);\n\tOut.ar(out, Pan2.ar(LPF.ar(Saw.ar(freq * [1, 1.005]).sum, 1800) * e, pan, amp));\n}).add;\n" } }; return v;
}
}
