#include "NoteFx.h"
#include "Effects.h"

namespace tl
{
using juce::String;
static double stepLines (float v) { static const double s[] = { 0.25, 1.0 / 3, 0.5, 2.0 / 3, 0.75, 1, 4.0 / 3, 1.5, 2, 3, 4, 6, 8, 12, 16, 32 }; return s[stepOf (v, 16)]; }
static String stepText (float v) { static const char* const s[] = { "1/4 step", "1/3 step", "1/2 step", "2/3 step", "3/4 step", "1 step", "1 1/3 steps", "1 1/2 steps", "2 steps", "3 steps", "4 steps", "6 steps", "8 steps", "12 steps", "16 steps", "32 steps" }; return s[stepOf (v, 16)]; }
static double strumLines (float v) { return v * v; } // from one note of the chord to the next
static int around (float v, int span) { return stepOf (v, 2 * span + 1) - span; }
static float at (int k, int steps) { return ((float) k + 0.5f) / (float) steps; }
static String pct (float v) { return String (juce::roundToInt (v * 100)) + "%"; }
static String plus (int k, const char* one, const char* many) { return (k > 0 ? "+" : "") + String (k) + " " + (std::abs (k) == 1 ? one : many); }
static const char* const kOrders[] = { "Up", "Down", "Up, down", "Down, up", "As played", "Random", "Walk", "Together" };
static const char* const kFromScale[] = { "Scale: triad", "Scale: seventh", "Scale: ninth", "Scale: thirds", "Scale: fifths" };
static constexpr int kChords = 5 + 13;

const FxSpec& noteSpec (int type)
{
    static const auto all = []
    {
        auto key = [] (float v) { return String (std::array { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }[(size_t) stepOf (v, 12)]); };
        auto scale = [] (float v) { return String (tuneScale (stepOf (v, kTuneScales)).name); };
        auto strum = [] (float v) { return v <= 0 ? String ("Together") : String (strumLines (v), 2) + " steps apart"; };
        auto way = [] (float v) { return String (std::array { "Low to high", "High to low", "Taking turns" }[(size_t) stepOf (v, 3)]); };
        auto extra = [] (float v) { const int k = around (v, 24); return k == 0 ? String ("Off") : plus (k, "semitone", "semitones"); };
        auto note = [] (float v) { return juce::MidiMessage::getMidiNoteName (stepOf (v, 128), true, true, 4); };
        const float major = at (1, kTuneScales);
        std::vector<FxSpec> s;
        s.push_back ({ "Transpose", { { "Semitones", 0.5f, [] (float v) { return plus (around (v, 24), "semitone", "semitones"); }, 49 }, { "Octaves", 0.5f, [] (float v) { return plus (around (v, 4), "octave", "octaves"); }, 9 } }, "Chance", 1 });
        s.push_back ({ "Scale", { { "Key", 0, key, 12 }, { "Scale", major, scale, kTuneScales }, { "Move", 0.5f, [] (float v) { return plus (around (v, 14), "note of the scale", "notes of the scale"); }, 29 },
                                  { "Outside it", 0, [] (float v) { return String (std::array { "To the nearest", "Down to it", "Up to it", "Left out" }[(size_t) stepOf (v, 4)]); }, 4 } }, "Chance", 1 });
        s.push_back ({ "Chord", { { "Chord", 0, [] (float v) { const int k = stepOf (v, kChords); return String (k < 5 ? kFromScale[k] : arpChords()[(size_t) k - 4].name); }, kChords }, { "Key", 0, key, 12 }, { "Scale", major, scale, kTuneScales },
                                  { "Turned over", 0, [] (float v) { const int k = stepOf (v, 5); return k == 0 ? String ("Root lowest") : plus (k, "note up", "notes up"); }, 5 },
                                  { "Spread", 0, [] (float v) { return String (std::array { "Close", "Drop 2", "Open", "Wide" }[(size_t) stepOf (v, 4)]); }, 4 }, { "Strum", 0, strum }, { "Strum goes", 0, way, 3 } }, "Chance", 1 });
        s.push_back ({ "Own chord", { { "Note 2", at (31, 49), extra, 49 }, { "Note 3", 0.5f, extra, 49 }, { "Note 4", 0.5f, extra, 49 }, { "Note 5", 0.5f, extra, 49 }, { "Strum", 0, strum }, { "Strum goes", 0, way, 3 }, { "Added notes", 1, [] (float v) { return pct (v) + " as loud"; } } }, "Chance", 1 });
        s.push_back ({ "Arp", { { "Order", 0, [] (float v) { return String (kOrders[stepOf (v, 8)]); }, 8 }, { "Speed", at (5, 16), stepText, 16 }, { "Gate", 0.6f, pct }, { "Octaves", 0, [] (float v) { const int k = stepOf (v, 4) + 1; return String (k) + (k == 1 ? " octave" : " octaves"); }, 4 },
                                { "Swing", 0, pct }, { "Each note", 0, [] (float v) { const int k = stepOf (v, 4) + 1; return k == 1 ? String ("Once") : String (k) + " times"; }, 4 }, { "Rhythm", 1, [] (float v) { const int k = stepOf (v, kArpSteps) + 1; return String (k) + (k == 1 ? " step long" : " steps long"); }, kArpSteps } }, "Chance", 1 });
        s.push_back ({ "Note echo", { { "Time", at (9, 16), stepText, 16 }, { "Repeats", at (2, 16), [] (float v) { return String (stepOf (v, 16) + 1); }, 16 }, { "Each moves", 0.5f, [] (float v) { return plus (around (v, 12), "semitone", "semitones"); }, 25 }, { "Fades to", 0.7f, [] (float v) { return pct (v) + " each time"; } },
                                      { "Bounce", 0.5f, [] (float v) { const int k = juce::roundToInt ((v - 0.5f) * 100); return k == 0 ? String ("Even") : k < 0 ? "Faster " + String (-k) + "%" : "Slower " + String (k) + "%"; } } }, "Chance", 1 });
        s.push_back ({ "Human", { { "Loudness", 0.2f, [] (float v) { return "+/- " + String (juce::roundToInt (v * 64)); } }, { "Late", 0.1f, [] (float v) { return "up to " + String (v * 0.5f, 2) + " step"; } }, { "Octave jumps", 0, pct } }, "Plays", 1 });
        s.push_back ({ "Loudness", { { "Add", 0.5f, [] (float v) { const int k = around (v, 64); return (k > 0 ? "+" : "") + String (k); }, 129 }, { "Even out", 0, pct }, { "Softest", 0, [] (float v) { return String (stepOf (v, 127) + 1); }, 127 }, { "Loudest", 1, [] (float v) { return String (stepOf (v, 127) + 1); }, 127 } }, "Chance", 1 });
        s.push_back ({ "Length", { { "Length", at (2, 16), stepText, 16 } }, "Chance", 1 });
        s.push_back ({ "Range", { { "Lowest", at (36, 128), note, 128 }, { "Highest", at (84, 128), note, 128 }, { "Outside it", 0, [] (float v) { return String (v < 0.5f ? "Left out" : "By octaves into it"); }, 2 } }, "Chance", 1 });
        s.push_back ({ "Latch", {}, "Chance", 1 });
        return s;
    }();
    return all[(size_t) juce::jlimit (0, (int) all.size() - 1, type - kNoteFx)];
}
const char* noteAbout (int type)
{
    static const char* const s[] = { "up or down by semitones and octaves", "keep every note in a key, or move along it", "one note plays a whole chord, from a scale or by name", "one note plays four of your own beside it", "arpeggiator: held notes one after the other, in a rhythm you draw", "repeats that can climb or fall, and fade",
                                     "small differences in loudness and time, and notes left out", "velocity: add, even out, limit", "every note exactly this long", "only notes between two keys, for splits", "keys stay down until you play the next ones" };
    return s[juce::jlimit (0, kNoteFxTypes - 1, type - kNoteFx)];
}
bool makesNotes (int t) { return t == nfChord || t == nfOwnChord || t == nfArp || t == nfEcho || t == nfHuman || t == nfLength || t == nfLatch; }
bool notesChanged (const Track& t) { for (auto& x : t.fx[kPaths]) if (x.on) return true; return false; }

static float dice (juce::uint32 seed, int a, int b) { juce::uint32 h = seed * 2654435761u ^ (juce::uint32) a * 668265263u ^ (juce::uint32) b * 374761393u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16; return (float) ((h & 0xffffff) / 16777216.0); }
void NoteList::add (const NoteEv& x) { if (n >= (int) e.size()) return; int i = n++; while (i > 0 && e[(size_t) i - 1].at > x.at) { e[(size_t) i] = e[(size_t) i - 1]; --i; } e[(size_t) i] = x; }

// ---- one effect ----
void NoteStage::put (NoteList& out, NoteEv e, double wait, int n, double linc) // now, or some lines from now
{
    if (wait > 0) { const double k = e.at + std::ceil (wait / linc - 1.0e-6); if (k >= n) { if (numLater < (int) later.size()) later[(size_t) numLater++] = { wait - linc * (n - e.at), e }; return; } e.at = (int) k; }
    out.add (e);
}
void NoteStage::kid (int in, const NoteEv& o, double wait) { if (numKids == (int) kids.size()) { std::move (kids.begin() + 1, kids.end(), kids.begin()); --numKids; } kids[(size_t) numKids++] = { in, o.id, o.note, o.col, wait }; }
void NoteStage::end (NoteList& out, const NoteEv& off, int n, double linc)
{
    int keep = 0; for (int k = 0; k < numKids; ++k) { const auto x = kids[(size_t) k]; if (x.in != off.id) { kids[(size_t) keep++] = x; continue; } auto e = off; e.id = x.out; e.note = x.note; put (out, e, x.wait, n, linc); } numKids = keep;
}
void NoteStage::hush (NoteList& out, int when, bool gridOnly) // lets go of all it has made, and forgets what was to come
{
    int keep = 0; for (int k = 0; k < numLater; ++k) { const auto& x = later[(size_t) k]; if (gridOnly && x.e.col < 0) { later[(size_t) keep++] = x; continue; } if (x.e.type == 1) { auto e = x.e; e.at = when; out.add (e); } } numLater = keep;
    keep = 0; for (int k = 0; k < numKids; ++k) { const auto x = kids[(size_t) k]; if (gridOnly && x.col < 0) { kids[(size_t) keep++] = x; continue; } NoteEv e; e.at = when; e.type = 1; e.id = x.out; e.note = x.note; e.col = x.col; out.add (e); } numKids = keep;
}
void NoteStage::reset (bool alsoLive)
{
    if (alsoLive) { numLater = numKids = numHeld = 0; pos = start = 0; tick = 0; played = walk = turn = down = 0; fresh = false; lastLen = 0; was = true; return; }
    int keep = 0; for (int k = 0; k < numLater; ++k) if (later[(size_t) k].e.col < 0) later[(size_t) keep++] = later[(size_t) k]; numLater = keep;
    keep = 0; for (int k = 0; k < numKids; ++k) if (kids[(size_t) k].col < 0) kids[(size_t) keep++] = kids[(size_t) k]; numKids = keep;
    keep = 0; for (int k = 0; k < numHeld; ++k) if (held[(size_t) k].e.col < 0) held[(size_t) keep++] = held[(size_t) k]; numHeld = keep;
}

static int toScale (int note, int key, int shape, int how) // the note itself, or -1
{
    auto may = [&] (int k) { return (shape >> (((k - key) % 12 + 12) % 12)) & 1; }; if (may (note)) return note; if (how == 3) return -1;
    for (int d = 1; d < 12; ++d) { if (how != 2 && note - d >= 0 && may (note - d)) return note - d; if (how != 1 && note + d < 128 && may (note + d)) return note + d; } return note;
}
static int along (int note, int key, int shape, int steps) // so many notes of the scale further
{
    const int by = steps < 0 ? -1 : 1; for (int k = std::abs (steps); k > 0;) { note += by; if ((shape >> (((note - key) % 12 + 12) % 12)) & 1) --k; } return note;
}
static int intoRange (int note) { while (note < 0) note += 12; while (note > 127) note -= 12; return note; }

void NoteStage::run (const NoteList& in, NoteList& out, int n, const float* v, bool on, const NoteWhen& w, int& nextId)
{
    out.clear(); const double linc = std::max (1.0e-12, w.linc);
    if (was && ! on) { hush (out, 0, false); if (type == nfLatch) for (int k = 0; k < numHeld; ++k) { auto q = held[(size_t) k].e; q.at = 0; out.add (q); } numHeld = 0; } was = on; if (! on) { for (int i = 0; i < in.n; ++i) out.add (in.e[(size_t) i]); return; }

    { const int all = numLater; numLater = 0; for (int k = 0; k < all; ++k) { const auto x = later[(size_t) k]; auto e = x.e; e.at = 0; put (out, e, x.left, n, linc); } } // each goes back to a place at or before its own
    if (type == nfArp) return arp (in, out, n, v, w, nextId);
    if (type == nfLatch) return latch (in, out);

    for (int i = 0; i < in.n; ++i)
    {
        auto e = in.e[(size_t) i]; if (e.id == 0) { if (e.type == 2) hush (out, e.at, true); out.add (e); continue; }
        const float roll = dice (w.seed, e.id, type); const bool act = roll < v[kMix] || v[kMix] >= 1;
        auto leave = [&] { if (e.first && e.col >= 0) { NoteEv q; q.at = e.at; q.type = 1; q.col = e.col; q.first = true; out.add (q); } }; // nothing here: what sounded in that column still ends
        switch (type)
        {
            case nfTranspose: if (e.type != 1 && act) e.note = intoRange (e.note + around (v[0], 24) + 12 * around (v[1], 4)); out.add (e); break;
            case nfScale:
            {
                if (e.type != 1 && act) { const int key = stepOf (v[0], 12), shape = tuneScale (stepOf (v[1], kTuneScales)).shape, to = toScale (e.note, key, shape, stepOf (v[3], 4)); if (to < 0) { if (e.type == 0) leave(); break; } e.note = intoRange (along (to, key, shape, around (v[2], 14))); }
                out.add (e); break;
            }
            case nfVelocity:
                if (e.type == 0 && act) { double x = e.vol < 0 ? 127 : e.vol; x += (90 - x) * v[1]; x += around (v[0], 64); const int lo = stepOf (v[2], 127) + 1, hi = std::max (lo, stepOf (v[3], 127) + 1); e.vol = juce::jlimit (lo, hi, juce::roundToInt (x)); } out.add (e); break;
            case nfRange:
            {
                if (e.type != 1 && act) { const int lo = std::min (stepOf (v[0], 128), stepOf (v[1], 128)), hi = std::max (stepOf (v[0], 128), stepOf (v[1], 128)); if (v[2] >= 0.5f) { while (e.note < lo) e.note += 12; while (e.note > hi && e.note - 12 >= lo) e.note -= 12; } else if (e.note < lo || e.note > hi) { if (e.type == 0) leave(); break; } }
                out.add (e); break;
            }
            case nfLength:
                if (e.type == 0 && act) { e.step.len = 0; out.add (e); auto q = e; q.type = 1; q.soft = false; put (out, q, stepLines (v[0]), n, linc); kid (e.id, e, -1); break; }
                if (e.type == 1) { bool mine = false; int keep = 0; for (int k = 0; k < numKids; ++k) { if (kids[(size_t) k].in == e.id) mine = true; else kids[(size_t) keep++] = kids[(size_t) k]; } numKids = keep; if (mine && ! e.soft) break; } out.add (e); break; // its own length counts, not when the key goes up
            case nfHuman:
                if (e.type == 0)
                {
                    if (! act) { leave(); break; } auto r = [&] (int k) { return dice (w.seed, e.id, 100 + k); }; const double late = v[1] * 0.5 * r (0); if (v[0] > 0) e.vol = juce::jlimit (1, 127, juce::roundToInt ((e.vol < 0 ? 100 : e.vol) + (r (1) * 2 - 1) * v[0] * 64)); if (r (2) < v[2]) e.note = intoRange (e.note + (r (3) < 0.5f ? -12 : 12));
                    put (out, e, late, n, linc); kid (e.id, e, late); break;
                }
                if (e.type == 1) end (out, e, n, linc); else out.add (e); break;
            case nfEcho:
                if (e.type == 0)
                {
                    out.add (e); const int many = stepOf (v[1], 16) + 1, by = around (v[2], 12); double wait = 0, gap = stepLines (v[0]), loud = e.vol < 0 ? 127 : e.vol; const double bend = std::pow (2.0, (v[4] - 0.5) * 1.2);
                    for (int r = 1; r <= many; ++r) { wait += gap; gap = std::max (0.02, gap * bend); loud *= v[3]; auto q = e; q.note = e.note + by * r; if (loud < 1.5 || q.note < 0 || q.note > 127) break; if (dice (w.seed, e.id, 200 + r) >= v[kMix] && v[kMix] < 1) continue; q.id = nextId++; q.vol = juce::jlimit (1, 127, juce::roundToInt (loud)); q.own = true; q.first = false; put (out, q, wait, n, linc); kid (e.id, q, wait); }
                    break;
                }
                out.add (e); if (e.type == 1) end (out, e, n, linc); break;
            case nfChord: case nfOwnChord:
            {
                if (e.type == 1) { out.add (e); end (out, e, n, linc); break; } if (e.type != 0 || ! act) { out.add (e); break; }
                std::array<int, 6> up { e.note }; int m = 1, turns = 0, spread = 0; float strum = 0, way = 0, loud = 1;
                if (type == nfOwnChord) { for (int k = 0; k < 4; ++k) if (const int by = around (v[k], 24); by != 0) up[(size_t) m++] = e.note + by; strum = v[4]; way = v[5]; loud = v[6]; }
                else
                {
                    const int kind = stepOf (v[0], kChords), key = stepOf (v[1], 12), shape = tuneScale (stepOf (v[2], kTuneScales)).shape; turns = stepOf (v[3], 5); spread = stepOf (v[4], 4); strum = v[5]; way = v[6];
                    if (kind >= 5) { const auto& c = arpChords()[(size_t) kind - 4]; for (int k = 1; k < c.count; ++k) up[(size_t) m++] = e.note + c.up[(size_t) k]; }
                    else { static const std::array<std::array<int, 4>, 5> deg { { { 2, 4 }, { 2, 4, 6 }, { 2, 4, 6, 8 }, { 2 }, { 4 } } }; const int root = toScale (e.note, key, shape, 1); for (int k : deg[(size_t) kind]) if (k > 0) up[(size_t) m++] = along (root, key, shape, k); }
                }
                std::array<int, 6> order {}; for (int k = 0; k < m; ++k) order[(size_t) k] = k; auto sort = [&] { std::sort (order.begin(), order.begin() + m, [&] (int x, int y) { return up[(size_t) x] < up[(size_t) y]; }); }; sort();
                for (int k = 0; k < turns; ++k) { up[(size_t) order[0]] += 12; sort(); }
                if (spread == 1 && m > 2) { up[(size_t) order[(size_t) m - 2]] -= 12; sort(); } if (spread == 2 && m > 2) { up[(size_t) order[1]] += 12; sort(); } if (spread == 3) { auto o = order; for (int k = 1; k < m; ++k) up[(size_t) o[(size_t) k]] += k % 2 ? 12 : 0; if (m > 1) up[(size_t) o[0]] -= 12; sort(); }
                const int dir = stepOf (way, 3); const bool back = dir == 1 || (dir == 2 && ++turn % 2 == 0); const double gap = strumLines (strum);
                for (int k = 0; k < m; ++k) // the key's own note is always first in its column, so that sample commands find it
                {
                    auto q = e; q.note = up[(size_t) k]; if (q.note < 0 || q.note > 127) { if (k > 0) continue; q.note = intoRange (q.note); } int place = 0; while (order[(size_t) place] != k) ++place; const double wait = gap * (back ? m - 1 - place : place);
                    if (k > 0) { q.id = nextId++; q.first = false; if (type == nfOwnChord) q.vol = juce::jlimit (1, 127, juce::roundToInt ((e.vol < 0 ? 127 : e.vol) * loud)); } put (out, q, wait, n, linc); if (k > 0) kid (e.id, q, wait);
                }
                break;
            }
            default: out.add (e);
        }
    }
}
void NoteStage::latch (const NoteList& in, NoteList& out) // keys only: a release waits until the next key comes down with none held
{
    for (int i = 0; i < in.n; ++i)
    {
        const auto& e = in.e[(size_t) i]; if (e.id == 0 || e.col >= 0) { out.add (e); continue; }
        if (e.type == 1) { down = std::max (0, down - 1); if (numHeld < (int) held.size()) held[(size_t) numHeld++].e = e; else out.add (e); continue; }
        if (e.type == 0) { if (down++ == 0) { for (int k = 0; k < numHeld; ++k) { auto q = held[(size_t) k].e; q.at = e.at; out.add (q); } numHeld = 0; } } out.add (e);
    }
}
void NoteStage::arp (const NoteList& in, NoteList& out, int n, const float* v, const NoteWhen& w, int& nextId)
{
    const double linc = std::max (1.0e-12, w.linc), len = stepLines (v[1]), swing = v[4] * 0.66 * len; auto when = [&] (long k) { return start + (double) k * len + (k % 2 ? swing : 0.0); };
    if (w.playing) { const double by = w.line - pos; if (std::abs (by) > 1.0e-6) { start += by; when2 += by; for (int k = 0; k < numHeld; ++k) held[(size_t) k].end += by; } pos = w.line; } // the lane went back to its start, or somewhere else: go on as if it had not
    if (len != lastLen && lastLen > 0 && numHeld > 0) { start = when2; tick = 0; } lastLen = len;
    int ev = 0;
    for (int guard = 0; guard < 4096; ++guard)
    {
        int at2 = n; if (numHeld > 0) at2 = (int) std::min ((double) n, std::max (0.0, std::ceil ((when (tick) - pos) / linc - 1.0e-6))); const bool first = ev < in.n && in.e[(size_t) ev].at <= at2; if (! first && at2 >= n) break;
        if (first)
        {
            const int here = in.e[(size_t) ev].at; const bool empty = numHeld == 0; bool came = false, ended = false;
            for (; ev < in.n && in.e[(size_t) ev].at == here; ++ev)
            {
                const auto& e = in.e[(size_t) ev]; if (e.id == 0) { if (e.type == 2) { hush (out, here, true); int keep = 0; for (int k = 0; k < numHeld; ++k) if (held[(size_t) k].e.col < 0) held[(size_t) keep++] = held[(size_t) k]; numHeld = keep; } out.add (e); continue; }
                if (e.type == 1) { int keep = 0; for (int k = 0; k < numHeld; ++k) if (held[(size_t) k].e.id != e.id) held[(size_t) keep++] = held[(size_t) k]; else ended = true; numHeld = keep; continue; }
                if (e.type == 6) { for (int k = 0; k < numHeld; ++k) if (held[(size_t) k].e.id == e.id) held[(size_t) k].e.note = e.note; continue; }
                if (e.first && e.col >= 0) { NoteEv q; q.at = here; q.type = 1; q.col = e.col; q.first = true; out.add (q); } // whatever sounded in that column ends
                if (numHeld < (int) held.size()) { held[(size_t) numHeld++] = { e, e.step.len > 0 && e.col >= 0 ? pos + linc * here + e.step.len : 1.0e18 }; came = true; }
            }
            if (numHeld == 0) { if (ended) hush (out, here, false); continue; }
            if (empty && came)
            {
                start = pos + linc * here; tick = 0; count = 0; played = 0; walk = 0; const bool live = held[0].e.col < 0; if (w.playing) { const double q = std::floor (start * 256 + 0.01) / 256; if (! live && start - q <= linc * 1.01) start = q; } // where the grid has it, not where the sample fell
                if (live && w.playing) { fresh = true; }
            }
            continue;
        }
        const double now = when (tick); int keep = 0; for (int k = 0; k < numHeld; ++k) if (held[(size_t) k].end > now + 1.0e-6) held[(size_t) keep++] = held[(size_t) k]; numHeld = keep; if (numHeld == 0) continue;
        const int step = (int) (count % (stepOf (v[6], kArpSteps) + 1)); const float level = v[kArpStep0 + step]; const bool rest = level <= 0.02f || (v[kMix] < 1 && dice (w.seed, (int) count, 300 + held[0].e.id) >= v[kMix]);
        if (! rest)
        {
            std::array<int, 24> list {}; int m = 0; for (int k = 0; k < numHeld; ++k) { bool have = false; for (int x = 0; x < m; ++x) have |= held[(size_t) list[(size_t) x]].e.note == held[(size_t) k].e.note; if (! have) list[(size_t) m++] = k; }
            const int order = stepOf (v[0], 8), octs = stepOf (v[3], 4) + 1, all = m * octs; if (order != 4) std::sort (list.begin(), list.begin() + m, [&] (int x, int y) { return held[(size_t) x].e.note < held[(size_t) y].e.note; });
            const double hold = std::max (0.02, len * v[2]); auto play = [&] (int k)
            {
                const auto& h = held[(size_t) list[(size_t) (k % m)]].e; auto q = h; q.at = at2; q.type = 0; q.note = h.note + 12 * (k / m); if (q.note > 127) return; q.id = nextId++; q.own = true; q.first = false; q.step.len = 0; q.slice = 0; if (level < 0.99f) q.vol = juce::jlimit (1, 127, juce::roundToInt ((h.vol < 0 ? 127 : h.vol) * level)); out.add (q); q.type = 1; put (out, q, hold, n, linc);
            };
            const int turns = played / (stepOf (v[5], 4) + 1), around2 = std::max (1, 2 * all - 2); const bool again = played % (stepOf (v[5], 4) + 1) != 0; ++played;
            if (order == 7) for (int k = 0; k < m; ++k) play (k + m * (turns % octs));
            else
            {
                int k = turns % all; if (order == 1) k = all - 1 - k; if (order == 2 || order == 3) { const int x = turns % around2; k = x < all ? x : around2 - x; if (order == 3) k = all - 1 - k; }
                if (order == 5) { k = (int) (dice (w.seed, turns, 400 + all) * (float) all); if (all > 1 && k == walk && ! again) k = (k + 1) % all; walk = k; } if (order == 6) { if (! again && played > 1) walk += dice (w.seed, turns, 500) < 0.5f ? -1 : 1; if (walk < 0) walk = std::min (1, all - 1); if (walk >= all) walk = std::max (0, all - 2); k = walk; }
                play (juce::jlimit (0, all - 1, k));
            }
        }
        if (std::exchange (fresh, false)) { const double q = std::ceil (now / len + 0.4) * len; start = q - len; tick = 0; if (swing > 0 && ((long) std::floor (q / len + 0.5)) % 2 == 0) { start -= len; tick = 1; } } // keys: the first one at once, the rest on the lane's own steps
        ++tick; ++count;
    }
    pos += linc * n; when2 = when (tick);
}

// ---- the chain ----
void NoteChain::drop (int k, int when)
{
    const auto o = outs[(size_t) k]; outs[(size_t) k] = outs[(size_t) --numOuts]; if (o.soft) return; // the next note in the column ends it
    if (o.col < 0) for (int q = 0; q < numOuts; ++q) if (outs[(size_t) q].col < 0 && outs[(size_t) q].note == o.note) return; // that key still sounds for another note
    if (o.col >= kNoteCol) for (int q = 0; q < numOuts; ++q) if (outs[(size_t) q].col == o.col) return;
    if (numOut < (int) out.size()) out[(size_t) numOut++] = { when, 1, o.col, o.note, o.inst, 0, 0, 0, false };
}
void NoteChain::send (const NoteEv& e)
{
    if (e.id == 0 || e.type == 6) { if (e.type == 2) { int keep = 0; for (int k = 0; k < numOuts; ++k) if (outs[(size_t) k].col < 0 || outs[(size_t) k].col >= kNoteLive) outs[(size_t) keep++] = outs[(size_t) k]; numOuts = keep; } if (numOut < (int) out.size() && (e.type != 6 || e.first)) out[(size_t) numOut++] = { e.at, e.type, e.col, e.note, e.inst, e.vol, e.slice, e.startOfs, e.reverse, e.step }; return; }
    if (e.type == 1) { for (int k = 0; k < numOuts; ++k) if (outs[(size_t) k].id == e.id) { outs[(size_t) k].soft = e.soft && outs[(size_t) k].col >= 0 && outs[(size_t) k].col < kCols; drop (k, e.at); break; } return; }
    if (e.type != 0) return; int col = e.col;
    if (col < 0) { if (e.own) col = kNoteLive + turnLive++ % 32; }
    else if (! e.first)
    {
        auto busy = [&] (int c) { for (int k = 0; k < numOuts; ++k) if (outs[(size_t) k].col == c) return true; return false; }; int k = 0; if (e.own) k = 16 + turns[(size_t) col]++ % 16; else while (k < 15 && busy (kNoteCol + col + k * kCols)) ++k; col += kNoteCol + k * kCols;
    }
    if (numOuts == (int) outs.size()) drop (0, e.at); outs[(size_t) numOuts++] = { e.id, col, e.note, e.inst, false };
    if (numOut < (int) out.size()) out[(size_t) numOut++] = { e.at, 0, col, e.note, e.inst, e.vol, e.slice, e.startOfs, e.reverse, e.step };
}
void NoteChain::reset (bool alsoLive)
{
    now.fill (0); int keep = 0; for (int k = 0; k < numOuts; ++k) if (! alsoLive && (outs[(size_t) k].col < 0 || outs[(size_t) k].col >= kNoteLive)) outs[(size_t) keep++] = outs[(size_t) k]; numOuts = keep; if (alsoLive) { numKeys = 0; turns.fill (0); turnLive = 0; nextId = 1; }
}
void NoteChain::run (const std::vector<NoteNode>& chain, const std::function<void (const FxSlot&, float*)>& values, const NoteMsg* in, int numIn, int n, const NoteWhen& w)
{
    numOut = 0; juce::uint64 s = 0; for (auto& x : chain) s = s * 1000003u + (juce::uint64) x.slot->id + 1;
    if (s != sig) { sig = s; while (numOuts > 0) { outs[(size_t) numOuts - 1].soft = false; drop (numOuts - 1, 0); } reset (true); for (auto& x : chain) x.stage->reset (true); wrote = {}; } // the chain is another one: begin again
    a.clear();
    for (int i = 0; i < numIn; ++i)
    {
        const auto& m = in[i]; NoteEv e; e.at = m.offset; e.type = m.type; e.col = m.col; e.note = m.note; e.inst = m.inst; e.vol = m.vol; e.slice = m.slice; e.startOfs = m.startOfs; e.reverse = m.reverse; e.step = m.step; e.first = true;
        if (m.type == 2) { now.fill (0); a.add (e); continue; }
        if (m.type != 0 && m.type != 1 && m.type != 6) { a.add (e); continue; }
        if (m.col >= 0 && m.col < kCols)
        {
            auto& id = now[(size_t) m.col]; auto& l = wrote[(size_t) m.col]; if (m.type == 6) { e.id = id; l.note = m.note; a.add (e); continue; }
            if (id != 0) { auto q = e; q.type = 1; q.id = id; q.soft = m.type == 0; a.add (q); id = 0; } if (m.type == 1) { e.id = 0; a.add (e); continue; }
            if (e.inst < 0) e.inst = l.inst; l.note = m.note; l.vol = m.vol; l.step = m.step; l.step.prob = 1; l.step.speed = 0; l.inst = e.inst; e.step.prob = 1; id = e.id = nextId++; a.add (e); continue;
        }
        if (m.type == 0) { e.id = nextId++; if (numKeys == (int) keys.size()) { std::move (keys.begin() + 1, keys.end(), keys.begin()); --numKeys; } keys[(size_t) numKeys++] = { m.note, e.id }; a.add (e); continue; }
        bool known = false; int keep = 0; for (int k = 0; k < numKeys; ++k) { if (keys[(size_t) k].note != m.note) { keys[(size_t) keep++] = keys[(size_t) k]; continue; } e.id = keys[(size_t) k].id; a.add (e); known = true; } numKeys = keep; if (! known) a.add (e);
    }
    for (auto& x : chain) { std::array<float, kFxKnobs> v; values (*x.slot, v.data()); x.stage->run (a, b, n, v.data(), x.slot->on, w, nextId); std::copy_n (b.e.begin(), b.n, a.e.begin()); a.n = b.n; }
    for (int i = 0; i < a.n; ++i) send (a.e[(size_t) i]);
}

// ---- written down ----
std::vector<NoteNode> NoteChain::nodes (const Track& t) { std::vector<NoteNode> v; for (auto& x : t.fx[kPaths]) v.push_back ({ &x, std::make_shared<NoteStage> (x.type) }); return v; }
void noteValues (const FxSlot& s, const PatternTrack& pt, double line, float* v) { std::copy (s.v.begin(), s.v.end(), v); for (int k = 0; k < fxIds (s.type) * 8; ++k) if (const auto& c = pt.curves[fxKey (s.id, k)]; ! c.empty()) v[k] = evalCurve (c, line); }
Pattern writeNotes (const Song& s, int track, int pattern, int& lost)
{
    Pattern p = *s.patterns[(size_t) pattern]; auto& pt = p.tracks[(size_t) track]; const auto from = pt; const auto& tr = s.tracks[(size_t) track]; const auto chain = NoteChain::nodes (tr); const auto notes = std::make_unique<NoteChain>(); constexpr int fine = 256;
    struct N { int on, off = -1, col, note, inst, vol; Step step; }; std::vector<N> all; std::vector<int> open ((size_t) kNoteLive + 64, -1); std::array<Cell, kCols> last; std::vector<NoteMsg> in; lost = 0;
    for (int l = 0; l < p.lines; ++l)
    {
        in.clear(); const Retrig re (from.fx[(size_t) l]); for (int c = 0; c < tr.cols; ++c)
        {
            auto e = from.played (l, c); const bool again = e.note == kEmpty; const int vol = e.vol; if (again && re.on) e = last[(size_t) c]; if (e.note == kEmpty) continue; const int delay = from.played (l, c).delay, hits = re.on && e.note >= 0 ? re.hits : 1;
            for (int h = 0; h < hits; ++h) { const int o = delay + (int) std::lround ((double) h / hits * fine); if (o >= fine) break; if (re.on && e.note >= 0) e.vol = re.volume (vol, h, again); in.push_back ({ o, e.note >= 0 ? 0 : 1, c, std::max (0, e.note), e.inst, e.vol, 0, 0, false, e.step }); } if (e.note >= 0) last[(size_t) c] = e;
        }
        std::stable_sort (in.begin(), in.end(), [] (auto& x, auto& y) { return x.offset < y.offset; });
        notes->run (chain, [&] (const FxSlot& x, float* v) { noteValues (x, from, l, v); }, in.data(), (int) in.size(), fine, { 1.0 / fine, (double) l, true, 1 });
        for (int i = 0; i < notes->numOut; ++i) { const auto& m = notes->out[(size_t) i]; if (m.type > 1 || m.col < 0 || m.col >= (int) open.size()) continue; const int t = l * fine + m.offset; if (auto& o = open[(size_t) m.col]; o >= 0) { all[(size_t) o].off = t; o = -1; } if (m.type == 0) { open[(size_t) m.col] = (int) all.size(); all.push_back ({ t, -1, m.col, m.note, m.inst, m.vol, m.step }); } }
    }
    for (auto& c : pt.cells) c = {}; for (auto& f : pt.fx) { if (f.cmd == 'R') f.cmd = 0; if (f.cmd2 == 'R') f.cmd2 = 0; }
    std::stable_sort (all.begin(), all.end(), [] (auto& x, auto& y) { return x.on != y.on ? x.on < y.on : x.col < y.col; }); std::array<int, kCols> until {};
    for (auto& x : all)
    {
        const int line = x.on / fine; auto free = [&] (int c) { return pt.cell (line, c).empty() && until[(size_t) c] <= x.on; }; int c = x.col < kCols && free (x.col) ? x.col : -1; for (int k = 0; k < kCols && c < 0; ++k) if (free (k)) c = k;
        if (c < 0) { for (int k = kCols; --k >= 0 && c < 0;) if (pt.cell (line, k).empty()) c = k; if (c < 0) { ++lost; continue; } } // no column is silent: one gives way
        const double len = x.off < 0 ? 0 : (double) (x.off - x.on) / fine; auto st = x.step; if (len > 0 && (st.len <= 0 || st.len > len)) st.len = (float) std::max (0.02, len); auto& cell = pt.cell (line, c); cell.note = x.note; cell.inst = x.inst; cell.vol = x.vol; cell.delay = x.on % fine; cell.step = st; until[(size_t) c] = x.off < 0 ? 1 << 30 : x.off;
    }
    return p;
}

static void lay (Song& s, int t, int type, std::initializer_list<std::pair<int, float>> v, const char* rhythm = nullptr)
{
    auto x = makeFx (type, s.newFx (type)); for (auto& q : v) x.v[(size_t) q.first] = q.second; if (rhythm != nullptr) { const String r (rhythm); x.v[6] = at (r.length() - 1, kArpSteps); for (int k = 0; k < r.length(); ++k) x.v[(size_t) (kArpStep0 + k)] = r[k] == 'X' ? 1.0f : r[k] == 'x' ? 0.6f : 0.0f; } s.chain (t, kNoteChain).push_back (x);
}
const std::vector<NoteStack>& noteStacks()
{
    static const std::vector<NoteStack> all {
        { "One-finger chords", "sevenths from C minor, strummed a little", [] (Song& s, int t) { lay (s, t, nfChord, { { 0, at (1, kChords) }, { 2, at (2, kTuneScales) }, { 4, at (1, 4) }, { 5, 0.25f } }); } },
        { "Trance arp", "a triad of C minor, up over two octaves", [] (Song& s, int t) { lay (s, t, nfChord, { { 0, at (0, kChords) }, { 2, at (2, kTuneScales) } }); lay (s, t, nfArp, { { 3, at (1, 4) }, { 2, 0.5f } }, "XxxXxxXxxXxxXxXx"); } },
        { "Broken chords", "ninths that wander, twice as slow", [] (Song& s, int t) { lay (s, t, nfChord, { { 0, at (2, kChords) }, { 2, at (2, kTuneScales) }, { 4, at (2, 4) } }); lay (s, t, nfArp, { { 0, at (6, 8) }, { 1, at (8, 16) }, { 2, 0.9f } }); } },
        { "Climbing fifths", "every note echoes upwards in fifths and fades", [] (Song& s, int t) { lay (s, t, nfEcho, { { 0, at (9, 16) }, { 1, at (3, 16) }, { 2, at (12 + 7, 25) }, { 3, 0.65f } }); } },
        { "Octave bass", "jumps between the note and the octave above", [] (Song& s, int t) { lay (s, t, nfArp, { { 1, at (8, 16) }, { 3, at (1, 4) }, { 2, 0.7f } }); } },
        { "Hold and play", "keys stay down, arp as you played them", [] (Song& s, int t) { lay (s, t, nfLatch, {}); lay (s, t, nfArp, { { 0, at (4, 8) } }); } },
        { "Power chords", "fifth and octave", [] (Song& s, int t) { lay (s, t, nfOwnChord, { { 0, at (24 + 7, 49) }, { 1, at (24 + 12, 49) } }); } },
        { "Loose drums", "loudness and time a little uneven, now and then a hit missing", [] (Song& s, int t) { lay (s, t, nfHuman, { { 0, 0.35f }, { 1, 0.12f }, { kMix, 0.95f } }); } } };
    return all;
}
}
