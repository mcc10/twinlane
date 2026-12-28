#include "../Source/GuitarHand.h"
#include "../Source/Generators.h"
#include "../Source/Kits.h"
#include "../Source/Tracks.h"
#include "../Source/Resample.h"
#include "../Source/Manual.h"
#include "../Source/Engrave.h"
#include "../Source/Help.h"
#include "../Source/Score.h"
#include "../Source/UserSynths.h"
#include "../Source/Engine.h"
#include "../Source/ProjectIO.h"
#include "../Source/SynthText.h"
#include "../Source/Code.h"
#include "../Source/ScPatch.h"
#include "../Source/Shared.h"
#include "../Source/Kits.h"
#include "../Source/SampleEdit.h"
#include "../Source/SynthLibrary.h"
#include "../Source/ClipEdit.h"
#include "../Source/MidiIn.h"
#include "../Source/PatternText.h"
#include <thread>
#include <chrono>
#include <iostream>
using namespace tl;
static int failures = 0;
#define CHECK(x) do { const bool ok_ = (x); std::cout << (ok_ ? "  ok    " : "  FAIL  ") << #x << "\n"; if (! ok_) ++failures; } while (0)
#define CHECK_NEAR(a, b, by) do { const double a_ = (a), b_ = (b); const bool ok_ = std::abs (a_ - b_) <= (by); std::cout << (ok_ ? "  ok    " : "  FAIL  ") << #a << " = " << a_ << " is near " << b_ << "\n"; if (! ok_) ++failures; } while (0)

static SamplePtr impulse (int n = 64) { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, n); d->audio.clear(); d->audio.setSample (0, 0, 1.0f); d->buildPeaks(); return d; }
static std::shared_ptr<Song> base (SamplePtr s) { auto g = std::make_shared<Song>(); g->bpm = 120; g->lpb = 4; auto i = std::make_shared<Instrument>(); i->sample = s; i->gain = 1; g->instruments = { i }; return g; }
static std::vector<int> onsets (const juce::AudioBuffer<float>& b, float th = 0.5f) { std::vector<int> r; for (int i = 0; i < b.getNumSamples(); ++i) if (std::abs (b.getSample (0, i)) > th) r.push_back (i); return r; }
static bool same (const std::vector<int>& a, const std::vector<int>& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); ++i) if (std::abs (a[i] - b[i]) > 1) return false; return true; } // within one sample
static void show (const std::vector<int>& v) { std::cout << "        "; for (int x : v) std::cout << x << " "; std::cout << "\n"; }

struct Rig
{
    std::unique_ptr<Engine> own = std::make_unique<Engine>(); Engine& e = *own; juce::MidiBuffer midi; int pos = 0; juce::AudioBuffer<float> out { 2, 1 << 20 }; Rig() { out.clear(); }
    void run (int frames, int block, const std::function<float (int)>& input = {})
    {
        for (int d = 0; d < frames; )
        {
            const int n = std::min (block, frames - d);
            juce::AudioBuffer<float> in (2, n), o (2, n); in.clear();
            if (input) for (int i = 0; i < n; ++i) { in.setSample (0, i, input (pos + i)); in.setSample (1, i, input (pos + i)); }
            e.process (o, in, midi, {}); midi.clear();
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, o, c, 0, n);
            pos += n; d += n;
        }
    }
};

// Twinlanes that follow the tempo, stay the same, or run at their own fraction of it; and what can be done to their clips.
static void testTwins()
{
    std::cout << "Twinlanes: time\n"; const double sr = 48000; auto tone = [&] (double hz, int n) { auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio.setSize (1, n); for (int i = 0; i < n; ++i) d->audio.setSample (0, i, (float) (0.5 * std::sin (i * hz / sr * 6.283185307179586))); d->buildPeaks(); return SamplePtr (d); };
    auto song = [&] (SamplePtr d, int stretch, double at = 0) { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->layout = { 0 }; s->tracks[0].stretch = stretch; auto p = std::make_shared<Pattern> (32); Clip c; c.sample = d; c.length = d->length(); c.samplesPerLine = 6000 * d->rate / sr; c.startLine = at; p->tracks[0].clips = { c }; s->patterns = { p }; s->order = { 0 }; settleTwins (*s); return s; };
    auto play = [&] (std::shared_ptr<Song> s, double seconds) { settleTwins (*s); return renderOffline (s, sr, false, 0, (juce::int64) (seconds * sr)); };
    auto pitch = [&] (const juce::AudioBuffer<float>& b, int a, int n) { int up = 0; double first = -1, last = 0; for (int i = a + 1; i < a + n; ++i) { const float x = b.getSample (0, i - 1), y = b.getSample (0, i); if (x < 0 && y >= 0) { last = i - 1 + x / (x - y); if (first < 0) first = last; else ++up; } } return up / std::max (1.0, last - first) * sr; };
    auto level = [] (const juce::AudioBuffer<float>& b, int a, int n) { return b.getRMSLevel (0, a, n); };
    auto evenly = [&] (const juce::AudioBuffer<float>& b, int a, int n) { float lo = 9, hi = 0; for (int i = a; i + 1200 <= a + n; i += 600) { const float v = b.getRMSLevel (0, i, 1200); lo = std::min (lo, v); hi = std::max (hi, v); } return lo / hi; };
    const auto a440 = tone (440, 96000); const float full = 0.3536f * 0.8f; juce::ignoreUnused (full);
    auto asIs = play (song (a440, stTape), 2); const float ref = level (asIs, 4000, 80000);
    for (int k : { (int) stSmooth, (int) stDrums }) { auto x = play (song (a440, k), 2); float d = 0; for (int i = 0; i < 95000; ++i) d = std::max (d, std::abs (x.getSample (0, i) - asIs.getSample (0, i))); CHECK (d < 1.0e-6f); } // at its own tempo nothing touches it
    for (double bpm : { 60.0, 97.0, 133.0, 200.0 })
    {
        auto s = song (a440, stSmooth); s->bpm = bpm; const int n = (int) (96000 * 120 / bpm); auto x = play (s, n / sr + 0.5); const double hz = pitch (x, 6000, n - 12000); const float v = level (x, 6000, n - 12000) / ref, even = evenly (x, 3000, n - 6000), after = level (x, n + 200, 10000);
        auto t = song (a440, stTape); t->bpm = bpm; const double tape = pitch (play (t, n / sr), 6000, n - 12000); std::cout << "        " << bpm << " bpm: " << hz << " Hz, level " << v << ", evenness " << even << ", after its end " << after << "; like tape " << tape << " Hz\n"; CHECK (std::abs (hz - 440) < 1.5 && v > 0.8f && v < 1.2f && even > 0.6f && after < 1.0e-5f && std::abs (tape - 440 * bpm / 120) < 0.5);
    }
    { auto s = song (a440, stSmooth); auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[0].clips[0].pitch = 7; s->patterns[0] = p; CHECK_NEAR (pitch (play (s, 2), 6000, 80000), 440 * std::pow (2, 7 / 12.0), 2); }
    { // stays the same: begins on its line, and is the recording itself
        auto s = song (a440, stSmooth, 4); s->tracks[0].twinStay = true; settleTwins (*s); s->bpm = 90; auto x = play (s, 3); float d = 0; for (int i = 200; i < 95000; ++i) d = std::max (d, std::abs (x.getSample (0, 32000 + i) - asIs.getSample (0, i))); std::cout << "        stays the same: off by " << d << ", ends at line " << s->patterns[0]->tracks[0].clips[0].endLine() << "\n"; CHECK (d < 1.0e-4f && level (x, 0, 31990) < 1.0e-6f && std::abs (s->patterns[0]->tracks[0].clips[0].endLine() - 16) < 1.0e-6);
        s->tracks[0].twinOwn = true; s->tracks[0].twinNum = 3; s->tracks[0].twinDen = 2; x = play (s, 3); CHECK_NEAR (pitch (x, 27000, 50000), 440, 1.5); // 3:2 as fast, the pitch kept
        CHECK (level (x, 21333 + 65000, 20000) < 1.0e-5f && level (x, 21333 + 55000, 6000) > ref * 0.7f); s->tracks[0].stretch = stTape; CHECK_NEAR (pitch (play (s, 3), 27000, 50000), 660, 1); s->bpm = 140; CHECK_NEAR (pitch (play (s, 3), 27000, 50000), 660, 1);
    }
    { // drums: the hits stay hits and land where they belong
        auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio.setSize (2, 96000); for (int i = 0; i < 96000; ++i) { const int k = i % 12000; const float v = (float) (std::exp (-k / 2500.0) * std::sin (k * 0.05) * 0.8); d->audio.setSample (0, i, v); d->audio.setSample (1, i, v); } d->buildPeaks();
        for (double bpm : { 80.0, 100.0, 150.0, 220.0 }) for (int k : { (int) stDrums, (int) stSmooth })
        {
            auto s = song (d, k); s->bpm = bpm; const double gap = 12000 * 120 / bpm; auto x = play (s, 1.8 * 120 / bpm); int worst = 0; float weakest = 9; for (int h = 0; h < 7; ++h) { const int at = (int) (h * gap); float top = 0; int when = -1; for (int i = std::max (0, at - 1500); i < at + 2000; ++i) { const float v = std::abs (x.getSample (0, i)); if (v > 0.25f && when < 0) when = i; top = std::max (top, v); } worst = std::max (worst, when < 0 ? 9999 : std::abs (when - at)); weakest = std::min (weakest, top); }
            std::cout << "        " << bpm << " bpm, " << (k == stDrums ? "for drums" : "smooth") << ": hits at most " << worst << " samples off, the weakest " << weakest << "\n"; if (k == stDrums) CHECK (worst < 150 && weakest > 0.55f);
        }
    }
    { // on its own fraction the twinlane has its own playhead, and starts again with the pattern
        auto s = song (tone (440, 24000), stTape); s->tracks[0].twinOwn = true; s->tracks[0].twinDen = 2; auto p = std::make_shared<Pattern> (*s->patterns[0]); p->resize (8); s->patterns[0] = p; auto x = play (s, 3); CHECK_NEAR (pitch (x, 3000, 40000), 220, 1); CHECK_NEAR (pitch (x, 51000, 40000), 220, 1); s->tracks[0].twinDen = 1; s->tracks[0].twinNum = 2; x = play (s, 2); CHECK_NEAR (pitch (x, 1000, 10000), 880, 3); CHECK (level (x, 13000, 10000) < 1.0e-5f && level (x, 25000, 10000) > 0.2f); // twice round in one pattern
    }
    { // a clip that runs on past its pattern is one unbroken sound, also when it is stretched
        auto s = song (tone (440, 240000), stSmooth); s->tracks[0].overflow = ovSend; auto p = std::make_shared<Pattern> (*s->patterns[0]); p->resize (16); auto q = std::make_shared<Pattern> (16); s->patterns = { p, q, q }; s->order = { 0, 1, 2 }; s->bpm = 100; settleTwins (*s); auto x = renderOffline (s, sr, true, 0, (juce::int64) (sr * 5.5)); const float even = evenly (x, 3000, 250000); std::cout << "        across two patterns: evenness " << even << "\n"; CHECK (even > 0.7f && std::abs (pitch (x, 3000, 250000) - 440) < 1);
    }
    { // the tempo moves while it plays
        auto e = std::make_unique<Engine>(); e->prepare (sr, 256); auto s = song (a440, stSmooth); auto set = [&] (double bpm) { auto z = std::make_shared<Song> (*s); z->bpm = bpm; settleTwins (*z); e->setSong (z); }; set (120); juce::AudioBuffer<float> all (2, 96000), in (0, 256); juce::MidiBuffer none; e->play(); for (int i = 0; i + 256 <= 96000; i += 256) { set (120 - 40.0 * i / 96000); juce::AudioBuffer<float> v (all.getArrayOfWritePointers(), 2, i, 256); e->process (v, in, none, {}); }
        const float even = evenly (all, 3000, 88000); std::cout << "        while the tempo falls from 120 to 80: " << pitch (all, 9000, 80000) << " Hz, evenness " << even << "\n"; CHECK (std::abs (pitch (all, 9000, 80000) - 440) < 3 && even > 0.5f);
    }
    { // how much work it is
        auto s = song (a440, stSmooth); auto p = std::make_shared<Pattern> (*s->patterns[0]); s->layout.clear(); for (int t = 0; t < 8; ++t) { s->layout.push_back (t); s->tracks[(size_t) t].stretch = stSmooth; p->tracks[(size_t) t].clips = p->tracks[0].clips; } s->patterns[0] = p; s->bpm = 90; const auto t0 = std::chrono::steady_clock::now(); play (s, 2.5); std::cout << "        8 stretched clips take " << std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2.5 * 100 << "% of one core\n";
    }
    std::cout << "Twinlanes: editing\n";
    {
        auto s = song (a440, stSmooth, 4); Clip c = s->patterns[0]->tracks[0].clips[0]; CHECK (c.id > 0); Clip x = c; cutStart (x, 6); CHECK (x.startLine == 6 && x.offset == 12000 && x.length == 84000 && std::abs (x.endLine() - c.endLine()) < 1.0e-6); cutStart (x, 1); CHECK (x.startLine == 4 && x.offset == 0 && x.length == 96000); cutEnd (x, 10); CHECK (x.length == 36000 && std::abs (x.endLine() - 10) < 1.0e-6); cutEnd (x, 99); CHECK (x.length == 96000);
        Clip a, b; CHECK (splitClip (c, 9, a, b) && a.length == 30000 && b.offset == 30000 && b.startLine == 9 && std::abs (b.endLine() - c.endLine()) < 1.0e-6); CHECK (joinClips (a, b) && a.length == c.length); CHECK (! splitClip (c, 3, a, b));
        x = c; stretchClip (x, 12); CHECK (std::abs (x.endLine() - 12) < 1.0e-6 && std::abs (clipSpeed (x, *s, 0) - 2) < 1.0e-6); setClipSpeed (x, *s, 0, 1); CHECK (std::abs (x.endLine() - 20) < 1.0e-6); x.fadeIn = 1000; x.fadeOut = 2000; cutEnd (x, 8); turnClip (x); CHECK (x.offset == 72000 && x.length == 24000 && x.fadeIn == 2000 && x.fadeOut == 1000 && std::abs (x.sample->audio.getSample (0, 72000 + 10) - c.sample->audio.getSample (0, 24000 - 11)) < 1.0e-6f);
        x = c; levelClip (x, 1); CHECK (std::abs (x.gain - 2) < 0.01f); x = c; x.fadeIn = 24000; CHECK (clipGain (x, 0) < 0.01f && std::abs (clipGain (x, 12000) - 0.7071f) < 0.001f && clipGain (x, 30000) == 1.0f); s->tracks[1].num = 2; clipToTrack (x, *s, 0, 1); CHECK (std::abs (clipSpeed (x, *s, 1) - 1) < 1.0e-9 && std::abs (x.endLine() - 36) < 1.0e-6);
        s->tracks[0].twinStay = true; s->tracks[0].twinOwn = true; s->tracks[0].twinNum = 5; s->tracks[0].twinDen = 4; s->tracks[0].stretch = stDrums; auto p = std::make_shared<Pattern> (*s->patterns[0]); auto& q = p->tracks[0].clips[0]; q.pitch = -3; q.fadeIn = 77; q.fadeOut = 88; q.mute = true; s->patterns[0] = p; settleTwins (*s); juce::MemoryOutputStream o; saveSong (*s, o); juce::MemoryInputStream i (o.getData(), o.getDataSize(), false); auto z = loadSong (i); const auto& w = z->patterns[0]->tracks[0].clips[0]; const auto& u = z->tracks[0];
        CHECK (u.twinStay && u.twinOwn && u.twinNum == 5 && u.twinDen == 4 && u.stretch == stDrums && w.pitch == -3 && w.fadeIn == 77 && w.fadeOut == 88 && w.mute && std::abs (w.speed - s->patterns[0]->tracks[0].clips[0].speed) < 1.0e-9); CHECK (level (play (z, 1), 0, 48000) < 1.0e-6f); // it is muted
        auto two = std::make_shared<Song> (*s); auto pp = std::make_shared<Pattern> (*p); pp->tracks[1].clips = pp->tracks[0].clips; two->patterns[0] = pp; two->layout = { 0, 1 }; settleTwins (*two); CHECK (two->patterns[0]->tracks[0].clips[0].id != two->patterns[0]->tracks[1].clips[0].id);
    }
}

// The commands of the steps: what each does to a tone, as it comes out.
static void testNoteFx()
{
    std::cout << "Effects on notes\n"; auto song = [&] (std::function<void (PatternTrack&)> f, int cols = 3) { auto s = std::make_shared<Song>(); s->bpm = 60; s->lpb = 4; s->layout = { 0 }; auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, 480000); for (int i = 0; i < 480000; ++i) d->audio.setSample (0, i, (float) (0.2 * std::sin (i * 0.0575))); d->buildPeaks(); s->instruments = { makeInstrument (d) }; auto p = std::make_shared<Pattern> (16); f (p->tracks[0]); s->patterns = { p }; s->order = { 0 }; s->tracks[0].cols = cols; return s; };
    auto fx = [] (std::shared_ptr<Song> s, int type, std::vector<std::pair<int, float>> v) -> std::shared_ptr<Song> { auto x = makeFx (type, s->newFx (type)); for (auto& q : v) x.v[(size_t) q.first] = q.second; s->chain (0, kNoteChain).push_back (x); return s; };
    auto sel = [] (int k, int n) { return ((float) k + 0.5f) / (float) n; }; auto one = [] (PatternTrack& t) { t.cell (0, 0) = { 60, 0, 100, 0 }; t.cell (4, 0) = { 62, 0, 100, 0 }; t.cell (8, 0).note = kOff; };
    auto text = [] (const Song& s) { juce::String r; for (auto& n : playedNotes (s, 0)) r << juce::String (n.at * 4, 2) << ":" << n.note << "-" << juce::String (n.end * 4, 2) << " "; return r.trim(); };
    auto is = [&] (const std::shared_ptr<Song>& s, const char* want) { const auto got = text (*s); if (got != want) std::cout << "        got  " << got << "\n        want " << want << "\n"; CHECK (got == want); };
    is (song (one), "0.00:60-4.00 4.00:62-8.00"); is (fx (song (one), nfTranspose, { { 0, sel (24 + 5, 49) }, { 1, sel (5, 9) } }), "0.00:77-4.00 4.00:79-8.00");
    is (fx (song ([] (PatternTrack& t) { t.cell (0, 0) = { 61, 0, 100, 0 }; t.cell (2, 0) = { 64, 0, 100, 0 }; t.cell (4, 0).note = kOff; }), nfScale, { { 2, sel (14 + 2, 29) } }), "0.00:64-2.00 2.00:67-4.00"); // C sharp goes down to C, then two notes along C major
    is (fx (song (one), nfChord, {}), "0.00:60-4.00 0.00:64-4.00 0.00:67-4.00 4.00:62-8.00 4.00:65-8.00 4.00:69-8.00"); // C major, D minor
    is (fx (song (one), nfChord, { { 0, sel (12, 18) }, { 3, sel (1, 5) } }), "0.00:63-4.00 0.00:67-4.00 0.00:70-4.00 0.00:72-4.00 4.00:65-8.00 4.00:69-8.00 4.00:72-8.00 4.00:74-8.00"); // minor sevenths, turned over once
    is (fx (song (one), nfChord, { { 5, 0.5f } }), "0.00:60-4.00 0.25:64-4.25 0.50:67-4.50 4.00:62-8.00 4.25:65-8.25 4.50:69-8.50");
    auto chord = [] (PatternTrack& t) { t.cell (0, 0) = { 60, 0, 100, 0 }; t.cell (0, 1) = { 64, 0, 100, 0 }; t.cell (0, 2) = { 67, 0, 100, 0 }; t.cell (4, 0) = { 65, 0, 100, 0 }; t.cell (4, 1) = { 69, 0, 100, 0 }; t.cell (4, 2) = { 72, 0, 100, 0 }; for (int c = 0; c < 3; ++c) t.cell (6, c).note = kOff; };
    is (fx (song (chord), nfArp, { { 2, 0.5f } }), "0.00:60-0.50 1.00:64-1.50 2.00:67-2.50 3.00:60-3.50 4.00:69-4.50 5.00:72-5.50"); // the chord changes under it without starting over
    { auto s = fx (song (one), nfArp, { { 1, sel (2, 16) }, { 2, 0.5f }, { 3, sel (1, 4) }, { 6, sel (2, 16) }, { kArpStep0 + 1, 0 } }); is (s, "0.00:60-0.25 1.00:72-1.25 1.50:60-1.75 2.50:72-2.75 3.00:60-3.25 4.00:74-4.25 4.50:62-4.75 5.50:74-5.75 6.00:62-6.25 7.00:74-7.25 7.50:62-7.75"); }
    is (fx (song ([] (PatternTrack& t) { t.cell (0, 0) = { 60, 0, 100, 0 }; t.cell (1, 0).note = kOff; }), nfEcho, { { 0, sel (8, 16) }, { 2, sel (12 + 7, 25) } }), "0.00:60-1.00 2.00:67-3.00 4.00:74-5.00 6.00:81-7.00");
    is (fx (song (one), nfLength, { { 0, sel (2, 16) } }), "0.00:60-0.50 4.00:62-4.50"); is (fx (song (one), nfRange, { { 1, sel (61, 128) } }), "0.00:60-4.00"); is (fx (song (one), nfRange, { { 1, sel (61, 128) }, { 2, 1 } }), "0.00:60-4.00 4.00:50-8.00");
    is (fx (fx (song (one), nfChord, {}), nfArp, { { 2, 0.5f } }), "0.00:60-0.50 1.00:64-1.50 2.00:67-2.50 3.00:60-3.50 4.00:65-4.50 5.00:69-5.50 6.00:62-6.50 7.00:65-7.50"); // one key, a chord, an arp of it
    { auto s = fx (song (one), nfTranspose, {}); s->chain (0, kNoteChain)[0].on = false; is (s, "0.00:60-4.00 4.00:62-8.00"); s->chain (0, kNoteChain)[0].on = true; s->patterns[0] = [&] { auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[0].curves[fxKey (s->chain (0, kNoteChain)[0].id, 0)] = { { 0, sel (24, 49) }, { 3.9, sel (24, 49) }, { 3.95, sel (24 + 12, 49) } }; return p; }(); is (s, "0.00:60-4.00 4.00:74-8.00"); }
    { // written into the grid it plays the same, with the effects off
        auto s = fx (fx (song (one), nfChord, {}), nfArp, { { 1, sel (2, 16) }, { 2, 0.5f } }); const auto before = text (*s); int lost = 0; auto p = std::make_shared<Pattern> (writeNotes (*s, 0, 0, lost)); s->patterns = { p }; for (auto& x : s->chain (0, kNoteChain)) x.on = false; s->tracks[0].cols = columnsUsed (s->patterns, 0); CHECK (lost == 0 && text (*s) == before); if (text (*s) != before) std::cout << text (*s) << "\n" << before << "\n";
        auto a = fx (song (one), nfArp, { { kArpStep0 + 3, 0.25f } }); juce::MemoryOutputStream mo; saveSong (*a, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto b = loadSong (mi); CHECK (b && b->chain (0, kNoteChain).size() == 1 && std::abs (b->chain (0, kNoteChain)[0].v[(size_t) kArpStep0 + 3] - 0.25f) < 1.0e-4f && text (*b) == text (*a));
    }
    { // what sounds: a triad from one note, gone when the note is; and the keys
        auto energy = [] (const juce::AudioBuffer<float>& b, int from, int note) { const double w = 2 * 3.14159265358979 * 440 * std::pow (2.0, (note - 69) / 12.0) / 48000; double re = 0, im = 0; for (int i = 0; i < 9600; ++i) { const double x = b.getSample (0, from + i) * (0.5 - 0.5 * std::cos (2 * 3.14159265358979 * i / 9600)); re += x * std::cos (w * i); im += x * std::sin (w * i); } return std::sqrt (re * re + im * im) / 2400; };
        auto s = song ([] (PatternTrack& t) { t.cell (0, 0) = { 69, 0, 127, 0 }; t.cell (4, 0).note = kOff; }); s->instruments[0] = [&] { auto i = std::make_shared<Instrument> (*s->instruments[0]); auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, 480000); for (int k = 0; k < 480000; ++k) d->audio.setSample (0, k, (float) (0.2 * std::sin (2 * 3.14159265358979 * 440 * k / 48000.0))); d->buildPeaks(); i->sample = d; i->root = 69; i->gain = 0.8f; return i; }(); fx (s, nfOwnChord, { { 0, sel (24 + 4, 49) }, { 1, sel (24 + 7, 49) } });
        auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (48000, 256); e.setSong (s); auto run = [&] (int blocks, std::function<void (juce::MidiBuffer&, int)> m = {}) { juce::AudioBuffer<float> all (2, blocks * 256), b (2, 256), in (2, 256); in.clear(); for (int k = 0; k < blocks; ++k) { b.clear(); juce::MidiBuffer mb; if (m) m (mb, k); e.process (b, in, mb, {}); for (int c = 0; c < 2; ++c) all.copyFrom (c, k * 256, b, c, 0, 256); } return all; };
        e.play(); auto a = run (300); const double r = energy (a, 20000, 69), t = energy (a, 20000, 73), f = energy (a, 20000, 76), q = energy (a, 20000, 72), after = energy (a, 60000, 73); std::cout << "        root " << r << ", third " << t << ", fifth " << f << ", between " << q << ", after the OFF " << after << "\n"; CHECK (r > 0.02 && t > r * 0.7 && f > r * 0.7 && q < r * 0.05 && after < r * 0.02);
        e.stop(); run (40); auto i = std::make_shared<Instrument> (*s->instruments[0]); i->oneShot = false; auto z = std::make_shared<Song> (*s); z->instruments = { i }; e.setSong (z); e.midiTrack = 0; e.currentInst = 0; auto k = run (400, [] (juce::MidiBuffer& m, int n) { if (n == 2) m.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 127), 0); if (n == 200) m.addEvent (juce::MidiMessage::noteOff (1, 69), 0); }); std::cout << "        keys: " << energy (k, 20000, 73) << ", let go " << energy (k, 70000, 73) << "\n"; CHECK (energy (k, 20000, 73) > r * 0.6 && energy (k, 70000, 73) < r * 0.02 && energy (k, 70000, 69) < r * 0.02);
    }
    { // nothing hangs, whatever is stacked, changed or taken away while it plays
        juce::Random rnd (7); auto s = song (chord); auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (48000, 128); e.setSong (s); e.play(); juce::AudioBuffer<float> b (2, 128), in (2, 128); in.clear(); float most = 0;
        for (int k = 0; k < 6000; ++k) { if (k % 60 == 0 && k < 5000) { auto z = std::make_shared<Song> (*s); auto& c = z->chain (0, kNoteChain); if (c.size() > 4 || (rnd.nextInt (3) == 0 && ! c.empty())) c.erase (c.begin() + rnd.nextInt ((int) c.size())); else { const int type = kNoteFx + rnd.nextInt (kNoteFxTypes); auto x = makeFx (type, z->newFx (type)); for (int q = 0; q < 24; ++q) x.v[(size_t) q] = rnd.nextFloat(); c.push_back (x); } if (! c.empty() && rnd.nextInt (3) == 0) c.back().on = ! c.back().on; z->instruments = { rnd.nextBool() ? makeSynth (3) : s->instruments[0] }; s = z; e.setSong (s); } if (k == 5000) { auto z = std::make_shared<Song> (*s); z->chain (0, kNoteChain).clear(); s = z; e.setSong (s); e.stop(); } juce::MidiBuffer m; if (k < 4900 && k % 37 == 0) m.addEvent (juce::MidiMessage::noteOn (1, 50 + k % 23, (juce::uint8) 90), k % 128); if (k % 37 == 20) m.addEvent (juce::MidiMessage::noteOff (1, 50 + (k - 20) % 23), 3); b.clear(); e.process (b, in, m, {}); if (k > 5900) most = std::max (most, b.getMagnitude (0, 128)); }
        std::cout << "        left sounding after all that: " << most << "\n"; CHECK (most < 0.001f);
    }
}
static void testSlices()
{
    std::cout << "Slices at the hits\n"; const double sr = 44100; juce::Random rnd (3); auto d = std::make_shared<SampleData>(); d->rate = sr; const int beat = (int) (sr * 60 / 170 / 4); d->audio.setSize (2, beat * 32); d->audio.clear(); std::vector<int> loud, soft; auto* x = d->audio.getWritePointer (0);
    auto hit = [&] (int step, int kind, float vol) { const int at = step * beat + (step % 2 ? 300 : 0); (vol > 0.3f ? loud : soft).push_back (at); double ph = 0; float hp = 0; for (int i = 0; i < (kind == 2 ? 2600 : 9000) && at + i < d->audio.getNumSamples(); ++i) { const double t = i / sr; ph += (kind == 0 ? 50 + 120 * std::exp (-t * 40) : 190) / sr * 6.283185; const float n = rnd.nextFloat() * 2 - 1, h = n - hp; hp = n; x[at + i] += vol * (float) (kind == 0 ? std::sin (ph) * std::exp (-t * 12) : kind == 1 ? (0.5 * std::sin (ph) + 0.6 * n) * std::exp (-t * 16) : 0.5 * h * std::exp (-t * 60)); } }; // kick, snare, hat
    for (int bar = 0; bar < 2; ++bar) { const int o = bar * 16; for (int s : { 0, 2, 10 }) hit (o + s, 0, 0.9f); for (int s : { 4, 12 }) hit (o + s, 1, 0.8f); for (int s : { 7, 9, 15 }) hit (o + s, 1, 0.1f); for (int s : { 6, 8, 14 }) hit (o + s, 2, 0.25f); }
    juce::FloatVectorOperations::copy (d->audio.getWritePointer (1), x, d->audio.getNumSamples()); d->buildPeaks(); auto found = [&] (const std::vector<int>& got, const std::vector<int>& want) { int n = 0; for (int w : want) for (int g : got) if (std::abs (g - w) < sr * 0.004) { ++n; break; } return n; };
    const auto hits = findHits (*d); const auto mid = pickHits (hits, 0.5f), low = pickHits (hits, 0.15f), high = pickHits (hits, 1); std::cout << "        " << loud.size() << " loud and " << soft.size() << " soft; found by default " << found (mid, loud) << " and " << found (mid, soft) << " of " << mid.size() << ", low " << found (low, loud) << " and " << found (low, soft) << " of " << low.size() << ", full " << found (high, loud) << " and " << found (high, soft) << " of " << high.size() << "; before " << found (findTransients (*d), loud) << " and " << found (findTransients (*d), soft) << "\n";
    CHECK (found (mid, loud) == (int) loud.size() && found (mid, soft) == (int) soft.size() && mid.size() == loud.size() + soft.size()); CHECK (low.size() < mid.size() && found (low, loud) >= 8); CHECK (high.size() >= mid.size() && (int) high.size() <= kMaxSlices);
    // written into the grid at its own speed, the slices play what the sample was
    auto s = std::make_shared<Song>(); s->bpm = 170; s->lpb = 4; s->layout = { 0 }; auto i = std::make_shared<Instrument> (*makeInstrument (d)); i->slices = mid; s->instruments = { i }; auto p = std::make_shared<Pattern> (32); const int n = layHits (p->tracks[0], 32, 0, 0, *i, d->length() / sr * 170 / 60 * 4); s->patterns = { p }; s->order = { 0 }; s->tracks[0].cols = columnsUsed (s->patterns, 0); CHECK (n == (int) mid.size()); CHECK (p->tracks[0].cell (4, 0).note == kSliceBase + 2 && p->tracks[0].cell (4, 0).delay < 10);
    auto rendered = [&] (std::shared_ptr<Song> q) { auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (sr, 512); e.setSong (q); e.play(); juce::AudioBuffer<float> all (2, 512 * 200), b (2, 512), in (2, 512); in.clear(); for (int k = 0; k < 200; ++k) { b.clear(); juce::MidiBuffer m; e.process (b, in, m, {}); for (int c = 0; c < 2; ++c) all.copyFrom (c, k * 512, b, c, 0, 512); } if (! q->instruments[0]->slices.empty()) CHECK (e.sliceLit[2] > 0 && e.sliceLit[127] == 0); return all; };
    auto whole = std::make_shared<Song> (*s); auto w = std::make_shared<Instrument> (*i); w->slices.clear(); whole->instruments = { w }; auto wp = std::make_shared<Pattern> (32); wp->tracks[0].cell (0, 0) = { w->root, 0, -1, 0 }; whole->patterns = { wp }; const auto a = rendered (s), b = rendered (whole); double aa = 0, bb = 0; for (int k = 0; k < 100000; k += 400) { const double l1 = a.getRMSLevel (0, k, 400), l2 = b.getRMSLevel (0, k, 400); aa += std::abs (l1 - l2); bb += l2; } std::cout << "        cut up against whole: " << aa / bb * 100 << "% apart\n"; CHECK (aa / bb < 0.08);
}
static void testCommands()
{
    std::cout << "Commands on the steps\n"; const double sr = 48000; auto tone = std::make_shared<SampleData>(); tone->rate = sr; tone->audio.setSize (1, 480000); for (int i = 0; i < 480000; ++i) tone->audio.setSample (0, i, (float) (0.5 * std::sin (i * 480 / sr * 6.283185307179586))); tone->buildPeaks();
    auto song = [&] (SamplePtr d) { auto s = std::make_shared<Song>(); s->bpm = 60; s->lpb = 4; s->layout = { 0 }; auto i = makeInstrument (d); s->instruments = { i }; return s; }; // a step is 12000 samples
    auto play = [&] (std::shared_ptr<Song> s, std::function<void (PatternTrack&)> f, double lines = 6) { auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; f (p->tracks[0]); s->patterns = { p }; s->order = { 0 }; return renderOffline (s, sr, false, 0, (juce::int64) (lines * 12000)); };
    auto hz = [&] (const juce::AudioBuffer<float>& b, double line, int n = 2400) { const int a = (int) (line * 12000); double first = -1, last = 0; int up = 0; for (int i = a + 1; i < a + n; ++i) { const float x = b.getSample (0, i - 1), y = b.getSample (0, i); if (x < 0 && y >= 0) { last = i - 1 + x / (x - y); if (first < 0) first = last; else ++up; } } return up / std::max (1.0, last - first) * sr; }; auto semis = [&] (double f) { return 12 * std::log2 (f / 480); };
    auto level = [&] (const juce::AudioBuffer<float>& b, double line, int n = 1000) { return b.getMagnitude (0, (int) (line * 12000), n); }; auto s = song (tone); const float full = level (play (s, [] (auto&) {}), 2);
    auto x = play (s, [] (PatternTrack& t) { t.fx[1] = { 'U', 0x20 }; }); CHECK_NEAR (semis (hz (x, 0.5)), 0, 0.02); CHECK_NEAR (semis (hz (x, 1.4)), 1, 0.08); CHECK_NEAR (semis (hz (x, 4)), 2, 0.03); x = play (s, [] (PatternTrack& t) { t.fx[1] = { 'D', 0x60 }; }); CHECK_NEAR (semis (hz (x, 3)), -6, 0.05);
    x = play (s, [] (PatternTrack& t) { t.cell (2, 0) = { 67, 0, 127, 0 }; t.fx[2] = { 'G', 0x38 }; }); CHECK_NEAR (semis (hz (x, 2.9)), 3.5, 0.2); CHECK_NEAR (semis (hz (x, 5)), 7, 0.02); // 3.5 semitones a step, so it takes two
    x = play (s, [] (PatternTrack& t) { t.cell (1, 0) = { 72, 0, 127, 0 }; t.fx[1] = { 'G', 0xff }; t.cell (3, 0) = { 60, 0, 127, 0 }; t.fx[3] = { 'G', 0xff }; }); CHECK_NEAR (semis (hz (x, 2.2)), 12, 0.02); CHECK_NEAR (semis (hz (x, 5)), 0, 0.02); // there and back
    x = play (s, [] (PatternTrack& t) { t.fx[1] = { 'A', 0x47 }; }); CHECK_NEAR (semis (hz (x, 1.01, 1700)), 0, 0.2); CHECK_NEAR (semis (hz (x, 1.0 + 1 / 6.0 + 0.01, 1700)), 4, 0.2); CHECK_NEAR (semis (hz (x, 1.0 + 2 / 6.0 + 0.01, 1700)), 7, 0.2); CHECK_NEAR (semis (hz (x, 3)), 0, 0.02);
    x = play (s, [] (PatternTrack& t) { for (int l = 1; l < 5; ++l) t.fx[(size_t) l] = { 'V', 0x48 }; }); { double lo = 99, hi = -99; for (double l = 1; l < 5; l += 0.05) { const double v = semis (hz (x, l, 700)); lo = std::min (lo, v); hi = std::max (hi, v); } std::cout << "        vibrato between " << lo << " and " << hi << " semitones\n"; CHECK (lo < -0.8 && lo > -1.15 && hi > 0.8 && hi < 1.15); }
    x = play (s, [] (PatternTrack& t) { for (int l = 1; l < 5; ++l) t.fx[(size_t) l] = { 'T', 0x8f }; }); CHECK (level (x, 1.48, 300) < full * 0.05f && level (x, 1.97, 300) > full * 0.9f && level (x, 5.2) > full * 0.98f);
    x = play (s, [] (PatternTrack& t) { t.fx[1] = { 'O', 0x80 }; t.fx[2] = { 'O', 0x80 }; t.cell (4, 0) = { 60, 0, 127, 0 }; }); CHECK_NEAR (level (x, 1.95, 200) / full, 0.52, 0.04); CHECK (level (x, 3.2) < 0.001f && level (x, 4.2) > full * 0.98f);
    x = play (s, [] (PatternTrack& t) { t.fx[0] = { 'I', 0xff }; }); CHECK (level (x, 0, 200) < full * 0.05f && std::abs (level (x, 0.5, 200) / full - 0.5f) < 0.05f && level (x, 1.2) > full * 0.98f);
    // hits that fade, alone and with a slide; a click makes them easy to count
    auto click = song (impulse()); auto peaks = [&] (const juce::AudioBuffer<float>& b) { std::vector<float> v; for (int i = 0; i < b.getNumSamples(); ++i) if (const float a = std::abs (b.getSample (0, i)); a > 0.004f) v.push_back (a); std::cout << "        "; for (float a : v) std::cout << a << " "; std::cout << "\n"; return v; };
    auto h = peaks (play (click, [] (PatternTrack& t) { t.fx[0] = { 'R', 0x64 }; })); CHECK (h.size() == 4 && std::abs (h[1] / h[0] - 0.5f) < 0.02f && h[3] < h[2]); h = peaks (play (click, [] (PatternTrack& t) { t.fx[0] = { 'R', 0xe4 }; })); CHECK (h.size() == 4 && h[3] > h[2] && std::abs (h[2] / h[3] - 0.5f) < 0.02f); h = peaks (play (click, [] (PatternTrack& t) { t.fx[0] = { 'R', 0x44 }; t.fx[1] = { 'R', 0x44 }; })); CHECK (h.size() == 8 && std::is_sorted (h.rbegin(), h.rend())); CHECK (peaks (play (click, [] (PatternTrack& t) { t.fx[0] = { 'R', 0x80 }; })).size() == 16);
    x = play (s, [] (PatternTrack& t) { t.fx[1] = { 'R', 0x04, 'U', 0xc0 }; }); CHECK_NEAR (semis (hz (x, 1.8)), 12 * 0.9, 0.5); CHECK_NEAR (semis (hz (x, 3)), 12, 0.05); // two on one step: the pitch climbs through the hits
    { // no clicks: the level never jumps, neither as a faded note is replaced nor in the tremolo
        x = play (s, [] (PatternTrack& t) { t.fx[1] = { 'O', 0xff }; t.cell (2, 0) = { 60, 0, 127, 0 }; for (int l = 3; l < 6; ++l) t.fx[(size_t) l] = { 'T', 0xcf }; }); float most = 0; for (int i = 1; i < 70000; ++i) if (std::abs (i - 24000) > 200) most = std::max (most, std::abs (x.getSample (0, i) - x.getSample (0, i - 1))); CHECK (most < 0.5f * 0.0629f * 1.1f); CHECK (level (x, 1.985, 170) < full * 0.05f);
    }
    { // on drum pads: offset, backwards, cut, slide and fade
        auto ramp = std::make_shared<SampleData>(); ramp->rate = sr; ramp->audio.setSize (1, 48000); for (int i = 0; i < 48000; ++i) ramp->audio.setSample (0, i, (float) i / 48000.0f * (float) std::sin (i * 0.0628318)); ramp->buildPeaks(); auto i = std::make_shared<Instrument> (*makeRack (false)); auto r = std::make_shared<Rack> (*i->rack); r->pads[0].sample = ramp; r->pads[0].level = 0.8f; i->rack = r; r->fillNotes(); const int note = r->notes[0]; auto q = song (tone); q->instruments = { i }; auto on = [note] (PatternTrack& t) { t.cell (0, 0) = { note, 0, 127, 0 }; };
        const auto a = play (q, on), b = play (q, [&] (PatternTrack& t) { on (t); t.fx[0] = { 'S', 0x80 }; }), c = play (q, [&] (PatternTrack& t) { on (t); t.fx[0] = { 'B', 1 }; }), d = play (q, [&] (PatternTrack& t) { on (t); t.fx[1] = { 'C', 0x80 }; }), f = play (q, [&] (PatternTrack& t) { on (t); t.fx[1] = { 'U', 0xc0 }; }), g = play (q, [&] (PatternTrack& t) { on (t); t.fx[1] = { 'O', 0xff }; });
        std::cout << "        a pad: " << level (a, 0.1) << ", from halfway " << level (b, 0.1) << ", backwards " << level (c, 0.1) << ", cut " << level (d, 1.7) << ", slid " << semis (hz (f, 2.2)) << ", faded " << level (g, 2.2) << "\n"; CHECK (level (a, 0.1) > 0.005f && level (b, 0.1) > level (a, 0.1) * 5 && level (c, 0.1) > level (b, 0.1) * 1.5f && level (a, 1.7) > 0.1f && level (d, 1.7) < 0.0001f && std::abs (semis (hz (f, 2.2)) - 12) < 0.2 && level (g, 2.2) < 0.001f);
    }
    { // and on the modular synth
        auto q = song (tone); q->instruments = { makeSynth (3) }; auto z = play (q, [] (PatternTrack&) {}), y = play (q, [] (PatternTrack& t) { t.fx[1] = { 'O', 0xff }; }); std::cout << "        the synth: " << level (z, 2.2) << ", faded " << level (y, 2.2) << "\n"; CHECK (level (z, 1.0) > 0.01f && level (y, 2.2) < 0.0005f);
    }
    { // saved, and an older song's sixteen hits
        auto q = song (tone); auto p = std::make_shared<Pattern> (16); p->tracks[0].fx[3] = { 'R', 0x34, 'U', 0x12 }; p->tracks[0].fx[4] = { 'R', 0x20 }; q->patterns = { p }; q->tracks[0].twoFx = true; juce::MemoryOutputStream o; saveSong (*q, o); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); auto l = loadSong (in); const auto& f = l->patterns[0]->tracks[0].fx[3]; CHECK (l->tracks[0].twoFx && f.cmd == 'R' && f.val == 0x34 && f.cmd2 == 'U' && f.val2 == 0x12 && l->patterns[0]->tracks[0].fx[4].val == 0x20);
        for (auto& i : fxInfos()) { CHECK (juce::String (kFxLetters).containsChar ((juce::juce_wchar) i.cmd)); for (int v : i.tries) if (fxSays (i.cmd, v).isEmpty()) CHECK (false); } CHECK (fxInfos().size() == juce::String (kFxLetters).length());
    }
}

// Every piece of SuperCollider in the guides and the Examples menu, through the real program.
static void testGuides()
{
    std::cout << "SuperCollider in the guides\n"; const double sr = 48000; if (! CodeBridge::findLanguage().existsAsFile()) { std::cout << "        not installed here: skipped\n"; return; }
    auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->layout = { 0 }; auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (sr, 256); e.setSong (s); juce::MidiBuffer none; std::vector<float> l; const auto t0 = std::chrono::steady_clock::now(); long done = 0; CodeBridge b (e);
    auto until = [&] (double seconds, std::function<bool()> stop = {}) { const long end = done + (long) (seconds * sr); while (done < end) { juce::AudioBuffer<float> o (2, 256), in (2, 256); in.clear(); e.process (o, in, none, {}); for (int i = 0; i < 256; ++i) l.push_back (std::max (std::abs (o.getSample (0, i)), std::abs (o.getSample (1, i)))); done += 256; b.poll(); if (stop && stop()) return true; std::this_thread::sleep_until (t0 + std::chrono::duration_cast<std::chrono::steady_clock::duration> (std::chrono::duration<double> ((double) done / sr))); } return ! stop; };
    b.start (sr); if (! until (90, [&] { return b.state == CodeBridge::ready; })) { CHECK (false); return; }
    auto top = [&] { float v = 0; for (float x : l) v = std::max (v, x); return v; }; auto judge = [&] (const juce::String& name, int row, float least) { const bool plays = until (4, [&] { return b.cells[0][(size_t) row] == CodeBridge::playing || b.cells[0][(size_t) row] == CodeBridge::broken; }) && b.cells[0][(size_t) row] == CodeBridge::playing; l.clear(); until (1.3); const float v = top(); const bool ok = plays && v > least && v < 1.5f; failures += ! ok; std::cout << (ok ? "  ok    " : "  FAIL  ") << name << "  peak " << v << "\n"; if (! ok) std::cout << b.log.substring (std::max (0, b.log.length() - 500)) << "\n"; };
    b.run (0, 0, kOwnInstrument); judge ("Your own instrument", 0, 0.02f); b.run (0, 0, "Pbind(\\instrument, \\cc_bass, \\degree, Pseq([0, 4], inf), \\dur, 0.25, \\amp, 0.5)"); until (1.5);
    b.run (0, kFxRow, kOwnEffect); judge ("Your own effect", kFxRow, 0.02f); for (auto& x : scEffects()) { b.run (0, kFxRow, x.code); judge (x.name, kFxRow, 0.02f); } b.stop (0, kFxRow);
    b.stop (0, 0); until (0.5); auto alone = [&] (const juce::String& name, const juce::String& t) { b.eval (t); until (1); l.clear(); until (0.8); const float v = top(); const bool ok = v > 0.01f && v < 1.5f; failures += ! ok; std::cout << (ok ? "  ok    Run: " : "  FAIL  Run: ") << name << "  peak " << v << "\n"; if (! ok) std::cout << b.log.substring (std::max (0, b.log.length() - 500)) << "\n"; b.eval ("CmdPeriod.run"); until (0.5); };
    alone ("Your own instrument", tryInstrument (kOwnInstrument)); alone ("Your own effect", tryEffect (kOwnEffect)); for (auto& x : scEffects()) alone (x.name, tryEffect (x.code));
    for (int k = 0; k < (int) synthLibrary().size(); ++k) if (const auto t = libraryBlock (k); t.isNotEmpty()) { b.stop (0, 0); until (0.3); b.run (0, 0, t); judge (synthLibrary()[(size_t) k].label, 0, 0.004f); }
}

// With SuperCollider installed: plays real code through the built-in server, in real time.
static void testCode()
{
    std::cout << "SuperCollider terminals\n"; const double sr = 48000;
    if (! CodeBridge::findLanguage().existsAsFile()) { std::cout << "        not installed here: skipped\n"; return; }
    auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->layout = { 0, 1 }; s->tracks[1].num = 3; s->tracks[1].den = 2;
    const char* tick = "// tick\nPbind(\\instrument, \\t_click, \\dur, 1, \\amp, 1)";
    s->tracks[0].code.text[0] = tick; s->tracks[0].code.playing = 0; s->tracks[1].code.text[0] = tick; s->tracks[1].code.playing = 0;
    auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (sr, 256); e.setSong (s);
    juce::MidiBuffer none; std::vector<float> l, r; const auto t0 = std::chrono::steady_clock::now(); long done = 0; CodeBridge b (e); float in0 = 0;
    auto until = [&] (double seconds, std::function<bool()> stop = {}) { const long end = done + (long) (seconds * sr); while (done < end) { juce::AudioBuffer<float> o (2, 256), in (2, 256); for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::fill (in.getWritePointer (c), in0, 256); e.process (o, in, none, {}); l.insert (l.end(), o.getReadPointer (0), o.getReadPointer (0) + 256); r.insert (r.end(), o.getReadPointer (1), o.getReadPointer (1) + 256); done += 256; b.poll(); if (stop && stop()) return true; std::this_thread::sleep_until (t0 + std::chrono::duration_cast<std::chrono::steady_clock::duration> (std::chrono::duration<double> ((double) done / sr))); } return ! stop; };
    auto clear = [&] { l.clear(); r.clear(); }; auto rms = [&] (int a, int n) { double x = 0; for (int i = a; i < a + n && i < (int) l.size(); ++i) x += l[(size_t) i] * l[(size_t) i]; return std::sqrt (x / n); };
    auto hits = [&] { std::vector<int> h; for (int i = 0; i < (int) l.size(); ++i) if (std::abs (l[(size_t) i]) > 0.2f && (h.empty() || i - h.back() > 2000)) h.push_back (i); return h; };
    b.start (sr); const bool up = until (90, [&] { return b.state == CodeBridge::ready; }); std::cout << b.log; CHECK (up); if (! up) return; std::cout << "        ready after " << (double) done / sr << " s\n";
    b.eval ("SynthDef(\\t_click, { |out, amp = 1| FreeSelf.kr(Line.kr(0, 1, 0.01) >= 1); OffsetOut.ar(out, Impulse.ar(0) * amp ! 2) }).add; SynthDef(\\t_blip, { |out, amp = 1| OffsetOut.ar(out, Line.ar(1, 0, 0.005, doneAction: 2) * amp ! 2) }).add;"); until (0.5);
    {   // values that every block shares
        auto& sh = tl::Shared::all(); b.run (0, 0, "{ K2A.ar(~get.(\\t_level, 0.1)) ! 2 }"); CHECK (until (4, [&] { return b.cells[0][0] == CodeBridge::playing; })); until (0.6); clear(); until (0.2); const double first = rms (0, 4800); sh.set (sh.find ("t_level"), 0.3f); until (0.2); clear(); until (0.2); const double then = rms (0, 4800); std::cout << "        a shared value: " << first << ", then " << then << "\n"; CHECK (first > 0.02 && std::abs (then / first - 3) < 0.1);
        b.run (0, 0, "{ ~send.(\\t_out, DC.kr(0.7)); Silent.ar ! 2 }"); until (1.5); CHECK (std::abs (sh.get (sh.find ("t_out")) - 0.7f) < 0.001f); b.run (0, 0, "Pbind(\\instrument, \\t_click, \\dur, 0.25, \\amp, Pfunc { ~send.(\\t_seen, ~get.(\\t_level, 9) * 2); 0 })"); until (2); CHECK (std::abs (sh.get (sh.find ("t_seen")) - 0.6f) < 0.001f); b.stop (0, 0); until (0.5); clear(); // sounds send, and patterns read and send
    }
    {   // patches: compiled by the language, on request
        auto& f = tl::ScForge::get(); b.onDef = [&] (int id, bool ok, juce::String t) { f.heard (id, ok, t); }; const auto& sc = *tl::patchLanguage ("sc"); juce::String err; const juce::String tag ("// " + juce::String (juce::Time::currentTimeMillis()) + "\n"); auto settle = [&] (tl::PatchPlug& p) { return until (10, [&] { f.poll (b, juce::Time::getMillisecondCounter()); return p.checkFile() && ! p.isWaiting(); }); };
        auto fx = tl::PatchPlug::create (tl::PatchPlug::describe (sc, "New patch", {}, false), sr, err), ins = tl::PatchPlug::create (tl::PatchPlug::describe (sc, "New patch", {}, true), sr, err); auto level = [] (tl::PatchPlug& p, float in) { juce::AudioBuffer<float> x (2, 64); juce::MidiBuffer m; float v = 0; for (int i = 0; i < 200; ++i) { m.clear(); if (i == 0) m.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 127), 0); for (int c = 0; c < 2; ++c) for (int j = 0; j < 64; ++j) x.setSample (c, j, in); p.processBlock (x, m); if (i > 100) v = std::max (v, x.getMagnitude (0, 64)); } return v; };
        fx->load (tag + "{ |in, gain = 0.5| in * gain }", "half", {}, true); CHECK (fx->isWaiting()); CHECK (settle (*fx)); CHECK (fx->problem().isEmpty() && fx->knobCount() == 1 && std::abs (level (*fx, 0.4f) - 0.2f) < 0.001f);
        fx->load (tag + "\n{ |in, gain = 0.5|\n\tin * * gain\n}", "half", {}, true); CHECK (settle (*fx)); std::cout << "        " << fx->problem() << "\n"; CHECK (fx->older() && fx->problem().contains ("line 4") && std::abs (level (*fx, 0.4f) - 0.2f) < 0.001f);
        fx->load (tag + "{ |in| in.nothingLikeIt }", "x", {}, true); CHECK (settle (*fx)); std::cout << "        " << fx->problem() << "\n"; CHECK (fx->problem().contains ("nothingLikeIt"));
        fx->load (tag + "{ |in| \"text\" }", "x", {}, true); CHECK (settle (*fx)); std::cout << "        " << fx->problem() << "\n"; CHECK (fx->older());
        fx->load (tag + "(\n SynthDef(\\mine, { |out, wet = 0.25| ReplaceOut.ar(out, In.ar(out, 2) * wet) }).add;\n)\n(\n SynthDef(\\other, { 0 })\n)", "def", {}, true); CHECK (settle (*fx)); std::cout << "        " << fx->problem() << "\n"; CHECK (fx->problem().isEmpty() && std::abs (level (*fx, 0.4f) - 0.1f) < 0.001f);
        ins->load (tag + "{ |freq| SinOsc.ar(freq) }", "plain", {}, true); CHECK (settle (*ins)); CHECK (ins->problem().isEmpty()); std::cout << "        a plain sine: " << level (*ins, 0) << "\n"; CHECK (level (*ins, 0) > 0.5f);
        ins->load (tag + "{ |freq, gate, amp = 0.5| SinOsc.ar(freq) * gate * amp }", "plain", {}, true); CHECK (settle (*ins)); std::cout << "        " << ins->problem() << "\n"; CHECK (ins->problem().isEmpty() && level (*ins, 0) > 0.3f);
    }
    b.run (0, 0, tick, true); CHECK (until (3, [&] { return b.cells[0][0] == CodeBridge::armed; }));
    clear(); e.play(); until (6); auto h = hits(); show (h); // the song starts after the lead, on the beat, every 24000 samples
    const int lead = (int) (Engine::kCodeLead * sr); bool on = h.size() >= 10; for (size_t i = 0; i < h.size(); ++i) on &= std::abs (h[i] - (lead + (int) i * 24000)) <= 64 + 24; CHECK (on);
    b.stop (0, 0); until (0.3); b.run (1, 0, tick); clear(); const long mark = done; until (6); h = hits(); show (h); // the second lane runs at 3:2, so its beats are 16000 apart; it comes in on its bar
    on = h.size() >= 8; for (size_t i = 1; i < h.size(); ++i) on &= std::abs (h[i] - h[i - 1] - 16000) <= 70; juce::ignoreUnused (mark); CHECK (on);
    b.run (1, 0, "Pbind(\\dur, "); CHECK (until (3, [&] { return b.cells[1][0] == CodeBridge::broken; })); clear(); until (1); CHECK (hits().size() >= 2); // the old one plays on
    b.run (1, 0, "// tone\n{ SinOsc.ar(440, 0, 0.3) }"); until (3); clear(); until (0.5); std::cout << "        tone " << rms (0, 20000) << "\n"; CHECK (std::abs (rms (0, 20000) - 0.212) < 0.01);
    b.run (1, kFxRow, "{ |in| in * 0.5 }"); CHECK (until (3, [&] { return b.cells[1][(size_t) kFxRow] == CodeBridge::playing; })); until (0.4); clear(); until (0.5); CHECK (std::abs (rms (0, 20000) - 0.106) < 0.006);
    { // several effects, one after another, in the order of their blocks; each switched by itself
        const int two = kFxRow + 3; auto top = [&] { until (0.5); clear(); until (0.3); return *std::max_element (l.begin(), l.end()); }; b.run (1, two, "{ |in| in.clip2(0.1) }"); CHECK (until (3, [&] { return b.cells[1][(size_t) two] == CodeBridge::playing; })); b.setOrder (1, { 0, kFxRow, two }); const float first = top(); b.setOrder (1, { 0, two, kFxRow }); const float second = top(); b.stop (1, kFxRow); const float alone = top(); b.stop (1, two); const float none = top();
        std::cout << "        halved then clipped " << first << ", clipped then halved " << second << ", clipped " << alone << ", neither " << none << "\n"; CHECK (std::abs (first - 0.1f) < 0.01f && std::abs (second - 0.05f) < 0.01f && std::abs (alone - 0.1f) < 0.01f && std::abs (none - 0.3f) < 0.01f);
    }
    b.stop (1, 0); b.stop (1, kFxRow); until (0.5); clear(); until (0.3); CHECK (rms (0, 10000) < 1.0e-4);
    // the master: plain code comes out there, and its FX cell changes everything
    auto m = std::make_shared<Song> (*s); m->master.code.text[(size_t) kFxRow] = "x"; m->instruments = { std::make_shared<Instrument>() }; e.setSong (m);
    b.eval ("x = { SinOsc.ar(300, 0, 0.2) }.play"); until (0.8); clear(); until (0.4); std::cout << "        plain { }.play " << rms (0, 10000) << "\n"; CHECK (std::abs (rms (0, 10000) - 0.1414) < 0.01);
    b.run (kMaster, kFxRow, "{ |in| in * 0.1 }"); until (1); clear(); until (0.4); CHECK (std::abs (rms (0, 10000) - 0.0141) < 0.002); b.eval ("x.free"); b.stop (kMaster, kFxRow); until (0.5);
    in0 = 0.25f; b.eval ("y = { SoundIn.ar([0, 1]) }.play"); until (0.6); clear(); until (0.3); CHECK (std::abs (l[5000] - 0.25f) < 0.01f); in0 = 0; b.eval ("y.free");
    { auto i = std::make_shared<Instrument>(); auto d = std::make_shared<SampleData>(); d->rate = sr; d->name = "My break"; d->audio.setSize (1, 48000); for (int k = 0; k < 48000; ++k) d->audio.setSample (0, k, k < 24000 ? 0.1f : 0.4f); d->buildPeaks(); i->sample = d; i->name = "My break"; i->slices = { 0, 24000 }; auto q = std::make_shared<Song> (*m); q->instruments = { i }; b.sendSamples (*q); }
    until (0.6); b.run (0, 0, "Pbind(\\type, \\sample, \\sample, \\my_break, \\slice, 1, \\dur, 1, \\amp, 1)"); until (3); clear(); until (0.6); CHECK (std::abs (*std::max_element (l.begin(), l.end()) - 0.283f) < 0.02f);
    e.stop(); until (0.4); clear(); until (0.5); CHECK (rms (0, 20000) < 1.0e-4); clear(); e.play(); until (1.5); CHECK (rms (lead + 2000, 20000) > 0.2); // Stop silences it, Play brings it back
    { // a track's code recorded into its own twinlane
        e.stop(); until (0.4); auto q = std::make_shared<Song> (*m); q->tracks[0].recordOwnOutput = true; e.setSong (q); e.ensureTakes (3, (int) sr * 10); e.armed[0] = true; e.recording = true; b.run (0, 0, "Pbind(\\instrument, \\t_blip, \\dur, 1, \\amp, 1)", true); until (0.5); e.play(); until (3); e.stop(); until (0.2); e.recording = false; e.armed[0] = false;
        int count = 0, first = -1; for (auto& k : e.takes) if (auto* t = k.load(); t && t->state == Take::done && t->count > 48000) { for (int i = 0, last = -9999; i < t->count; ++i) if (std::abs (t->audio.getSample (0, i)) > 0.2f && i - last > 2000) { last = i; ++count; if (first < 0) first = i; } } std::cout << "        recorded " << count << " clicks, the first at " << first << "\n"; CHECK (count >= 5 && first >= 0 && first < 100);
    }
    { // hushed code runs on in its place, drum pads are heard meanwhile; and a song started while a terminal plays falls in on its bar
        e.recording = false; e.armed[0] = false; e.stop(); until (0.5); auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0 }; q->patterns = { std::make_shared<Pattern> (16) }; q->order = { 0 }; e.setSong (q); until (0.2);
        b.eval ("~p = Pbind(\\instrument, \\t_click, \\dur, Pseq([0.5, 0.5, 1], inf), \\amp, 1).play(quant: 1)"); until (1.5); CHECK (b.patterns); clear(); until (4); const auto free0 = hits(); std::vector<int> at; clear(); const long t0 = done; until (1); b.hush (false, true); until (1.1); b.hush (false, false); until (3); at = hits(); show (at);
        bool fits = ! at.empty(), gap = false; for (size_t k = 1; k < at.size(); ++k) { const int d = at[k] - at[k - 1]; gap |= d > 40000; const double beats = d / 24000.0 * 2; fits &= std::abs (beats - std::round (beats)) < 0.01; } int silent = 0; for (int x : at) silent += x > 54000 && x < 98000; juce::ignoreUnused (t0); CHECK (fits && gap && silent == 0); // the same grid of half beats after as before
        b.run (0, 0, "{ SinOsc.ar(500, 0, 0.3) }"); until (2.5); clear(); until (0.4); const double both = rms (0, 18000); b.hush (true, false); until (0.4); clear(); until (2); const auto alone = hits(); CHECK (both > 0.2 && alone.size() >= 3 && rms (alone[0] + 1000, 8000) < 0.001); b.hush (false, true); until (0.4); clear(); until (0.4); CHECK (std::abs (rms (0, 18000) - 0.212) < 0.02); b.hush (true, true); until (0.4); clear(); until (1); CHECK (rms (0, 40000) < 1.0e-4); b.hush (false, false); b.stop (0, 0); until (0.5); // clips and terminal, each on its own
        auto click = std::make_shared<SampleData>(); click->rate = sr; click->audio.setSize (1, 400); click->audio.clear(); click->audio.setSample (0, 0, 0.5f); auto in = std::make_shared<Instrument>(); in->sample = click; in->gain = 1; auto w = std::make_shared<Song> (*q); w->instruments = { in }; auto p = std::make_shared<Pattern> (16); for (int k = 0; k < 16; k += 4) p->tracks[0].cell (k, 0) = { 60, 0, 127 }; w->patterns = { p }; e.setSong (w); until (0.13);
        e.codeBusy = b.patterns.load(); clear(); e.play(); until (6); std::vector<int> low, high; for (int i = 0; i < (int) l.size(); ++i) { const float x = std::abs (l[(size_t) i]); if (x > 0.05f) { if (low.empty() || i - low.back() > 2000) low.push_back (i); } } show (low); int on2 = 0, off2 = 0; for (size_t k = 1; k < low.size(); ++k) { const double beats = (low[k] - low[0]) / 12000.0; if (std::abs (beats - std::round (beats)) < 0.012) ++on2; else ++off2; } std::cout << "        together " << on2 << ", apart " << off2 << "\n"; CHECK (on2 > 10 && off2 == 0);
        b.eval ("~p.stop; ~p = nil"); e.stop(); until (0.6); CHECK (! b.patterns); e.codeBusy = false; clear(); until (0.5); CHECK (rms (0, 20000) < 1.0e-4); e.setSong (q); until (0.1);
    }
    { // clips started and stopped by steps of the song, on the beat, from the first beat and across the turn of the pattern
        e.recording = false; e.armed[0] = false; e.stop(); until (0.5); auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0 }; auto p = std::make_shared<Pattern> (32); p->tracks[0].setCode (0, 0); p->tracks[0].setCode (8, -1); p->tracks[0].setCode (16, 1); p->tracks[0].setCode (22, 0); p->tracks[0].setCode (24, -1); q->patterns = { p }; q->order = { 0 }; e.setSong (q); until (0.1);
        const char* one = "Pbind(\\instrument, \\t_click, \\dur, 0.5, \\amp, 1)"; const char* two = "Pbind(\\instrument, \\t_click, \\dur, 0.25, \\amp, 1)"; b.makeReady (0, 0, one); b.makeReady (0, 1, two); until (0.5); clear(); double last = -1e9; e.play();
        until (5.6, [&] { const auto w = e.whereNow(); if (w.running) for (auto& c : cuesAhead (*q, w, 0.45)) if (c.line > last + 0.3) { last = c.line; b.cue (w.epoch, c.track, c.clip, c.line / 4.0); } return false; });
        auto h2 = hits(); show (h2); std::vector<int> want; for (int turn = 0; turn < 2; ++turn) for (double x : { 0.0, 2.0, 4.0, 6.0, 16.0, 17.0, 18.0, 19.0, 20.0, 21.0, 22.0 }) if (const int k = lead + (int) ((x + turn * 32) * 6000); k < 5.5 * sr) want.push_back (k);
        bool good = h2.size() == want.size(); for (size_t k = 0; k < std::min (h2.size(), want.size()); ++k) good &= std::abs (h2[k] - want[k]) <= 64 + 48; CHECK (good); e.stop(); until (0.5); clear(); until (1); CHECK (rms (0, 40000) < 1.0e-4); // and nothing more once the song stops
    }
    { // the terminal plays into the master, whether or not anything has a clip; and a track can record its code alone
        e.recording = false; e.armed[0] = false; e.stop(); until (0.4); auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0 }; e.setSong (q); until (0.1); b.eval ("x = { SinOsc.ar(300, 0, 0.2) }.play"); until (0.8); clear(); until (0.4); CHECK (std::abs (rms (0, 10000) - 0.1414) < 0.01); b.eval ("x.free"); until (0.3);
        for (auto& k : e.takes) if (auto* t = k.load()) t->state = Take::idle; auto w = std::make_shared<Song> (*q); auto noise = std::make_shared<SampleData>(); noise->rate = sr; noise->audio.setSize (1, 480000); for (int i = 0; i < 480000; ++i) noise->audio.setSample (0, i, 0.5f); noise->buildPeaks(); auto i = std::make_shared<Instrument>(); i->sample = noise; w->instruments = { i };
        auto p = std::make_shared<Pattern> (64); p->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; w->patterns[0] = p; w->tracks[0].recordCode = true; e.setSong (w); e.ensureTakes (3, (int) sr * 10); e.armed[0] = true; e.recording = true; b.run (0, 0, "{ SinOsc.ar(440, 0, 0.1) }", true); until (0.5); e.play(); until (3); clear(); until (0.2); const float heard = *std::max_element (l.begin(), l.end()); e.armed[0] = false; until (0.2);
        float most = 0; int n = 0; for (auto& k : e.takes) if (auto* t = k.load(); t && t->state == Take::done) { n = t->count; most = t->audio.getMagnitude (0, n / 2, n / 4); } std::cout << "        heard " << heard << ", on the tape " << most << "\n"; CHECK (heard > 0.4f && n > 48000 && std::abs (most - 0.1f) < 0.01f); b.stop (0, 0); until (0.3);
    }
    { // the main terminal into a channel: through its mute, also what the code starts later, and not what plays into the master
        e.recording = false; e.stop(); b.eval ("CmdPeriod.run"); until (0.6); auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0, 1 }; auto quiet = std::make_shared<Song> (*q); quiet->tracks[1].mute = true; e.setSong (q); until (0.1); auto level = [&] (std::shared_ptr<Song> w) { e.setSong (w); until (0.3); clear(); until (0.3); return rms (0, 12000); };
        for (auto* c : { "{ SinOsc.ar(300, 0, 0.2) }.play", "fork { 0.3.wait; { SinOsc.ar(300, 0, 0.2) }.play }", "Pbind(\\instrument, \\default, \\dur, 0.1, \\amp, 0.3).play" }) { b.eval (c, 1); until (0.9); const double on = level (q), off = level (quiet), back = level (q); std::cout << "        into channel 2: " << on << ", muted " << off << "  " << c << "\n"; CHECK (on > 0.02 && off < 1.0e-4 && back > 0.02); b.eval ("CmdPeriod.run"); until (0.5); }
        b.eval ("{ SinOsc.ar(300, 0, 0.2) }.play"); until (0.6); CHECK (std::abs (level (quiet) - 0.1414) < 0.01); b.eval ("{ SinOsc.ar(440, 0, 0.2) }.play", 1); until (0.5); CHECK (std::abs (level (quiet) - 0.1414) < 0.01); CHECK (std::abs (level (q) - 0.2) < 0.01); b.hush (false, true); until (0.4); clear(); until (0.3); CHECK (rms (0, 12000) < 1.0e-4); b.hush (false, false); until (0.4); b.eval ("nope.nope.nope", 1); until (0.2); b.eval ("CmdPeriod.run"); until (0.5); clear(); until (0.3); CHECK (rms (0, 12000) < 1.0e-4);
        b.eval ("{ SinOsc.ar(300, 0, 0.2) }.play"); until (0.6); CHECK (std::abs (level (quiet) - 0.1414) < 0.01); b.eval ("CmdPeriod.run"); until (0.4); e.setSong (q); until (0.1); // an error in a channel's code does not leave the terminal there
    }
    { // the names it knows arrive a moment later
        until (3); auto n = Symbols::shared(); juce::String pre; auto c = n->complete ("{ MoogLad", pre); std::cout << "        " << n->classes.size() << " classes, " << n->methods.size() << " methods; SinOsc.ar(" << n->hint ("SinOsc.ar(").args.joinIntoString (", ") << ")\n"; CHECK (n->classes.size() > 1400 && ! c.empty() && c[0].text == "MoogLadder" && n->hint ("SinOsc.ar(1, 2, ").args[2] == "mul = 1.0");
    }
    { // your own SynthDefs: read from a folder, compiled, known by name, and changed while running
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("tl-synths-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000))); dir.createDirectory(); userSynthFolder() = dir.getFullPathName(); const auto f = dir.getChildFile ("a.scd"); f.replaceWithText ("SynthDef(\\tlTest, { |out, freq = 200, amp = 0.5, bright = 3| Out.ar(out, SinOsc.ar(freq) * Env.perc(0.001, 0.2).kr(2) * amp ! 2) }).add;\nSynthDef(\\tlBad, { Nope.ar }).add;"); UserSynths us; b.onDef = [&] (int id, bool ok, juce::String t) { us.heard (id, ok, t); }; us.poll (b, true); for (int i = 0; i < 12 && (us.fresh.isEmpty() || us.errors.empty()); ++i) { us.poll (b, false); until (0.25); }
        const int k = librarySynth ("tlTest"); std::cout << "        " << us.fresh.joinIntoString (",") << ", errors " << us.errors.size() << (us.errors.empty() ? juce::String() : " " + us.errors.begin()->second) << "\n"; CHECK (k > 0 && us.errors.size() == 1 && synthLibrary()[(size_t) k].params.size() == 1 && synthLibrary()[(size_t) k].params[0].name == "bright");
        b.eval ("Synth(\\tlTest, [\\amp, 0.6])"); until (0.1); clear(); b.eval ("Synth(\\tlTest, [\\amp, 0.6])"); until (0.4); CHECK (*std::max_element (l.begin(), l.end()) > 0.3f); b.padErrors.clear(); b.sendPad (0, 9, "Synth(\\tlTest); // from the pool"); b.sendPad (0, 10, "\\nobody"); until (1); CHECK (b.padErrors.size() == 1 && b.padErrors.count ({ 0, 10 }) == 1);
        us.fresh.clear(); until (1.1); f.replaceWithText ("SynthDef(\\tlTest, { |out, freq = 200, amp = 0.5, bright = 3, extra = 0.2| Out.ar(out, SinOsc.ar(freq) * extra * Env.perc(0.001, 0.2).kr(2) * amp ! 2) }).add;"); f.setLastModificationTime (juce::Time::getCurrentTime() + juce::RelativeTime::seconds (5)); us.look(); for (int i = 0; i < 12 && us.fresh.isEmpty(); ++i) { us.look(); us.poll (b, false); until (0.25); } const int k2 = librarySynth ("tlTest"); CHECK (k2 > k && synthLibrary()[(size_t) k2].params.size() == 2 && us.errors.empty()); b.padErrors.clear();
        // sorted into folders: moved, it stays one synth; deleted, it leaves the list
        us.poll (b, false); const int now = librarySynth ("tlTest"); us.fresh.clear(); dir.getChildFile ("Pads").createDirectory(); CHECK (us.move ("a.scd", "Bass/Deep").isEmpty() && dir.getChildFile ("Bass/Deep/a.scd").existsAsFile() && UserSynths::folders().contains ("Pads") && UserSynths::folders().contains ("Bass/Deep")); us.look(); us.poll (b, false); until (0.6); us.look(); us.poll (b, false);
        CHECK (now > 0 && librarySynth ("tlTest") == now && synthLibrary()[(size_t) now].source == "Bass/Deep/a.scd" && ! synthLibrary()[(size_t) now].hidden); CHECK (us.move ("a.scd", "Pads").isNotEmpty()); dir.getChildFile ("Bass/Deep/a.scd").deleteFile(); us.look(); us.poll (b, false); CHECK (synthLibrary()[(size_t) now].hidden); dir.deleteRecursively();
    }
    { // the generators of sc3-plugins: some are played in the engine, and the language has their classes
        e.stop(); until (0.4); for (auto* c : { "DFM1.ar(Saw.ar(110), 900, 0.8)", "MoogLadder.ar(Saw.ar(110), 2000, 0.3)", "GlitchRHPF.ar(Saw.ar(110), 900, 0.5)", "DWGPlucked.ar(220, 0.6, inp: LPF.ar(WhiteNoise.ar, 3000) * Decay.kr(Impulse.kr(3), 0.01)) * 0.1", "StkClarinet.ar(220)", "StkMandolin.ar(220, 64, 64, 64, 64, 64, 1)", "JPverb.ar(Impulse.ar(4) ! 2)", "Greyhole.ar(Impulse.ar(4) ! 2)", "NHHall.ar(Impulse.ar(4) ! 2)", "OteyPiano.ar(220, 1, 0) * 0.2", "CrossoverDistortion.ar(SinOsc.ar(220))", "SawDPW.ar(110)" })
        {
            b.eval (juce::String ("~x = { ") + c + " * 0.2 }.play"); until (0.3); clear(); until (0.6); float m = 0; for (float y : l) m = std::max (m, std::abs (y)); b.eval ("~x.free; ~x = nil"); until (0.3); std::cout << "        " << c << "  " << m << "\n"; CHECK (m > 0.0005f && m < 4);
        }
    }
    { // a pad with code of its own
        e.recording = false; e.armed[0] = false; e.stop(); until (0.4); auto q = std::make_shared<Song>(); q->layout = { 0, 1 }; auto k = std::make_shared<Rack>(); k->pads[0].code = "x"; k->pads[0].useCode = true; k->pads[0].plays = padSynth; k->pads[1] = k->pads[0]; k->pads[1].out = 1; auto i = std::make_shared<Instrument>(); i->rack = k; q->instruments = { i }; q->tracks[1].mute = true; e.setSong (q);
        b.sendPad (0, 0, "{ |freq = 100, amp = 1| SinOsc.ar(freq) * Env.perc(0.001, 0.2).kr(2) * amp }"); b.sendPad (0, 1, "SynthDef(\\foo, { |out, amp = 1| Out.ar(out, SinOsc.ar(300) * Env.perc(0.001, 0.2).kr(2) * amp ! 2) })"); b.sendPad (0, 5, "{ |freq "); until (1); CHECK (b.padErrors.size() == 1 && b.padErrors.count ({ 0, 5 }) == 1);
        clear(); none.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 127), 0); until (0.006); none.clear(); until (0.6); const float hit = *std::max_element (l.begin(), l.end()); int first = 0; while (first < (int) l.size() && std::abs (l[(size_t) first]) < 1e-3f) ++first; std::cout << "        code pad " << hit << ", first sound at " << first << "\n"; CHECK (hit > 0.2f && first < 400 && std::abs (l.back()) < 1e-3f);
        clear(); none.addEvent (juce::MidiMessage::noteOn (1, 37, (juce::uint8) 127), 0); until (0.006); none.clear(); until (0.5); CHECK (*std::max_element (l.begin(), l.end()) < 1e-3f); q = std::make_shared<Song> (*q); q->tracks[1].mute = false; e.setSong (q); until (0.1); clear(); none.addEvent (juce::MidiMessage::noteOn (1, 37, (juce::uint8) 127), 0); until (0.006); none.clear(); until (0.5); CHECK (*std::max_element (l.begin(), l.end()) > 0.2f);
    }
    { // drum pads from code: \\pad events on the beat, plain OSC messages, and the track argument
        e.recording = false; e.armed[0] = false; e.stop(); until (0.4); auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0, 1 }; q->tracks[0].code = s->tracks[0].code; auto k = std::make_shared<Rack>(); k->pads[4].sample = impulse(); k->pads[5].sample = impulse(); auto i = std::make_shared<Instrument>(); i->rack = k; q->instruments = { i }; e.setSong (q); b.sendSamples (*q);
        b.run (0, 0, "Pbind(\\type, \\pad, \\pad, 5, \\dur, 0.5, \\velocity, 127)", true); until (0.5); clear(); e.play(); until (5); auto x = hits(); show (x); bool good = x.size() >= 8; for (size_t n = 1; n < x.size(); ++n) good &= std::abs (x[n] - x[n - 1] - 12000) <= 48; CHECK (good); if (! x.empty()) { std::cout << "        first pad " << x[0] - lead << " samples from the beat\n"; CHECK (std::abs (x[0] - lead) <= 70); }
        b.stop (0, 0); until (0.5); clear(); b.eval ("s.addr.sendMsg(\"/twinlane/pad\", 6, 127)"); until (0.5); show (hits()); CHECK (hits().size() == 1); auto w = std::make_shared<Song> (*q); w->tracks[1].mute = true; e.setSong (w); until (0.1); clear(); b.eval ("s.addr.sendMsg(\"/twinlane/pad\", 6, 127, 2)"); until (0.5); CHECK (hits().empty()); b.eval ("s.addr.sendMsg(\"/twinlane/pad\", 6, 127, 1)"); until (0.5); CHECK (hits().size() == 1);
    }
    { // code that starts its own synths is seen to play, and a plain mistake is still a mistake
        std::printf ("Code that plays by itself\n"); auto q = std::make_shared<Song>(); q->layout = { 0, 1 }; e.setSong (q); b.stop (0, 0); b.stop (1, 0); until (0.5);
        b.run (0, 0, "~mine = Synth(\\cc_pad, [\\freq, 200, \\amp, 0.3]); ~b = (quit: { 1 });"); until (1.2); clear(); until (0.4); CHECK (b.cells[0][0] == CodeBridge::playing && b.loose[0] && rms (0, 12000) > 0.01);
        b.eval ("CmdPeriod.run"); until (0.8); clear(); until (0.4); CHECK (rms (0, 12000) < 0.001 && ! b.loose[0] && b.cells[0][0] == CodeBridge::stopped);
        b.run (0, 0, "3 + 4"); until (0.8); CHECK (b.cells[0][0] == CodeBridge::broken); b.run (0, 0, "Pbind(\\instrument, \\cc_bass, \\amp, 0.3)"); until (1.5); CHECK (b.cells[0][0] == CodeBridge::playing && ! b.loose[1]); b.stop (0, 0); b.loose.fill (false); until (0.4);
    }
    { // the ways people write a first sound: every one has to start, and end with Stop and with the song's own Stop
        std::printf ("Sounds that are told to play\n"); auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0, 1 }; e.setSong (q); until (0.3); auto sound = [&] (double wait) { until (wait); clear(); until (0.3); return rms (0, 12000); };
        for (const char* t : { "{ Saw.ar(440) }.play", "(\n{ Saw.ar(440) }.play\n)", "(Saw.ar(440)).play", "( Saw.ar(440).play )", "{ Saw.ar(440) }.play;", "{ Saw.ar(440, 0.3) ! 2 }.play()", "Saw.ar(440)", "(\nPbind(\\instrument, \\cc_bass, \\dur, 0.25, \\amp, 0.4).play;\n)", "x = { Saw.ar(440) }.play; x", "fork { loop { (instrument: \\cc_bass, amp: 0.4, sustain: 0.2).play; 0.25.wait } }", "Synth(\\cc_pad, [\\freq, 200, \\amp, 0.3])" })
        {
            b.run (0, 0, t); const double on = sound (1.0); b.stop (0, 0); const double off = sound (0.7); b.run (0, 0, t); const double again = sound (1.0); e.play(); const double song = sound (1.6); e.stop(); const double silent = sound (0.7); e.play(); const double back = sound (2.8); e.stop(); until (0.3); b.stop (0, 0); const double end = sound (0.6); const bool ok = on > 0.01 && off < 1.0e-4 && again > 0.01 && std::abs (again / on - 1) < 0.35 && song > 0.01 && silent < 1.0e-4 && back > 0.01 && end < 1.0e-4; failures += ! ok;
            std::cout << (ok ? "  ok    " : "  FAIL  ") << juce::String (t).replace ("\n", " ") << "\n        on " << on << ", off " << off << ", on again " << again << ", with the song " << song << ", song stopped " << silent << ", song again " << back << ", off " << end << "\n";
        }
        b.loose.fill (false);
    }
    { // a strip whose clips play through another track: heard there, moved while it plays, and back
        std::printf ("A strip playing through another track\n"); e.recording = false; e.armed[0] = false; e.stop(); until (0.4); for (int mode : { 0, 1 })
        {
            auto q = std::make_shared<Song>(); q->bpm = 120; q->lpb = 4; q->layout = { 0, 1 }; q->tracks[1].mute = true; e.setSong (q); until (0.2); b.route (0, 1); b.run (0, 0, mode == 0 ? "{ SinOsc.ar(300, 0, 0.2) }" : "Pbind(\\instrument, \\cc_bass, \\dur, 0.125, \\amp, 0.4)"); until (1.5); clear(); until (0.5); const double there = rms (0, 12000); b.route (0, 0); until (0.6); clear(); until (0.5); const double here = rms (0, 12000); b.route (0, 1); until (0.6); clear(); until (0.5); const double again = rms (0, 12000);
            std::cout << "        muted track " << there << ", its own " << here << ", muted again " << again << "\n"; CHECK (there < 0.001 && here > 0.02 && again < 0.001); b.stop (0, 0); b.route (0, 0); until (0.4);
        }
    }
    std::cout << b.log.fromLastOccurrenceOf ("ready", false, false); b.shutdown(); until (0.3); CHECK (b.state == CodeBridge::off);
}

// --run file code code...: runs a .scd file through Twinlane, then each piece of code, and says how loud it is after each.
static int runFile (const juce::StringArray& a)
{
    auto own = std::make_unique<Engine>(); auto& e = *own; const double sr = 48000; e.prepare (sr, 256); auto s = std::make_shared<Song>(); s->layout = { 0 }; e.setSong (s); CodeBridge b (e); b.start (sr); juce::MidiBuffer none; juce::String said;
    auto t = std::chrono::steady_clock::now(); long done = 0; auto wait = [&] (double sec, bool untilReady) { double p = 0; long n = 0; float top = 0; for (const long end = done + (long) (sec * sr); done < end; done += 256) { juce::AudioBuffer<float> o (2, 256), in (2, 256); in.clear(); e.process (o, in, none, {}); p += std::pow (o.getRMSLevel (0, 0, 256), 2); top = std::max (top, o.getMagnitude (0, 256)); ++n; b.poll(); if (untilReady && b.state == CodeBridge::ready) break; std::this_thread::sleep_until (t + std::chrono::duration_cast<std::chrono::steady_clock::duration> (std::chrono::duration<double> ((double) done / sr))); } return std::pair (std::sqrt (p / (double) std::max (1L, n)), top); };
    wait (60, true); b.log.clear(); b.eval (juce::File::getCurrentWorkingDirectory().getChildFile (a[0]).loadFileAsString()); b.log.clear(); wait (4, false);
    for (int i = 1; i < a.size(); ++i) { b.eval (a[i]); const auto r = wait (2.5, false); std::cout << a[i] << "   level " << r.first << ", peak " << r.second << "\n"; }
    std::cout << b.log; return b.log.contains ("ERROR") ? 1 : 0;
}

// --measure: plays every library synth and says how loud it is and whether it ends (for SuperCollider/library/pack.py).
static int measureLibrary (int from, int to)
{
    std::cout << std::unitbuf;
    const double sr = 48000; const auto& all = synthLibrary(); std::cout << "{\n"; bool first = true;
    for (int k = from; k < std::min (to, (int) all.size()); ++k)
    {
        float top = 0, late = 0; double sum = 0; bool bad = false; float held = 0; const auto t0 = std::chrono::steady_clock::now(); long blocks = 0; int quiet = -1;
        for (float note : { 48.0f, 60.0f, 72.0f })
        {
            auto h = LibraryHost::create (sr); h->ensure (k); h->waitUntilReady (3000); juce::AudioBuffer<float> b (2, 64), rest (1, 64); b.clear(); float* o[512]; for (auto& x : o) x = rest.getWritePointer (0); o[0] = b.getWritePointer (0); o[1] = b.getWritePointer (1);
            std::vector<float> v; for (auto& p : all[(size_t) k].params) v.push_back (p.reset); h->on (0, 0, 5000, k, note, 0.5f / all[(size_t) k].gain, 0, v.data(), (int) v.size());
            for (int i = 0; i < 11 * 750; ++i, ++blocks)
            {
                h->run (o); if (i == 750 && all[(size_t) k].gate >= 0) h->off (0, 5000); const float m = b.getMagnitude (0, 64); if (! (m < 1000)) bad = true;
                if (i < 750) { top = std::max (top, m); for (int c = 0; c < 2; ++c) for (int q = 0; q < 64; ++q) sum += b.getSample (c, q) * b.getSample (c, q); } if (i > 700 && i < 750) held = std::max (held, m); if (i > 10 * 750) late = std::max (late, m); if (bad) break; if (i > 10 * 750 && m > 1e-4f) quiet = 0;
            }
        }
        const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (double) (blocks * 64 / sr);
        std::cout << (first ? "" : ",\n") << "\"" << all[(size_t) k].name << "\":{\"top\":" << (bad ? -1 : top) << ",\"rms\":" << (bad ? -1 : std::sqrt (sum / (750.0 * 64 * 6))) << ",\"late\":" << (bad ? -1 : late) << ",\"cpu\":" << cpu << "}"; first = false; juce::ignoreUnused (quiet, held);
    }
    std::cout << "\n}\n"; return 0;
}

static int probe (const juce::String& name, const juce::String& param)
{
    const int k = librarySynth (name); const auto& s = synthLibrary()[(size_t) k]; for (float x : { 0.0f, 0.3f, 0.6f, 1.0f }) { auto h = LibraryHost::create (48000); h->ensure (k); h->waitUntilReady (3000); juce::AudioBuffer<float> b (2, 64), rest (1, 64); b.clear(); float* o[512]; for (auto& x : o) x = rest.getWritePointer (0); o[0] = b.getWritePointer (0); o[1] = b.getWritePointer (1);
        std::vector<float> v; int at = -1; for (size_t i = 0; i < s.params.size(); ++i) { v.push_back (s.params[i].reset); if (s.params[i].name == param) { at = (int) i; v.back() = s.params[i].value (x); } } const float nn = getenv ("NOTE") ? (float) atof (getenv ("NOTE")) : 60.0f; h->on (0, 0, 5000, k, nn, 0.6f, 0, v.data(), (int) v.size()); double e = 0, d = 0; float last = 0; int first = -1;
        for (int i = 0; i < 750; ++i) { h->run (o); for (int q = 0; q < 64; ++q) { const float y = b.getSample (0, q); if (first < 0 && std::abs (y) > 1e-4f) first = i * 64 + q; e += y * y; d += (y - last) * (y - last); last = y; } } double e2 = 0; const int ramp = getenv ("RAMP") ? atoi (getenv ("RAMP")) : 1; for (int i = 0; i < 375; ++i) { if (i < ramp) h->set (5000, k, at, s.params[(size_t) at].value (x * (1 - (i + 1.0f) / ramp))); h->run (o); if (i > 100) for (int q = 0; q < 64; ++q) e2 += b.getSample (0, q) * b.getSample (0, q); }
        std::cout << param << " = " << s.params[(size_t) at].value (x) << " (control " << s.params[(size_t) at].index << "): energy " << e << ", brightness " << d / std::max (1e-9, e) << ", first " << first << ", after set to lowest " << e2 << "\n"; }
    return 0;
}
static std::shared_ptr<Song> scoreSong()
{
    auto s = std::make_shared<Song>(); s->bpm = 132; s->lpb = 4; s->layout = { 0, 1, 2, 3, 4, 5, 6 }; const char* names[] = { "Lead Guitar", "Bass Guitar", "Alto sax", "Piano", "Kick", "Snare", "Hat" }; for (int t = 0; t < 7; ++t) s->tracks[(size_t) t].name = names[t]; for (auto& t : s->tracks) for (int p = 0; p < kParams; ++p) t.params[(size_t) p] = paramDefault (p); s->tracks[0].cols = s->tracks[3].cols = 4; s->tracks[2].part.as = partAlto; s->tracks[6].num = 3; s->tracks[6].den = 2; s->sheet.title = "Test & Trial"; s->sheet.composer = "Twinlane";
    auto a = std::make_shared<Pattern> (64), b = std::make_shared<Pattern> (28); auto n = [] (Pattern& p, int t, int line, int note, int col = 0, int delay = 0, float len = 0) { Cell c { note, -1, 100, delay }; c.step.len = len; p.tracks[(size_t) t].cell (line, col) = c; };
    const int riff[] = { 0, 52, 2, 55, 3, 57, 6, 59, 8, 62, 10, 64, 11, 62, 14, 59 }; for (int q = 0; q < 16; q += 2) n (*a, 0, riff[q], riff[q + 1]); const int em[] = { 52, 59, 64, 67 }, c9[] = { 48, 55, 64, 72 }, d5[] = { 50, 57, 62, 66 }; for (int k = 0; k < 4; ++k) { n (*a, 0, 16, em[k], k); n (*a, 0, 22, c9[k], k); n (*a, 0, 24, d5[k], k); n (*a, 0, 28, kOff, k); } // chords, one off the beat
    n (*a, 0, 32, 64); n (*a, 0, 33, 66, 0, 85); n (*a, 0, 34, 67, 0, 171); n (*a, 0, 36, 71); n (*a, 0, 37, 69, 0, 85); n (*a, 0, 38, 67, 0, 171); n (*a, 0, 40, 66); n (*a, 0, 48, 40, 0); n (*a, 0, 48, 59, 1); n (*a, 0, 50, 62, 1); n (*a, 0, 52, 64, 1); n (*a, 0, 54, 67, 1); n (*a, 0, 56, 66, 1); n (*a, 0, 60, 63, 1); // triplets, then a ringing low E under a line
    for (int l = 0; l < 64; l += 2) n (*a, 1, l, (l / 16) % 2 ? 31 : 28 + (l % 8 == 6 ? 3 : 0)); n (*a, 2, 4, 69); n (*a, 2, 10, 71); n (*a, 2, 16, 72); n (*a, 2, 30, 71); n (*a, 2, 32, 68); n (*a, 2, 48, kOff);
    for (int l = 0; l < 64; l += 16) { n (*a, 3, l, 40 + l / 16); n (*a, 3, l, 64, 1); n (*a, 3, l, 67, 2); n (*a, 3, l + 4, 71, 3); n (*a, 3, l + 8, 52, 0); } for (int l = 0; l < 64; l += 8) { n (*a, 4, l, 36); n (*a, 4, l + 3, 36); n (*a, 5, l + 4, 38); } for (int l = 0; l < 64; ++l) if (l % 2 == 0) n (*a, 6, l, 42);
    for (int l = 0; l < 28; l += 4) { n (*b, 0, l, 52 + l / 4); n (*b, 4, l, 36); n (*b, 1, l, 28); } s->patterns = { a, b }; s->order = { 0, 1, 0 }; return s;
}
// An LFO on the start, the end and the loop of a sample whose value is its own place in it.
static void testGuitarSynth()
{
    std::printf ("Guitar synth\n"); constexpr double R = 48000;
    // A guitar string, near enough: picked notes with many partials, the high ones dying first, the second partial as strong as the first.
    auto pluck = [] (std::vector<float>& x, double from, double len, double note, float how) { const double hz = 440 * std::pow (2.0, (note - 69) / 12); const int a = (int) (from * R), n = (int) (len * R); if ((int) x.size() < a + n) x.resize ((size_t) (a + n), 0.0f); juce::Random d (a); for (int i = 0; i < n; ++i) { double y = 0; for (int k = 1; k <= 12 && k * hz < 9000; ++k) y += (k == 1 ? 0.8 : 1.0 / k) * std::exp (-i / R * (0.8 + 0.7 * k)) * std::sin (2 * juce::MathConstants<double>::pi * k * hz * i / R + k * k); const double in = std::min (1.0, i / 100.0), out = std::min (1.0, (n - i) / 400.0); x[(size_t) (a + i)] += (float) (how * 0.5 * in * out * (y + (i < 300 ? 0.5 * (d.nextFloat() - 0.5) : 0.0))); } };
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    { // the ear: every note once, at its pitch, soon
        const std::vector<int> notes { 40, 41, 45, 52, 40, 59, 64, 71, 76, 88, 64, 45 }; std::vector<float> x (4800, 0.0f); double worst = 0, slow = 0; int picks = 0, wrong = 0; for (size_t k = 0; k < notes.size(); ++k) pluck (x, 0.1 + 0.4 * (double) k, 0.4, notes[k], k % 3 == 1 ? 0.2f : 0.7f); x.resize (x.size() + 9600, 0.0f);
        PitchEar ear; ear.prepare (rate); std::vector<float> y ((size_t) (x.size() * rate / R) - 4); for (size_t i = 0; i < y.size(); ++i) { const double at = i * R / rate; const size_t j = (size_t) at; y[i] = x[j] + (float) (at - (double) j) * (x[j + 1] - x[j]); }
        for (size_t i = 0; i + 32 <= y.size(); i += 32) { ear.process (y.data() + i, y.data() + i, 32); const double s = i / rate - 0.1; const int k = (int) std::floor (s / 0.4); if (k < 0 || k >= (int) notes.size()) continue; const double in = s - 0.4 * k; if (ear.picked) { ++picks; slow = std::max (slow, in); } if (in > 0.08 && in < 0.36) { const double off = 100 * (60 + 12 * ear.octave - notes[(size_t) k]); if (std::abs (off) > 50) ++wrong; else worst = std::max (worst, std::abs (off)); } }
        std::printf ("        %.0f Hz: %d notes heard of %d, the slowest after %.0f ms, at most %.1f cents off, wrong %d times, ends %s\n", rate, picks, (int) notes.size(), slow * 1000, worst, wrong, ear.gate ? "held" : "silent"); CHECK (picks == (int) notes.size() && slow < 0.05 && worst < 8 && wrong == 0 && ! ear.gate);
        PitchEar quiet; quiet.prepare (rate); int n = 0; juce::Random d (3); for (int i = 0; i < 3000; ++i) { float z[32]; for (int j = 0; j < 32; ++j) z[j] = 0.0015f * (float) std::sin ((i * 32 + j) * 2 * juce::MathConstants<double>::pi * 60 / rate) + 0.0005f * (d.nextFloat() - 0.5f); quiet.process (z, z, 32); n += quiet.picked; } CHECK (n == 0); // hum alone plays nothing
    }
    { // a bend is followed, not picked again
        std::vector<float> x (48000 * 2); double ph = 0; for (size_t i = 0; i < x.size(); ++i) { const double note = 57 + 2 * juce::jlimit (0.0, 1.0, (i / R - 0.5) / 0.5); ph += 440 * std::pow (2.0, (note - 69) / 12) / R; x[i] = 0.4f * (float) (std::sin (6.28318530718 * ph) + 0.5 * std::sin (2 * 6.28318530718 * ph)); } PitchEar e; e.prepare (R); int n = 0; float last = 0, jump = 0; for (size_t i = 0; i + 32 <= x.size(); i += 32) { e.process (&x[i], &x[i], 32); n += e.picked; if (i > 9600) jump = std::max (jump, std::abs (e.octave - last)); last = e.octave; } CHECK (n == 1 && jump < 0.02f); CHECK_NEAR (60 + 12 * e.octave, 59, 0.05);
    }
    auto base = [&] (int preset) { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->addTrack (0); s->instruments = { makeSynth (preset) }; s->patterns = { std::make_shared<Pattern> (64) }; s->order = { 0 }; auto& t = s->tracks[(size_t) s->layout[0]]; t.synth.on = true; t.synth.inst = 0; t.params[pGuitar] = 1; return s; };
    auto play = [&] (std::shared_ptr<Song> s, const std::vector<float>& x, bool hear = true, bool run = false) { auto e = std::make_unique<Engine>(); e->prepare (R, 256); e->setSong (s); e->monitor[(size_t) s->layout[0]] = hear; if (run) e->play (0); juce::AudioBuffer<float> all (2, (int) x.size()), in (2, 256), out (2, 256); all.clear(); juce::MidiBuffer m; for (int i = 0; i + 256 <= (int) x.size(); i += 256) { for (int c = 0; c < 2; ++c) in.copyFrom (c, 0, x.data() + i, 256); out.clear(); e->process (out, in, m, {}); for (int c = 0; c < 2; ++c) all.copyFrom (c, i, out, c, 0, 256); } return all; };
    auto hz = [&] (const juce::AudioBuffer<float>& b, int from, double lo, double hi) { const float* d = b.getReadPointer (0, from); double best = -1; int at = 0; for (int lag = (int) (R / hi); lag <= (int) (R / lo); ++lag) { double s = 0, a = 1.0e-9; for (int i = 0; i < 8000; ++i) { s += d[i] * d[i + lag]; a += d[i + lag] * d[i + lag]; } if (s / std::sqrt (a) > best * 1.02) { best = s / std::sqrt (a); at = lag; } } return R / at; };
    std::vector<float> two; pluck (two, 0.1, 1.0, 45, 0.7f); pluck (two, 1.1, 1.0, 52, 0.7f); two.resize (48000 * 5 / 2, 0.0f);
    for (int k = 14; k < synthPresetNames().size(); ++k)
    {
        auto b = play (base (k), two); const double by = k == 15 || k == 17 || k == 20 ? 0.25 : k == 21 ? 0.5 : 1, a = hz (b, 24000, 24, 400), c = hz (b, 72000, 24, 400); bool good = true; for (int i = 0; i < b.getNumSamples(); ++i) good &= std::isfinite (b.getSample (0, i)); const float loud = b.getMagnitude (0, 9600, 86400), late = b.getMagnitude (0, 114000, 5000);
        std::printf ("        %-16s peak %.3f, after the end %.4f, %.1f and %.1f Hz\n", synthPresetNames()[k].toRawUTF8(), loud, late, a, c); CHECK (good && loud > 0.05f && loud < 1.5f && late < (k == 19 ? 0.1f : 0.02f));
        if (k != 19) { const double wa = 110 * by, wc = 164.81 * by; auto near = [] (double x, double w) { const double r = std::log2 (x / w); return std::abs (r - std::round (r)) < 0.03 && std::abs (r) < 2.1; }; CHECK (near (a, wa) && near (c, wc)); }
    }
    { // the locked patches hold still: with another string ringing along, every piece of a held note is made of your note, its multiples and its divisions
        std::vector<float> x; pluck (x, 0.1, 1.6, 45, 0.7f); pluck (x, 0.12, 1.6, 52, 0.09f); pluck (x, 1.7, 1.6, 57, 0.7f); pluck (x, 1.72, 1.6, 50, 0.09f); x.resize (48000 * 7 / 2, 0.0f); juce::Random d (5); for (auto& v : x) v += 0.002f * (d.nextFloat() - 0.5f);
        for (int k : { 14, 15, 16, 20 })
        {
            const auto b = play (base (k), x); double least = 1; const float* p2 = b.getReadPointer (0); for (int part = 0; part < 8; ++part) { const bool second = part >= 4; const double f = (second ? 220 : 110) / 4.0; const int period = (int) std::lround (R / f), at = (int) (R * (second ? 1.95 : 0.35)) + (part % 4) * 14000; double same = 0, all = 1.0e-9; for (int i = 0; i < period * 2; ++i) { const double u = p2[at + i], v = p2[at + i + period]; same += u * v; all += 0.5 * (u * u + v * v); } least = std::min (least, same / all); } // it repeats itself after four turns of the string
            std::printf ("        %-16s repeats itself: %.3f at the least\n", synthPresetNames()[k].toRawUTF8(), least); CHECK (least > 0.9);
        }
    }
    { // bypass is the clean guitar and nothing else; at the left of the mix too, and in the middle both
        auto off = base (14); off->tracks[(size_t) off->layout[0]].synth.on = false; const auto dry = play (off, two); auto same = [&] (const juce::AudioBuffer<float>& b) { float d = 0; for (int i = 4800; i < b.getNumSamples(); ++i) d = std::max (d, std::abs (b.getSample (0, i) - dry.getSample (0, i))); return d; };
        auto s = base (14); auto& t = s->tracks[(size_t) s->layout[0]]; t.synth.bypass = true; CHECK (same (play (s, two)) < 1.0e-5f); s = base (14); s->tracks[(size_t) s->layout[0]].params[pGuitar] = 0; CHECK (same (play (s, two)) < 1.0e-5f); s = base (14); const auto wet = play (s, two); CHECK (same (wet) > 0.05f); s = base (14); s->tracks[(size_t) s->layout[0]].params[pGuitar] = 0.5f; const auto both = play (s, two); float d = 0; for (int i = 4800; i < both.getNumSamples(); ++i) d = std::max (d, std::abs (both.getSample (0, i) - wet.getSample (0, i) - dry.getSample (0, i))); CHECK (d < 0.001f);
        CHECK (play (base (14), two, false).getMagnitude (0, two.size() > 0 ? (int) two.size() : 0) == 0); // not heard on this track: nothing
    }
    { // the recording in the twinlane plays it again; with Replay on notes it stays clean and the grid plays the patch, never both
        auto d = std::make_shared<SampleData>(); d->rate = R; d->audio.setSize (1, (int) two.size()); d->audio.copyFrom (0, 0, two.data(), (int) two.size()); auto make = [&] (bool byNotes, bool notes, bool clip) { auto s = base (18); const auto t = (size_t) s->layout[0]; s->tracks[t].synth.byNotes = byNotes; auto p = std::make_shared<Pattern> (64); if (clip) { Clip c; c.sample = d; c.length = (int) two.size(); c.startLine = 0; c.samplesPerLine = 6000; c.id = newClipId(); p->tracks[t].clips.push_back (c); } if (notes) p->tracks[t].cell (4, 0) = { 72, 0 }; s->patterns = { p }; return s; };
        const std::vector<float> none (two.size(), 0.0f); auto run = [&] (bool a, bool b, bool c) { return play (make (a, b, c), none, false, true); }; auto apart = [] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b) { float x = 0; for (int i = 0; i < a.getNumSamples(); ++i) x = std::max (x, std::abs (a.getSample (0, i) - b.getSample (0, i))); return x; };
        const auto guitar = run (false, false, true); CHECK (guitar.getMagnitude (9600, 40000) > 0.05f); CHECK (apart (guitar, run (false, true, true)) == 0); CHECK (run (true, false, true).getMagnitude (9600, 60000) < 0.0005f); const auto notes = run (true, true, true); CHECK (notes.getMagnitude (30000, 20000) > 0.05f && apart (notes, run (true, true, false)) < 0.0005f);
    }
    for (int k : { 0, 1, 5, 7 }) { // a second note is at its own pitch, and glides there only when Glide is on
        auto s = base (k); const auto t = (size_t) s->layout[0]; s->tracks[t].synth.on = false; auto p = std::make_shared<Pattern> (64); p->tracks[t].cell (0, 0) = { 48, 0 }; p->tracks[t].cell (8, 0) = { 55, 0 }; s->patterns = { p }; auto b = play (s, std::vector<float> (96000, 0.0f), false, true); const double a = hz (b, 12000, 90, 160), c = hz (b, 72000, 90, 320); std::printf ("        preset %d: %.1f then %.1f Hz\n", k, a, c); auto near = [] (double x, double w) { const double r = std::log2 (x / w); return std::abs (r - std::round (r)) < 0.03; }; CHECK (near (c, 196)); }
    { // the guitar as a keyboard: each note once on the chosen instrument, let go when the string is; switched off, nothing
        auto make = [&] (bool live, int plays) { auto s = base (18); auto& y = s->tracks[(size_t) s->layout[0]].synth; y.on = false; y.live = live; y.plays = plays; s->instruments.push_back (makeSynth (5)); return s; };
        const auto a = play (make (true, 0), two, false); CHECK (a.getMagnitude (0, 9600, 86400) > 0.05f && a.getMagnitude (0, 114000, 5000) < 0.01f); auto near = [] (double x, double w) { const double r = std::log2 (x / w); return std::abs (r - std::round (r)) < 0.03; }; CHECK (near (hz (a, 24000, 24, 400), 110) && near (hz (a, 72000, 24, 400), 164.81));
        const auto b = play (make (true, -1), two, false), c = play (make (true, 1), two, false); float d = 0, e = 0; for (int i = 0; i < a.getNumSamples(); ++i) { d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); e = std::max (e, std::abs (a.getSample (0, i) - c.getSample (0, i))); } CHECK (d == 0 && e > 0.05f && play (make (false, 0), two, false).getMagnitude (0, (int) two.size()) == 0);
        std::vector<float> h (72000); double ph = 0; for (size_t i = 0; i < h.size(); ++i) { ph += (i < 36000 ? 220.0 : 277.18) / R; h[i] = 0.4f * (float) (std::sin (6.28318530718 * ph) + 0.5 * std::sin (2 * 6.28318530718 * ph)); } const auto q = play (make (true, 0), h, false); CHECK (near (hz (q, 20000, 24, 400), 220) && near (hz (q, 56000, 24, 400), 277.18)); // hammered on
        auto s = make (true, 0); auto z = std::make_unique<Engine>(); z->prepare (R, 256); z->setSong (s); juce::AudioBuffer<float> in (2, 256), out (2, 256); juce::MidiBuffer m; float late = 0; for (int i = 0; i < 400; ++i) { for (int k = 0; k < 2; ++k) in.copyFrom (k, 0, two.data() + i * 256 % 40000, 256); if (i == 60) { CHECK (z->played[(size_t) s->layout[0]] > 0); z->setSong (make (false, 0)); } out.clear(); z->process (out, in, m, {}); if (i > 300) late = std::max (late, out.getMagnitude (0, 256)); } CHECK (late == 0 && z->played[(size_t) s->layout[0]] == 0); // switched off under a note: it does not hang
    }
    { // saved and opened again
        auto s = base (17); auto& t = s->tracks[(size_t) s->layout[0]]; t.synth.bypass = t.synth.byNotes = true; t.synth.sense = 0.25f; t.synth.live = true; t.synth.plays = 3; t.params[pGuitar] = 0.7f; juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); const auto& q = z->tracks[(size_t) z->layout[0]]; CHECK (q.synth.on && q.synth.bypass && q.synth.byNotes && q.synth.inst == 0 && q.synth.live && q.synth.plays == 3 && std::abs (q.synth.sense - 0.25f) < 0.001f && std::abs (q.params[pGuitar] - 0.7f) < 0.001f && z->instruments[0]->synth->modules.size() == s->instruments[0]->synth->modules.size());
    }
    { auto x = two; while (x.size() < 48000 * 10) x.insert (x.end(), two.begin(), two.end()); const auto t0 = juce::Time::getMillisecondCounterHiRes(); play (base (16), x); std::printf ("        three PLLs and the ear take %.1f%% of one core\n", (juce::Time::getMillisecondCounterHiRes() - t0) / (x.size() / R * 10)); }
}
static void testMidiIn()
{
    std::printf ("MIDI files\n"); auto file = [] (double bpm, std::vector<std::tuple<int, double, double, int, int>> notes, bool two = false) { juce::MidiMessageSequence q; if (bpm > 0) q.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::round (6.0e7 / bpm)), 0); if (two) q.addEvent (juce::MidiMessage::tempoMetaEvent (400000), 9600); for (auto [ch, at, len, note, vel] : notes) { q.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) vel), at * 480); q.addEvent (juce::MidiMessage::noteOff (ch, note), (at + len) * 480); } q.sort(); juce::MidiFile f; f.setTicksPerQuarterNote (480); f.addTrack (q); juce::MemoryOutputStream o; f.writeTo (o); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); MidiSong m; CHECK (readMidi (in, m)); return m; };
    auto song = [] { Song s; s.bpm = 120; s.lpb = 4; s.addTrack (0); s.addTrack (1); s.patterns = { std::make_shared<Pattern> (16) }; s.order = { 0 }; s.instruments = { makeSynth (0), makeRack (true) }; return s; };
    { // tempo, timing, length, velocity, chords
        const auto m = file (174, { { 1, 0, 0.5, 60, 90 }, { 1, 0, 0.5, 64, 91 }, { 1, 1.1, 0.25, 67, 92 }, { 1, 2.999, 1, 55, 93 } }, true); CHECK_NEAR (m.bpm, 174, 0.02); CHECK (m.changes && m.parts.size() == 1 && ! m.parts[0].drums && m.parts[0].notes.size() == 4);
        auto s = song(); s.tracks[(size_t) s.layout[0]].num = 3; const int t = s.layout[0]; const auto r = placeMidi (s, m.parts[0], t, 0, 0); const auto& q = s.patterns[0]->tracks[(size_t) t]; CHECK (r.notes == 4 && r.lost == 0 && r.added == 0 && s.tracks[(size_t) t].cols == 2 && s.tracks[(size_t) t].num == 1);
        CHECK (q.cell (0, 0).note == 60 && q.cell (0, 1).note == 64 && q.cell (0, 0).vol == 90 && q.cell (0, 0).inst == 0 && q.cell (4, 0).note == 67 && std::abs (q.cell (4, 0).delay - 102) <= 2 && q.cell (12, 0).note == 55 && q.cell (12, 0).delay == 0); CHECK_NEAR (q.cell (0, 0).step.len, 2, 0.01);
    }
    { // longer than a pattern: on through free blocks, new ones where a block repeats, and the next file uses the same ones
        auto s = song(); s.patterns.push_back (std::make_shared<Pattern> (16)); s.patterns.push_back (std::make_shared<Pattern> (16)); s.order = { 0, 1, 2, 2 }; std::vector<std::tuple<int, double, double, int, int>> v; for (int i = 0; i < 20; ++i) v.push_back ({ 1, i, 0.5, 40 + i, 100 }); const auto m = file (100, v); const auto r = placeMidi (s, m.parts[0], s.layout[0], 0, 0);
        CHECK (r.notes == 20 && r.patterns == (std::vector<int> { 0, 1, 3, 4, 5 }) && r.added == 3 && s.order == (std::vector<int> { 0, 1, 3, 4, 5, 2, 2 }) && s.patterns[5]->tracks[(size_t) s.layout[0]].cell (12, 0).note == 59); const auto r2 = placeMidi (s, m.parts[0], s.layout[1], 0, 0); CHECK (r2.added == 0 && r2.patterns == r.patterns && s.patterns[3]->tracks[(size_t) s.layout[0]].cell (0, 0).note == 48);
    }
    { // drums: the pads with those names, a column each; a plug-in gets the numbers as they are
        std::vector<std::tuple<int, double, double, int, int>> v; for (int i = 0; i < 8; ++i) { v.push_back ({ 10, i * 0.5, 0.1, 42, 80 }); if (i % 4 == 0) v.push_back ({ 10, i * 0.5, 0.1, 36, 120 }); if (i % 4 == 2) v.push_back ({ 10, i * 0.5, 0.1, 38, 110 }); } v.push_back ({ 10, 3.75, 0.1, 38, 60 }); v.push_back ({ 10, 3.875, 0.1, 38, 50 }); const auto m = file (174, v); CHECK (m.parts.size() == 1 && m.parts[0].drums);
        auto s = song(); const int t = s.layout[0]; CHECK (drumsIn (s, 0) == 1); const auto& rack = *s.instruments[1]->rack; for (auto [gm, name] : std::initializer_list<std::pair<int, const char*>> { { 36, "Kick" }, { 35, "Kick" }, { 38, "Snare" }, { 42, "Closed hat" }, { 46, "Open hat" }, { 49, "Crash" }, { 51, "Ride" }, { 41, "Low tom" }, { 50, "High tom" }, { 39, "Clap" } }) { const int k = drumPad (rack, gm); CHECK (k >= 0 && rack.pads[(size_t) k].name.equalsIgnoreCase (name)); }
        const auto r = placeMidi (s, m.parts[0], t, 0, 1); CHECK (r.lost == 0 && r.notes == (int) v.size()); const auto& q = s.patterns[0]->tracks[(size_t) t]; const int hat = rack.notes[(size_t) drumPad (rack, 42)], kick = rack.notes[(size_t) drumPad (rack, 36)]; int in = 0; for (int l = 0; l < 16; l += 2) in += q.cell (l, 0).note == hat && q.cell (l, 0).step.len == 0; CHECK (in == 8); bool has = false; for (int k = 0; k < kCols; ++k) has |= q.cell (0, k).note == kick; CHECK (has); placeMidi (s, m.parts[0], t, 0, 0); bool raw = false; for (int k = 0; k < kCols; ++k) raw |= s.patterns[0]->tracks[(size_t) t].cell (0, k).note == 36; CHECK (raw);
        auto e = std::make_shared<Song> (s); placeMidi (*e, m.parts[0], t, 0, 1); CHECK (renderOffline (e, 48000, false, 0, 48000).getMagnitude (0, 48000) > 0.05f);
    }
    { // several channels in one track; no tempo; not MIDI at all
        const auto m = file (0, { { 1, 0, 1, 60, 90 }, { 2, 0, 1, 40, 90 }, { 10, 0, 1, 36, 90 } }); CHECK (m.bpm == 0 && m.parts.size() == 3 && m.parts[2].drums && together (m.parts).notes.size() == 3 && ! together (m.parts).drums); juce::MemoryInputStream junk ("hello there", 11, false); MidiSong x; CHECK (! readMidi (junk, x));
        std::vector<std::tuple<int, double, double, int, int>> many; for (int i = 0; i < 12; ++i) many.push_back ({ 1, 0, 1, 40 + i, 90 }); auto s = song(); const auto r = placeMidi (s, file (90, many).parts[0], s.layout[0], 0, 0); CHECK (r.notes == kCols && r.lost == 12 - kCols);
    }
}
static void testPatternText()
{
    std::printf ("Patterns as text\n"); using juce::String; Song s; s.lpb = 4; for (int i = 0; i < 3; ++i) s.addTrack (i); const int d = s.layout[0], b = s.layout[1], k = s.layout[2]; s.tracks[(size_t) d].name = "Drums"; s.tracks[(size_t) b].name = "Bass"; s.patterns = { std::make_shared<Pattern> (16) }; s.order = { 0 }; s.instruments = { makeSynth (0), makeRack (true) };
    auto put = [&] (Song& x, const String& text, const String& before = {}, int inst = 0, juce::uint32 dice = 1) { std::vector<TextError> e; const bool c = writePatternText (x, 0, text, before, inst, dice, e); for (auto& q : e) std::printf ("        line %d: %s\n", q.line, q.what.toRawUTF8()); return std::pair (c, (int) e.size()); };
    auto cell = [&] (const Song& x, int t, int l, int c) -> const Cell& { return x.patterns[0]->tracks[(size_t) t].cell (l, c); }; auto hits = [&] (const Song& x, int t, int note) { int n = 0; for (int l = 0; l < 16; ++l) for (int c = 0; c < kCols; ++c) n += cell (x, t, l, c).note == note; return n; };
    CHECK (noteNamed ("C4") == 60 && noteNamed ("F#2") == 42 && noteNamed ("Eb3") == 51 && noteNamed ("C-4") == 60 && noteNamed ("H2") < 0 && noteNamed ("C") < 0 && noteNamed ("kick") < 0);
    const auto& rack = *s.instruments[1]->rack; auto pad = [&] (int gm) { return rack.notes[(size_t) drumPad (rack, gm)]; };
    { // drums by name, a short line again and again, how loud
        auto x = s; CHECK (put (x, "[1 Drums]\nkick x... x..x\nsnare ....X..o ....9...\nhat x.x.\n", {}, 1) == std::pair (true, 0)); CHECK (hits (x, d, pad (36)) == 6 && hits (x, d, pad (38)) == 3 && hits (x, d, pad (42)) == 8 && x.tracks[(size_t) d].cols == 3); int v = 0; for (int c = 0; c < kCols; ++c) if (cell (x, d, 4, c).note == pad (38)) v = cell (x, d, 4, c).vol; CHECK (v == 124 && cell (x, d, 0, 0).inst == 1);
        const auto t = patternText (x, 0); CHECK (t.contains ("[1 Drums]") && t.contains ("kick") && t.contains ("x... x..x") && t.contains ("[2 Bass]")); auto y = x; CHECK (put (y, t, {}, 1) == std::pair (false, 0)); // its own text changes nothing
        const auto p1 = x.patterns[0]; auto q = std::make_shared<Pattern> (*x.patterns[0]); for (int c = 0; c < kCols; ++c) if (q->tracks[(size_t) d].cell (0, c).note == pad (36)) { q->tracks[(size_t) d].cell (0, c).delay = 33; q->tracks[(size_t) d].cell (0, c).step.pan = 0.5f; } x.patterns[0] = q; const auto was = patternText (x, 0); CHECK (put (x, was.replace ("x... x..x", "x.x. x..x"), was, 1).first); bool kept = false; for (int c = 0; c < kCols; ++c) kept |= cell (x, d, 0, c).delay == 33 && cell (x, d, 0, c).step.pan == 0.5f; CHECK (kept && hits (x, d, pad (36)) == 8); // the steps that stay keep all they had
        CHECK (put (x, "[1]\n", was, 1).first && hits (x, d, pad (36)) == 0); CHECK (put (x, "[1] kick x...\n", {}, 1).first && hits (x, d, pad (36)) == 4);
    }
    { // notes: held, rests, velocity, chords; and back
        auto x = s; CHECK (put (x, "[2 Bass]\nnotes C2 - . Eb2@80 | F2 G2 - -\n[3]\nnotes Cm7 - - - C4+E4 - . .  // two\n") == std::pair (true, 0)); CHECK (cell (x, b, 0, 0).note == 36 && cell (x, b, 0, 0).step.len == 2 && cell (x, b, 3, 0).note == 39 && cell (x, b, 3, 0).vol == 80 && cell (x, b, 3, 0).step.len == 0 && cell (x, b, 8, 0).note == 36);
        CHECK (cell (x, k, 0, 0).note == 48 && cell (x, k, 0, 3).note == 58 && cell (x, k, 4, 1).note == 64 && x.tracks[(size_t) k].cols == 4 && cell (x, k, 4, 0).step.len == 2); const auto t = patternText (x, 0); std::printf ("%s", t.toRawUTF8()); auto y = x; CHECK (put (y, t) == std::pair (false, 0)); Song z = s; CHECK (put (z, t).first); CHECK (patternText (z, 0) == t); for (int l = 0; l < 16; ++l) CHECK (cell (z, b, l, 0).note == cell (x, b, l, 0).note);
        auto q = std::make_shared<Pattern> (*x.patterns[0]); q->tracks[(size_t) b].cell (3, 0).delay = 50; x.patterns[0] = q; const auto was = patternText (x, 0); CHECK (put (x, was.replaceFirstOccurrenceOf ("C2", "D2"), was).first && cell (x, b, 0, 0).note == 38 && cell (x, b, 3, 0).delay == 50 && cell (x, b, 3, 0).note == 39);
        CHECK (patternText (x, 0, b).startsWith ("[2 Bass]") && ! patternText (x, 0, b).contains ("[3"));
    }
    { // strings that ring over each other get a line each
        auto x = s; auto q = std::make_shared<Pattern> (*x.patterns[0]); auto& t = q->tracks[(size_t) k]; t.cell (0, 0) = { 60, 0 }; t.cell (0, 0).step.len = 8; t.cell (4, 1) = { 64, 0 }; t.cell (4, 1).step.len = 2; x.tracks[(size_t) k].cols = 2; x.patterns[0] = q; const auto a = patternText (x, 0, k); CHECK (a.indexOf ("notes") != a.lastIndexOf ("notes")); auto y = x; CHECK (put (y, a) == std::pair (false, 0)); Song z = s; CHECK (put (z, a).first && cell (z, k, 4, 1).note == 64 && cell (z, k, 0, 0).step.len == 8);
    }
    { // rules
        auto x = s; CHECK (put (x, "[1]\nkick euclid 5 16\nhat every 2 vel 60-100\nsnare every 8 shift 4 fill last\n[2]\nnotes random C minor every 2 octave 2-3\n[3]\nC3 every 4\n", {}, 1) == std::pair (true, 0)); CHECK (hits (x, d, pad (36)) == 5 && hits (x, d, pad (42)) == 8 && hits (x, d, pad (38)) == 5 && hits (x, k, 48) == 4); int n = 0; for (int l = 0; l < 16; ++l) if (const int v = cell (x, b, l, 0).note; v >= 0) { ++n; const int c = v % 12; CHECK ((c == 0 || c == 2 || c == 3 || c == 5 || c == 7 || c == 8 || c == 10) && v >= 36 && v < 60); } CHECK (n == 8);
        auto y = s, z = s; const String r ("[2]\nnotes random C minor every 1\n"); put (y, r, {}, 0, 5); put (z, r, {}, 0, 6); CHECK (patternText (y, 0) != patternText (z, 0)); z = s; put (z, r, {}, 0, 5); CHECK (patternText (y, 0) == patternText (z, 0));
    }
    { // mistakes: said where, and only that channel stays as it was
        auto x = s; put (x, "[1]\nkick x...\n", {}, 1); const auto was = patternText (x, 0); for (auto* bad : { "[1]\nkikc x...\n", "[1]\nkick x..q\n", "[1]\nkick every\n", "[1]\nkick euclid 9 4\n", "[2]\nnotes C2 H9\n", "[2]\nnotes random C happy\n", "[99]\n", "kick x\n", "[1]\nkick x\nkick .\n", "[1]\nkick xxxxxxxxxxxxxxxxx\n", "[2]\nfoo x..\n", "[3]\nnotes C4@200\n" }) { auto y = x; const auto r = put (y, bad, was, 1); CHECK (! r.first && r.second == 1 && y.patterns[0] == x.patterns[0]); }
        auto y = x; const auto r = put (y, "[1]\nkikc x\n[2]\nnotes C2 . . .\n", was, 1); CHECK (r.first && r.second == 1 && hits (y, d, pad (36)) == 4 && cell (y, b, 0, 0).note == 36);
    }
    { // anything at all, and never a crash; text made from a pattern always reads back as the same pattern
        juce::Random r (4); const String some ("[]1234567890xXo.-| \nCDEFGABbm#@+notes kick every euclid random chance vel /"); for (int i = 0; i < 3000; ++i) { String t ("[" + String (1 + r.nextInt (3)) + "]\n"); for (int n = r.nextInt (60); --n >= 0;) t << String::charToString (some[r.nextInt (some.length())]); auto x = s; std::vector<TextError> e; writePatternText (x, 0, t, {}, r.nextInt (2), 3, e); }
        for (int i = 0; i < 300; ++i) { auto x = s; auto q = std::make_shared<Pattern> (16); for (int n = r.nextInt (14); --n >= 0;) { auto& c = q->tracks[(size_t) b].cell (r.nextInt (16), r.nextInt (3)); c = { 30 + r.nextInt (50), 0, r.nextInt (3) ? -1 : r.nextInt (128) }; if (r.nextInt (2)) c.step.len = 0.5f + r.nextInt (6); if (r.nextInt (8) == 0) c = { kOff, -1 }; } x.tracks[(size_t) b].cols = 3; x.patterns[0] = q; auto y = x; std::vector<TextError> e; const auto t = patternText (x, 0); if (writePatternText (y, 0, t, {}, 0, 1, e) || ! e.empty()) { std::printf ("%s", t.toRawUTF8()); CHECK (false); break; } }
    }
}
static void testMutes()
{
    std::printf ("Mutes for the notes, the twinlane and the code\n"); constexpr double R = 48000; const int step = 6000, len = 16 * step; auto tone = [] (double hz, int n) { auto d = std::make_shared<SampleData>(); d->rate = R; d->audio.setSize (1, n); for (int i = 0; i < n; ++i) d->audio.setSample (0, i, 0.5f * (float) std::sin (2 * juce::MathConstants<double>::pi * hz * i / R)); d->buildPeaks(); return d; };
    auto make = [&] (bool clip, bool note) { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->addTrack (0); const auto t = (size_t) s->layout[0]; auto in = std::make_shared<Instrument> (*makeInstrument (tone (440, 48000 * 12))); in->oneShot = false; s->instruments = { in }; s->patterns.clear(); s->order.clear(); for (int k = 0; k < 3; ++k) { auto p = std::make_shared<Pattern> (16); if (clip) { Clip c; c.sample = tone (330, len + (k == 0 ? step * 6 : 0)); c.length = c.sample->length(); c.samplesPerLine = step; c.id = newClipId(); p->tracks[t].clips.push_back (c); } if (note && k == 0) p->tracks[t].cell (0, 0) = { 60, 0 }; s->patterns.push_back (p); s->order.push_back (k); } s->tracks[t].overflow = ovSend; return s; };
    auto level = [&] (const juce::AudioBuffer<float>& b, int pattern) { return b.getMagnitude (0, pattern * len + step, len - 2 * step); }; auto jump = [] (const juce::AudioBuffer<float>& b) { float x = 0; for (int i = 1; i < b.getNumSamples(); ++i) x = std::max (x, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); return x; }; auto mute = [] (std::shared_ptr<Song> s, int pattern, bool PatternTrack::* m) { auto q = std::make_shared<Pattern> (*s->patterns[(size_t) pattern]); q->tracks[(size_t) s->layout[0]].*m = true; s->patterns[(size_t) pattern] = q; };
    { // the twinlane: in one pattern, and in the song; what runs over from before is silent too, and nothing clicks
        auto s = make (true, false); const auto all = renderOffline (s, R, true, 0, len * 3); mute (s, 1, &PatternTrack::noTwin); const auto b = renderOffline (s, R, true, 0, len * 3); CHECK (level (all, 1) > 0.1f && level (b, 0) > 0.1f && level (b, 1) < 1.0e-4f && level (b, 2) > 0.1f); CHECK (jump (b) < 0.12f); CHECK (! s->plays (s->layout[0], Song::twin, 1) && s->plays (s->layout[0], Song::twin, 2) && s->plays (s->layout[0], Song::notes, 1));
        auto z = make (true, false); mute (z, 0, &PatternTrack::noTwin); CHECK (level (renderOffline (z, R, true, 0, len * 3), 0) < 1.0e-4f); s->tracks[(size_t) s->layout[0]].audio = false; CHECK (renderOffline (s, R, true, 0, len * 3).getMagnitude (0, len * 3) < 1.0e-4f);
    }
    { // the notes: a long one is let go when its lane is muted, and the audio beside it goes on
        auto s = make (false, true); CHECK (level (renderOffline (s, R, true, 0, len * 3), 1) > 0.1f); mute (s, 1, &PatternTrack::noNotes); const auto b = renderOffline (s, R, true, 0, len * 3); CHECK (level (b, 0) > 0.1f && level (b, 1) < 1.0e-3f && jump (b) < 0.1f); auto z = make (true, true); mute (z, 1, &PatternTrack::noNotes); CHECK (level (renderOffline (z, R, true, 0, len * 3), 1) > 0.1f);
    }
    { // pressed while it plays: a short fade each way
        auto s = make (true, false); auto e = std::make_unique<Engine>(); e->prepare (R, 256); e->setSong (s); e->play (0); juce::AudioBuffer<float> all (2, 256 * 300), in (2, 256), out (2, 256); in.clear(); juce::MidiBuffer m; for (int i = 0; i < 300; ++i) { if (i == 100 || i == 200) { auto z = std::make_shared<Song> (*s); z->tracks[(size_t) s->layout[0]].audio = i == 200; e->setSong (z); } out.clear(); e->process (out, in, m, {}); for (int c = 0; c < 2; ++c) all.copyFrom (c, i * 256, out, c, 0, 256); } CHECK (all.getMagnitude (0, 256 * 20, 256 * 70) > 0.1f && all.getMagnitude (0, 256 * 110, 256 * 80) < 1.0e-4f && all.getMagnitude (0, 256 * 210, 256 * 80) > 0.1f && jump (all) < 0.05f);
    }
    { // saved; an older song has everything on
        auto s = make (true, true); mute (s, 1, &PatternTrack::noTwin); mute (s, 2, &PatternTrack::noCode); mute (s, 0, &PatternTrack::noNotes); s->tracks[(size_t) s->layout[0]].codeOn = false; juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); const auto t = (size_t) z->layout[0]; CHECK (z->patterns[1]->tracks[t].noTwin && ! z->patterns[1]->tracks[t].noNotes && z->patterns[2]->tracks[t].noCode && z->patterns[0]->tracks[t].noNotes && ! z->tracks[t].codeOn && z->tracks[t].audio);
    }
}
static void testRendering()
{
    std::printf ("Patterns made into sounds, and sounds between instruments and pads\n"); constexpr double R = 48000; const int step = 6000, len = 16 * step;
    auto d = std::make_shared<SampleData>(); d->rate = R; d->name = "tone"; d->audio.setSize (1, 12000); for (int i = 0; i < 12000; ++i) d->audio.setSample (0, i, 0.4f * (float) std::sin (2 * juce::MathConstants<double>::pi * 440 * i / R)); d->buildPeaks();
    Song s; s.bpm = 120; s.lpb = 4; s.addTrack (0); s.addTrack (1); const auto a = (size_t) s.layout[0], b = (size_t) s.layout[1]; s.instruments = { makeInstrument (d) }; auto p = std::make_shared<Pattern> (16); p->tracks[a].cell (0, 0) = { 60, 0, 127, 0 }; p->tracks[a].cell (15, 0) = { 60, 0, 127, 0 }; p->tracks[b].cell (8, 0) = { 60, 0, 127, 0 }; s.patterns = { p }; s.order = { 0 };
    auto loud = [] (const SamplePtr& x, int from, int n) { return x->audio.getMagnitude (from, n); };
    const auto one = renderPattern (s, 0, (int) a, R, "one"), all = renderPattern (s, 0, -1, R, "all"); CHECK (one && all && one->length() == len && all->length() == len); if (! one || ! all) return;
    CHECK (loud (one, 100, step) > 0.05f && loud (one, 8 * step + 100, step) < 1.0e-4f && loud (all, 8 * step + 100, step) > 0.05f); // one channel, or all of them
    CHECK (loud (one, 15 * step + 200, step - 400) > 0.05f && loud (one, step + 100, step / 2) > 0.02f); // the last note runs over the end, so its rest is at the start
    { auto x = s; x.tracks[a].params[pVolume] = 0.2f; x.master.level = 0.1f; const auto q = renderPattern (x, 0, (int) a, R, "q"); CHECK (q && std::abs (loud (q, 100, step) - loud (one, 100, step)) < 0.01f); } // the fader is not in it: it goes through one again
    { // played by C4 it is what it was
        auto x = s; x.instruments.push_back (patternInstrument (one)); auto y = std::make_shared<Pattern> (16); y->tracks[a].cell (0, 0) = { 60, 1, 127, 0 }; x.patterns = { y }; const auto z = renderOffline (std::make_shared<Song> (x), R, false, 0, len); const float k = z.getMagnitude (0, 0, len) / loud (one, 0, len); CHECK (k > 0.5f && k < 1.6f && z.getMagnitude (0, 5 * step, 5 * step) < 1.0e-4f && z.getMagnitude (0, 15 * step + 200, step - 400) > 0.03f);
    }
    { auto x = std::make_shared<Song> (s); const auto c = patternClip (s, one, (int) b); CHECK (std::abs (c.endLine() - 16) < 0.001); auto y = std::make_shared<Pattern> (16); y->tracks[b].overlay (c); x->patterns = { y }; x->tracks[b].audio = true; const auto z = renderOffline (x, R, false, 0, len); CHECK (z.getMagnitude (0, 100, step) > 0.03f && z.getMagnitude (0, 8 * step, step) < 1.0e-3f && z.getMagnitude (0, 15 * step + 200, step - 400) > 0.03f); }
    { // to a pad and back
        Instrument i; i.name = "kick"; i.sample = d; i.start = 0.1; i.end = 0.6; i.fine = 25; i.gain = 0.6f; i.reverse = true; i.attack = 0.01f; i.release = 0.3f; const auto pad = padFrom (i, 3); CHECK (pad.sample == d && pad.name == "kick" && pad.reverse && pad.mode == padOneShot && std::abs (pad.pitch - 0.25f) < 1.0e-4f);
        const auto back = instrumentFrom (pad); CHECK (back && back->sample == d && back->start == 0.1 && back->end == 0.6 && std::abs (back->fine - 25) < 0.01f && std::abs (back->gain - 0.6f) < 1.0e-4f && back->reverse && back->oneShot && std::abs (back->attack - 0.01f) < 1.0e-5f && std::abs (back->release - 0.3f) < 1.0e-5f);
        auto low = pad; low.pitch = -5.5f; const auto l = instrumentFrom (low); CHECK (l && std::abs ((60 - l->root) + l->fine / 100 + 5.5f) < 1.0e-4f); // as low on C4 as it was on the pad
        i.loop = loopForward; i.loopStart = 0.2; i.loopEnd = 0.5; const auto lp = padFrom (i, 0); CHECK (lp.loop && lp.start == 0.2 && lp.end == 0.5); CHECK (! instrumentFrom (Pad())); Instrument r; r.rack = std::make_shared<Rack>(); CHECK (! padCanHold (r) && padCanHold (i));
    }
}
static void testTracks (bool sound)
{
    std::printf ("Text tracker\n"); CHECK (isTracks ("\n// hello\n tracks steps 4\nkick x...") && ! isTracks ("tracksuit") && ! isTracks ("{ Saw.ar }") && tracksToCode ("{ Saw.ar }") == "{ Saw.ar }");
    auto wrong = [] (const char* t, const char* says) { const auto c = tracksToCode (t); const bool ok = c.startsWith ("Error(") && c.contains (says); if (! ok) std::cout << c.substring (0, 300) << "\n"; return ok; };
    CHECK (wrong ("tracks\nkcik x...", "line 2") && wrong ("tracks\nkick x... chance", "a number is missing") && wrong ("tracks\nkick", "no steps") && wrong ("tracks\n\nacid C2 . Q9", "line 3") && wrong ("tracks\nkick x... decay loud", "decay") && wrong ("tracks\nkick x... x0/2", "not a speed") && wrong ("tracks wobble\nkick x", "wobble") && wrong ("tracks", "no lanes"));
    const auto c = tracksToCode ("tracks\nkick x..x..x\nhat x.x. x3/2 chance 50 decay 0.05-0.2\n#snare X\nacid 0 . [2 4] - key C minor oct 2\npad3 x..\n---\nSynthDef(\\zap, {})"); CHECK (c.contains ("twKick") && c.contains ("[0.16667, ") && c.contains ("Pwhite(0.05, 0.2)") && ! c.contains ("twSnare") && c.contains ("[39.0, 43.0]") && c.contains ("\\pad, 3") && c.contains ("zap"));
    if (! sound) return; auto own = std::make_unique<Engine>(); auto& e = *own; const double sr = 48000; e.prepare (sr, 256); auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->layout = { 0 }; e.setSong (s); CodeBridge b (e); b.start (sr); juce::MidiBuffer none; const auto from = std::chrono::steady_clock::now(); long done = 0; double power = 0; float top = 0; long n = 0;
    auto run = [&] (double sec) { power = 0; top = 0; n = 0; for (const long end = done + (long) (sec * sr); done < end; done += 256) { juce::AudioBuffer<float> o (2, 256), in (2, 256); in.clear(); e.process (o, in, none, {}); for (int i = 0; i < 256; ++i) { const float x = o.getSample (0, i); power += x * x; top = std::max (top, std::abs (x)); ++n; } b.poll(); std::this_thread::sleep_until (from + std::chrono::duration<double> ((double) done / sr)); } return std::sqrt (power / (double) std::max (1l, n)); };
    for (int i = 0; i < 120 && b.state == CodeBridge::starting; ++i) run (0.5); if (b.state != CodeBridge::ready) { std::cout << "  SuperCollider did not start\n"; return; } run (0.5);
    for (auto& x : tracksExamples()) { b.log.clear(); b.run (0, 0, x.text); run (1.5); const double on = run (3); const float peak = top; b.stop (0, 0); run (3.2); const double off = run (0.5); const bool ok = on > 0.01 && off < 0.004 && peak < 1.5f && ! b.log.contains ("ERROR"); std::cout << (ok ? "  ok    " : "  FAIL  ") << x.name << ": " << on << ", peak " << peak << ", stopped " << off << "\n"; if (! ok) { ++failures; std::cout << b.log.substring (0, 1500) << "\n"; } }
    { // notes from code into the grid, from a list and from a pattern
        std::vector<CodeBridge::GridNote> got; juce::String where; b.onGrid = [&] (const juce::String& to, const std::vector<CodeBridge::GridNote>& n) { where = to; got = n; }; b.eval ("~toGrid.(\"My drums\", 100.collect { |i| [36, 100, i * 0.25, 0.2] })"); run (1); CHECK (where == "My drums" && got.size() == 100 && got[99].at == 24.75 && got[0].note == 36); b.eval ("~toGrid.(\\Bass, Pbind(\\midinote, Pseq([40, Rest(), [43, 47]], inf), \\dur, 0.5, \\amp, 0.25), 3)"); run (1); CHECK (where == "Bass" && got.size() == 6 && got[1].note == 43 && got[1].at == 1 && std::abs (got[0].vel - 63.5) < 0.1); if (got.size() != 6) std::cout << b.log.substring (0, 1200);
    }
    { b.log.clear(); b.run (0, 0, "tracks\nkcik x..."); run (0.8); CHECK (b.errors[0][0].contains ("line 2")); std::cout << "        " << b.errors[0][0] << "\n"; } b.shutdown();
}
static void testGenerators()
{
    std::printf ("Notes from algorithms\n"); auto same = [] (const MidiPart& a, const MidiPart& b) { if (a.notes.size() != b.notes.size()) return false; for (size_t i = 0; i < a.notes.size(); ++i) if (a.notes[i].at != b.notes[i].at || a.notes[i].note != b.notes[i].note || a.notes[i].vel != b.notes[i].vel) return false; return true; };
    for (int k = 0; k < kGenDrums; ++k)
    {
        bool good = true, again = true, other = false; size_t least = 9999, most = 0; for (int st = 0; st < genStyles (k).size(); ++st) for (juce::uint32 dice = 1; dice < 12; ++dice)
        {
            GenSettings g; g.drums = k; g.style = st; g.dice = dice; g.bars = 1 + (int) dice % 8; g.melody = 1 + (int) dice % 3; g.bass = 1 + (int) dice % 8; g.chords = 1 + (int) dice % 7; g.scale = (int) dice; if (dice % 3 == 0) { g.busy = g.chop = g.rolls = g.kicks = g.toms = g.cymbals = g.gaps = g.change = g.wild = 1; } if (dice % 4 == 0) { g.busy = g.chop = g.rolls = g.kicks = g.toms = g.cymbals = g.gaps = g.change = g.wild = 0; } g.fill = (int) dice % 7; g.feel = (int) dice % 3; g.hats = (int) dice % 14;
            const auto r = generate (g), q = generate (g); again &= same (r.drums, q.drums) && same (r.melody, q.melody); auto h = g; h.dice += 100; other |= ! same (r.drums, generate (h).drums); const double end = g.bars * 4; for (int part = 0; part < 4; ++part) for (auto& n : genPart (r, part).notes) good &= n.at >= 0 && n.at < end && n.note >= 24 && n.note < 110 && n.vel > 0 && n.vel < 128 && n.len > 0; least = std::min (least, r.drums.notes.size() / (size_t) g.bars); most = std::max (most, r.drums.notes.size() / (size_t) g.bars);
        }
        const bool ok = good && again && other && least >= 1; std::cout << (ok ? "  ok    " : "  FAIL  ") << genDrumNames()[k] << ": " << least << " to " << most << " hits a bar\n"; if (! ok) ++failures;
    }
    { // learned from the grid: a groove it has never heard comes back as itself when it may not stray
        Song s; s.lpb = 4; s.addTrack (0); auto p = std::make_shared<Pattern> (16); auto& t = p->tracks[(size_t) s.layout[0]]; for (int l : { 0, 3, 9 }) t.cell (l, 0) = { 36, -1, 127, 0 }; for (int l : { 5, 13 }) t.cell (l, 1) = { 38, -1, 127, 0 }; for (int l = 0; l < 16; l += 3) t.cell (l, 2) = { 42, -1, 90, 0 }; s.patterns = { p }; s.order = { 0 }; const auto g = groovesIn (s, s.layout[0], { 0 }); CHECK (g.size() == 1 && g[0].bars.size() == 1 && g[0].bars[0][2] == "x..x.....x......" && g[0].bars[0][1] == ".....x.......x.." && g[0].bars[0][0] == "x..x..x..x..x..x");
        GenSettings q; q.drums = genLearned; q.wild = 0; q.busy = 0; q.change = 0; q.fill = 0; q.crash = false; q.gaps = 0; q.bars = 4; int right = 0, all = 0; for (juce::uint32 dice = 1; dice < 20; ++dice) { q.dice = dice; for (auto& n : generate (q, &g).drums.notes) { const int st = (int) std::lround (n.at * 4) % 16; ++all; right += n.note == 36 ? (st == 0 || st == 3 || st == 9) : n.note == 38 ? (st == 5 || st == 13) : st % 3 == 0; } } std::cout << "        " << right << " of " << all << " as it was taught\n"; CHECK (right > all * 9 / 10 && all > 500);
    }
    { // a whole song: parts that come back are the same pattern, all of it is played, nothing before it is changed
        Song s; s.lpb = 4; s.addTrack (0); s.addTrack (1); s.patterns = { std::make_shared<Pattern> (64) }; s.order = { 0 }; s.instruments = { makeRack (true), makeSynth (1) }; GenTargets to; to.drums = s.layout[0]; to.bass = s.layout[1]; to.voice[0] = 0; to.voice[1] = 1; const auto was = s.patterns[0]; GenSettings g; const int at = writeSong (s, g, to, genForm (0)); CHECK (at == 1 && s.patterns[0] == was && s.order.size() == 1 + 14 && s.order[2] == s.order[6] && s.order[4] == s.order[8] && s.order[2] != s.order[4] && s.order[3] != s.order[2]);
        bool notes = true; for (size_t i = 1; i < s.order.size(); ++i) { int n = 0, b = 0; for (auto& c : s.patterns[(size_t) s.order[i]]->tracks[(size_t) to.drums].cells) n += c.note >= 0; for (auto& c : s.patterns[(size_t) s.order[i]]->tracks[(size_t) to.bass].cells) b += c.note >= 0; notes &= n > 4 && b > 0; } CHECK (notes); s.order = { s.order[4] }; const auto z = renderOffline (std::make_shared<Song> (s), 48000, false, s.order[0], 48000 * 4); CHECK (z.getMagnitude (0, z.getNumSamples()) > 0.05f);
    }
}
static void testLoopsAndHand()
{
    std::printf ("Columns that go round by themselves, and notes that a hand can play\n"); constexpr double R = 48000; const int step = 6000; Song s; s.bpm = 120; s.lpb = 4; s.addTrack (0); auto d = std::make_shared<SampleData>(); d->rate = R; d->audio.setSize (1, 2000); for (int i = 0; i < 2000; ++i) d->audio.setSample (0, i, 0.5f); d->buildPeaks(); s.instruments = { makeInstrument (d) }; auto p = std::make_shared<Pattern> (16); auto& t = p->tracks[(size_t) s.layout[0]]; t.cell (0, 0) = { 60, 0, 127, 0 }; t.cell (9, 0) = { 60, 0, 127, 0 }; t.loop[0] = 5; s.patterns = { p }; s.order = { 0 };
    const auto b = renderOffline (std::make_shared<Song> (s), R, false, 0, 16 * step); bool right = true; for (int l = 0; l < 16; ++l) right &= (b.getMagnitude (l * step + 300, 1000) > 0.1f) == (l % 5 == 0); CHECK (right); { juce::MemoryOutputStream o; saveSong (s, o); juce::MemoryInputStream i (o.getData(), o.getDataSize(), false); const auto q = loadSong (i); CHECK (q && q->patterns[0]->tracks[(size_t) s.layout[0]].loop[0] == 5); }
    CHECK (canFret ({ 40, 47, 52, 56, 59, 64 }) && canFret ({ 43, 47, 50, 55, 59, 67 }) && canFret ({ 60, 64, 67 }) && ! canFret ({ 40, 41 }) && ! canFret ({ 41, 88 }) && ! canFret ({ 60, 61, 62, 63 }) && ! canFret ({ 40, 45, 50, 55, 59, 64, 69 }));
    { std::vector<HeardNote> v { { 0, 1, 45, 100 }, { 0.01, 0.2, 57, 40 }, { 0.01, 0.9, 52, 90 }, { 1, 1.5, 61, 90 }, { 2, 2.02, 84, 30 }, { 2.1, 2.5, 60, 90 }, { 3, 3.1, 20, 90 } }; auto w = v; GuitarRules r; CHECK (tidyGuitar (w, r) == 3 && w.size() == 4 && w[2].pitch == 61); auto k = v; r.key = 9; r.scale = 0; tidyGuitar (k, r); CHECK (k.size() == 3); k = v; r.move = true; tidyGuitar (k, r); CHECK (k.size() == 4 && k[2].pitch == 60); k = v; r = {}; r.hand = false; CHECK (tidyGuitar (k, r) == 0 && k.size() == v.size()); }
    { Instrument i; i.rack = makeRack (true)->rack; CHECK (drumShort (i, 36).isNotEmpty() && drumShort (Instrument(), 36).isEmpty()); }
}
static void testRepeats()
{
    std::printf ("Patterns that repeat\n"); Song s; s.patterns.clear(); for (int i = 0; i < 4; ++i) s.patterns.push_back (std::make_shared<Pattern> (4)); using V = std::vector<int>; s.order = { 0, 1, 1, 2, 0 };
    auto r = s.runs(); CHECK (r.size() == 4 && r[1].at == 1 && r[1].times == 2 && r[3].at == 4); CHECK (s.repeatBlocks ({ 0 }, 3, 3) == 5 && s.order == (V { 0, 0, 0, 1, 1, 2, 0 })); CHECK (s.repeatBlocks ({ 0 }, 1, 2) == 0 && s.order == (V { 0, 1, 1, 2, 0 })); // the place that is playing stays in its block
    CHECK (s.repeatBlocks ({ 1, 2 }, 4, 0) == 0 && s.order == (V { 0, 1, 1, 1, 1, 2, 2, 2, 2, 0 })); s.repeatBlocks ({ 1, 2 }, 1); CHECK (s.order == (V { 0, 1, 2, 0 })); s.repeatBlocks ({ 1 }, 0); CHECK (s.order.size() == 4); V many; for (int i = 0; i < 40; ++i) many.push_back (i % 2); s.order = many; V all; for (int i = 0; i < 40; ++i) all.push_back (i); s.repeatBlocks (all, 99); CHECK (s.order == many); // more than a song can hold: left as it was
    s.order = { 0, 1, 1, 1, 2 }; V w { 0 }; CHECK (s.moveBlocks (w, 1, 2) == 1 && s.order == (V { 1, 1, 1, 0, 2 }) && w[0] == 3); w = { 0 }; CHECK (s.moveBlocks (w, 1, 1) == 2 && s.order == (V { 0, 1, 1, 1, 2 })); w = { 0 }; s.moveBlocks (w, -1); CHECK (s.order == (V { 0, 1, 1, 1, 2 })); w = { 1, 2 }; s.moveBlocks (w, -1); CHECK (s.order == (V { 1, 1, 1, 2, 0 }));
}
static void testSending()
{
    std::printf ("Sending a track to another\n"); auto s = std::make_shared<Song>(); s->bpm = 120; s->addTrack (0); s->addTrack (1); const int a = s->layout[0], b = s->layout[1]; auto p = std::make_shared<Pattern> (16); auto d = std::make_shared<SampleData>(); d->audio.setSize (1, 48000); d->audio.clear(); d->rate = 48000;
    auto& x = p->tracks[(size_t) a]; x.cell (0, 0) = { 60, 2, 90, 10 }; x.cell (0, 1) = { 64, 2 }; x.cell (12, 0) = { 67, 2 }; x.cell (12, 0).step.prob = 0.5f; x.cell (14, 0).note = kOff; x.fx[4] = { 'R', 4, 'C', 128 }; auto& y = p->tracks[(size_t) b]; y.cell (0, 0) = { 40, 1 }; y.cell (3, 0) = { 41, 1 }; y.setCode (2, 0);
    Clip c; c.sample = d; c.length = 48000; c.startLine = 4; c.samplesPerLine = 6000; c.id = newClipId(); x.clips.push_back (c); c.startLine = 0; c.id = newClipId(); y.clips.push_back (c); s->patterns = { p, std::make_shared<Pattern> (8) }; s->tracks[(size_t) a].cols = 2; const auto fresh = *s;
    auto t = [&] (int pat, int k) -> const PatternTrack& { return s->patterns[(size_t) pat]->tracks[(size_t) k]; };
    CHECK (sendNotes (*s, { 0, a }, { 0, b }, false, true) == 3 && notesOn (*s, { 0, b }) == 3 && notesOn (*s, { 0, a }) == 3 && s->tracks[(size_t) b].cols == 2 && s->tracks[(size_t) b].twoFx); // in place of what was there
    CHECK (t (0, b).cell (0, 0).note == 60 && t (0, b).cell (0, 0).delay == 10 && t (0, b).cell (12, 0).step.prob == 0.5f && t (0, b).cell (14, 0).note == kOff && t (0, b).fx[4].get ('C') == 128 && t (0, b).cell (3, 0).empty() && t (0, b).codeAt (2) != nullptr && t (0, b).clips.size() == 1);
    *s = fresh; CHECK (sendNotes (*s, { 0, a }, { 0, b }, true, false) == 3 && notesOn (*s, { 0, b }) == 5 && notesOn (*s, { 0, a }) == 0 && t (0, b).cell (0, 0).note == 40 && t (0, b).cell (0, 2).note == 64 && s->tracks[(size_t) b].cols == 3 && ! t (0, a).fx[4].any()); // beside it, and moved
    *s = fresh; CHECK (sendNotes (*s, { 0, a }, { 1, a }, false, false) == 2 && notesOn (*s, { 0, a }) == 3); // into a shorter pattern: the late note has no place, so nothing is taken away here
    *s = fresh; CHECK (sendNotes (*s, { 0, a }, { 0, a }, false, false) == 0 && notesOn (*s, { 0, a }) == 3);
    *s = fresh; for (int k = 0; k < 9; ++k) sendNotes (*s, { 0, a }, { 0, b }, true, true); CHECK (s->tracks[(size_t) b].cols <= kCols && t (0, b).cell (0, 0).note == 40); // more than there are columns for
    *s = fresh; CHECK (sendClips (*s, { 0, a }, { 0, b }, false, false) == 1 && clipsOn (*s, { 0, a }) == 0 && clipsOn (*s, { 0, b }) == 1 && t (0, b).clips[0].startLine == 4 && t (0, b).clips[0].id != fresh.patterns[0]->tracks[(size_t) a].clips[0].id && notesOn (*s, { 0, b }) == 2);
    *s = fresh; CHECK (sendClips (*s, { 0, a }, { 0, b }, true, true) == 1 && clipsOn (*s, { 0, b }) == 2 && clipsOn (*s, { 0, a }) == 1);
    *s = fresh; s->tracks[(size_t) b].num = 2; sendClips (*s, { 0, a }, { 0, b }, false, true); CHECK_NEAR (clipSpeed (t (0, b).clips[0], *s, b), clipSpeed (t (0, a).clips[0], *s, a), 0.001); // a track with another clock: the audio keeps its speed
    { // the audio of a track in every pattern, moved as one
        *s = fresh; auto q = std::make_shared<Pattern> (*s->patterns[1]); Clip k = c; k.startLine = 1; k.id = newClipId(); q->tracks[(size_t) a].clips.push_back (k); k.id = fresh.patterns[0]->tracks[(size_t) a].clips[0].id; k.startLine = 7; q->tracks[(size_t) b].clips.push_back (k); s->patterns[1] = q; s->patterns.push_back (std::make_shared<Pattern> (16)); int in = 0; auto ids = clipsEverywhere (*s, a, &in); CHECK (ids.size() == 2 && in == 2);
        const auto was = *s; moveEverywhere (*s, ids, a, a, 2, false); CHECK (t (0, a).clips[0].startLine == 6 && t (1, a).clips[0].startLine == 3 && ids.size() == 2 && t (1, b).clips[0].startLine == 7); moveEverywhere (*s, ids, a, a, -5, false); CHECK (t (0, a).clips[0].startLine == 1 && t (1, a).clips[0].startLine == 0); // one with the same number on another track stays; none goes past the start
        *s = was; ids = clipsEverywhere (*s, a); moveEverywhere (*s, ids, a, b, 0, false); CHECK (t (0, a).clips.empty() && t (1, a).clips.empty() && t (0, b).clips.size() == 2 && ids.size() == 2); *s = was; ids = clipsEverywhere (*s, a); const auto old = ids; moveEverywhere (*s, ids, a, b, 0, true); CHECK (t (0, a).clips.size() == 1 && t (1, a).clips.size() == 1 && ids != old);
        *s = was; ids = clipsEverywhere (*s, a); { auto some = ids; auto z = *s; moveEverywhere (z, some, a, b, 0, false, { 1 }); CHECK (z.patterns[0]->tracks[(size_t) a].clips.size() == 1 && z.patterns[1]->tracks[(size_t) a].clips.empty() && some.size() == 1 && clipsEverywhere (z, a, nullptr, { 0 }).size() == 1); } /* only the chosen patterns */ changeEverywhere (*s, ids, a, [] (Clip& x, int) { x.mute = true; }); CHECK (t (0, a).clips[0].mute && t (1, a).clips[0].mute && ! t (1, b).clips[0].mute); takeEverywhere (*s, ids, a); CHECK (t (0, a).clips.empty() && t (1, a).clips.empty() && t (1, b).clips.size() == 1);
    }
    *s = fresh; clearNotes (*s, { 0, b }); CHECK (notesOn (*s, { 0, b }) == 0 && t (0, b).codeAt (2) != nullptr && clipsOn (*s, { 0, b }) == 1); clearClips (*s, { 0, b }); CHECK (clipsOn (*s, { 0, b }) == 0 && fresh.patterns[0]->tracks[(size_t) b].clips.size() == 1);
}
static void testPoints()
{
    std::printf ("LFO on a sample's start, end and loop\n"); constexpr double R = 48000; const int len = 48000 * 4, step = 6000;
    auto base = [&] { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->addTrack (0); auto p = std::make_shared<Pattern> (16); auto d = std::make_shared<SampleData>(); d->audio.setSize (1, len); d->rate = R; for (int i = 0; i < len; ++i) d->audio.setSample (0, i, 0.1f + 0.8f * (float) i / (float) len); d->buildPeaks(); auto in = std::make_shared<Instrument>(); in->sample = d; in->gain = 0.8f; s->instruments = { in }; const int t = s->layout[0]; for (int l = 0; l < 16; l += 4) p->tracks[(size_t) t].cell (l, 0) = { 60, 0 }; s->patterns = { p }; s->order = { 0 }; return s; };
    auto lfo = [] (Song& s, std::vector<LfoTarget> to, double length) { Lfo l; l.length = length; l.smooth = 0; l.shape = {}; l.shape.steps = false; l.to = std::move (to); s.lfos.push_back (l); return l; };
    auto plain = renderOffline (base(), R, false, 0, step * 15); const float unit = plain.getSample (0, 1000) / (0.1f + 0.8f * 1000 / (float) len); auto at = [&] (const juce::AudioBuffer<float>& b, int i) { return (b.getSample (0, i) / unit - 0.1f) / 0.8f; }; // the place in the sample that is heard
    { auto s = base(); const auto l = lfo (*s, { { 0, pointKey (0, 0), 0.0f, 0.8f } }, 32); auto b = renderOffline (s, R, false, 0, step * 15); for (int n = 0; n < 4; ++n) { const float want = l.shape.at (n * 4 / 32.0) * 0.8f + 1000.0f / len; std::printf ("        note %d starts at %.3f, wanted %.3f\n", n, at (b, n * 4 * step + 1000), want); CHECK_NEAR (at (b, n * 4 * step + 1000), want, 0.01); } }
    { auto s = base(); auto off = base(); lfo (*off, { { 0, pointKey (0, 0), 0.5f, 0.5f } }, 32); off->lfos[0].on = false; auto a = renderOffline (off, R, false, 0, step * 15); float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d = std::max (d, std::abs (a.getSample (0, i) - plain.getSample (0, i))); CHECK (d == 0); } // off: as if it were not there
    { // the end comes in under a note that sounds: it stops, without a click
        auto s = base(); auto& t = s->patterns[0]->tracks[(size_t) s->layout[0]]; auto p = std::make_shared<Pattern> (*s->patterns[0]); for (int l = 4; l < 16; ++l) p->tracks[(size_t) s->layout[0]].cell (l, 0) = {}; juce::ignoreUnused (t); s->patterns = { p }; lfo (*s, { { 0, pointKey (0, 1), 1.0f, 0.05f } }, 32); auto b = renderOffline (s, R, false, 0, step * 15); int last = 0; float jump = 0; for (int i = 200; i < b.getNumSamples(); ++i) { if (std::abs (b.getSample (0, i)) > 0.001f) last = i; jump = std::max (jump, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); } std::printf ("        stopped after %.2f steps, largest jump %.4f\n", last / (double) step, jump); CHECK (last > step * 4 && last < step * 13 && jump < 0.02f); }
    { // a loop that is moved along the sample is heard moving, and does not click
        auto s = base(); auto in = std::make_shared<Instrument> (*s->instruments[0]); in->loop = loopForward; in->loopStart = 0; in->loopEnd = 0.05; s->instruments = { in }; auto p = std::make_shared<Pattern> (*s->patterns[0]); for (int l = 4; l < 16; ++l) p->tracks[(size_t) s->layout[0]].cell (l, 0) = {}; s->patterns = { p }; const auto l = lfo (*s, { { 0, pointKey (0, 2), 0.0f, 0.9f }, { 0, pointKey (0, 3), 0.05f, 0.95f } }, 32); auto b = renderOffline (s, R, false, 0, step * 15); int in2 = 0, all = 0; float jump = 0; for (int i = step; i < b.getNumSamples(); i += 100) { const double w = l.shape.at (i / (double) step / 32) * 0.9; ++all; in2 += at (b, i) > w - 0.06 && at (b, i) < w + 0.06; } for (int i = 200; i < b.getNumSamples(); ++i) jump = std::max (jump, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); std::printf ("        loop where it should be %d of %d times, largest jump %.4f\n", in2, all, jump); CHECK (in2 > all * 0.95 && jump < 0.02f); }
    { // by automation, and on a pad of a rack
        auto s = base(); auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[(size_t) s->layout[0]].curves[pointKey (0, 0)] = { { 0, 0.25f }, { 15, 0.25f } }; s->patterns = { p }; auto b = renderOffline (s, R, false, 0, step * 15); CHECK_NEAR (at (b, 1000), 0.25 + 1000.0 / len, 0.01);
        auto r = base(); auto in = std::make_shared<Instrument>(); auto rack = std::make_shared<Rack>(); rack->pads[5].sample = r->instruments[0]->sample; in->rack = rack; r->instruments = { in }; auto q = std::make_shared<Pattern> (16); q->tracks[(size_t) r->layout[0]].cell (0, 0) = { rack->notes[5], 0 }; r->patterns = { q }; auto a = renderOffline (r, R, false, 0, step * 4); lfo (*r, { { 0, padPointKey (0, 5, 0), 0.5f, 0.5f } }, 32); auto c = renderOffline (r, R, false, 0, step * 4); const float u = a.getSample (0, 1000) / (0.1f + 0.8f * 1000 / (float) len); CHECK_NEAR ((c.getSample (0, 1000) / u - 0.1f) / 0.8f, 0.5 + 1000.0 / len, 0.01);
        CHECK (pointsOf (r->instruments, padPointKey (0, 5, 1)).pad == 5 && ! pointsOf (r->instruments, padPointKey (0, 6, 0)) && ! pointsOf (r->instruments, pointKey (0, 0))); }
}
static void testLfo()
{
    std::printf ("LFO\n"); constexpr double R = 48000;
    { // the shapes themselves
        LfoShape s; CHECK (s.at (0.01) == 1 && s.at (0.07) == 0); s.gate = 0.5f; s.step.assign (4, 1); CHECK (s.at (0.1) == 1 && s.at (0.2) == 0); s.fall = 1; CHECK_NEAR (s.at (0.0625), 0.5, 0.01);
        s = {}; s.step = { 1, 0.5f }; s.swing = 0.5f; CHECK (s.at (0.6) == 1 && s.at (0.7) == 0.5f);
        LfoShape c; c.steps = false; CHECK_NEAR (c.at (0.25), 0.5, 0.001); CHECK_NEAR (c.at (0.5), 1, 0.001); c.point[0].bend = 1; CHECK (c.at (0.25) < 0.1f); c.point[0].bend = -1; CHECK (c.at (0.25) > 0.9f);
        int n = 0; for (auto& g : lfoPresets()) for (auto& x : g.second) { ++n; LfoShape q; CHECK (readLfoShape (lfoShapeText (x), q) && q.steps == x.steps); for (int i = 0; i <= 100; ++i) { const float v = x.at (i / 100.0); if (! (v >= -0.001f && v <= 1.001f)) { CHECK (false); break; } if (std::abs (v - q.at (i / 100.0)) > 0.02f && i % 25) { CHECK (false); break; } } } CHECK (n > 25);
        CHECK (! readLfoShape ("junk", c) && ! readLfoShape ("line 1 0 0||0,0", c));
    }
    auto base = [&] { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->addTrack (0); auto p = std::make_shared<Pattern> (16); auto smp = std::make_shared<SampleData>(); smp->audio.setSize (1, 48000 * 4); smp->rate = R; for (int i = 0; i < smp->audio.getNumSamples(); ++i) smp->audio.setSample (0, i, 0.5f); smp->buildPeaks(); auto in = std::make_shared<Instrument>(); in->sample = smp; s->instruments.push_back (in);
        const int t = s->layout[0]; p->tracks[(size_t) t].cell (0, 0) = { 60, 0 }; s->patterns = { p }; s->order = { 0 }; return s; };
    const double step = R * 60 / 120 / 4; auto level = [&] (const juce::AudioBuffer<float>& b, double at) { return b.getMagnitude (0, (int) (at * step) - 60, 120); };
    { // a gate on a lane's volume opens and closes on the steps, to within a millisecond
        auto s = base(); const int t = s->layout[0]; Lfo l; l.length = 16; l.smooth = 0; l.to.push_back ({ t, pVolume, 0, 0.8f }); s->lfos.push_back (l); auto b = renderOffline (s, R, false, 0, (juce::int64) (step * 15));
        const float open = level (b, 0.5); CHECK (open > 0.2f); for (int k = 0; k < 14; ++k) { const float x = level (b, k + 0.5); CHECK (k % 2 ? x < 0.001f : std::abs (x - open) < 0.01f); }
        int edge = 0; for (int i = (int) (step * 0.9); i < step * 1.1; ++i) if (std::abs (b.getSample (0, i)) < open * 0.5f) { edge = i; break; } CHECK (std::abs (edge - step) < 48);
        auto same = renderOffline (s, R, false, 0, (juce::int64) (step * 15)); float d = 0; for (int i = 0; i < b.getNumSamples(); ++i) d = std::max (d, std::abs (b.getSample (0, i) - same.getSample (0, i))); CHECK (d == 0);
        // saved and opened again it does the same
        juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); CHECK (z && z->lfos.size() == 1 && z->lfos[0].to.size() == 1); if (z) { auto c = renderOffline (z, R, false, 0, (juce::int64) (step * 15)); CHECK_NEAR (level (c, 0.5), open, 0.001); CHECK (level (c, 1.5) < 0.001f); }
        // on the lane's own clock, at twice the speed
        s->tracks[(size_t) t].num = 2; s->lfos[0].clock = t; auto f = renderOffline (s, R, false, 0, (juce::int64) (step * 7)); CHECK (level (f, 0.25) > 0.2f && level (f, 0.75) < 0.001f && level (f, 1.25) > 0.2f);
        s->lfos[0].on = false; auto o = renderOffline (s, R, false, 0, (juce::int64) (step * 7)); CHECK (level (o, 0.75) > 0.2f);
    }
    { // the master's volume, a group's and an effect's knob; between two values, not all the way
        auto s = base(); const int t = s->layout[0]; Lfo l; l.length = 16; l.smooth = 0; l.to.push_back ({ 0, kMasterVolKey, 0.4f, 0.8f }); s->lfos.push_back (l); auto b = renderOffline (s, R, false, 0, (juce::int64) (step * 6)); CHECK_NEAR (level (b, 1.5) / level (b, 0.5), 0.25, 0.01);
        s->tracks[(size_t) t].group = 2; s->groups[2].used = true; s->lfos[0].to[0].key = kGroupVolKey + 2; b = renderOffline (s, R, false, 0, (juce::int64) (step * 6)); CHECK_NEAR (level (b, 1.5) / level (b, 0.5), 0.25, 0.01);
        auto x = makeFx (fxFilter, s->newFx (fxFilter)); x.v[kMix] = 0; x.v[2] = 0.6f; s->tracks[(size_t) t].fx[0].push_back (x); s->lfos[0].to[0] = { t, fxKey (x.id, kMix), 0, 1 }; s->tracks[(size_t) t].group = -1; b = renderOffline (s, R, false, 0, (juce::int64) (step * 6)); auto lit = std::make_shared<Song> (*s); lit->lfos.clear(); lit->tracks[(size_t) t].fx[0][0].v[kMix] = 1; const auto wet = renderOffline (lit, R, false, 0, (juce::int64) (step * 6)); CHECK_NEAR (level (b, 2.9), level (wet, 2.9), 0.02); CHECK (std::abs (level (b, 3.9) - level (wet, 3.9)) > 0.02f);
        // automation of the master's volume, from any lane
        s = base(); auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[(size_t) t].curves[kMasterVolKey] = { { 0, 0.8f }, { 3.99, 0.8f }, { 4, 0.0f } }; s->patterns[0] = p; b = renderOffline (s, R, false, 0, (juce::int64) (step * 7)); CHECK (level (b, 2) > 0.2f && level (b, 5) < 0.001f);
    }
    { // once, from each note
        auto s = base(); const int t = s->layout[0]; auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[(size_t) t].cell (8, 0) = { 60, 0 }; s->patterns[0] = p; Lfo l; l.length = 4; l.smooth = 0; l.once = true; l.restart = lfoNote; l.shape.steps = false; l.shape.point = { { 0, 1 }, { 1, 0 } }; l.to.push_back ({ t, pVolume, 0, 0.8f }); s->lfos.push_back (l);
        auto b = renderOffline (s, R, false, 0, (juce::int64) (step * 15)); CHECK (level (b, 0.3) > level (b, 2) && level (b, 2) > 0.02f && level (b, 6) < 0.001f && level (b, 8.3) > 0.2f && level (b, 13) < 0.001f);
    }
    { // switched on and off along the song, how far it goes, and one LFO at the controls of another
        auto s = base(); const int t = s->layout[0]; Lfo l; l.length = 16; l.smooth = 0; l.to.push_back ({ t, pVolume, 0, 0.8f }); s->lfos.push_back (l); auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[(size_t) t].curves[lfoKey (0, lfoOn)] = { { 0, 0 }, { 3.99, 0 }, { 4, 1 }, { 7.99, 1 }, { 8, 0 } }; s->patterns[0] = p; auto b = renderOffline (s, R, false, 0, (juce::int64) (step * 15));
        CHECK (level (b, 1.5) > 0.2f && level (b, 3.5) > 0.2f && level (b, 4.5) > 0.2f && level (b, 5.5) < 0.001f && level (b, 7.5) < 0.001f && level (b, 9.5) > 0.2f);
        s = base(); s->lfos.push_back (l); const float full = level (renderOffline (s, R, false, 0, (juce::int64) (step * 6)), 0.5); s->lfos[0].amount = 0.5f; b = renderOffline (s, R, false, 0, (juce::int64) (step * 6)); CHECK_NEAR (level (b, 1.5) / full, 0.25, 0.02); s->lfos[0].amount = 1; s->lfos[0].speed = 0.5f + 1 / 6.0f; b = renderOffline (s, R, false, 0, (juce::int64) (step * 6)); CHECK (level (b, 0.25) > 0.2f && level (b, 0.75) < 0.001f && level (b, 1.25) > 0.2f);
        for (const bool after : { false, true }) { s = base(); Lfo m; m.length = 16; m.smooth = 0; m.shape.step = { 0, 1 }; m.to.push_back ({ 0, lfoKey (after ? 0 : 1, lfoOn), 0, 1 }); s->lfos = after ? std::vector<Lfo> { l, m } : std::vector<Lfo> { m, l }; b = renderOffline (s, R, false, 0, (juce::int64) (step * 15)); CHECK (level (b, 1.5) > 0.2f && level (b, 5.5) > 0.2f && level (b, 9.5) < 0.001f && level (b, 10.5) > 0.2f && level (b, 11.5) < 0.001f); }
        juce::MemoryOutputStream mo; s->lfos[0].speed = 0.7f; s->lfos[0].amount = 0.3f; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); CHECK (std::abs (z->lfos[0].speed - 0.7f) < 0.001f && std::abs (z->lfos[0].amount - 0.3f) < 0.001f && z->lfos[1].to[0].key == lfoKey (0, lfoOn));
    }
    { // removing a lane takes its targets along
        auto s = base(); s->addTrack (1); const int t = s->layout[1]; Lfo l; l.clock = t; l.to.push_back ({ t, pPan, 0, 1 }); l.to.push_back ({ s->layout[0], pPan, 0, 1 }); s->lfos.push_back (l); s->removeTrack (t); CHECK (s->lfos[0].to.size() == 1 && s->lfos[0].clock == -1);
    }
}

static void testRun()
{
    CHECK (deviceName ("MPD226") == "MPD226" && deviceName ("MIDIIN2 (MPD226)") == "MPD226" && deviceName ("MIDIIN4 (MPD226)") == "MPD226" && deviceName ("MPD226 Port A") == "MPD226" && deviceName ("MPK mini 3") == "MPK mini 3" && deviceName ("Port Royal keys") == "Port Royal keys");
    std::printf ("What Run runs\n"); int a, b; const juce::String c ("// notes ( here\n\n{ SinOsc.ar }.play;\n\n(\nPbind(\n\\dur, 1\n).play;\n)\n\nPbind(\n  \\a, \"(\"\n)\n.play;\n// the end\n");
    CHECK (codeToRun (c, 0, a, b) == "{ SinOsc.ar }.play;" && a == 2); CHECK (codeToRun (c, 2, a, b) == "{ SinOsc.ar }.play;"); CHECK (codeToRun (c, 3, a, b).startsWith ("(\nPbind(") && a == 4 && b == 8); CHECK (codeToRun (c, 6, a, b).endsWith (").play;\n)"));
    CHECK (codeToRun (c, 11, a, b).startsWith ("Pbind(") && codeToRun (c, 11, a, b).endsWith (".play;") && a == 10 && b == 13); CHECK (codeToRun (c, 14, a, b).endsWith (".play;") && a == 10); CHECK (codeToRun ("// only\n", 0, a, b).isEmpty() && codeToRun ({}, 0, a, b).isEmpty()); CHECK (codeToRun ("a.b;\n(\nc", 2, a, b) == "c"); CHECK (codeToRun ("/* x\n y */ 1.postln\n2", 0, a, b).endsWith ("1.postln"));
}

static void testCues()
{
    std::printf ("The code lane\n"); auto s = std::make_shared<Song>(); s->layout = { 0, 1 }; s->patterns = { std::make_shared<Pattern> (16), std::make_shared<Pattern> (8) }; s->order = { 0, 1 }; auto a = std::make_shared<Pattern> (16), b = std::make_shared<Pattern> (8);
    a->tracks[0].setCode (0, 0); a->tracks[0].setCode (12, 1); a->tracks[0].setCode (12, 2); a->tracks[0].setCode (3, 3); a->tracks[0].clearCode (3); b->tracks[0].setCode (4, -1); a->tracks[1].setCode (12, 1); s->patterns = { a, b }; CHECK (a->tracks[0].code.size() == 2 && a->tracks[0].codeAt (12)->clip == 2);
    SongPlace w; w.running = true; w.songMode = true; w.perSecond = 8; w.speed.fill (1); w.speed[1] = 2; auto text = [&] (double sec) { juce::String r; for (auto& c : cuesAhead (*s, w, sec)) r << c.track << ":" << c.clip << "@" << juce::String (c.line, 2) << " "; return r.trim(); };
    CHECK (text (0.4) == "0:0@0.00"); w.free = 11; w.local[0] = 11; w.local[1] = 22; w.shift[0] = 100; std::cout << "        " << text (3.5) << "\n"; CHECK (text (0.5) == "0:2@112.00 1:1@28.00"); // the second lane goes twice as fast and comes round twice in the pattern
    CHECK (text (1.2) == "0:2@112.00 0:-1@120.00 1:1@28.00"); CHECK (text (3.5).startsWith ("0:2@112.00 0:-1@120.00 0:0@124.00 0:2@136.00")); w.songMode = false; CHECK (text (0.7).contains ("0:0@116.00")); w.running = false; CHECK (text (9).isEmpty());
    juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); CHECK (z && z->patterns[0]->tracks[0].code.size() == 2 && z->patterns[1]->tracks[0].codeAt (4) && z->patterns[1]->tracks[0].codeAt (4)->clip == -1);
}

static void testSampleEdit()
{
    std::printf ("The sample editor\n"); auto ramp = [] (int n, int ch = 1, double rate = 48000) { auto d = std::make_shared<SampleData>(); d->rate = rate; d->name = "r"; d->audio.setSize (ch, n); for (int c = 0; c < ch; ++c) for (int i = 0; i < n; ++i) d->audio.setSample (c, i, (float) (i + 1) / (float) n * (c ? -1.0f : 1.0f)); d->buildPeaks(); return d; };
    auto s = ramp (10000); auto v = [] (const wave::Edit& e, int i) { return e.sample->audio.getSample (0, i); }; auto r = [&] (int i) { return s->audio.getSample (0, i); };
    { auto e = wave::cut (*s, 2000, 5000); CHECK (e.sample->length() == 7000 && v (e, 1000) == r (1000) && v (e, 2000) == r (5000) && v (e, 6999) == r (9999)); float most = 0; for (int i = 1; i < 7000; ++i) most = std::max (most, std::abs (v (e, i) - v (e, i - 1))); CHECK (most < 0.01f); // the join is blended
      Instrument i; i.sample = s; i.start = 0.1; i.end = 1; i.loopStart = 0.3; i.loopEnd = 0.8; i.slices = { 0, 1500, 3000, 4000, 6000 }; wave::apply (i, e); CHECK (i.sample == e.sample && i.end == 1 && i.slices == std::vector<int> ({ 0, 1500, 2000, 3000 })); CHECK_NEAR (i.start * 7000, 1000, 0.01); CHECK_NEAR (i.loopStart * 7000, 2000, 0.01); CHECK_NEAR (i.loopEnd * 7000, 5000, 0.01); }
    { auto e = wave::trim (*s, 2000, 5000); CHECK (e.sample->length() == 3000 && v (e, 0) == r (2000) && v (e, 2999) == r (4999)); Pad p; p.sample = s; p.start = 0.25; p.end = 1; wave::apply (p, e, 0); CHECK_NEAR (p.start * 3000, 500, 0.01); CHECK (p.end == 1); Instrument i; i.sample = s; i.end = 0.4; i.start = 0.1; wave::apply (i, e); CHECK_NEAR (i.start, 0, 1e-9); CHECK_NEAR (i.end * 3000, 2000, 0.01); }
    { auto c = wave::copy (*s, 1000, 1500); auto e = wave::paste (*s, 4000, 4000, *c); CHECK (e.sample->length() == 10500 && v (e, 3999) == r (3999) && v (e, 4000) == r (1000) && v (e, 4499) == r (1499) && v (e, 4500) == r (4000)); Pad p; p.sample = s; wave::apply (p, e, 0); CHECK (p.start == 0 && p.end == 1); auto w = wave::paste (*s, 4000, 6000, *c); CHECK (w.sample->length() == 8500 && v (w, 4500) == r (6000)); }
    { auto st = ramp (4410, 2, 44100); auto e = wave::paste (*s, 0, 0, *st); CHECK (e.added == 4800 && std::abs (v (e, 2400)) < 1e-6f); auto q = wave::paste (*st, 0, 0, *wave::copy (*s, 0, 4800)); CHECK (q.sample->audio.getNumChannels() == 2 && q.added == 4410); CHECK_NEAR (v (q, 2000), r ((int) (2000 * 48000.0 / 44100)), 2e-4); } // another rate, and stereo into mono
    { auto e = wave::silence (*s, 3000, 6000); CHECK (v (e, 4500) == 0 && v (e, 2999) == r (2999) && v (e, 6000) == r (6000) && e.sample->length() == 10000); auto f = wave::fade (*s, 0, 1000, true); CHECK (v (f, 0) == 0 && v (f, 1000) == r (1000)); auto g = wave::fade (*s, 9000, 10000, false); CHECK (v (g, 9999) == 0 && v (g, 8999) == r (8999)); auto n = wave::normalise (*wave::gain (*s, 0, 10000, 0.25f).sample, 0, 10000); CHECK_NEAR (n.sample->audio.getMagnitude (0, 10000), 0.989, 0.001); auto b = wave::reverse (*s, 0, 10000); CHECK (v (b, 0) == r (9999) && r (0) < 0.001f); }
    { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, 48000); for (int i = 0; i < 48000; ++i) d->audio.setSample (0, i, (float) std::sin (i * 0.0131)); d->buildPeaks(); const int z = wave::nearZero (*d, 10100); CHECK (std::abs (z - 10100) < 480 && std::abs (d->audio.getSample (0, z)) < 0.014f); auto e = wave::smoothLoop (*d, 9000, 20000, 0.05); CHECK_NEAR (v (e, 19999), d->audio.getSample (0, 8999), 1e-4); CHECK (! wave::smoothLoop (*d, 0, 20000, 0.05).sample && ! wave::cut (*d, 0, 48000).sample); } // the loop's last sample leads into its first
}
static void testLimits()
{
    { std::vector<PatternPtr> v { std::make_shared<Pattern> (16) }; auto q = std::make_shared<Pattern> (16); q->tracks[0].setCode (0, 1); q->tracks[0].setCode (4, -1); q->tracks[0].setCode (8, 2); q->tracks[3].setCode (2, 0); v[0] = q; moveClipSteps (v, 0, 1, 3, 0); auto& a = v[0]->tracks[0]; auto& b = v[0]->tracks[3]; CHECK (b.codeAt (0) && b.codeAt (0)->clip == 0 && a.codeAt (2) && a.codeAt (2)->clip == 1 && a.codeAt (4)->clip == -1 && a.codeAt (8)->clip == 2 && ! a.codeAt (0) && ! b.codeAt (2)); moveClipSteps (v, 0, 2, 0, 3); CHECK (v[0]->tracks[0].codeAt (8)->clip == 3); } // clips swapped: their steps follow
    std::printf ("Limiter and maximizer\n"); constexpr double R = 48000; auto run = [&] (int type, std::map<int, float> set, const std::vector<float>& in, int* late = nullptr) { auto d = makeDevice (type, R); auto s = makeFx (type, 1); for (auto& [k, v] : set) s.v[(size_t) k] = v; if (late) *late = d->late(); Context cx; auto l = in, r = in; for (size_t i = 0; i + 16 <= in.size(); i += 16) runDevice (*d, true, s.v.data(), l.data() + i, r.data() + i, 16, R, cx); return l; };
    auto top = [] (const std::vector<float>& x, size_t from = 0) { float m = 0; for (size_t i = from; i < x.size(); ++i) m = std::max (m, std::abs (x[i])); return m; }; auto rms = [] (const std::vector<float>& x, size_t from, size_t to) { double s = 0; for (size_t i = from; i < to; ++i) s += (double) x[i] * x[i]; return std::sqrt (s / (double) (to - from)); };
    std::vector<float> quiet (19200), hits (96000), tone (96000); for (size_t i = 0; i < quiet.size(); ++i) quiet[i] = 0.3f * (float) std::sin ((double) i * 0.05); juce::Random rnd (4); for (size_t i = 0; i < hits.size(); ++i) { const double t = (double) (i % 12000) / R; hits[i] = (float) (1.6 * std::sin (6.283 * 60 * t) * std::exp (-t * 18) + 0.8 * (rnd.nextDouble() * 2 - 1) * std::exp (-t * 60)); } for (size_t i = 0; i < tone.size(); ++i) tone[i] = 0.99f * (float) std::sin (6.283185307 * 12000 * (double) i / R + 0.785398);
    int late = 0; { auto o = run (fxLimit, {}, quiet, &late); float d = 0; for (size_t i = 400; i < quiet.size() - 64; ++i) d = std::max (d, std::abs (o[i] - quiet[i - (size_t) late])); CHECK (late > 0 && late < 100 && d < 1e-5f); } // below the ceiling it changes nothing but the time
    for (float c : { 0.975f, 0.5f }) { const float ceil = std::pow (10.0f, (-12 + 12 * c) / 20); auto o = run (fxLimit, { { 0, 0.5f }, { 1, c } }, hits); CHECK (top (o) <= ceil + 1e-4f && top (o) > ceil * 0.9f); auto m = run (fxMax, { { 0, 0.5f }, { 1, c } }, hits); std::cout << "        maximizer peak " << top (m) << " of " << ceil << "\n"; CHECK (top (m) <= ceil + 1e-4f && top (m) > ceil * 0.8f); }
    { auto o = run (fxLimit, { { 0, 0.25f }, { 1, 1.0f } }, tone); double most = 0; for (size_t i = 4000; i + 32 < 9000; ++i) for (double f : { 0.25, 0.5, 0.75 }) { double y = 0; for (int k = -15; k <= 16; ++k) { const double t = k - f, q = 3.14159265358979 * t; y += o[(size_t) ((int) i + k)] * (std::abs (q) < 1e-9 ? 1 : std::sin (q) / q) * (0.5 + 0.5 * std::cos (q / 16.5)); } most = std::max (most, std::abs (y)); } std::cout << "        between the samples it reaches " << most << "\n"; CHECK (most < 1.03 && most > 0.9); } // a tone whose peaks fall between the samples
    { auto dry = rms (hits, 12000, 84000); auto m = run (fxMax, { { 0, 0.5f }, { 1, 1.0f } }, hits); std::cout << "        louder by " << rms (m, 12000, 84000) / dry * top (hits) << " at the same peak\n"; CHECK (rms (m, 12000, 84000) > dry / top (hits) * 1.7); // against the same hits simply turned down to the ceiling
      auto s = run (fxMax, { { 0, 0.02f }, { 1, 1.0f }, { 2, 0 }, { 4, 1 } }, quiet, &late); double d = 0; for (size_t i = 2000; i < quiet.size() - 64; ++i) d = std::max (d, (double) std::abs (s[i] - quiet[i - (size_t) late])); CHECK (d < 1e-3); } // louder; and on "same level" a quiet sound comes back as it was
    { auto half = run (fxLimit, { { kMix, 0.5f } }, quiet, &late); double d = 0; for (size_t i = 400; i < quiet.size() - 64; ++i) d = std::max (d, (double) std::abs (half[i] - quiet[i - (size_t) late])); CHECK (d < 1e-4); } // dry and wet stay in step
}
static void testFaust (bool show)
{
    std::printf ("Effects for guitar and the rest\n"); using W = std::vector<float>;
    struct Out { W l, r; double load = 0; };
    auto run = [] (int type, std::map<juce::String, float> set, const W& in, double rate = 48000, int block = 32) // set: by the knob's name, 0 to 1
    {
        auto d = makeDevice (type, rate); auto s = makeFx (type, 1); const auto& sp = fxSpec (type);
        for (auto& [n, v] : set) { bool there = n == "Mix"; if (there) s.v[kMix] = v; for (size_t k = 0; k < sp.knobs.size(); ++k) if (n == sp.knobs[k].name) { s.v[k] = v; there = true; } CHECK (there); }
        Out o { in, in }; Context cx {}; cx.line = -1; cx.linesPerSample = 0; const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (size_t i = 0; i + (size_t) block <= in.size(); i += (size_t) block) runDevice (*d, true, s.v.data(), o.l.data() + i, o.r.data() + i, block, rate, cx);
        o.load = (juce::Time::getMillisecondCounterHiRes() - t0) / ((double) in.size() / rate * 10); return o;
    };
    auto rms = [] (const W& x, double from, double to, double rate = 48000) { double s = 0; const size_t a = (size_t) (from * rate), b = std::min (x.size(), (size_t) (to * rate)); for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i]; return 10 * std::log10 (s / (double) (b - a) + 1e-20); };
    auto top = [] (const Out& o) { float m = 0; for (auto* x : { &o.l, &o.r }) for (float v : *x) { if (! std::isfinite (v)) return 1.0e9f; m = std::max (m, std::abs (v)); } return m; };
    auto at = [] (const W& x, double hz, double from, double to, double rate = 48000) { double a = 0, b = 0; const size_t f = (size_t) (from * rate), e = (size_t) (to * rate); for (size_t i = f; i < e; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) (i - f) / (double) (e - f)), p = 6.283185307 * hz * (double) i / rate; a += x[i] * w * std::cos (p); b += x[i] * w * std::sin (p); } return 20 * std::log10 (std::sqrt (a * a + b * b) * 4 / (double) (e - f) + 1e-12); };
    auto tone = [] (double hz, double level, double seconds, double rate = 48000) { W w ((size_t) (seconds * rate)); for (size_t i = 0; i < w.size(); ++i) w[i] = (float) (level * std::sin (6.283185307 * hz * (double) i / rate)); return w; };
    auto strum = [] (double rate, double seconds) // plucked strings, a chord twice a second
    {
        W w ((size_t) (seconds * rate)); juce::Random rnd (7); const double hz[] = { 82.4, 123.5, 164.8, 207.7, 246.9, 329.6 };
        for (double t = 0; t < seconds; t += 0.5) for (int s = 0; s < 6; ++s) { W line ((size_t) (rate / hz[s])); float low = 0; for (auto& x : line) x = low += 0.5f * (rnd.nextFloat() * 2 - 1 - low); size_t p = 0; for (size_t i = (size_t) ((t + s * 0.006) * rate); i < std::min (w.size(), (size_t) ((t + 0.5) * rate)); ++i) { const size_t q = (p + 1) % line.size(); w[i] += line[p] * 0.22f; line[p] = 0.498f * (line[p] + line[q]); p = q; } }
        return w;
    };
    const auto guitar = strum (48000, 4), quiet = W (48000, 0.0f);
    if (show) std::printf ("%-16s %7s %7s %7s %7s %7s %7s\n", "", "out-in", "peak", "stereo", "dc", "96k", "load");
    for (int type = fxAmp; type < kFxTypes; ++type)
    {
        const auto& sp = fxSpec (type); CHECK (sp.knobs.size() <= (size_t) kMix && juce::String (faustAbout (type)).isNotEmpty()); for (auto& k : sp.knobs) CHECK (k.text (k.def).isNotEmpty() && k.text (0).isNotEmpty() && k.text (1).isNotEmpty() && k.def >= 0 && k.def <= 1); for (auto& k : sp.knobs) for (float v = 0; v <= 1; v += 0.093f) CHECK (k.text (v).length() < 14);
        const std::map<juce::String, float> wet = sp.send ? std::map<juce::String, float> { { "Mix", 1.0f }, { "Dry", 0.0f } } : std::map<juce::String, float> {}; auto o = run (type, wet, guitar); double dc = 0; for (float v : o.l) dc += v; dc /= (double) o.l.size();
        const auto guitar2 = strum (96000, 4); auto h = run (type, wet, guitar2, 96000); const double gain = rms (o.l, 0.5, 4) - rms (guitar, 0.5, 4), gain2 = rms (h.l, 0.5, 4, 96000) - rms (guitar2, 0.5, 4, 96000); double diff = 0; for (size_t i = 0; i < o.l.size(); ++i) diff += juce::square (o.l[i] - o.r[i]);
        if (show) std::printf ("%-16s %7.1f %7.2f %7.1f %7.4f %7.1f %6.2f%%\n", sp.name, gain, top (o), 10 * std::log10 (diff / (double) o.l.size() + 1e-20) - rms (o.l, 0, 4), dc, gain2 - gain, o.load);
        CHECK (gain > -14 && gain < 8 && top (o) < 2 && std::abs (dc) < 0.01 && std::abs (gain2 - gain) < 3.5); if (! show && (gain <= -14 || gain >= 8 || top (o) >= 2 || std::abs (dc) >= 0.01 || std::abs (gain2 - gain) >= 3.5)) std::printf ("  %s\n", sp.name);
        auto small = run (type, wet, guitar, 48000, 16); float most = 0; if (type != fxTape) for (size_t i = 0; i < 4800; ++i) most = std::max (most, std::abs (small.l[i] - o.l[i])); CHECK (most < 0.02f); // the same whatever the block size
        W ends = guitar; ends.resize (guitar.size() + 48000 * 25, 0.0f); auto e = run (type, wet, ends); CHECK (rms (e.l, 28, 29) < (type == fxTape ? -90 : -100)); if (rms (e.l, 28, 29) >= -90) std::printf ("  %s still sounds: %.1f dB\n", sp.name, rms (e.l, 28, 29));
        // Every knob anywhere, jumping about, with loud and with broken input: it must stay finite, within reason, and get over it.
        juce::Random dice (type); for (int turn = 0; turn < 12; ++turn)
        {
            auto d = makeDevice (type, turn % 3 == 0 ? 44100 : turn % 3 == 1 ? 96000 : 192000); auto s = makeFx (type, 1); Context cx {}; float worst = 0; bool fine = true; W a (32), b (32);
            for (int n = 0; n < 4000; ++n)
            {
                if (n % 200 == 0) for (size_t k = 0; k < sp.knobs.size(); ++k) s.v[k] = dice.nextInt (3) == 0 ? (float) dice.nextInt (2) : dice.nextFloat();
                for (int i = 0; i < 32; ++i) { a[(size_t) i] = (n / 300) % 3 == 0 ? 0.0f : (dice.nextFloat() * 2 - 1) * ((n / 300) % 3 == 1 ? 1.0f : 4.0f); b[(size_t) i] = -a[(size_t) i] * 0.7f; } runDevice (*d, n % 977 > 40, s.v.data(), a.data(), b.data(), 32, 48000, cx);
                for (int i = 0; i < 32; ++i) { fine &= std::isfinite (a[(size_t) i]) && std::isfinite (b[(size_t) i]); worst = std::max ({ worst, std::abs (a[(size_t) i]), std::abs (b[(size_t) i]) }); }
            }
            CHECK (fine && worst < 120); if (! fine || worst >= 120) { std::printf ("  %s: %s, %.1f at worst\n", sp.name, fine ? "finite" : "not finite", worst); break; }
        }
    }
    { auto o = run (fxOctaver, { { "Dry", 0 }, { "Octave down", 1 } }, tone (220, 0.3, 2)); CHECK (at (o.l, 110, 0.5, 1.5) > at (o.l, 220, 0.5, 1.5) + 12 && at (o.l, 110, 0.5, 1.5) > -22); auto t = run (fxOctaver, { { "Dry", 0 }, { "Octave down", 0 }, { "Two down", 1 } }, tone (220, 0.3, 2)); CHECK (at (t.l, 55, 0.5, 1.5) > at (t.l, 110, 0.5, 1.5) + 12); auto u = run (fxOctaver, { { "Dry", 0 }, { "Octave down", 0 }, { "Octave up", 1 } }, tone (220, 0.3, 2)); CHECK (at (u.l, 440, 0.5, 1.5) > at (u.l, 220, 0.5, 1.5) + 20);
      if (show) std::printf ("octaver: %.1f %.1f, %.1f %.1f, %.1f %.1f\n", at (o.l, 110, 0.5, 1.5), at (o.l, 220, 0.5, 1.5), at (t.l, 55, 0.5, 1.5), at (t.l, 110, 0.5, 1.5), at (u.l, 440, 0.5, 1.5), at (u.l, 220, 0.5, 1.5)); }
    { auto o = run (fxShift, { { "Shift", (std::cbrt (0.1f) + 1) / 2 }, { "Feedback", 0 } }, tone (500, 0.3, 2)); CHECK (at (o.l, 600, 0.5, 1.5) > -13 && at (o.l, 400, 0.5, 1.5) < at (o.l, 600, 0.5, 1.5) - 35 && at (o.l, 500, 0.5, 1.5) < at (o.l, 600, 0.5, 1.5) - 35); auto t = run (fxShift, { { "Shift", (std::cbrt (0.1f) + 1) / 2 }, { "Feedback", 0 }, { "Mode", 0.5f } }, tone (500, 0.3, 2)); CHECK (at (t.r, 400, 0.5, 1.5) > at (t.r, 600, 0.5, 1.5) + 35);
      if (show) std::printf ("shifter: up %.1f, down %.1f, straight %.1f; other side %.1f %.1f\n", at (o.l, 600, 0.5, 1.5), at (o.l, 400, 0.5, 1.5), at (o.l, 500, 0.5, 1.5), at (t.r, 400, 0.5, 1.5), at (t.r, 600, 0.5, 1.5)); }
    { auto o = run (fxHarmony, { { "Dry", 0 }, { "Detune", 0 }, { "Voice 1", 36.5f / 49 } }, tone (300, 0.3, 3)); double most = -200; for (double f = 580; f < 620; f += 1) most = std::max (most, at (o.l, f, 1, 2)); CHECK (most > -22 && at (o.l, 300, 1, 2) < most - 20); if (show) std::printf ("harmonizer: %.1f against %.1f\n", most, at (o.l, 300, 1, 2)); }
    { W in = tone (200, 0.3, 1); auto hiss = tone (3000, 0.001, 2); in.insert (in.end(), hiss.begin(), hiss.end()); auto o = run (fxGate, {}, in); CHECK (std::abs (rms (o.l, 0.2, 0.9) - rms (in, 0.2, 0.9)) < 0.2 && rms (o.l, 2, 3) < -110); if (show) std::printf ("gate: open %.2f dB, shut %.0f\n", rms (o.l, 0.2, 0.9) - rms (in, 0.2, 0.9), rms (o.l, 2, 3)); }
    { W in (96000); for (size_t i = 0; i < in.size(); ++i) { const double t = (double) (i % 24000) / 48000; in[i] = (float) (0.4 * std::sin (6.283 * 180 * t) * std::exp (-t * 8)); } auto shape = [&] (float hit, float body) { auto o = run (fxPunch, { { "Hit", hit }, { "Body", body } }, in); return std::pair (rms (o.l, 1, 1.012) - rms (in, 1, 1.012), rms (o.l, 1.2, 1.4) - rms (in, 1.2, 1.4)); }; const auto a = shape (1, 0.5f), b = shape (0, 0.5f), c = shape (0.5f, 1), d = shape (0.5f, 0); CHECK (a.first > 2 && b.first < -2 && c.second > 2 && d.second < -2); CHECK (std::abs (c.first) < 4); if (show) std::printf ("punch: hit %+.1f %+.1f (after %+.1f %+.1f), body %+.1f %+.1f (hit %+.1f %+.1f)\n", a.first, b.first, a.second, b.second, c.second, d.second, c.first, d.first); }
    { auto low = run (fxBands, { { "Amount", 0 }, { "Low", 1 }, { "Mid", 0.5f }, { "High", 0 } }, tone (60, 0.1, 1)), high = run (fxBands, { { "Amount", 0 }, { "Low", 1 }, { "High", 0 } }, tone (9000, 0.1, 1)), mid = run (fxBands, { { "Amount", 0 } }, tone (700, 0.1, 1)); const double in = 20 * std::log10 (0.1 / std::sqrt (2.0)); CHECK_NEAR (rms (mid.l, 0.3, 0.9) - in, 0, 1); CHECK (rms (low.l, 0.3, 0.9) - in > 9 && rms (high.l, 0.3, 0.9) - in < -9); if (show) std::printf ("multiband: %+.1f %+.1f %+.1f\n", rms (low.l, 0.3, 0.9) - in, rms (mid.l, 0.3, 0.9) - in, rms (high.l, 0.3, 0.9) - in);
      CHECK (rms (mid.r, 0.3, 0.9) - in > -1 && rms (mid.r, 0.3, 0.9) - in < 1); }
    for (int m = 0; m < 6; ++m) { const float v = (m + 0.5f) / 6; auto lo = run (fxAnalog, { { "Model", v }, { "Cutoff", 0.55f } }, tone (100, 0.1, 1)), hi = run (fxAnalog, { { "Model", v }, { "Cutoff", 0.55f } }, tone (8000, 0.1, 1)); const double a = rms (lo.l, 0.3, 0.9), b = rms (hi.l, 0.3, 0.9); if (show) std::printf ("analog %s: low %.1f, high %.1f\n", fxSpec (fxAnalog).knobs[2].text (v).toRawUTF8(), a, b); CHECK (m == 3 ? b > a + 18 : m == 5 ? b < -30 : a > b + 20); }
    for (int m = 0; m < 7; ++m) { const float v = (m + 0.5f) / 7; std::printf (show ? "amp %s:" : "", fxSpec (fxAmp).knobs[1].text (v).toRawUTF8()); for (float dr : { 0.0f, 0.4f, 1.0f }) { auto o = run (fxAmp, { { "Voice", v }, { "Drive", dr } }, guitar); const double g = rms (o.l, 0.5, 4) - rms (guitar, 0.5, 4); CHECK (g > -14 && g < 12); if (show) std::printf (" %+.1f (%.2f)", g, top (o)); } if (show) std::printf ("\n"); }
    for (int which : { 0, 3, 4, 5, 6, 7, 8 }) for (float hard : { 1.0f, 0.3f }) // the ready-made rigs, on a guitar plugged straight in, played hard and softly
    {
        Song song; readyStack (song, 0, which); W l = guitar, r; for (auto& x : l) x *= hard; r = l; const double in = rms (l, 0.5, 4);
        for (auto& x : song.chain (0, 0)) { auto d = makeDevice (x.type, 48000); Context cx {}; cx.line = -1; cx.linesPerSample = 8.0 / 48000; for (size_t i = 0; i + 32 <= l.size(); i += 32) runDevice (*d, true, x.v.data(), l.data() + i, r.data() + i, 32, 48000, cx); }
        Out o { l, r }; const double out = rms (l, 0.5, 4); CHECK (out > -34 && out < -6 && top (o) < 1.3f); if (show) std::printf ("rig %d: in %.1f, out %.1f dB, peak %.2f\n", which, in, out, top (o));
    }
    for (int type : { (int) fxAmp, (int) fxFuzz, (int) fxTape }) // what folds back down from above hearing: a 5210 Hz tone's harmonics 5 to 9 would land on these
    {
        auto o = run (type, type == fxAmp ? std::map<juce::String, float> { { "Drive", 0.8f } } : std::map<juce::String, float> {}, tone (5210, 0.5, 2)); double most = -200; for (int k = 5; k < 10; ++k) most = std::max (most, at (o.l, std::abs (5210.0 * k - 48000), 0.5, 1.5)); const double own = at (o.l, 5210, 0.5, 1.5); CHECK (most < own - 45); if (show) std::printf ("%s: folded back %.0f dB under the tone\n", fxSpec (type).name, own - most);
    }
    if (show) for (int m = 0; m < 7; ++m) { std::printf ("amp %-7s", fxSpec (fxAmp).knobs[1].text ((m + 0.5f) / 7).toRawUTF8()); for (double f : { 80.0, 160.0, 320.0, 640.0, 1280.0, 2560.0, 5120.0 }) { auto o = run (fxAmp, { { "Voice", (m + 0.5f) / 7 }, { "Drive", 0.0f } }, tone (f, 0.01, 1)); std::printf (" %6.1f", at (o.l, f, 0.4, 0.9) + 40); } std::printf ("\n"); }
    for (int type : { (int) fxSpring, (int) fxPlate, (int) fxHall, (int) fxShimmer }) { W in (48000 * 6, 0.0f); in[4800] = 1; auto o = run (type, { { "Mix", 1.0f }, { "Dry", 0.0f } }, in); CHECK (rms (o.l, 0.15, 0.5) > rms (o.l, 2, 3) + 6 && rms (o.l, 0.15, 0.5) > -70); if (show) std::printf ("%s after a click: %.1f, %.1f, %.1f, %.1f\n", fxSpec (type).name, rms (o.l, 0.1, 0.2), rms (o.l, 0.5, 1), rms (o.l, 2, 3), rms (o.l, 5, 6)); }
}
static void testChuckHelp()
{
    std::printf ("ChucK's help\n"); const auto& m = Manual::chuck(); CHECK (m.pages.size() > 160 && m.pages.count ("SinOsc") && m.pages.count ("TL") && m.pages.at ("LPF").parent == "FilterBasic");
    int played = 0; for (auto& [n, page] : m.pages)
    {
        const auto b = m.read (n); bool shown = false, fine = b.size() > 1 && b[0].kind == HelpBlock::title && b[0].all() == n && b[1].kind == HelpBlock::summary; for (auto& x : b) { for (auto& r : x.runs) if (r.style == HelpRun::link) fine &= m.has (r.target) || r.target == "Object"; if (x.kind == HelpBlock::code) shown |= x.indent == 0; fine &= ! x.all().contains ("opcodes/"); }
        CHECK (fine); if (! fine) std::cout << "  " << n << "\n"; if (page.category != "The language") continue; CHECK (shown);
        for (auto& x : b) if (x.kind == HelpBlock::code) { auto core = patchLanguage ("ck")->make (x.all(), {}, 48000); core->midi (0x90, 60, 100); float peak = 0, a[64], c[64]; for (int i = 0; i < 48000 * 2; i += 64) { std::fill_n (a, 64, 0.0f); std::fill_n (c, 64, 0.0f); core->run (a, c, 64); for (float v : a) peak = std::max (peak, std::abs (v)); } CHECK (! core->broken && peak > 0.02f && peak < 1.5f); if (core->broken || peak <= 0.02f || peak >= 1.5f) std::cout << "  " << n << ": " << core->problem << " " << peak << "\n"; ++played; }
    }
    CHECK (played >= 10); const juce::String code = "SinOsc s, t => ADSR env => dac;\nLPF f(800);\nMandolin many[4];\nsecond => dur wait;\n"; auto names = [&] (const juce::String& more, const juce::String& want) { juce::String pre; for (auto& i : m.completeCk (code + more, pre, code + more)) if (i.text == want) return true; return false; };
    CHECK (names ("s.fr", "freq") && names ("t.", "gain") && names ("env.key", "keyOn") && names ("f.", "Q") && names ("many[2].pl", "pluck") && names ("Std.mt", "mtof") && names ("Sin", "SinOsc") && names ("wai", "wait") && names ("TL.", "beat") && ! names ("s.", "Q") && ! names ("// s.fr", "freq") && ! names ("0.", "freq"));
    CHECK (m.kindOf ("t", code) == "SinOsc" && m.kindOf ("env", code) == "ADSR" && m.kindOf ("f", code) == "LPF" && m.kindOf ("many", code) == "Mandolin" && m.kindOf ("wait", code) == "dur" && m.kindOf ("nothing", code).isEmpty()); CHECK (m.meant ("env", code) == "ADSR" && m.meant ("keyOn", code + "env.keyOn();") == "Envelope" && m.meant ("spork", code) == "Shreds" && m.meant ("mtof", "Std.mtof(3)") == "Std");
    { const auto h = m.hintCk (code + "env.set(5::ms, ", code); CHECK (h.name == "set" && h.args.size() == 4 && h.at == 1); const auto g = m.hintCk (code + "Math.random2f(0, 1, ", code); CHECK (g.name == "random2f" && g.at == -1); const auto k = m.hintCk (code + "LPF g(", code); CHECK (k.name == "LPF" && k.args.size() == 2 && k.at == 0); CHECK (m.hintCk (code + "while (true) { ", code).args.isEmpty()); }
    { auto core = patchLanguage ("ck")->make ("SinOsc s => dac; <<< \"hello\", 3 >>>; while (true) { 100::ms => now; <<< \"again\" >>>; }", {}, 48000); float a[64], c[64]; for (int i = 0; i < 48000; i += 64) core->run (a, c, 64); CHECK (core->problem.isEmpty() && core->printed().contains ("hello") && core->printed().contains ("again")); auto bad = patchLanguage ("ck")->make ("SinOsc @ s; 100::ms => now; 3 => s.freq; 1::second => now;", {}, 48000); for (int i = 0; i < 48000; i += 64) bad->run (a, c, 64); CHECK (bad->problem.isNotEmpty()); } // what a program prints isn't a mistake; a mistake still is
}
static void testEngrave (const juce::File& out)
{
    std::printf ("Sheet music on the screen\n"); juce::ScopedJuceInitialiser_GUI gui; const auto song = scoreSong(); const auto score = makeScore (*song); double end = 0; for (auto& b : score.bars) end = std::max (end, (b.at + b.len) / (double) Score::kQ);
    for (int which = -1; which < (int) score.parts.size(); ++which) for (bool hand : { false, true })
    {
        EngraveStyle st; st.hand = hand; const auto t0 = juce::Time::getMillisecondCounterHiRes(); const auto e = engrave (toMusicXml (score, which), st); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; CHECK (e->problem.isEmpty() && ! e->pages.empty() && e->pages[0].shapes.size() > 60 && ! e->pages[0].words.empty()); if (e->pages.empty()) { std::cout << e->problem << "\n"; continue; }
        size_t shapes = 0; bool inside = true, order = true; for (auto& p : e->pages) { shapes += p.shapes.size(); for (auto& s : p.shapes) inside &= s.area.getX() > 0 && s.area.getY() > 0 && s.area.getRight() < e->w && s.area.getBottom() < e->h; for (auto& w : p.words) inside &= w.x > 0 && w.x < e->w && w.y > 0 && w.y < e->h && w.size > 8 && w.size < 200; } CHECK (inside);
        int bars = 0; for (size_t i = 0; i < e->moments.size(); ++i) { const auto& m = e->moments[i]; bars += m.bar; if (i > 0) order &= m.at > e->moments[i - 1].at && (m.page > e->moments[i - 1].page || m.top > e->moments[i - 1].top + 1 || m.x > e->moments[i - 1].x); order &= m.bottom > m.top + 20; } CHECK (order && bars == (int) score.bars.size()); const auto a = e->placeOf (0), z = e->placeOf (end - 0.01); CHECK (a.page == 0 && a.x > 50 && z.page == (int) e->pages.size() - 1 && z.bottom > z.top); { const auto& m = e->moments[e->moments.size() / 2]; CHECK (std::abs (e->timeAt (m.page, m.x + 1, m.top + 5) - m.at) < 1e-6); }
        if (which < 0) std::printf ("        %d pages, %d shapes, %d moments, %.0f ms\n", (int) e->pages.size(), (int) shapes, (int) e->moments.size(), ms);
        const auto f = (out == juce::File() ? juce::File::getSpecialLocation (juce::File::tempDirectory) : out).getChildFile ("engraved " + juce::String (which) + (hand ? " hand" : "") + ".pdf"); CHECK (savePdf (*e, f, "A (test)") && f.getSize() > 4000); if (out == juce::File()) f.deleteFile();
        if (out != juce::File()) { juce::Image im (juce::Image::RGB, juce::roundToInt (e->w * 0.5f), juce::roundToInt (e->h * 0.5f), true); { juce::Graphics g (im); g.fillAll (juce::Colours::white); g.setColour (juce::Colours::black); drawPage (g, *e, 0, 0.5f); } juce::FileOutputStream o (f.withFileExtension ("png")); juce::PNGImageFormat().writeImageToStream (im, o); }
    }
    CHECK (engrave ("this is no music", {})->problem.isNotEmpty()); CHECK (engrave (toMusicXml (score, -1), {})->problem.isEmpty()); // and it still works after that
}
static void testChords()
{
    { auto d = std::make_shared<SampleData>(); d->rate = 44100; d->audio.setSize (2, 1000); for (int c = 0; c < 2; ++c) for (int i = 0; i < 1000; ++i) d->audio.setSample (c, i, (float) i / 1000); d->buildPeaks(); Instrument in; in.name = "loop"; in.sample = d; in.slices = { 0, 300, 700 }; Rack r; r.pads[1].out = 3; r.pads[1].choke = 2; r.pads[1].sample = d; r.pads[1].level = 0.3f; // slices onto pads: the sounds change, the pads' settings stay
      CHECK (wave::slicesToPads (in, r) == 3 && r.pads[0].sample->length() == 300 && r.pads[1].sample->length() == 400 && r.pads[2].sample->length() == 300 && ! r.pads[3].sample); CHECK (r.pads[1].sample->audio.getSample (1, 0) == 0.3f && r.pads[1].sample->rate == 44100 && r.pads[1].name == "loop 2"); CHECK (r.pads[1].out == 3 && r.pads[1].choke == 2 && r.pads[1].level == 0.3f && std::abs (r.pads[0].level - 0.64f) < 0.001f); }
    std::printf ("Notes at the same moment\n"); PatternTrack t; t.cells.resize ((size_t) (4 * kCols)); auto put = [&] (int note, int delay, int& cols) { const int c = t.columnFor (1, note, delay, cols); if (c == cols) ++cols; t.cell (1, c) = { note, 0, 100, delay }; return c; };
    int cols = 1; CHECK (put (36, 0, cols) == 0 && put (38, 0, cols) == 1 && put (42, 0, cols) == 2 && cols == 3); CHECK (put (38, 10, cols) == 1 && cols == 3); CHECK (put (38, 128, cols) == 3 && cols == 4); for (int n = 50; n < 60; ++n) put (n, 0, cols); CHECK (cols == kCols); { std::vector<PatternPtr> v { std::make_shared<Pattern> (8), std::make_shared<Pattern> (4) }; CHECK (columnsUsed (v, 2) == 1); auto q = std::make_shared<Pattern> (4); q->tracks[2].cell (3, 2).note = 60; v[1] = q; CHECK (columnsUsed (v, 2) == 3 && columnsUsed (v, 1) == 1); }
    // pads with tracks of their own are written there, timed by that track
    auto k = std::make_shared<Rack>(); k->pads[0].sample = k->pads[1].sample = k->pads[2].sample = impulse(); k->pads[1].out = 1; auto i = std::make_shared<Instrument>(); i->rack = k; auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->layout = { 0, 1 }; s->instruments = { i }; s->patterns = { std::make_shared<Pattern> (16) }; s->order = { 0 };
    auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (48000, 256); e.setSong (s); juce::AudioBuffer<float> out (2, 256), in (2, 256); in.clear(); juce::MidiBuffer m; e.recording = true; e.midiTrack = 0; e.currentInst = 0; e.play(); for (int n : { 36, 37, 38 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 5); out.clear(); e.process (out, in, m, HostInfo());
    int at[3] = { -1, -1, -1 }; NoteEvent n; while (e.popNote (n)) if (n.on) at[n.note - 36] = n.track; CHECK (at[0] == 0 && at[1] == 1 && at[2] == 0);
    { auto q = *s; auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 36, 0, 100, 0 }; p->tracks[0].cell (0, 1) = { 37, 0, 90, 0 }; p->tracks[0].cell (4, 0) = { 37, 0, 80, 64 }; p->tracks[0].cell (5, 0) = { 37, 2, 80, 0 }; p->tracks[1].cell (4, 0) = { 60, 1, 1, 0 }; q.patterns = { p }; CHECK (movePadNotes (q.patterns, q.tracks, q.layout, 0, 37, 1) == 2); auto& z = *q.patterns[0]; CHECK (z.tracks[1].cell (0, 0).vol == 90 && z.tracks[1].cell (4, 1).delay == 64 && z.tracks[1].cell (4, 0).note == 60 && q.tracks[1].cols == 2 && z.tracks[0].cell (0, 0).note == 36 && z.tracks[0].cell (0, 1).empty() && z.tracks[0].cell (5, 0).note == 37); }
    auto g = std::make_shared<Song> (*s); g->master.docs = { { "One", "a\n\"b\" <c>", "", 0 }, { "Two", "x", "/tmp/two.scd", -123456789012345LL } }; g->master.doc = 1; juce::MemoryOutputStream mo; saveSong (*g, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto back = loadSong (mi); CHECK (back && back->master.docs == g->master.docs && back->master.doc == 1); // the terminal's documents
}
static void testTune()
{
    std::printf ("Stereo and Tune\n"); constexpr double R = 48000; using Buf = std::vector<float>;
    // a sung vowel: pulses at a moving pitch through three resonances
    auto sing = [&] (double seconds, std::function<double (double)> hz, double rate) { Buf b ((size_t) (seconds * rate)); double ph = 0; struct Res { double f, w, a, y1 = 0, y2 = 0; } rs[] = { { 700, 90, 1 }, { 1150, 110, 0.6 }, { 2600, 160, 0.3 } }; double tilt = 0; for (size_t i = 0; i < b.size(); ++i) { ph += hz ((double) i / rate) / rate; double x = 0; if (ph >= 1) { ph -= 1; x = 1; } tilt += 0.15 * (x - tilt); double y = 0; for (auto& q : rs) { const double r = std::exp (-3.14159 * q.w / rate), o = 2 * r * std::cos (6.28318 * q.f / rate) * q.y1 - r * r * q.y2 + tilt; q.y2 = q.y1; q.y1 = o; y += q.a * o; } b[i] = (float) (y * 0.05); } float m = 0; for (float x : b) m = std::max (m, std::abs (x)); for (auto& x : b) x *= 0.5f / m; return b; };
    auto run = [&] (const Buf& in, std::map<int, float> set, double rate, int* late = nullptr) { auto d = makeDevice (fxTune, rate); auto s = makeFx (fxTune, 1); for (auto& [k, v] : set) s.v[(size_t) k] = v; Buf l = in, r = in; for (size_t i = 0; i < l.size(); i += 32) runDevice (*d, true, s.v.data(), l.data() + i, r.data() + i, (int) std::min<size_t> (32, l.size() - i), rate, { 0, 0, 0, 0, nullptr }); if (late) *late = d->late(); bool same = true, fine = true; for (size_t i = 0; i < l.size(); ++i) { same &= std::abs (l[i] - r[i]) < 1e-5f; fine &= std::isfinite (l[i]) && std::abs (l[i]) < 1.5f; } CHECK (same && fine); return l; };
    auto pitchOf = [&] (const Buf& b, double at, double rate, double lo = 60, double hi = 1000) { const int n = (int) (0.08 * rate), from = (int) (at * rate); double best = -1; int g = 0; std::map<int, double> c; auto f = [&] (int k) { if (c.count (k)) return c[k]; double x = 0, e = 1e-9; for (int i = 0; i < n; i += 1) { const double p = b[(size_t) (from + i)], q = b[(size_t) (from + i + k)]; x += p * q; e += p * p + q * q; } return c[k] = 2 * x / e; }; for (int k = (int) (rate / hi); k < rate / lo; ++k) best = std::max (best, f (k)); for (int k = (int) (rate / hi) + 1; k < rate / lo; ++k) if (f (k) > 0.93 * best && f (k) >= f (k - 1) && f (k) >= f (k + 1)) { g = k; break; } if (! g) return 0.0; const double a = f (g - 1), m = f (g), z = f (g + 1); return rate / (g + 0.5 * (a - z) / (a - 2 * m + z)); };
    auto cents = [] (double a, double b) { return 1200 * std::log2 (a / b); }; const float hard = 0;
    for (double rate : { 44100.0, 48000.0, 96000.0 }) for (double f : { 84.0, 113.0, 225.0, 452.0, 700.0 })
    {
        const auto in = sing (1.0, [f] (double) { return f; }, rate); const auto out = run (in, { { 2, hard } }, rate); const double note = 440 * std::pow (2, std::round (12 * std::log2 (f / 440)) / 12), got = pitchOf (out, 0.6, rate); const double off = cents (got, note); if (std::abs (off) > 4) std::cout << "        the input itself reads " << pitchOf (in, 0.6, rate) << ", over ten periods " << 10 * pitchOf (out, 0.6, rate, note / 10.5, note / 9.5) << "\n        " << rate << " " << f << " -> " << got << " wanted " << note << "\n"; CHECK (std::abs (off) <= 4);
    }
    { // left alone it is the same voice, a fixed moment later; and dry waits as long
        const auto in = sing (1.0, [] (double t) { return 200 + 30 * t; }, R); int L = 0; const auto dry = run (in, { { kMix, 0 } }, R, &L); bool same = true; for (size_t i = 20000; i < 40000; ++i) same &= std::abs (dry[i] - in[i - (size_t) L]) < 1e-6f; CHECK (same && L == 1200);
        const auto out = run (in, { { 3, 0 } }, R); double x = 0, e = 0, g = 0; for (size_t i = 20000; i < 40000; ++i) { const double a = out[i], b = in[i - (size_t) L]; x += a * b; e += a * a; g += b * b; } std::cout << "        untouched likeness " << x / std::sqrt (e * g) << "\n"; CHECK (x / std::sqrt (e * g) > 0.97 && std::abs (std::sqrt (e / g) - 1) < 0.1);
    }
    { // a scale: C# between C and D is not in C major; hard goes straight there, slow takes its time, and wobble is ironed out
        const auto in = sing (1.4, [] (double t) { return t < 0.7 ? 262.5 : 275.0; }, R); const auto out = run (in, { { 1, 0.15f }, { 2, hard } }, R); CHECK (std::abs (cents (pitchOf (out, 0.4, R), 261.63)) < 4); CHECK (std::abs (cents (pitchOf (out, 1.1, R), 261.63)) < 6 || std::abs (cents (pitchOf (out, 1.1, R), 293.66)) < 6);
        const auto wob = sing (1.4, [] (double t) { return 220 * std::pow (2.0, 0.4 * std::sin (6.283 * 5.5 * t) / 12); }, R); double most = 0, was = 0; const auto flat = run (wob, { { 2, hard } }, R), slow = run (wob, { { 2, 1 } }, R); for (double t = 0.4; t < 1.2; t += 0.03) { most = std::max (most, std::abs (cents (pitchOf (flat, t, R), 220))); was = std::max (was, std::abs (cents (pitchOf (slow, t, R), 220))); } std::cout << "        a wobble of 40 cents: hard leaves " << most << ", slow leaves " << was << "\n"; CHECK (most < 12 && was > 25);
    }
    { // up five semitones the vowel stays put: the strongest region is still near 700 Hz
        const auto in = sing (1.0, [] (double) { return 110.0; }, R); auto peak = [&] (const Buf& b) { double best = 0, at = 0; for (double f = 400; f < 1000; f += 10) { double e = 0; for (int h = -4; h <= 4; ++h) { double c = 0, q = 0; const double g = f + h * 12; for (int i = 0; i < 9600; ++i) { const double a = 6.283185 * g * i / R, w = 0.5 - 0.5 * std::cos (6.283185 * i / 9600); c += b[(size_t) (24000 + i)] * w * std::cos (a); q += b[(size_t) (24000 + i)] * w * std::sin (a); } e += c * c + q * q; } if (e > best) { best = e; at = f; } } return at; };
        const auto up = run (in, { { 2, hard }, { 4, 17.5f / 25 } }, R), big = run (in, { { 2, hard }, { 5, 0.1f } }, R); std::cout << "        vowel at " << peak (in) << ", five semitones up at " << peak (up) << ", bigger throat at " << peak (big) << "\n"; CHECK (std::abs (cents (pitchOf (up, 0.6, R), 146.83)) < 5); CHECK (std::abs (peak (up) - 700) < 110); CHECK (peak (big) < peak (in) - 70); CHECK (std::abs (cents (pitchOf (big, 0.6, R), 110)) < 5);
    }
    { // breath and silence pass through
        Buf n (48000); juce::Random r (3); for (size_t i = 0; i < n.size(); ++i) n[i] = i < 30000 ? r.nextFloat() * 0.4f - 0.2f : 0; const auto out = run (n, { { 2, hard } }, R); double a = 0, b = 0; for (size_t i = 10000; i < 25000; ++i) { a += n[i] * n[i]; b += out[i] * out[i]; } CHECK (std::abs (std::sqrt (b / a) - 1) < 0.2); float m = 0; for (size_t i = 40000; i < 48000; ++i) m = std::max (m, std::abs (out[i])); CHECK (m < 1e-6f);
        const auto t0 = std::chrono::steady_clock::now(); run (sing (10, [] (double) { return 150.0; }, R), {}, R); std::cout << "        ten seconds of voice took " << std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() << " s\n";
    }
    { // in a song: the other tracks wait for it; Stereo does what a track's own controls do, on two speakers and on six
        auto base = [&] { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->addTrack (0); s->addTrack (1); auto p = std::make_shared<Pattern> (16); auto smp = std::make_shared<SampleData>(); smp->audio.setSize (2, 48000); smp->rate = R; for (int i = 0; i < 48000; ++i) { smp->audio.setSample (0, i, 0.3f * std::sin ((float) i * 0.05f)); smp->audio.setSample (1, i, 0.3f * std::sin ((float) i * 0.031f)); } smp->buildPeaks(); auto in = std::make_shared<Instrument>(); in->sample = smp; s->instruments.push_back (in); p->tracks[(size_t) s->layout[0]].cell (0, 0) = { 60, 0 }; s->patterns = { p }; s->order = { 0 }; return s; };
        auto diff = [] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int from, int to) { float d = 0; for (int c = 0; c < std::min (a.getNumChannels(), b.getNumChannels()); ++c) for (int i = from; i < to; ++i) d = std::max (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; };
        auto plain = base(); const int t = plain->layout[0], u = plain->layout[1]; auto a = renderOffline (plain, R, false, 0, 40000); auto tuned = base(); tuned->tracks[(size_t) u].fx[0].push_back (makeFx (fxTune, tuned->newFx (fxTune))); auto b = renderOffline (tuned, R, false, 0, 40000); CHECK (a.getMagnitude (0, 40000) > 0.1f && diff (a, b, 0, 38000) < 1e-5f);
        for (int six = 0; six < 2; ++six) for (auto v : { std::array { 0.2f, 0.5f, 0.0f }, std::array { 0.5f, 0.0f, 0.0f }, std::array { 0.6f, 0.9f, 0.7f } })
        {
            auto own = base(), fx = base(); own->tracks[(size_t) t].params[pPan] = v[0]; own->tracks[(size_t) t].params[pWidth] = v[1]; own->tracks[(size_t) t].params[pSurround] = v[2]; auto x = makeFx (fxStereo, fx->newFx (fxStereo)); for (size_t k = 0; k < 3; ++k) x.v[k] = v[k]; fx->tracks[(size_t) t].fx[0].push_back (x);
            auto play = [&] (std::shared_ptr<Song> s) { auto e = std::make_unique<Engine>(); e->prepare (R, 256); e->setSong (s); e->play(); juce::AudioBuffer<float> all (six ? 6 : 2, 256 * 120); juce::MidiBuffer none; for (int k = 0; k < 120; ++k) { juce::AudioBuffer<float> o (all.getNumChannels(), 256), i2 (2, 256); o.clear(); i2.clear(); e->process (o, i2, none, {}); for (int c = 0; c < o.getNumChannels(); ++c) all.copyFrom (c, k * 256, o, c, 0, 256); } return all; };
            const auto p = play (own), q = play (fx); CHECK (p.getMagnitude (0, 256 * 120) > 0.05f && diff (p, q, 2000, 256 * 120) < 0.002f); if (six && v[2] > 0) CHECK (q.getMagnitude (4, 2000, 20000) > 0.05f);
        }
    }
}

static void testArp()
{
    std::printf ("Arp and repeat\n"); constexpr double R = 48000; const double step = R * 60 / 120 / 4; // a click whose height says which note it is: 0.1 for C, up by 0.01 a semitone, through a multisample
    auto clicks = std::make_shared<std::vector<Zone>>(); for (int n = 0; n < 128; ++n) { auto d = std::make_shared<SampleData>(); d->rate = R; d->audio.setSize (1, 9000); for (int i = 0; i < 9000; ++i) d->audio.setSample (0, i, 0.005f * (float) n); d->buildPeaks(); Zone z; z.lo = z.hi = z.root = n; z.sample = d; clicks->push_back (z); }
    auto song = [&] (KeyPlay k) { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; s->addTrack (0); auto in = std::make_shared<Instrument>(); in->zones = clicks; in->gain = 1; in->release = 0; in->keys = k; s->instruments.push_back (in); s->patterns = { std::make_shared<Pattern> (16) }; s->order = { 0 }; return s; };
    struct Heard { double at; int note; double len; }; float unit = 0;
    auto read = [&] (const juce::AudioBuffer<float>& b) { std::vector<Heard> h; const float* d = b.getReadPointer (0); const int n = b.getNumSamples(); int from = -1; float now = 0; for (int i = 0; i < n; ++i) { const float x = d[i]; const bool flat = i + 40 < n && std::abs (d[i + 40] - x) < 0.0004f && x > 0.02f; if (from < 0) { if (flat) { from = i; now = x; } } else if (std::abs (x - now) > 0.0015f) { h.push_back ({ from / step, (int) std::lround (now / unit), (i - from) / step }); from = -1; i += 30; } } return h; };
    auto text = [] (const std::vector<Heard>& h) { juce::String r; for (auto& x : h) r << x.note << "@" << juce::String (x.at, 1) << " "; return r.trim(); };
    auto grid = [&] (KeyPlay k, std::function<void (Pattern&, int)> fill, double steps = 15.5) { auto s = song (k); auto p = std::make_shared<Pattern> (16); fill (*p, s->layout[0]); s->patterns = { p }; return read (renderOffline (s, R, false, 0, (juce::int64) (step * steps))); };
    { auto s = song ({}); auto p = std::make_shared<Pattern> (16); p->tracks[(size_t) s->layout[0]].cell (0, 0) = { 100, 0, 127 }; s->patterns = { p }; auto b = renderOffline (s, R, false, 0, 3000); unit = b.getSample (0, 1500) / 100; CHECK (unit > 0.001f); }
    auto chord = [] (Pattern& p, int t) { p.tracks[(size_t) t].cell (0, 0) = { 60, 0, 127 }; p.tracks[(size_t) t].cell (0, 1) = { 67, 0, 127 }; p.tracks[(size_t) t].cell (0, 2) = { 64, 0, 127 }; p.tracks[(size_t) t].cell (6, 0) = { kOff }; p.tracks[(size_t) t].cell (6, 1) = { kOff }; p.tracks[(size_t) t].cell (6, 2) = { kOff }; };
    KeyPlay up; up.mode = keysArp; up.grid = true; up.gate = 0.5f; auto wide = [&] (std::shared_ptr<Song> s) { s->tracks[(size_t) s->layout[0]].cols = 3; return s; };
    auto gridChord = [&] (KeyPlay k) { auto s = wide (song (k)); auto p = std::make_shared<Pattern> (16); chord (*p, s->layout[0]); s->patterns = { p }; return read (renderOffline (s, R, false, 0, (juce::int64) (step * 12))); };
    auto h = gridChord (up); std::cout << "        up: " << text (h) << "\n"; CHECK (text (h) == "60@0.0 64@1.0 67@2.0 60@3.0 64@4.0 67@5.0"); CHECK (h.size() > 1 && std::abs (h[1].len - 0.5) < 0.05);
    up.order = arpDown; CHECK (text (gridChord (up)) == "67@0.0 64@1.0 60@2.0 67@3.0 64@4.0 60@5.0"); up.order = arpUpDown; CHECK (text (gridChord (up)) == "60@0.0 64@1.0 67@2.0 64@3.0 60@4.0 64@5.0"); up.order = arpPlayed; CHECK (text (gridChord (up)) == "60@0.0 67@1.0 64@2.0 60@3.0 67@4.0 64@5.0");
    up.order = arpUp; up.octaves = 2; up.steps = 0.5; std::cout << "        two octaves, half steps: " << text (gridChord (up)) << "\n"; CHECK (text (gridChord (up)).startsWith ("60@0.0 64@0.5 67@1.0 72@1.5 76@2.0 79@2.5 60@3.0")); up.octaves = 1; up.steps = 1;
    up.order = arpRandom; { const auto a = gridChord (up), b = gridChord (up); bool rep = false; for (size_t i = 1; i < a.size(); ++i) rep |= a[i].note == a[i - 1].note; CHECK (a.size() == 6 && text (a) == text (b) && ! rep); } up.order = arpUp;
    { // one note and a chord to go with it; its own length; a new note starts the figure again; the grid plays plainly when the arp is not for it, and never repeats
        up.chord = 3; auto one = [] (Pattern& p, int t) { p.tracks[(size_t) t].cell (0, 0) = { 60, 0, 127 }; p.tracks[(size_t) t].cell (4, 0) = { 65, -1, 127 }; p.tracks[(size_t) t].cell (7, 0) = { kOff }; }; CHECK (text (grid (up, one)) == "60@0.0 63@1.0 67@2.0 60@3.0 65@4.0 68@5.0 72@6.0");
        auto brief = [] (Pattern& p, int t) { auto& c = p.tracks[(size_t) t].cell (0, 0); c = { 60, 0, 127 }; c.step.len = 2.5f; }; CHECK (text (grid (up, brief)) == "60@0.0 63@1.0 67@2.0"); up.grid = false; CHECK (grid (up, one).size() == 2); up.grid = true; up.mode = keysRepeat; CHECK (grid (up, one).size() == 2); up.mode = keysArp; up.chord = 0;
    }
    // by hand, with the song stopped and playing
    auto hand = [&] (KeyPlay k, bool playing, std::vector<std::tuple<double, int, bool>> keys, double steps) { auto s = song (k); auto e = std::make_unique<Engine>(); e->prepare (R, 128); e->setSong (s); e->midiTrack = s->layout[0]; e->currentInst = 0; if (playing) e->play(); const int blocks = (int) (steps * step / 128); juce::AudioBuffer<float> all (1, blocks * 128); for (int b = 0; b < blocks; ++b) { juce::AudioBuffer<float> o (2, 128), i2 (2, 128); o.clear(); i2.clear(); juce::MidiBuffer m; for (auto& [at, note, on] : keys) if (const int x = (int) (at * step) - b * 128; x >= 0 && x < 128) m.addEvent (on ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 127) : juce::MidiMessage::noteOff (1, note), x); e->process (o, i2, m, {}); all.copyFrom (0, b * 128, o, 0, 0, 128); } return read (all); };
    KeyPlay rep; rep.mode = keysRepeat; rep.gate = 0.5f; auto r1 = hand (rep, false, { { 0.3, 60, true }, { 4.6, 60, false } }, 8); std::cout << "        repeat: " << text (r1) << "\n"; CHECK (text (r1) == "60@0.3 60@1.3 60@2.3 60@3.3 60@4.3");
    rep.free = true; rep.hz = 16; CHECK (hand (rep, false, { { 0, 60, true }, { 4, 60, false } }, 8).size() == 8); rep.free = false; // sixteen a second for half a second
    { auto x = hand (rep, true, { { 0.8, 60, true }, { 4.5, 60, false } }, 8); std::cout << "        repeat while playing: " << text (x) << "\n"; CHECK (text (x) == "60@0.8 60@2.0 60@3.0 60@4.0"); x = hand (rep, true, { { 0.3, 60, true }, { 2.5, 60, false } }, 6); CHECK (text (x) == "60@0.3 60@1.0 60@2.0"); }
    { KeyPlay a = up; auto x = hand (a, false, { { 0, 60, true }, { 0.1, 64, true }, { 0.2, 67, true }, { 3.5, 64, false }, { 6.4, 60, false }, { 6.4, 67, false } }, 10); std::cout << "        arp by hand: " << text (x) << "\n"; CHECK (text (x).startsWith ("60@0.0 64@1.0 67@2.0 60@3.0") && x.size() == 7); a.latch = true; x = hand (a, false, { { 0, 60, true }, { 0.1, 64, true }, { 0.5, 60, false }, { 0.5, 64, false }, { 4.5, 72, true }, { 4.6, 72, false } }, 8); std::cout << "        latched: " << text (x) << "\n"; CHECK (text (x) == "60@0.0 64@1.0 60@2.0 64@3.0 60@4.0 72@4.5 72@5.5 72@6.5" || text (x) == "60@0.0 64@1.0 60@2.0 64@3.0 60@4.0 72@4.5 72@5.5 72@6.5 72@7.5"); }
    { // a drum rack repeats its pads; the song remembers; Stop ends it
        auto s = song ({}); auto k = std::make_shared<Rack>(); auto d = std::make_shared<SampleData>(); d->rate = R; d->audio.setSize (1, 1500); for (int i = 0; i < 1500; ++i) d->audio.setSample (0, i, 0.5f); d->buildPeaks(); k->pads[0].sample = d; auto in = std::make_shared<Instrument>(); in->rack = k; in->keys = rep; s->instruments = { in }; auto e = std::make_unique<Engine>(); e->prepare (R, 128); e->setSong (s); e->midiTrack = s->layout[0]; e->currentInst = 0; int hits = 0; float was = 0; auto run = [&] (int blocks, juce::MidiMessage* m) { for (int b = 0; b < blocks; ++b) { juce::AudioBuffer<float> o (2, 128), i2 (2, 128); o.clear(); i2.clear(); juce::MidiBuffer q; if (b == 0 && m) q.addEvent (*m, 0); e->process (o, i2, q, {}); for (int i = 0; i < 128; ++i) { const float x = o.getSample (0, i); if (x > 0.1f && was <= 0.1f) ++hits; was = x; } } }; auto on = juce::MidiMessage::noteOn (1, k->notes[0], (juce::uint8) 127), off = juce::MidiMessage::noteOff (1, k->notes[0]); run ((int) (step * 4.5 / 128), &on); CHECK (hits == 5); hits = 0; run (300, &off); CHECK (hits == 0); run (200, &on); hits = 0; e->play(); e->stop(); run (4, nullptr); hits = 0; run (300, nullptr); CHECK (hits == 0);
        juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); CHECK (z && z->instruments[0]->keys == rep);
    }
}

static void testScore()
{
    std::cout << "Sheet music\n"; auto s = scoreSong(); const auto o = makeScore (*s); constexpr int Q = Score::kQ; std::cout << "        " << o.parts.size() << " parts, " << o.bars.size() << " measures, key " << o.key << (o.minor ? " minor" : " major") << "\n"; CHECK (o.parts.size() == 5 && o.bars.size() == 10 && o.key == 1 && o.minor && o.bars[0].mark == "A" && o.bars[4].mark == "B" && o.bars[6].mark == "A" && o.bars[5].num == 7 && o.bars[5].den == 8 && o.bars[4].len == o.bars[5].len);
    bool full = true, tied = true, played = true; for (auto& p : o.parts) for (auto& st : p.staves) for (int v = 0; v < 2; ++v) { for (size_t b = 0; b < o.bars.size(); ++b) { int at = 0; for (auto& e : st.bars[b][(size_t) v]) { full &= e.at == at && e.len > 0; at += e.len; if (! e.whole) { const int base = (4 * Q >> e.type) * (e.dots ? 3 : 2) / 2; full &= std::abs (base * e.tupM / e.tupN - e.len) <= 1; } } full &= st.bars[b][(size_t) v].empty() || at == o.bars[b].len; } } CHECK (full); // every voice fills its measures, and each note's shape is its length
    for (auto& p : o.parts) if (! p.strings.empty()) for (auto& b : p.staves[0].bars) for (auto& v : b) for (auto& e : v) for (auto& n : e.notes) { played &= n.string >= 1 && n.fret >= 0 && n.fret <= 24 && p.strings[p.strings.size() - (size_t) n.string] + n.fret == n.midi; } CHECK (played); juce::ignoreUnused (tied);
    auto one = [&] (std::function<void (Song&, Pattern&)> f) { auto q = std::make_shared<Song> (*s); auto p = std::make_shared<Pattern> (16); f (*q, *p); q->patterns = { p }; q->order = { 0 }; q->layout = { 2 }; q->tracks[2].part.as = partTreble; juce::String r; const auto made = makeScore (*q); for (auto& e : made.parts[0].staves[0].bars[0][0]) { static const char* t[] = { "1", "2", "4", "8", "16", "32" }; r << (e.notes.empty() ? "r" : "") << t[e.type] << juce::String::repeatedString (".", e.dots) << (e.tupN > 1 ? "t" : "") << (! e.notes.empty() && e.notes[0].tieOut ? "~" : "") << " "; } return r.trim(); };
    auto at = [] (Pattern& p, int l, int note, int delay = 0) { p.tracks[2].cell (l, 0) = { note, -1, 100, delay }; };
    const auto a = one ([&] (Song&, Pattern& p) { at (p, 0, 60); at (p, 6, 62); at (p, 8, 64); }), b = one ([&] (Song&, Pattern& p) { at (p, 0, 60); at (p, 2, 62); at (p, 6, 64); at (p, 8, 65); }), c = one ([&] (Song&, Pattern& p) { at (p, 0, 60, 6); at (p, 1, 62, 80); at (p, 2, 64, 175); at (p, 4, 60); at (p, 8, kOff); }), d = one ([&] (Song& q, Pattern& p) { q.sheet.swing = true; for (int k = 0; k < 4; ++k) { at (p, k * 4, 60); at (p, k * 4 + 2, 62, 171); } }), f = one ([&] (Song& q, Pattern& p) { q.sheet.beats = 6; q.sheet.unit = 8; at (p, 0, 60); });
    std::cout << "        " << a << " | " << b << " | " << c << " | " << d << " | " << f << "\n"; CHECK (a == "4. 8 2" && b == "8 4 8 2" && c == "8t 8t 8t 4 r2" && d == "8 8 8 8 8 8 8 8" && f == "2.~");
    CHECK (readTuning ("D2 A2 D3 G3 B3 E4") == tunings (false)[1].notes && readTuning ("H2").empty() && readTuning ("Eb2 Ab2 C#3").size() == 3);
    const auto x = toMusicXml (o); auto doc = juce::parseXML (x.fromFirstOccurrenceOf (".dtd\">", false, false)); CHECK (doc != nullptr && doc->hasTagName ("score-partwise")); s->sheet.key = -3; s->tracks[0].part = { partGuitar, 4, "D2 A2 D3" }; juce::MemoryOutputStream m; saveSong (*s, m); juce::MemoryInputStream in (m.getData(), m.getDataSize(), false); auto t = loadSong (in); CHECK (t->sheet.title == "Test & Trial" && t->sheet.key == -3 && t->tracks[0].part.as == partGuitar && t->tracks[0].part.tuning == 4 && t->tracks[0].part.strings == "D2 A2 D3");
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("tl-midi"); dir.deleteRecursively(); CHECK (exportMidi (*s, dir, midiTogether) == 1 && exportMidi (*s, dir, midiPerTrack, { 0, 1 }) == 2); juce::MidiFile mf; if (auto is = dir.getChildFile ("Test & Trial.mid").createInputStream()) mf.readFrom (*is); CHECK (mf.getNumTracks() == 8); dir.deleteRecursively();
}
static void testPads()
{
    { auto f = makeFx (fxEq10, 1); auto db = [&] (double hz) { return eq10Db (f.v.data(), hz, 48000); }; bool ok = eqKind (f.v.data(), 0) == eqLowShelf && eqKind (f.v.data(), 9) == eqHighShelf; for (int b = 0; b < kEqBands; ++b) for (int k = 0; k < kEqKinds; ++k) { auto g = f; for (int q = 0; q < kEqBands; ++q) setEqKind (g.v.data(), q, (q * 5 + 1) % kEqKinds); setEqKind (g.v.data(), b, k); for (int q = 0; q < kEqBands; ++q) ok &= eqKind (g.v.data(), q) == (q == b ? k : (q * 5 + 1) % kEqKinds); } CHECK (ok);
      setEqKind (f.v.data(), 5, eqNotch); const double c = eqHz (f.v[eqFreq + 5]); const double n = db (c), side = db (c * 4); setEqKind (f.v.data(), 5, eqLowCut); const double cut = db (c / 4), above = db (c * 4); setEqKind (f.v.data(), 5, eqHighShelf); f.v[eqGain + 5] = 0.75f; const double lo = db (c / 8), hi = db (c * 8); std::cout << "10-band EQ: notch " << n << ", beside it " << side << ", low cut " << cut << " and " << above << ", shelf " << lo << " to " << hi << "\n"; CHECK (n < -40 && side > -1 && cut < -20 && above > -1 && std::abs (lo) < 0.5 && std::abs (hi - 9) < 0.5); }
    std::cout << "Pads: the controller's map, and layers\n"; const double sr = 48000; auto flat = [] (float v) { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, 2000); for (int i = 0; i < 2000; ++i) d->audio.setSample (0, i, v); d->buildPeaks(); return d; };
    auto rk = std::make_shared<Rack>(); rk->pads[0].sample = flat (0.1f); rk->pads[1].sample = flat (0.2f); rk->pads[17].sample = flat (0.4f); auto song = [&] { auto s = base (impulse()); auto i = std::make_shared<Instrument>(); i->rack = std::make_shared<Rack> (*rk); s->instruments = { i }; return s; };
    auto hit = [&] (Rig& r, int ch, int note, int vel = 127) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) vel), 5); r.e.mapPads (m, 0, 3, true); r.out.clear(); juce::AudioBuffer<float> o (2, 1024), in (0, 1024); o.clear(); r.e.process (o, in, m, {}); const float l = o.getSample (0, 700); juce::MidiBuffer none; for (int k = 0; k < 4; ++k) r.e.process (o, in, none, {}); return l; };
    Rig r; r.e.prepare (sr, 1024); r.e.setSong (song()); { juce::AudioBuffer<float> o (2, 1024), in (0, 1024); juce::MidiBuffer none; r.e.process (o, in, none, {}); } for (int i = 0; i < 64; ++i) r.e.padMap[(size_t) (60 + i)] = i; r.e.padMap[(size_t) (2 * 128 + 60)] = 17; // an MPD that starts at C4, and a pad that sends the same note on channel 3
    const float a = hit (r, 1, 60), b = hit (r, 1, 61), c = hit (r, 3, 60), d = hit (r, 2, 36); std::cout << "        " << a << " " << b << " " << c << " " << d << "\n"; CHECK (std::abs (b / a - 2) < 0.02f && std::abs (c / a - 4) < 0.02f && std::abs (d - a) < 0.001f && r.e.rawHit == 128 + 36 && r.e.rawFrom == 3 && r.e.rawCount == 4); // unmatched keys still play by their own note
    rk->pads[0].more = { { flat (0.3f), "two" }, { flat (0.5f), "three" } }; auto level = [&] (int how, int vel) { rk->pads[0].layering = how; r.e.setSong (song()); return hit (r, 1, 60, vel) / a; };
    const float all = level (0, 127), soft = level (1, 20) / std::pow (20 / 127.0f, 1.5f), hard = level (1, 127); rk->pads[0].layering = 2; r.e.setSong (song()); const float t1 = hit (r, 1, 60) / a, t2 = hit (r, 1, 60) / a, t3 = hit (r, 1, 60) / a, t4 = hit (r, 1, 60) / a; std::cout << "        layers: all " << all << ", soft " << soft << ", hard " << hard << ", in turn " << t1 << " " << t2 << " " << t3 << " " << t4 << "\n"; auto near = [] (float x, float y) { return std::abs (x - y) < 0.05f; }; CHECK (near (all, 9) && near (soft, 1) && near (hard, 5) && near (t1, 1) && near (t2, 3) && near (t3, 5) && near (t4, 1));
    auto s = song(); juce::MemoryOutputStream o; saveSong (*s, o); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); auto t = loadSong (in); const auto& q = t->instruments[0]->rack->pads[0]; CHECK (q.more.size() == 2 && q.layering == 2 && q.more[1].name == "three" && q.more[1].sample->length() == 2000);
    { auto one = [&] (int ch, int note, bool pads, bool mapped) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) 100), 5); r.e.mapPads (m, 0, 3, mapped, pads); return (*m.begin()).getMessage().getNoteNumber(); }; r.e.keysInst = 0; r.e.keysRack = 0; r.e.keysBase = 48; const int a1 = one (1, 60, true, true), a5 = one (1, 64, true, true), plain = one (5, 38, true, false), piano = one (5, 38, false, false); r.e.keysInst = -1; CHECK (a1 == 48 && a5 == 52 && plain == 50 && piano == 38); } // Keys: pads play semitones, matched or as they come; a piano stays a piano
    { // a pad's own effects: that pad alone goes through them, wherever it is sent, and a synth on a pad does too
        auto g = std::make_shared<Song> (*song()); auto k = std::make_shared<Rack> (*g->instruments[0]->rack); k->pads[0].more.clear(); k->pads[1] = k->pads[0]; auto ni = std::make_shared<Instrument> (*g->instruments[0]); ni->rack = k; g->instruments[0] = ni; Rig q; q.e.prepare (sr, 1024); q.e.setSong (g); { juce::AudioBuffer<float> o2 (2, 1024), in2 (0, 1024); juce::MidiBuffer none; q.e.process (o2, in2, none, {}); } for (int i = 0; i < 64; ++i) q.e.padMap[(size_t) (60 + i)] = i;
        const float plain0 = hit (q, 1, 60), plain1 = hit (q, 1, 61); auto w = std::make_shared<Song> (*g); auto fx = makeFx (fxDrive, w->newFx (fxDrive)); fx.v[3] = 0; fx.v[0] = 0; w->chain (0, padChain (0, 0)).push_back (fx); q.e.setSong (w); { juce::AudioBuffer<float> o2 (2, 1024), in2 (0, 1024); juce::MidiBuffer none; q.e.process (o2, in2, none, {}); } hit (q, 1, 60); const float with0 = hit (q, 1, 60), with1 = hit (q, 1, 61); std::cout << "        a pad's own effect: " << plain0 << " to " << with0 << ", its neighbour " << plain1 << " to " << with1 << "\n"; CHECK (plain0 > 0.01f && with0 < plain0 * 0.7f && std::abs (with1 - plain1) < plain1 * 0.02f);
        juce::MemoryOutputStream o3; saveSong (*w, o3); juce::MemoryInputStream i3 (o3.getData(), o3.getDataSize(), false); CHECK (loadSong (i3)->chain (0, padChain (0, 0)).size() == 1);
    }
    CHECK (sliceOf (36, 8) == 0 && sliceOf (60, 8) == 0 && sliceOf (67, 8) == 7 && sliceOf (68, 8) == 0 && sliceOf (24, 8) == 0 && sliceOf (60, 16) == 0 && sliceOf (48, 16) == 12 && sliceOf (51, 16) == 15 && sliceOf (36 + 40, 48) == 40); // slices under the keys in any octave
    const auto defs = findDefs ("// SynthDef(\\no, {})\n(\nSynthDef(\\one, { |freq = 440| Out.ar(0, SinOsc.ar(freq) * \")\".size) }).add;\n)\nx = SynthDef.new(\"two\", { /* ( */ Saw.ar($)) }).store; Synth(\\one); MySynthDef(\\three, 1)"); CHECK (defs.size() == 2 && defs[0].name == "one" && defs[0].code.endsWith (".size) })") && defs[1].name == "two" && defs[1].code.startsWith ("SynthDef.new(") && defs[1].code.endsWith ("})"));
    const auto& lib = synthLibrary()[(size_t) librarySynth ("superSaw")]; LibSynth x; CHECK (describeDef (lib.def, x) && x.freq == lib.freq && x.amp == lib.amp && x.gate == lib.gate && x.params.size() >= lib.params.size() && ! describeDef (juce::MemoryBlock ("SCgfnonsense!", 13), x));
    const int k = addUserSynth ("mine", lib.def, "a.scd"), k2 = addUserSynth ("mine", lib.def, "a.scd"), k3 = addUserSynth ("mine", synthLibrary()[(size_t) librarySynth ("kick808")].def, "a.scd"); CHECK (k > 0 && k == k2 && k3 != k && synthLibrary()[(size_t) k].hidden && librarySynth ("mine") == k3 && synthLibrary()[(size_t) k].server != synthLibrary()[(size_t) k3].server);
    auto u = base (impulse()); u->instruments = { makeLibrary (k) }; auto pt = std::make_shared<Pattern> (16); pt->tracks[0].cell (0, 0) = { 57, 0, 127, 0 }; u->patterns[0] = pt; juce::MemoryOutputStream uo; saveSong (*u, uo); juce::MemoryInputStream ui (uo.getData(), uo.getDataSize(), false); auto ul = loadSong (ui); CHECK (ul->instruments[0]->lib && ul->instruments[0]->lib->index == k); const float heard = renderOffline (ul, sr, false, 0, 48000).getMagnitude (0, 48000); std::cout << "        your own synth, from a saved song: " << heard << "\n"; CHECK (heard > 0.02f);
}
struct FakeBox : PluginBox // an instrument that holds a level while a key is down, or an effect that doubles and answers late
{
    int late = 0; bool inst = false; int down = 0, vel = 0; float knob = 0; std::vector<std::array<int, 4>> q; std::vector<float> line; size_t at = 0; double beat = -1;
    void midi (int o, int s, int a, int b) override { q.push_back ({ o, s, a, b }); } void set (int, float v) override { knob = v; } int latency() const override { return late; }
    void run (float* l, float* r, double, double b, bool) override
    {
        beat = b; if (inst) { for (int i = 0; i < kBlock; ++i) { for (auto& m : q) if (m[0] == i) { if (m[1] == 0x90) { ++down; vel = m[3]; } else if (m[1] == 0x80) --down; } l[i] = r[i] = down > 0 ? (float) vel / 127 * (1 - knob) : 0; } q.clear(); return; }
        if (line.empty()) line.assign ((size_t) std::max (1, late), 0.0f); for (int i = 0; i < kBlock; ++i) { float x = l[i]; if (late > 0) { std::swap (x, line[at]); if (++at >= line.size()) at = 0; } l[i] = r[i] = 2 * x; }
    }
};
struct FakeShelf : PluginShelf { std::map<int, std::shared_ptr<FakeBox>> all; std::shared_ptr<PluginBox> box (int id) override { auto i = all.find (id); return i == all.end() ? nullptr : i->second; } };
static void testPlugins()
{
    std::cout << "Plug-ins\n"; const double sr = 48000; FakeShelf shelf; auto ref = std::make_shared<PluginRef>(); ref->name = "Fake"; ref->knobs = { { "a", "Alpha" } };
    auto s = base (impulse()); { auto i = std::make_shared<Instrument>(); i->name = "Fake"; i->plugin = ref; i->plugId = 90; s->instruments.push_back (i); } shelf.all[90] = std::make_shared<FakeBox>(); shelf.all[90]->inst = true; auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 60, 1, 127, 0 }; p->tracks[0].cell (2, 0) = { kOff, -1, -1, 0 }; p->tracks[0].cell (4, 0) = { 62, 1, 64, 0 }; p->tracks[0].cell (4, 1) = { 65, 1, 64, 0 }; p->tracks[1].cell (4, 0) = { 60, 0, -1, 0 }; p->tracks[0].curves[synKey (1, 0, 0)] = { { 0, 0 }, { 8, 0 }, { 9, 0.5f }, { 16, 0.5f } }; s->tracks[0].cols = 2; s->layout = { 0, 1 }; s->patterns[0] = p; s->nextFx = 100;
    { Rig r; r.e.setShelf (&shelf); r.e.prepare (sr, 256); r.e.setSong (s); r.e.play(); r.run (72000, 256); auto& o = r.out; int on = 0, off = 0; while (on < 60000 && std::abs (o.getSample (0, on)) < 0.1f) ++on; off = on; while (off < 60000 && std::abs (o.getSample (0, off)) > 0.1f) ++off; std::cout << "        note " << on << " to " << off << ", level " << o.getSample (0, 3000) << ", with the knob up " << o.getSample (0, 60000) << "\n"; CHECK (on == 64 && off == 12064 && std::abs (o.getSample (0, 60000) - o.getSample (0, 30000) * 0.5f) < 0.01f && std::abs (shelf.all[90]->beat - 72000 / 24000.0) < 0.02); }
    { // a pad that plays an instrument of the song
        auto q = std::make_shared<Song> (*s); auto k = std::make_shared<Rack>(); auto& pd = k->pads[0]; pd.via = 1; pd.plays = padSynth; pd.pitch = 3; auto i = std::make_shared<Instrument>(); i->rack = k; q->instruments[0] = i; auto pt = std::make_shared<Pattern> (16); pt->tracks[0].cell (2, 0) = { 36, 0, 127, 0 }; q->patterns[0] = pt; shelf.all[90] = std::make_shared<FakeBox>(); shelf.all[90]->inst = true;
        Rig r; r.e.setShelf (&shelf); r.e.prepare (sr, 256); r.e.setSong (q); r.e.play(); r.run (60000, 256); int on = 0; while (on < 59000 && r.out.getSample (0, on) < 0.1f) ++on; int off = on; while (off < 59000 && r.out.getSample (0, off) > 0.1f) ++off; std::cout << "        a pad through it: " << on << " to " << off << "\n"; CHECK (on > 11900 && on < 12200 && off - on > 11000 && off - on < 13000 && shelf.all[90]->down == 0);
        juce::MemoryOutputStream o; saveSong (*q, o); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); CHECK (loadSong (in)->instruments[0]->rack->pads[0].via == 1); shelf.all[90] = std::make_shared<FakeBox>(); shelf.all[90]->inst = true;
    }
    auto dry = std::make_shared<Song> (*s); for (int late : { 0, 100, 1000 })
    {
        auto q = std::make_shared<Song> (*s); auto fx = makeFx (fxPlugin, 50); fx.plugin = ref; q->tracks[1].fx[0] = { fx }; shelf.all[50] = std::make_shared<FakeBox>(); shelf.all[50]->late = late; q->tracks[0].params[pVolume] = 0.8f;
        auto hit = [&] (std::shared_ptr<Song> g, int solo) { shelf.all[90]->q.clear(); shelf.all[90]->down = 0; g = std::make_shared<Song> (*g); g->tracks[(size_t) (1 - solo)].mute = true; Rig r; r.e.setShelf (&shelf); r.e.prepare (sr, 256); r.e.setSong (g); r.e.play(); r.run (48000, 256); int i = 20000; while (i < 47000 && std::abs (r.out.getSample (0, i)) < 0.05f) ++i; return std::make_pair (i, r.out.getSample (0, i)); };
        const auto a = hit (q, 1), b = hit (q, 0), c = hit (dry, 1); fx.v[kMix] = 0.5f; auto h = std::make_shared<Song> (*q); h->tracks[1].fx[0] = { fx }; const auto m = hit (h, 1); std::cout << "        plug-in " << late << " samples late: hit " << a.first << " x" << a.second / c.second << ", the other track " << b.first << ", half mixed x" << m.second / c.second << "\n";
        CHECK (a.first == c.first + 64 + late && std::abs (a.second / c.second - 2) < 0.01f && std::abs (b.first - (24064 + 64 + late)) <= 1 && m.first == a.first && std::abs (m.second / c.second - 1.5f) < 0.02f);
        shelf.all[50] = std::make_shared<FakeBox>(); shelf.all[50]->late = late; shelf.all[90]->q.clear(); shelf.all[90]->down = 0; struct Own : PluginShelf { FakeShelf& f; explicit Own (FakeShelf& x) : f (x) {} std::shared_ptr<PluginBox> box (int id) override { return f.box (id); } }; offlineShelf() = [&] (const Song&, double) { return std::make_shared<Own> (shelf); }; auto z = std::make_shared<Song> (*q); z->tracks[0].mute = true; auto e = renderOffline (z, sr, false, 0, 48000); offlineShelf() = nullptr; int i = 0; while (i < 47000 && std::abs (e.getSample (0, i)) < 0.05f) ++i; CHECK (e.getNumSamples() == 48000 && std::abs (i - 24000) <= 1);
        shelf.all[90]->q.clear(); shelf.all[90]->down = 0;
    }
}
// --demo n file.wav seconds: plays a demo with its code running, as the program would, and says how loud each part of the song is.
static void demoMix (int k)
{
    auto s = demoSong (k); for (int t : s->layout) { auto q = std::make_shared<Song> (*s); for (int x : q->layout) q->tracks[(size_t) x].mute = x != t; std::cout << s->tracks[(size_t) t].name << ":"; const int fr = 48000 * 48; auto b = renderOffline (q, 48000, true, 0, fr); for (int i = 0; i < 8; ++i) std::cout << "  " << juce::roundToInt (juce::Decibels::gainToDecibels (b.getRMSLevel (0, i * fr / 8, fr / 8))) << " (" << juce::String (b.getMagnitude (i * fr / 8, fr / 8), 2) << ")"; std::cout << "\n"; }
}
static int playDemo (int k, const juce::File& to, double seconds, bool withCode)
{
    auto s = demoSong (k); auto own = std::make_unique<Engine>(); auto& e = *own; const double sr = 48000; e.prepare (sr, 256); e.setSong (s); e.songMode = true; CodeBridge b (e); juce::MidiBuffer none; const long total = (long) (seconds * sr); juce::AudioBuffer<float> all (2, (int) total); all.clear();
    auto t = std::chrono::steady_clock::now(); long done = 0; auto step = [&] (juce::AudioBuffer<float>& o) { juce::AudioBuffer<float> in (2, 256); in.clear(); e.process (o, in, none, {}); done += 256; if (withCode) { b.poll(); std::this_thread::sleep_until (t + std::chrono::duration_cast<std::chrono::steady_clock::duration> (std::chrono::duration<double> ((double) done / sr))); } };
    if (withCode) { b.start (sr); juce::AudioBuffer<float> o (2, 256); while (done < 60 * sr && b.state != CodeBridge::ready) step (o); if (b.state != CodeBridge::ready) { std::cout << "no SuperCollider\n"; return 1; } b.log.clear(); b.sendSamples (*s); for (int c : s->layout) for (int r = 0; r < kClips; ++r) if (s->tracks[(size_t) c].code.text[(size_t) r].isNotEmpty()) b.makeReady (c, r, s->tracks[(size_t) c].code.text[(size_t) r]); for (int q = 0; q < 200; ++q) step (o); for (int c : s->layout) if (s->tracks[(size_t) c].code.runs (kFxRow)) b.run (c, kFxRow, s->tracks[(size_t) c].code.text[(size_t) kFxRow]); for (int q = 0; q < 100; ++q) step (o); }
    e.play(); std::array<double, kTracks> sent; sent.fill (-1.0e9); int cues = 0; for (long at = 0; at + 256 <= total; at += 256) { juce::AudioBuffer<float> o (all.getArrayOfWritePointers(), 2, (int) at, 256); if (withCode) { const auto now = e.whereNow(); for (auto& c : cuesAhead (*s, now, 0.45)) if (c.line > sent[(size_t) c.track] + 0.3) { sent[(size_t) c.track] = c.line; b.cue (now.epoch, c.track, c.clip, c.line / s->lpb); ++cues; } } step (o); }
    for (int i = 0; i < (int) seconds; i += 4) { const int n = std::min (4 * 48000, (int) total - i * 48000); std::cout << i << " s: " << juce::Decibels::gainToDecibels (all.getRMSLevel (0, i * 48000, n)) << " dB, peak " << all.getMagnitude (i * 48000, n) << "\n"; } writeWav (to, all, sr); if (withCode) std::cout << cues << " code steps\n" << b.log << "\n"; return b.log.contains ("ERROR");
}
#include "../Source/Patch.h"
#include "../Source/Manual.h"
#include "../Source/PdDoc.h"
#if JUCE_LINUX
#include <unistd.h>
#include <sys/wait.h>
#endif
juce::AudioProcessorEditor* tl::PatchPlug::createEditor() { return nullptr; } // its window is not in the tests
static void check (bool ok, const juce::String& what) { if (! ok) { ++failures; std::cout << "  FAIL  " << what << "\n"; } }
struct Beat : juce::AudioPlayHead { double bpm = 120, beat = 0; bool on = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (beat); i.setIsPlaying (on); return i; } };
struct Heard { float peak = 0, rms = 0, late = 0; double load = 0; bool bad = false; };
static Heard hear (tl::PatchPlug& p, double secs, double rate, int note = 48, juce::AudioBuffer<float>* keep = nullptr) // a note held for the first 60%, or a sawtooth and noise bursts for effects
{
    Beat b; p.setPlayHead (&b); Heard h; juce::Random r (5); juce::AudioBuffer<float> x (2, 64); double e = 0; int n = 0; float ph = 0; const auto t0 = juce::Time::getHighResolutionTicks(); const int total = (int) (secs * rate / 64); const bool ins = p.getPluginDescription().isInstrument; if (keep) keep->setSize (2, total * 64);
    for (int k = 0; k < total; ++k)
    {
        juce::MidiBuffer m; if (ins && k == 2) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0); if (ins && k == (int) (total * 0.6)) m.addEvent (juce::MidiMessage::noteOff (1, note), 0);
        for (int i = 0; i < 64; ++i) { float v = 0; if (! ins && k < total * 0.6) { ph += 110.0f / (float) rate; ph -= std::floor (ph); const double s = std::fmod ((k * 64 + i) / rate, 0.5); v = (ph * 2 - 1) * 0.3f + (s < 0.05 ? (r.nextFloat() - 0.5f) * 0.6f : 0.0f); } x.setSample (0, i, v); x.setSample (1, i, v * 0.9f); }
        b.beat = k * 64 / rate * b.bpm / 60; p.processBlock (x, m); for (int c = 0; c < 2; ++c) for (int i = 0; i < 64; ++i) { const float v = x.getSample (c, i); h.bad |= ! std::isfinite (v); h.peak = std::max (h.peak, std::abs (v)); e += v * v; ++n; if (k > total * 0.97) h.late = std::max (h.late, std::abs (v)); } if (keep) for (int c = 0; c < 2; ++c) keep->copyFrom (c, k * 64, x, c, 0, 64);
    }
    h.load = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0) / secs; h.rms = (float) std::sqrt (e / std::max (1, n)); p.setPlayHead (nullptr); return h;
}
// The library's synths written as code must sound like the ones in the library. Random ones are compared by level alone.
static int compareLibrary (bool list)
{
    int off = 0, n = 0; const double sr = 48000; const auto& lib = synthLibrary(); const auto ex = tl::patchLanguage ("sc")->examples(); auto host = LibraryHost::create (sr);
    for (int k = 0; k < (int) lib.size(); ++k)
    {
        const auto& s = lib[(size_t) k]; if (s.user) continue; const tl::PatchExample* e = nullptr; for (auto& x : ex) if ((x.name == s.label || x.name == s.label + " 2") && x.instrument && x.about.contains (s.source)) e = &x; if (e == nullptr) { ++off; std::cout << "no code for " << s.label << "\n"; continue; } ++n;
        host->ensure (k); host->waitUntilReady (5000); std::vector<float> v; for (auto& p : s.params) v.push_back (p.reset); double a = 0, b = 0; host->on (0, 0, 9000 + k, k, 60, 0.62f, 0, v.data(), (int) v.size()); std::vector<std::vector<float>> bus ((size_t) (kTracks + kPadBuses) * 2, std::vector<float> (64)); std::vector<float*> out; for (auto& x : bus) out.push_back (x.data());
        for (int i = 0; i < 750; ++i) { host->run (out.data()); for (int c = 0; c < 2; ++c) for (float x : bus[(size_t) c]) a += x * x; } host->kill (0, 9000 + k); host->run (out.data());
        juce::String err; auto p = tl::PatchPlug::create (tl::PatchPlug::describe (*tl::patchLanguage ("sc"), e->name, e->name, true), sr, err); juce::AudioBuffer<float> x (2, 64); juce::MidiBuffer m; for (int i = 0; i < 750; ++i) { x.clear(); m.clear(); if (i == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0); p->processBlock (x, m); for (int c = 0; c < 2; ++c) for (int j = 0; j < 64; ++j) b += x.getSample (c, j) * x.getSample (c, j); }
        const double d = 10 * std::log10 ((b + 1e-9) / (a + 1e-9)); const bool bad = std::abs (d) > 2 || p->problem().isNotEmpty(); off += bad; if (bad || list) std::cout << (bad ? "OFF  " : "     ") << s.source << "  " << s.label << "  library " << juce::String (std::sqrt (a / 96000), 4) << "  code " << juce::String (std::sqrt (b / 96000), 4) << "  " << juce::String (d, 1) << " dB  " << p->problem() << "\n";
    }
    std::cout << n << " compared, " << off << " off\n"; return off;
}
static void testPatches (bool list)
{
    {
        const auto& pd = *tl::patchLanguage ("pd"); juce::String err; const auto dir = juce::File::createTempFile (""); dir.createDirectory();
        dir.getChildFile ("mine.pd").replaceWithText ("#N canvas 0 0 400 300 12;\n#X obj 20 20 voice-mine;\n#X obj 20 60 dac~;\n#X obj 200 20 hsl 128 15 100 900 0 0 empty pitch Pitch -2 -8 0 10 #fff #000 #000 0 1;\n#X connect 0 0 1 0;\n#X connect 0 0 1 1;\n");
        dir.getChildFile ("voice-mine.pd").replaceWithText ("#N canvas 0 0 400 300 12;\n#X obj 20 20 r pitch;\n#X obj 20 60 osc~;\n#X obj 20 90 *~ 0.3;\n#X obj 20 120 outlet~;\n#X obj 120 20 tl-knob level 0 1 0.3;\n#X connect 0 0 1 0;\n#X connect 1 0 2 0;\n#X connect 2 0 3 0;\n#X connect 4 0 2 1;\n");
        const auto f = dir.getChildFile ("mine.pd"); auto p = tl::PatchPlug::create (tl::PatchPlug::describe (pd, "mine", f.getFullPathName(), true), 48000, err); check (p->problem().isEmpty(), "a patch with another beside it opens " + p->problem()); check (p->knobCount() == 2 && p->knob (0).id == "pitch" && p->knob (0).lo == 100 && p->knob (0).hi == 900, "a slider with a receive name is a knob"); check (hear (*p, 0.5, 48000).peak > 0.2f, "it plays");
        p->setKnob (1, 0.5f); juce::MemoryBlock m; p->getStateInformation (m); dir.getChildFile ("voice-mine.pd").replaceWithText (dir.getChildFile ("voice-mine.pd").loadFileAsString().replace ("level 0 1 0.3", "loud 0 1 0.9")); juce::Thread::sleep (20); dir.getChildFile ("voice-mine.pd").setLastModificationTime (juce::Time::getCurrentTime() + juce::RelativeTime::seconds (5)); check (p->checkFile() && p->knob (1).id == "tl-loud" && p->knobsChanged, "saving the other file reloads the patch and its knobs"); check (! p->checkFile(), "and only once");
        dir.deleteRecursively(); auto q = tl::PatchPlug::create (tl::PatchPlug::describe (pd, "mine", f.getFullPathName(), true), 48000, err); q->setStateInformation (m.getData(), (int) m.getSize()); check (q->problem().isEmpty() && q->knobCount() == 2 && std::abs (q->knobValue (1) - 0.5f) < 0.01f && hear (*q, 0.5, 48000).peak > 0.4f, "the song holds all of it, without the files");
        q->load ("#N canvas 0 0 400 300 12;\n#X obj 20 20 nothing-like-this~ 4;\n#X obj 20 60 osc~ 440;\n#X obj 20 90 dac~;\n#X connect 1 0 2 0;\n", "broken", {}, false); check (q->problem().contains ("nothing-like-this~"), "a missing object is named: " + q->problem()); check (hear (*q, 0.3, 48000).peak > 0.5f, "and the rest still plays");
        std::vector<std::unique_ptr<tl::PatchPlug>> many; for (int i = 0; i < 12; ++i) many.push_back (tl::PatchPlug::create (tl::PatchPlug::describe (pd, "Bells", "Bells", true), 48000, err)); std::atomic<bool> stop { false }; double worst = 0; std::thread audio ([&] { juce::AudioBuffer<float> x (2, 64); juce::MidiBuffer m; while (! stop) { x.clear(); const auto a = juce::Time::getMillisecondCounterHiRes(); many[0]->processBlock (x, m); worst = std::max (worst, juce::Time::getMillisecondCounterHiRes() - a); juce::Thread::sleep (1); } }); for (int i = 0; i < 60; ++i) many[1 + (size_t) (i % 11)] = tl::PatchPlug::create (tl::PatchPlug::describe (pd, "Bells", "Bells", true), 48000, err); stop = true; audio.join(); if (list) std::cout << "loading held the sound up for at most " << worst << " ms\n"; check (hear (*many[0], 0.5, 48000).peak > 0.05f, "others can come and go while one plays");
    }
    {
        const auto& cs = *tl::patchLanguage ("cs"); juce::String err; auto p = tl::PatchPlug::create (tl::PatchPlug::describe (cs, "Super saw", cs.examples()[0].name, true), 48000, err); const juce::String good = "<CsoundSynthesizer>\n<CsInstruments>\nchn_k \"tone\", 1, 3, 900, 100, 5000 ; Hz\ninstr 1\n  outs poscil:a(0.4, chnget:k(\"tone\")), poscil:a(0.4, 220)\nendin\n</CsInstruments>\n</CsoundSynthesizer>\n";
        p->load (good, "mine", {}, false); check (p->problem().isEmpty() && p->knobCount() == 1 && p->knob (0).unit == "Hz" && hear (*p, 0.5, 48000).peak > 0.3f, "Csound: written code plays, with its knob  " + p->problem()); p->setKnob (0, 0.7f);
        p->load (good.replace ("endin", "  aout = nothinglikeit(3)\nendin"), "mine", {}, true); check (p->older() && p->problem().contains ("line 6") && p->knobCount() == 1 && std::abs (p->knobValue (0) - 0.7f) < 0.001f && hear (*p, 0.5, 48000).peak > 0.3f, "a mistake is named with its line, and the last one that worked plays on  " + p->problem());
        p->load (good.replace ("0.4, 220", "0.1, 220"), "mine", {}, true); check (! p->older() && p->problem().isEmpty() && std::abs (p->knobValue (0) - 0.7f) < 0.001f, "mended, its knob stays where it was");
        for (auto* wrong : { "aout = nothinglikeit(3)", "aout = moogladder(", "asig = )", "kx = \"text\"", "asig poscil 0.3", "asig poscil 0.3, 440, 3, 4, 5, 6, 7", "if kx == 1 then", "endif", "kx = ky", "asig = poscil:z(1,2)", "a1, a2 = poscil(1, 2)", "kArr[] = ", "\"", "/* never closed", "S1 = 3 + \"a\"", "goto nowhere", "xin", "xout 3", "instr 3", "opcode foo, a, a", "k1 = k2 + + 3 *", "f(1)(2)", "while 1 do", "$NOPE", "#include \"nothere\"", "a1 = a1(3)", "i1 = cpsmidi(1,2,3)", "schedule(1, 0, -1)", "schedule(1, 0, 1)", "kn = 0\n  while kn < 1 do\n  kz = 1\n  od", "in = 0\n  while in < 1 do\n  iz = 1\n  od", "ii = 0\n  while ii < 1 do\n  iz = 1\n  od", "again:\n  kgoto again" })
            for (int turn = 0; turn < 3; ++turn) { p->load (good.replace ("endin", juce::String ("  ") + wrong + "\nendin"), "mine", {}, true); hear (*p, 0.05, 48000); } // none of these may bring the program down, or never end
        p->load (good, "mine", {}, true); check (! p->older() && p->problem().isEmpty() && hear (*p, 0.5, 48000).peak > 0.3f, "after thirty kinds of mistakes it still plays");
        const auto& m = tl::Manual::csound(); juce::String pre; check (m.pages.size() > 1300 && m.has ("zdf_1pole") && m.read ("moogladder").size() > 8 && m.search ("moog")[0] == "moog" && tl::Manual::pd().pages.size() > 200, "the manuals are inside"); const auto v = m.complete ("asig = moogl", pre, ""); check (pre == "moogl" && v.size() >= 2 && v[0].text == "moogladder", "suggestions"); check (m.complete ("; moogl", pre, "").empty() && m.complete ("a \"moogl", pre, "").empty(), "none inside text");
        const auto h = m.hint ("  asig = moogladder(vco2:a(0.3, 110), 800"), g = m.hint ("  outs asig, "), w = m.hint ("a = vco2:a(0.3, "); check (h.name == "moogladder" && h.at == 1 && h.args.size() >= 3, "a hint inside brackets"); check (g.name == "outs" && g.at == 1, "a hint without brackets"); check (w.name == "vco2" && w.at == 1, "a hint after name:a");
        check (tl::manualSounds().getChildFile ("fox.wav").existsAsFile(), "the sounds of the examples unpack");
    }
    {
        const auto& pd = *tl::patchLanguage ("pd"); juce::String err; int same = 0, counted = 0; for (auto& e : pd.examples()) { const auto files = tl::patchFiles (e.text); const auto c = tl::PdCanvas::read (files[0].text); const auto once = c->write(), twice = tl::PdCanvas::read (once)->write(); auto v = files; v[0].text = once; auto a = tl::PatchPlug::create (tl::PatchPlug::describe (pd, e.name, e.name, e.instrument), 48000, err); auto b = tl::PatchPlug::create (tl::PatchPlug::describe (pd, e.name, e.name, e.instrument), 48000, err); b->load (tl::bundle (v), e.name, {}, false); const auto pa = a->ports ({}); counted += pa.size() == c->boxes.size(); bool ok = true; for (auto& x : c->cords) ok &= x.from < (int) pa.size() && x.to < (int) pa.size() && x.out < pa[(size_t) x.from].out && x.in < pa[(size_t) x.to].in; const float ha = hear (*a, 1, 48000).rms, hb = hear (*b, 1, 48000).rms; if (list && (! ok || pa.size() != c->boxes.size() || once != twice)) std::cout << e.name << " ports " << pa.size() << " boxes " << c->boxes.size() << " ok " << ok << " same " << (once == twice) << "\n"; same += once == twice && ok && b->problem().isEmpty() && a->knobCount() == b->knobCount() && (hb > 0.0005f) == (ha > 0.0005f); }
        check (same == (int) pd.examples().size() && counted == same, "every Pd example goes through the editor unchanged (" + juce::String (same) + ", " + juce::String (counted) + ")");
        auto c = tl::PdCanvas::read (pd.blank (true)); tl::PdCanvas::Box b; b.text = tl::PdCanvas::stored ("lop~ 900"); b.x = 200; b.y = 210; c->boxes.push_back (b); c->cords.push_back ({ 5, 0, 8, 0 }); auto p = tl::PatchPlug::create (tl::PatchPlug::describe (pd, "New patch", {}, true), 48000, err); p->load (c->write(), "x", {}, true); auto q = p->ports ({}); check (q.size() == 9 && q[8].in == 2 && q[8].out == 1 && q[8].sigOut == 1 && q[8].ok && p->problem().isEmpty(), "a box added by hand has its ways in and out");
        c->boxes[8].text = "nosuchthing"; p->load (c->write(), "x", {}, true); q = p->ports ({}); check (q.size() == 9 && ! q[8].ok && hear (*p, 0.5, 48000).peak > 0.02f, "a wrong name is marked, and the rest plays"); c->remove ({ 0, 8 }); check (c->boxes.size() == 7 && c->cords.size() == 8 && c->cords[0] == tl::PdCanvas::Cord { 0, 0, 1, 0 }, "removing renumbers the cords"); check (tl::PdCanvas::shown (tl::PdCanvas::stored ("1, 2 $1; go 3")) == "1, 2 $1; go 3" && tl::PdCanvas::stored ("1,2") == "1 \\, 2", "commas and dollars as Pd writes them");
    }
   #if JUCE_WINDOWS
    { const auto d = loadAudioFile (juce::File::getCurrentWorkingDirectory().getChildFile ("Tests/tone.m4a"), 0); check (d != nullptr && std::abs (d->length() / d->rate - 1) < 0.12 && d->audio.getMagnitude (0, d->audio.getNumSamples()) > 0.2f, "an M4A file loads, by Windows' own decoder"); }
   #endif
    { // ChucK
        const auto& ck = *tl::patchLanguage ("ck"); juce::String err; auto p = tl::PatchPlug::create (tl::PatchPlug::describe (ck, "New patch", {}, true), 48000, err); check (p->knobCount() == 2 && p->knob (0).id == "cutoff" && p->knob (0).hi == 12000 && p->knob (0).start == 2500 && p->knob (0).log && p->knob (1).unit == "s", "ChucK: globals are knobs, with the ranges from the comments"); p->setKnob (0, 0.7f);
        const auto good = p->text(); p->load (good.replace ("off => now;", "off => => now;"), "x", {}, true); check (p->older() && p->problem().contains ("line 19") && hear (*p, 0.5, 48000).peak > 0.05f && std::abs (p->knobValue (0) - 0.7f) < 0.001f, "a mistake is named with its line, and what worked plays on  " + p->problem());
        for (auto* wrong : { "nothing => now;", "SinOsc s => nowhere;", "while (true) { 1 => int x; }", "\"never closed", "fun void note (int a) { }", "1/0 => int z;", "int a[3]; a[7] => int z;", "null @=> Event @ e; e => now;", "me.exit();", "Machine.crash();", "class A extends A { }", "}", "{", "5 => dac;", "1::samp => now; Std.system(\"ls\");", "SndBuf b; \"nofile.wav\" => b.read;", "fun int f (int n) { return f(n + 1); } f(0);", "Machine.removeAll();", "FileIO f; f.open(\"/tmp/tl-written\", FileIO.WRITE); f <= \"x\"; f.close();", "Noise n => WvOut w => blackhole; \"/tmp/tl-written.wav\" => w.wavFilename; 10::ms => now;", "@import \"nothing\"" })
            for (int turn = 0; turn < 2; ++turn) { p->load (juce::String (wrong) + "\n" + good, "x", {}, true); hear (*p, 0.05, 48000); }
        p->load (good, "x", {}, true); check (p->problem().isEmpty() && hear (*p, 0.5, 48000).peak > 0.05f, "after all kinds of mistakes it still plays"); check (! juce::File ("/tmp/tl-written").exists() && ! juce::File ("/tmp/tl-written.wav").exists(), "and nothing was written to the disk");
        auto e = tl::PatchPlug::create (tl::PatchPlug::describe (ck, "New patch", {}, false), 48000, err); e->load ("Impulse i => dac; while (true) { 1 => i.next; TL.sync(1); }", "x", {}, false); struct Head : juce::AudioPlayHead { double bpm = 120, beat = 0; juce::Optional<PositionInfo> getPosition() const override { PositionInfo q; q.setBpm (bpm); q.setPpqPosition (beat); q.setIsPlaying (true); return q; } } head; e->setPlayHead (&head); std::vector<double> at; juce::AudioBuffer<float> b (2, 64); juce::MidiBuffer m; for (int i = 0; i < 48000 * 6 / 64; ++i) { if (i == 48000 * 3 / 64) head.bpm = 150; b.clear(); e->processBlock (b, m); for (int j = 0; j < 64; ++j) if (b.getSample (0, j) > 0.5f) at.push_back (head.beat + j * head.bpm / 60 / 48000); head.beat += 64 * head.bpm / 60 / 48000; }
        double off = 0; for (size_t i = 1; i < at.size(); ++i) off = std::max (off, std::abs (at[i] - std::round (at[i]))); check (at.size() > 12 && off < 0.004, "it follows the song's beats, and a change of speed (" + juce::String (at.size()) + " beats, " + juce::String (off * 400, 1) + " ms off at most)"); e->setPlayHead (nullptr);
    }
    { // SuperCollider: what can be told without its language
        const auto& sc = *tl::patchLanguage ("sc"); juce::String err; check (sc.examples().size() > 180, "the library's synths are there as code (" + juce::String (sc.examples().size()) + ")"); check (! sc.isInstrument ("{ |in, a = 1| in * a }") && ! sc.isInstrument ("// x\n{ arg in, a = 1; in * a }") && ! sc.isInstrument ("SynthDef(\\x, { |out| ReplaceOut.ar(out, In.ar(out, 2)) })") && sc.isInstrument ("{ |freq, gate| SinOsc.ar(freq) } // In.ar") && sc.isInstrument ("SynthDef(\\x, { |out, freq| Out.ar(out, LocalIn.ar(1) + SinOsc.ar(freq)) })"), "an effect is told from an instrument");
        auto p = tl::PatchPlug::create (tl::PatchPlug::describe (sc, "New patch", {}, false), 48000, err); check (p->knobCount() == 3 && p->knob (0).id == "drive" && p->knob (0).lo == 1 && p->knob (0).hi == 40 && p->knob (0).log && p->knob (1).unit == "Hz", "ranges come from the comments"); auto q = tl::PatchPlug::create (tl::PatchPlug::describe (sc, "New patch", {}, true), 48000, err); int shape = -1; for (int k = 0; k < q->knobCount(); ++k) if (q->knob (k).id == "shape") shape = k; check (shape == 2 && q->knob (shape).steps == 3 && q->getParameters()[shape]->getText (0.5f, 20) == "square", "and names for choices");
        const auto was = p->text(); p->setKnob (0, 0.8f); p->load (was.replace ("drive = 4", "drive = 5"), "x", {}, true); check (p->isWaiting() && p->problem().startsWith ("Compiling") && p->knobCount() == 3 && hear (*p, 0.5, 48000).peak > 0.02f, "changed code waits for SuperCollider, and what was there plays on"); check (! p->checkFile(), "until there is an answer"); tl::ScForge::get().giveUp ("No SuperCollider here"); check (p->checkFile() && ! p->isWaiting() && p->problem() == "No SuperCollider here" && std::abs (p->knobValue (0) - 0.8f) < 0.001f && hear (*p, 0.5, 48000).peak > 0.02f, "no answer: it says so and plays on");
        p->load (was, "x", {}, true); check (p->problem().isEmpty() && ! p->isWaiting(), "back to what was"); juce::MemoryBlock m; p->getStateInformation (m); check (juce::ValueTree::readFromData (m.getData(), m.getSize())["compiled"].getBinaryData() != nullptr, "the song keeps the compiled sound");
        juce::ValueTree t ("PATCH"); t.setProperty ("text", "{ |in| 0.unixCmd; in }", nullptr).setProperty ("name", "not mine", nullptr); juce::MemoryOutputStream o; t.writeToStream (o); auto x = tl::PatchPlug::create (tl::PatchPlug::describe (sc, "New patch", {}, false), 48000, err); x->setStateInformation (o.getData(), (int) o.getDataSize()); check (! x->isWaiting() && ! tl::ScForge::get().wants() && x->problem().contains ("Press Run"), "code that comes in a song is not run by itself");
        auto w = tl::PatchPlug::create (tl::PatchPlug::describe (sc, "Two Saws", "Two Saws", true), 48000, err); juce::AudioBuffer<float> b (2, 64); juce::MidiBuffer n; auto run = [&] (int blocks) { float peak = 0; for (int i = 0; i < blocks; ++i) { b.clear(); w->processBlock (b, n); n.clear(); peak = std::max (peak, b.getMagnitude (0, 64)); } return peak; }; n.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0); n.addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100), 0); check (run (100) > 0.05f, "two notes"); n.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0); n.addEvent (juce::MidiMessage::noteOff (1, 48), 0); n.addEvent (juce::MidiMessage::noteOff (1, 55), 0); run (1500); check (run (50) > 0.05f, "the pedal holds them"); n.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 0); run (1500); check (run (50) < 0.001f, "and lets go");
    }
    for (auto& l : tl::patchLanguages()) for (const bool ins : { true, false }) { juce::String err; auto p = tl::PatchPlug::create (tl::PatchPlug::describe (l, "New patch", {}, ins), 48000, err); check (p != nullptr && p->problem().isEmpty() && hear (*p, 1, 48000, 48).peak > 0.02f, l.name + ": a blank " + (ins ? "instrument" : "effect") + " can be heard  " + (p ? p->problem() : err)); }
    for (auto& l : tl::patchLanguages()) for (auto& e : l.examples())
    {
        juce::String err; auto p = tl::PatchPlug::create (tl::PatchPlug::describe (l, e.name, e.name, e.instrument), 48000, err); check (p != nullptr && p->problem().isEmpty(), e.name + ": opens  " + (p ? p->problem() : err)); if (! p) continue; auto h = hear (*p, 4, 48000, e.name == "Drum machine" ? 36 : 48); for (int again = 0; again < 4 && l.key == "sc" && h.rms < 0.003f; ++again) h = hear (*p, 4, 48000, 48); /* some of them are chance itself */
        if (list) std::cout << e.name.paddedRight (' ', 20) << e.group.paddedRight (' ', 20) << " knobs " << p->knobCount() << "  peak " << juce::String (h.peak, 2) << "  rms " << juce::String (h.rms, 3) << "  end " << juce::String (h.late, 3) << "  load " << juce::String (h.load * 100, 1) << "%\n";
        check ((l.key == "pb" && ! p->text().contains ("vco") && ! p->text().contains ("uni.")) /* made of the guitar itself, so notes alone are silent; the --patchbay test plays them */ || e.name == "Superstatic" /* chance alone decides whether that one crackles or is silent */ || (h.peak > 0.04f && h.rms > (l.key == "sc" ? 0.003f : 0.005f)), e.name + ": can be heard"); check (h.peak < (e.name == "Superstatic" ? 4.0f : 1.6f), e.name + ": is not too loud (" + juce::String (h.peak, 2) + ")"); check ((p->knobCount() > 0 || l.key == "sc" || l.key == "pb" /* its knobs are on its modules */) && p->knobCount() <= (l.key == "sc" || l.key == "pb" ? tl::PatchPlug::kKnobs : tl::kPlugKnobs), e.name + ": has knobs");
        for (int turn = 0; turn < 2; ++turn) { for (int k = 0; k < p->knobCount(); ++k) p->setKnob (k, turn ? 1.0f : 0.0f); const auto w = hear (*p, 1.5, 48000); check (! w.bad && w.peak < 8, e.name + ": stays in hand with every knob at its " + (turn ? "highest" : "lowest") + " (" + juce::String (w.peak, 2) + ")"); }
    }
}

static void testRates()
{
    std::printf ("Sample rates\n"); auto tone = [] (double hz) { SampleData d; d.rate = 48000; d.audio.setSize (2, 48000); for (int c = 0; c < 2; ++c) for (int i = 0; i < 48000; ++i) d.audio.setSample (c, i, 0.5f * (float) std::sin (2 * juce::MathConstants<double>::pi * hz * i / 48000)); return d; }; auto level = [] (const SampleData& d) { const int n = d.length(); return d.audio.getRMSLevel (0, n / 4, n / 2); };
    for (double r : { 44100.0, 22050.0, 16000.0, 8000.0, 4000.0 }) { const auto low = wave::atRate (tone (500), r, false), high = wave::atRate (tone (r * 0.8), r, false), rough = wave::atRate (tone (r * 0.8), r, true); CHECK (low.sample && low.sample->rate == r && std::abs (low.sample->length() - r) < 2); CHECK_NEAR (level (*low.sample), 0.3535, 0.004); CHECK (level (*high.sample) < (r > 40000 ? 1.0 : 0.003) && level (*rough.sample) > 0.3f); } // what the rate cannot hold is gone, or rings on purpose
    { auto i = std::make_shared<Instrument>(); auto d = std::make_shared<SampleData> (tone (500)); i->sample = d; i->start = 0.25; i->end = 0.75; i->slices = { 0, 12000, 24000 }; wave::apply (*i, wave::atRate (*d, 16000, false)); CHECK_NEAR (i->start, 0.25, 0.001); CHECK_NEAR (i->end, 0.75, 0.001); CHECK (i->slices.size() == 3 && std::abs (i->slices[1] - 4000) < 2 && std::abs (i->slices[2] - 8000) < 2); }
    { const auto f = juce::File::createTempFile (".wav"); CHECK (writeWav (f, tone (500).audio, 44100, 16)); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (f.createInputStream().release(), true)); CHECK (r && r->sampleRate == 44100 && r->bitsPerSample == 16); f.deleteFile(); }
    { auto s = starterSong (true); const auto dir = juce::File::createTempFile ("d"); ExportJob j; j.stems = false; j.to = 16000; j.patterns = { 0 }; CHECK (exportFiles (*s, dir, 48000, j) == 1); juce::WavAudioFormat w; const auto all = dir.findChildFiles (juce::File::findFiles, false, "*.wav"); std::unique_ptr<juce::AudioFormatReader> r (all.isEmpty() ? nullptr : w.createReaderFor (all[0].createInputStream().release(), true)); CHECK (r && r->sampleRate == 16000 && r->lengthInSamples > 16000); dir.deleteRecursively(); }
}
// An instrument with a channel of its own, an LFO on that number, and instruments that change places.
static void testChannels()
{
    std::printf ("Channels of instruments\n"); constexpr double R = 48000; const double step = R * 60 / 120 / 4; auto len = [&] (int n) { return (juce::int64) (step * n); };
    auto base = [] { auto s = std::make_shared<Song>(); s->bpm = 120; s->lpb = 4; for (int k = 0; k < 4; ++k) s->addTrack (k); auto smp = std::make_shared<SampleData>(); smp->audio.setSize (1, 48000 * 4); smp->rate = R; for (int i = 0; i < 48000 * 4; ++i) smp->audio.setSample (0, i, 0.5f * std::sin ((float) i * 0.05f)); auto i = std::make_shared<Instrument>(); i->name = "a"; i->sample = smp; i->root = 60; i->loop = loopForward; s->instruments = { i }; auto p = std::make_shared<Pattern> (16); s->patterns = { p }; s->order = { 0 }; return s; };
    auto put = [] (Song& s, int track, int line, int note, int inst, int col = 0) { auto p = std::make_shared<Pattern> (*s.patterns[0]); p->tracks[(size_t) track].cell (line, col) = { note, inst }; s.patterns[0] = p; }; auto send = [] (Song& s, int inst, int t) { auto n = std::make_shared<Instrument> (*s.instruments[(size_t) inst]); n->out = t; s.instruments[(size_t) inst] = n; };
    auto loud = [&] (const juce::AudioBuffer<float>& b, double at, int ch = 0) { return b.getMagnitude (ch, (int) (at * step) - 60, 120); }; auto differ = [] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < std::min (a.getNumSamples(), b.getNumSamples()); ++i) d = std::max (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; };
    { // from the first track to the second: heard there, ended by its own column, and the second's own notes go on
        auto s = base(); const int a = s->layout[0], b = s->layout[1]; s->tracks[(size_t) a].params[pPan] = 0; s->tracks[(size_t) b].params[pPan] = 1; put (*s, a, 0, 60, 0); put (*s, a, 4, kOff, -1); put (*s, a, 8, 64, 0); put (*s, a, 10, 67, -1);
        auto x = renderOffline (s, R, false, 0, len (12)); CHECK (loud (x, 2) > 0.1f && loud (x, 2, 1) < 0.001f); send (*s, 0, b); x = renderOffline (s, R, false, 0, len (12)); CHECK (loud (x, 2) < 0.001f && loud (x, 2, 1) > 0.1f && loud (x, 7, 1) < 0.001f && loud (x, 9, 1) > 0.1f && loud (x, 11, 1) > 0.1f);
        auto alone = base(); alone->tracks[(size_t) b].params[pPan] = 1; put (*alone, b, 0, 60, 0); put (*alone, b, 4, kOff, -1); put (*alone, b, 8, 64, 0); put (*alone, b, 10, 67, -1); CHECK (differ (x, renderOffline (alone, R, false, 0, len (12))) < 1.0e-5f); // just as if it were written there
        put (*s, b, 6, kOff, -1); put (*s, b, 9, kOff, -1); CHECK (loud (renderOffline (s, R, false, 0, len (12)), 9.7, 1) > 0.1f); // an end on that track is not its end
        juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto z = loadSong (mi); CHECK (z && z->instruments[0]->out == b); s->removeTrack (b); CHECK (s->instruments[0]->out == -1);
    }
    { // two tracks send to a third in the same column, both are heard
        auto s = base(); const int a = s->layout[0], b = s->layout[1], c = s->layout[2]; put (*s, a, 0, 60, 0); const float one = loud (renderOffline (s, R, false, 0, len (4)), 2); send (*s, 0, c); put (*s, b, 0, 60, 0); CHECK_NEAR (loud (renderOffline (s, R, false, 0, len (4)), 2) / one, 2, 0.05);
    }
    { // a rack goes as a whole
        auto s = base(); const int a = s->layout[0], b = s->layout[1]; s->tracks[(size_t) a].params[pPan] = 0; s->tracks[(size_t) b].params[pPan] = 1; auto rack = std::make_shared<Rack>(); rack->pads[0].sample = s->instruments[0]->sample; auto i = std::make_shared<Instrument>(); i->rack = rack; i->name = "r"; s->instruments[0] = i; put (*s, a, 0, rack->notes[0], 0); CHECK (loud (renderOffline (s, R, false, 0, len (4)), 1) > 0.05f); send (*s, 0, b); auto x = renderOffline (s, R, false, 0, len (4)); CHECK (loud (x, 1) < 0.001f && loud (x, 1, 1) > 0.05f);
    }
    { // an LFO on the number: every note stays where it began
        auto s = base(); const int a = s->layout[0], b = s->layout[1]; s->tracks[(size_t) a].params[pPan] = 0; s->tracks[(size_t) b].params[pPan] = 1; Lfo l; l.length = 8; l.shape.step = { 0, 1 }; l.to.push_back ({ 0, routeKey (0), routeValue (0), routeValue (1) }); s->lfos.push_back (l);
        put (*s, a, 1, 60, 0); put (*s, a, 7, kOff, -1); put (*s, a, 12, 60, 0); auto x = renderOffline (s, R, false, 0, len (16)); CHECK (loud (x, 2) > 0.1f && loud (x, 6) > 0.1f && loud (x, 6, 1) < 0.001f && loud (x, 9) < 0.001f && loud (x, 14) < 0.001f && loud (x, 14, 1) > 0.1f);
        s->lfos.clear(); auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[(size_t) a].curves[routeKey (0)] = { { 0, routeValue (0) }, { 9, routeValue (0) }, { 9.01, routeValue (1) } }; s->patterns[0] = p; x = renderOffline (s, R, false, 0, len (16)); CHECK (loud (x, 2) > 0.1f && loud (x, 14, 1) > 0.1f && loud (x, 14) < 0.001f); // and by automation
        CHECK (routePos (0) == -1); for (int k = 0; k < kTracks; ++k) CHECK (routePos (routeValue (k)) == k);
    }
    for (int demo = 0; demo < 5; ++demo) // songs sound the same whatever the order of their instruments
    {
        auto s = demoSong (demo); if (! s || s->instruments.size() < 2) continue; auto z = std::make_shared<Song> (*s); const int n = (int) s->instruments.size(); std::vector<InstPtr> was = s->instruments; moveInstrument (*z, 0, n - 1); CHECK (z->instruments[(size_t) n - 1] && z->instruments[(size_t) n - 1]->name == was[0]->name); moveInstrument (*z, n / 2, 0); moveInstrument (*z, 0, 60); CHECK (z->instruments.size() == 61);
        bool synths = false; for (auto& i : s->instruments) if (i && i->synth) synths = true; auto x = renderOffline (s, R, true, 0, (juce::int64) R * 6), again = renderOffline (s, R, true, 0, (juce::int64) R * 6), y = renderOffline (z, R, true, 0, (juce::int64) R * 6); const float noise = differ (x, again), d = differ (x, y); std::printf ("  song %d: %d instruments, differs by %g, twice the same by %g\n", demo, n, d, noise); CHECK (x.getMagnitude (0, x.getNumSamples()) > 0.01f && d <= noise * 1.5f + 1.0e-5f); juce::ignoreUnused (synths);
        moveInstrument (*z, 60, 0); moveInstrument (*z, 0, n / 2); moveInstrument (*z, n - 1, 0); bool same = true; for (int k = 0; k < n; ++k) same &= (z->instruments[(size_t) k] == nullptr) == (was[(size_t) k] == nullptr) && (! was[(size_t) k] || z->instruments[(size_t) k]->name == was[(size_t) k]->name); for (size_t q = 0; q < s->patterns.size(); ++q) for (size_t t = 0; t < kTracks; ++t) for (size_t c = 0; c < s->patterns[q]->tracks[t].cells.size(); ++c) same &= s->patterns[q]->tracks[t].cells[c].inst == z->patterns[q]->tracks[t].cells[c].inst; CHECK (same);
    }
    for (const bool back : { false, true }) // moved while it plays, and undone: nothing is heard of it
    {
        auto s = base(); const int a = s->layout[0], b = s->layout[1]; s->instruments.push_back (std::make_shared<Instrument> (*makeSynth (3))); s->instruments.push_back (std::make_shared<Instrument> (*makeSynth (0))); put (*s, a, 0, 60, 0); put (*s, b, 0, 48, 1); put (*s, a, 6, 64, -1); put (*s, b, 7, 50, -1); auto z = std::make_shared<Song> (*s); moveInstrument (*z, 0, 2);
        auto play = [&] (bool move) { auto e = std::make_unique<Engine>(); e->prepare (R, 512); e->setSong (s); e->editPattern = 0; e->songMode = false; juce::AudioBuffer<float> out (2, 512 * 110), in (0, 512); juce::MidiBuffer none; { juce::AudioBuffer<float> w (2, 512); e->process (w, in, none, {}); } e->play(); for (int k = 0; k < 110; ++k) { if (move && k == 30) e->setSong (z); if (move && back && k == 50) e->setSong (s); float* at[] = { out.getWritePointer (0, k * 512), out.getWritePointer (1, k * 512) }; juce::AudioBuffer<float> w (at, 2, 512); e->process (w, in, none, {}); } return out; };
        const auto x = play (false), y = play (true); CHECK (x.getMagnitude (0, 512 * 100, 512 * 10) > 0.01f && differ (x, play (false)) == 0 && differ (x, y) < 1.0e-5f);
    }
    { // everything that names a slot
        auto s = base(); s->instruments.resize (5); s->ccMap.push_back ({ 1, -1, synKey (0, 1, 2) }); Lfo l; l.to.push_back ({ 0, routeKey (0), 0, 1 }); s->lfos.push_back (l); s->padFx[padChain (0, 3)].push_back (makeFx (fxFilter, s->newFx (fxFilter))); s->boards.push_back ({ "x", 0, 0, true }); s->tracks[0].synth.plays = 0; moveInstrument (*s, 0, 3);
        CHECK (s->ccMap[0].param == synKey (3, 1, 2) && s->lfos[0].to[0].key == routeKey (3) && s->padFx.count (padChain (3, 3)) == 1 && s->padFx.count (padChain (0, 3)) == 0 && s->boards[0].inst == 3 && s->tracks[0].synth.plays == 3 && s->instruments[3]);
    }
}
int main (int argc, char** argv)
{
    void reportCrashes(); reportCrashes();
    std::cout << std::unitbuf; // so that a crash leaves its last words
    if (argc > 1 && juce::String (argv[1]) == "--channels") { testRates(); testChannels(); std::printf ("%d failed\n", failures); return failures; }
    if (argc > 4 && juce::String (argv[1]) == "--guitarwav") // a guitar recording through one of the guitar patches: number in.wav out.wav
    {
        const auto d = loadAudioFile (juce::File (argv[3]), 0); if (! d) return 1; auto s = std::make_shared<Song>(); s->addTrack (0); s->instruments = { makeSynth (juce::String (argv[2]).getIntValue()) }; s->patterns = { std::make_shared<Pattern> (64) }; s->order = { 0 }; auto& t = s->tracks[(size_t) s->layout[0]]; t.synth.on = true; t.synth.inst = 0; t.params[pGuitar] = 1;
        auto e = std::make_unique<Engine>(); e->prepare (d->rate, 128); e->setSong (s); e->monitor[(size_t) s->layout[0]] = true; juce::AudioBuffer<float> all (2, d->length()), in (2, 128), out (2, 128); all.clear(); juce::MidiBuffer m; for (int i = 0; i + 128 <= d->length(); i += 128) { for (int c = 0; c < 2; ++c) in.copyFrom (c, 0, d->audio, std::min (c, d->audio.getNumChannels() - 1), i, 128); e->process (out, in, m, {}); for (int c = 0; c < 2; ++c) all.copyFrom (c, i, out, c, 0, 128); } return writeWav (juce::File (argv[4]), all, d->rate) ? 0 : 1;
    }
    if (argc > 4 && juce::String (argv[1]) == "--demo") return playDemo (juce::String (argv[2]).getIntValue(), juce::File (argv[3]), juce::String (argv[4]).getDoubleValue(), argc > 5);
    if (argc > 3 && juce::String (argv[1]) == "--savedemo") { juce::File o (argv[3]); o.deleteFile(); juce::FileOutputStream f (o); saveSong (*demoSong (juce::String (argv[2]).getIntValue()), f); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--demomix") { demoMix (juce::String (argv[2]).getIntValue()); return 0; }
    if (argc > 3 && juce::String (argv[1]) == "--demoscore") { juce::StringArray notes; const int n = exportScore (*demoSong (juce::String (argv[2]).getIntValue()), juce::File (argv[3]), true, true, true, notes); std::cout << n << " files\n" << notes.joinIntoString ("\n") << "\n"; return n == 0; }
    if (argc > 2 && juce::String (argv[1]) == "--score") { juce::StringArray notes; const int n = exportScore (*scoreSong(), juce::File (argv[2]), true, true, true, notes); std::cout << n << " files\n" << notes.joinIntoString ("\n") << "\n"; return n == 0; }
   #if JUCE_LINUX
    if (argc > 1 && juce::String (argv[1]) == "--csmanual") // every example of Csound's manual by itself, to see which of them would bring the program down
    {
        juce::ScopedJuceInitialiser_GUI gui; const auto& m = tl::Manual::csound(); const juce::String only = argc > 2 ? juce::String (argv[2]) : juce::String(); int wrote = 0, good = 0, silent = 0, bad = 0, dead = 0; for (auto& [name, page] : m.pages) if (only.isEmpty() || name == only) for (auto& b : m.read (name)) if (b.kind == tl::HelpBlock::code && (b.indent >= 0 || only.isNotEmpty()))
        {
            const auto text = b.runs[0].text; std::cout.flush(); const pid_t pid = fork(); if (pid == 0) { alarm (20); auto core = tl::patchLanguage ("cs")->make (text, tl::manualSounds(), 48000.0); if (core->problem.isNotEmpty() && argc > 2) std::cout << core->problem << std::endl; if (core->broken) _exit (2); std::vector<float> l (64), r (64); float top = 0; for (int i = 0; i < 48000 * 3; i += 64) { core->run (l.data(), r.data(), 64); for (float v : l) top = std::max (top, std::abs (v)); } const auto t = core->printed(); if (argc > 2) std::cout << t << std::endl; core = nullptr; _exit (top > 1.0e-4f ? 0 : t.isNotEmpty() ? 3 : 1); _exit (top > 1.0e-4f ? 0 : 1); }
            int st = 0; waitpid (pid, &st, 0); if (WIFSIGNALED (st)) { ++dead; std::cout << "DIES " << name << "  signal " << WTERMSIG (st) << "\n"; } else if (WEXITSTATUS (st) == 0) ++good; else if (WEXITSTATUS (st) == 3) ++wrote; else { WEXITSTATUS (st) == 1 ? ++silent : ++bad; std::cout << (WEXITSTATUS (st) == 1 ? "QUIET " : "NOT ") << name << "\n"; }
        }
        std::cout << good << " sound, " << wrote << " write, " << silent << " silent, " << bad << " do not start, " << dead << " die\n"; return dead;
    }
   #endif
    if (argc > 2 && juce::String (argv[1]) == "--sounds") { int bad = 0; for (auto& f : juce::File (argv[2]).findChildFiles (juce::File::findFiles, false)) { const auto d = loadAudioFile (f, 0); const float m = d ? d->audio.getMagnitude (0, d->audio.getNumSamples()) : 0; const bool ok = m > 0.2f && m < 1.1f && std::abs (d->length() / d->rate - 1) < 0.12; bad += ! ok; std::cout << (ok ? "ok    " : "FAIL  ") << f.getFileName() << "  " << (d ? d->length() : 0) << " at " << (d ? d->rate : 0) << ", peak " << m << "\n"; } return bad; }
    if (argc > 3 && juce::String (argv[1]) == "--ckexamples") // which of ChucK's own examples can be heard in the help window: a folder, and a list of files in it
    {
        juce::ScopedJuceInitialiser_GUI gui; const juce::File root (argv[2]); const auto& l = *tl::patchLanguage ("ck");
        for (auto& n : juce::StringArray::fromLines (juce::File (argv[3]).loadFileAsString())) { const auto f = root.getChildFile (n); if (n.isEmpty() || ! f.existsAsFile()) continue; auto core = l.make (f.loadFileAsString(), f.getParentDirectory(), 48000); juce::Random dice (1); float peak = 0; const double t0 = juce::Time::getMillisecondCounterHiRes(); if (! core->broken) for (int i = 0; i < 48000 * 12 && ! core->broken && juce::Time::getMillisecondCounterHiRes() - t0 < 12000; i += 64) { float x[64], y[64]; const float e = std::exp ((float) (i % 24000) / -6000.0f) * 0.4f; for (int k = 0; k < 64; ++k) x[k] = y[k] = e * std::sin ((float) (i + k) * (i / 24000 % 2 ? 0.029f : 0.043f)); core->run (x, y, 64); for (int k = 0; k < 64; ++k) peak = std::max ({ peak, std::abs (x[k]), std::abs (y[k]) }); } std::cout << "@" << n << "|" << (core->broken ? core->problem.replace ("\n", " ") : juce::String ("ok")) << "|" << juce::String (peak, 4) << "|" << core->printed().length() << "|" << (int) (juce::Time::getMillisecondCounterHiRes() - t0) << std::endl; }
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--sclib") { juce::ScopedJuceInitialiser_GUI gui; return compareLibrary (argc > 2); }
    if (argc > 3 && juce::String (argv[1]) == "--block") { juce::ScopedJuceInitialiser_GUI gui; const auto& l = *tl::patchLanguage (argv[2]); const auto t = juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]).loadFileAsString(); auto c = l.makeBlock ? l.makeBlock (t, 48000) : l.make (t, {}, 48000); std::cout << "problem: " << c->problem << "\n"; if (l.holds && l.holds (t)) c->midi (0x90, 48, 100); for (int s = 0; s < 6; ++s) { float top = 0; for (int i = 0; i < 375; ++i) { float a[64] {}, b[64] {}; c->time (120, (s * 375 + i) * 64 / 24000.0, true); c->run (a, b, 64); for (float x : a) top = std::max (top, std::abs (x)); } std::cout << top << " "; } std::cout << "\n" << c->printed() << "\n" << c->problem << "\n"; return 0; } // --block ck file: six half seconds of it
    if (argc > 1 && juce::String (argv[1]) == "--effects") { testFaust (true); std::cout << failures << " failures\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--engrave") { testEngrave (argc > 2 ? juce::File (argv[2]) : juce::File()); std::cout << failures << " failures\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--ckhelp") { testChuckHelp(); std::cout << failures << " failures\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--patches") { juce::ScopedJuceInitialiser_GUI gui; testPatches (true); std::cout << failures << " failures\n"; return failures; }
    if (argc > 4 && juce::String (argv[1]) == "--hear") // --hear "Example or file" note file.wav [knob=value ...]
    {
        juce::ScopedJuceInitialiser_GUI gui; const juce::String n (argv[2]); juce::PluginDescription d; for (auto& l : tl::patchLanguages()) for (auto& e : l.examples()) if (e.name == n) d = tl::PatchPlug::describe (l, n, n, e.instrument);
        if (juce::File::isAbsolutePath (n)) for (auto& l : tl::patchLanguages()) if (n.endsWith (l.extension)) d = tl::PatchPlug::describe (l, juce::File (n).getFileNameWithoutExtension(), n, l.isInstrument (juce::File (n).loadFileAsString()));
        juce::String e; auto p = tl::PatchPlug::create (d, 48000, e); if (! p) { std::cout << e << "\n"; return 1; } std::cout << "problem: " << p->problem() << "\n"; for (int i = 5; i < argc; ++i) for (int k = 0; k < p->knobCount(); ++k) if (juce::String (argv[i]).upToFirstOccurrenceOf ("=", false, false) == p->knob (k).id) p->setKnob (k, p->knob (k).knob (juce::String (argv[i]).fromFirstOccurrenceOf ("=", false, false).getFloatValue()));
        for (int k = 0; k < p->knobCount(); ++k) std::cout << p->knob (k).id << " = " << p->knob (k).value (p->knobValue (k)) << "\n"; juce::AudioBuffer<float> b; const auto h = hear (*p, 4, 48000, juce::String (argv[3]).getIntValue(), &b); std::cout << "peak " << h.peak << " rms " << h.rms << "\n"; juce::File o (argv[4]); o.deleteFile(); juce::WavAudioFormat w; if (auto s = o.createOutputStream()) if (auto* wr = w.createWriterFor (s.release(), 48000, 2, 16, {}, 0)) { wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); delete wr; } return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--tracks") { juce::ScopedJuceInitialiser_GUI gui; testTracks (true); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--plugins") { testPlugins(); return failures; }
    if (argc > 3 && juce::String (argv[1]) == "--probe") return probe (argv[2], argv[3]);
    if (argc > 1 && juce::String (argv[1]) == "--measure") return measureLibrary (argc > 2 ? juce::String (argv[2]).getIntValue() : 0, argc > 3 ? juce::String (argv[3]).getIntValue() : 9999);
    if (argc > 2 && juce::String (argv[1]) == "--run") return runFile (juce::StringArray (argv + 2, argc - 2));
    std::cout << std::unitbuf; // so a crash does not swallow what came before it
    if (argc > 1 && juce::String (argv[1]) == "--twins") { testTwins(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 2 && juce::String (argv[1]) == "--songs") { void writeSongs (const juce::File&); writeSongs (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 1 && juce::String (argv[1]) == "--guitar") { testGuitarSynth(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--points") { testMutes(); testRendering(); testPatternText(); testMidiIn(); testTracks (false); testGenerators(); testLoopsAndHand(); testRepeats(); testSending(); testPoints(); testLfo(); testChannels(); testRates(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--notes") { testNoteFx(); testSlices(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--commands") { testCommands(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--guides") { testGuides(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    if (argc > 1 && juce::String (argv[1]) == "--code") { CodeBridge::onlyBuiltIn = argc > 2 && juce::String (argv[2]) == "built-in"; testCode(); std::cout << (failures ? "FAILURES" : "All passed") << "\n"; return failures; }
    const double sr = 48000; // 120 bpm, 4 lines per beat -> 6000 samples per line
    testSampleEdit(); testChords(); testArp(); testLimits(); testTune(); testRun(); testCues(); testLfo(); testGuitarSynth(); testMutes(); testRendering(); testPatternText(); testMidiIn(); testTracks (false); testGenerators(); testLoopsAndHand(); testRepeats(); testSending(); testPoints(); testScore(); testPads(); testTwins(); testCommands(); testNoteFx(); testSlices(); testPlugins();
    std::cout << "Names, hints and help for code\n";
    {
        auto n = Symbols::read ("C Object\t\nS new\tmaxSize = 0\nC UGen\tObject\nM lpf\tfreq = 440, rq = 1\nM range\tlo = 0, hi = 1\nC SinOsc\tUGen\nS ar\tfreq = 440, phase = 0, mul = 1, add = 0\nS kr\tfreq = 440, phase = 0, mul = 1, add = 0\nC Saw\tUGen\nS ar\tfreq = 440, mul = 1, add = 0\nC Synth\tObject\nS new\tdefName, args, target, addAction = 'addToHead'\n");
        juce::String pre; auto c = [&] (const char* t) { juce::StringArray a; for (auto& i : n->complete (t, pre)) a.add (i.text); return a.joinIntoString (" "); }; auto h = [&] (const char* t) { auto x = n->hint (t); return x.name + ":" + (x.at >= 0 ? x.args[x.at] : juce::String ("-")); };
        CHECK (c ("{ Sin") == "SinOsc" && pre == "Sin" && c ("{ SinOsc.") == "ar kr" && c ("{ SinOsc.a") == "ar" && c ("Saw.ar(100).lp") == "lpf" && c ("\"Sin") == "" && c ("// Sin") == "" && c ("0.") == "" && c ("var cutoff = 1; cut") == "cutoff");
        CHECK (h ("SinOsc.ar(") == "SinOsc.ar:freq = 440" && h ("SinOsc.ar(200, Saw.ar(1, 2), ") == "SinOsc.ar:mul = 1" && h ("SinOsc.ar(mul: 0") == "SinOsc.ar:mul = 1" && h ("SinOsc.ar([1, 2") == "SinOsc.ar:freq = 440" && h ("Synth(\\a, ") == "Synth:args" && h ("x.lpf(200, ") == "lpf:rq = 1" && h ("SinOsc.ar(1)") == ":-" && h ("Pbind({ ") == ":-");
        auto b = readHelp ("class:: Foo\nsummary:: A strong::loud:: one\nrelated:: Classes/Bar\ncategories:: X\n\ndescription::\nUses link::Classes/Saw:: and code::a \\:: b::.\nSame line.\n\nNext.\nlist::\n## one\n## two code::x::\n::\nclassmethods::\nmethod:: ar, kr\nargument:: freq\nIn Hz. note::Careful.::\n\nexamples::\ncode::\n(\n{ Saw.ar }.play;\n)\n::\n");
        std::cout << "       "; for (auto& x : b) std::cout << " " << (int) x.kind << "[" << x.all().replace ("\n", "/") << "]"; std::cout << "\n";
        CHECK (b.size() == 15 && b[0].all() == "Foo" && b[1].all() == "A loud one" && b[4].all() == "Uses Saw and a :: b. Same line." && b[14].kind == HelpBlock::code && b[14].all() == "(\n{ Saw.ar }.play;\n)");
        if (const auto i = HelpIndex::build (CodeBridge::helpFolders()); i.pages.size() > 500) { int blank = 0, tags = 0; size_t blocks = 0; for (auto& p : i.pages) { auto r = readHelp (p.second.loadFileAsString()); blocks += r.size(); blank += r.size() < 2; for (auto& x : r) if (x.kind != HelpBlock::code) for (auto& y : x.runs) if (y.style == HelpRun::plain && y.text.contains ("::")) { ++tags; if (tags < 6) std::cout << "        left over in " << p.first << ": " << y.text.substring (0, 90) << "\n"; } } std::cout << "        " << i.pages.size() << " help pages, " << blocks << " blocks, " << blank << " blank, " << tags << " stray marks\n"; CHECK (blank < 20 && tags < 60 && i.find ("SinOsc") == "Classes/SinOsc" && i.search ("sinosc")[0] == "Classes/SinOsc"); }
    }
    std::cout << "Trigger timing\n";
    {
        auto s = base (impulse()); auto p = std::make_shared<Pattern> (8); auto& t = p->tracks[0];
        t.cell (0, 0) = { 60, 0, -1, 0 }; t.cell (3, 0) = { 60, 0, -1, 128 }; t.cell (5, 0) = { 60, 0, -1, 0 }; t.fx[5] = { 'R', 4 };
        s->patterns[0] = p;
        for (int bs : { 64, 512, 777 })
        {
            Rig r; r.e.prepare (sr, bs); r.e.setSong (s); r.e.play(); r.run (96000, bs);
            juce::AudioBuffer<float> v (r.out.getArrayOfWritePointers(), 2, 96000);
            auto o = onsets (v); show (o);
            CHECK ((same (o, std::vector<int> { 0, 21000, 30000, 31500, 33000, 34500, 48000, 69000, 78000, 79500, 81000, 82500 })));
        }
    }
    std::cout << "Tempo ratio 3:2 against the master\n";
    {
        auto s = base (impulse()); auto p = std::make_shared<Pattern> (4);
        p->tracks[0].cell (0, 0) = { 60, 0, -1, 0 }; p->tracks[1].cell (0, 0) = { 60, 0, -1, 0 };
        s->patterns[0] = p; s->tracks[1].num = 3; s->tracks[1].den = 2; s->tracks[0].mute = true;
        auto o = onsets (renderOffline (s, sr, false, 0, 72000)); show (o);
        CHECK ((same (o, std::vector<int> { 0, 16000, 24000, 40000, 48000, 64000 }))); // synced: restarts with the master
        s = std::make_shared<Song> (*s); s->tracks[1].sync = false;
        o = onsets (renderOffline (s, sr, false, 0, 72000)); show (o);
        CHECK ((same (o, std::vector<int> { 0, 16000, 32000, 48000, 64000 })));        // free: drifts across it
        s = std::make_shared<Song> (*s); s->tracks[1].ownBpm = true; s->tracks[1].bpm = 90;
        o = onsets (renderOffline (s, sr, false, 0, 72000)); show (o);
        CHECK ((same (o, std::vector<int> { 0, 32000, 64000 })));                      // its own 90 BPM
        s = std::make_shared<Song> (*s); s->bpm = 200;
        CHECK ((same (onsets (renderOffline (s, sr, false, 0, 72000)), std::vector<int> { 0, 32000, 64000 })));
    }
    std::cout << "Automated lane tempo\n";
    {
        auto s = base (impulse()); auto p = std::make_shared<Pattern> (8);
        for (int l = 0; l < 8; ++l) p->tracks[0].cell (l, 0) = { 60, 0, -1, 0 };
        p->tracks[0].curves[pTempo] = { { 0, 0.5f }, { 8, 1.0f } }; s->patterns[0] = p; s->tracks[0].sync = false; // x1 rising to x4
        const double ln2 = std::log (2.0); std::vector<int> want; // dt/dl = 6000 * 2^(-l/4)
        for (int l = 0; l < 8; ++l) want.push_back ((int) std::round (6000 * 4 / ln2 * (1 - std::pow (2.0, -l / 4.0))));
        auto r = renderOffline (s, sr, false, 0, 30000); auto o = onsets (r); show (o); show (want);
        bool ok = o.size() >= 8; for (size_t i = 0; ok && i < 8; ++i) ok = std::abs (o[i] - want[i]) < 12; CHECK (ok);
        // A bounce of a lane whose tempo moves must line up with its triggers again.
        auto b = bounceTriggers (*s, 0, 0, sr); CHECK (b.warp != nullptr);
        auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio = b.audio; d->buildPeaks();
        auto q = std::make_shared<Pattern> (*p); q->tracks[0].cells.assign (q->tracks[0].cells.size(), {}); Clip c; c.sample = d; c.length = d->length(); c.warp = b.warp; q->tracks[0].overlay (c);
        auto g = std::make_shared<Song> (*s); g->patterns[0] = q; auto o2 = onsets (renderOffline (g, sr, false, 0, 26500), 0.25f); show (o2);
        ok = o2.size() >= 7; for (int x : o2) { bool near_ = false; for (int y : o) near_ |= std::abs (x - y) < 3; ok &= near_; } CHECK (ok);
        // The same through the live recorder.
        Rig rig; rig.e.prepare (sr, 256); auto h = std::make_shared<Song> (*s); h->tracks[0].recordOwnOutput = true; rig.e.setSong (h); rig.e.ensureTakes (3, 60000);
        rig.e.armed[0] = true; rig.e.recording = true; rig.e.play(); rig.run (30000, 256); rig.e.stop(); rig.run (256, 256);
        Take* k = nullptr; for (auto& x : rig.e.takes) if (x.load() && x.load()->state == Take::done && x.load()->startLine == 0 && ! k) k = x.load();
        CHECK (k != nullptr && k->moved && std::abs (k->lines - 8.0) < 0.01);
        auto mids = juce::File::createTempFile ("mid2"); CHECK (exportMidi (*s, mids) == 1); juce::MidiFile mf; auto fs = mids.getChildFile ("01 Track 1.mid").createInputStream(); mf.readFrom (*fs);
        double at3 = -1; int nth = 0; for (auto* e : *mf.getTrack (0)) if (e->message.isNoteOn() && nth++ == 3) at3 = e->message.getTimeStamp();
        CHECK (std::abs (at3 / 240 * 6000 - want[3]) < 40); mids.deleteRecursively();
    }
    std::cout << "Song order with uneven pattern lengths\n";
    {
        auto s = base (impulse()); auto a = std::make_shared<Pattern> (3), b = std::make_shared<Pattern> (5);
        a->tracks[0].cell (0, 0) = { 60, 0, -1, 0 }; b->tracks[0].cell (4, 0) = { 60, 0, -1, 0 };
        s->patterns = { a, b }; s->order = { 0, 1, 0 };
        for (double bpm : { 120.0, 133.7 })
        {
            s->bpm = bpm; const double spl = samplesPerLine (*s, sr);
            auto o = onsets (renderOffline (std::make_shared<Song> (*s), sr, true, 0, (juce::int64) (22 * spl)), 0.5f); show (o);
            std::vector<double> want { 0, 7, 8, 11, 18, 19 }; bool ok = o.size() == want.size();
            for (size_t i = 0; ok && i < want.size(); ++i) ok = std::abs (o[i] - want[i] * spl) <= 1.01;
            CHECK (ok);
        }
    }
    std::cout << "Recording input to the audio lane, with latency compensation and loop passes\n";
    {
        auto s = base (impulse()); s->patterns[0] = std::make_shared<Pattern> (4); // 24000-sample loop
        Rig r; r.e.prepare (sr, 480); r.e.setSong (s); r.e.ensureTakes (3, 30000);
        const int lat = 700; r.e.recordLatency = lat; r.e.armed[0] = true; r.e.recording = true; r.e.play();
        // The player hits line 2 exactly (sample 12000 of each pass); it arrives `lat` later.
        auto in = [&] (int i) { return (i - lat) % 24000 == 12000 && i > lat ? 1.0f : 0.0f; };
        r.run (24000 * 2 + 9600, 480, in);
        r.e.stop(); r.run (480, 480);
        std::vector<Take*> done; for (auto& k : r.e.takes) if (auto* x = k.load(); x && x->state == Take::done) done.push_back (x);
        CHECK (done.size() == 3);
        CHECK (done[0]->count == 24000 && done[0]->startLine == 0.0);
        CHECK (done[0]->audio.getSample (0, 12000) == 1.0f && done[1]->audio.getSample (0, 12000) == 1.0f);
        // Turn it into a clip and play it back on the grid.
        auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio.makeCopyOf (done[0]->audio); d->buildPeaks();
        auto p = std::make_shared<Pattern> (4); Clip c; c.sample = d; c.length = 24000; c.samplesPerLine = done[0]->samplesPerLine; p->tracks[0].overlay (c);
        auto g = std::make_shared<Song> (*s); g->patterns[0] = p;
        auto o = onsets (renderOffline (g, sr, false, 0, 48000)); show (o);
        CHECK ((same (o, std::vector<int> { 12000, 36000 })));
        g->bpm = 60; o = onsets (renderOffline (g, sr, false, 0, 48000), 0.99f);
        CHECK (o.size() == 1 && o[0] == 24000); // audio stays on its line at half tempo
    }
    std::cout << "Live notes: quantise and no double trigger\n";
    {
        auto s = base (impulse()); s->patterns[0] = std::make_shared<Pattern> (4);
        Rig r; r.e.prepare (sr, 500); r.e.setSong (s); r.e.recording = true; r.e.play(); r.run (5500, 500);
        r.midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), 100); r.run (500, 500); // 5600: just before line 1
        NoteEvent n; CHECK (r.e.popNote (n) && n.line == 1 && n.delay == 0 && n.note == 60);
        auto p = std::make_shared<Pattern> (4); p->tracks[0].cell (1, 0) = { 60, 0, 127, 0 }; auto g = std::make_shared<Song> (*s); g->patterns[0] = p; r.e.setSong (g);
        r.run (30000, 500);
        juce::AudioBuffer<float> v (r.out.getArrayOfWritePointers(), 2, 36000); auto o = onsets (v); show (o);
        CHECK ((same (o, std::vector<int> { 5600, 30000 })));
    }
    std::cout << "Looped samples stop\n";
    {
        auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio.setSize (1, 4800); for (int i = 0; i < 4800; ++i) d->audio.setSample (0, i, 0.5f); d->buildPeaks();
        for (int loop : { (int) loopForward, (int) loopPingPong })
        {
            auto s = base (d); auto in = std::make_shared<Instrument> (*s->instruments[0]); in->loop = loop; s->instruments[0] = in; // One-shot left on, as for any new sample
            auto on = juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), off = juce::MidiMessage::noteOff (1, 60);
            Rig r; r.e.prepare (sr, 512); r.e.setSong (s);
            r.midi.addEvent (on, 0); r.run (48000, 512); CHECK (r.out.getMagnitude (40000, 8000) > 0.4f);           // keeps looping while held
            r.midi.addEvent (off, 0); r.run (24000, 512); CHECK (r.out.getMagnitude (60000, 12000) == 0.0f);          // stops on release
            r.midi.addEvent (on, 0); r.run (4800, 512); r.e.midiTrack = 3; r.midi.addEvent (off, 0); r.run (24000, 512); CHECK (r.out.getMagnitude (88000, 12000) == 0.0f); // even if another track is selected first
            r.e.midiTrack = 0; r.midi.addEvent (on, 0); r.run (4800, 512); r.e.stop(); r.run (9600, 512); CHECK (r.out.getMagnitude (108000, 7000) == 0.0f); // Stop ends it too
            auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 60, 0, -1, 0 }; p->tracks[0].cell (4, 0) = { kOff, -1, -1, 0 }; auto g = std::make_shared<Song> (*s); g->patterns[0] = p;
            auto b = renderOffline (g, sr, false, 0, 48000); CHECK (b.getMagnitude (20000, 3000) > 0.4f && b.getMagnitude (30000, 18000) == 0.0f); // OFF in a pattern
        }
        for (double a : { 0.0, 0.5, 0.9995 }) for (int loop : { 1, 2 }) { auto s = base (d); auto in = std::make_shared<Instrument> (*s->instruments[0]); in->loop = loop; in->loopStart = a; in->loopEnd = std::min (1.0, a + 0.0005); s->instruments[0] = in; auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 127, 0, -1, 0 }; s->patterns[0] = p; renderOffline (s, sr, false, 0, 48000); } // tiny loops, high notes: must not hang
    }
    std::cout << "Automation, touch override, filter\n";
    {
        auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio.setSize (1, 48000); for (int i = 0; i < 48000; ++i) d->audio.setSample (0, i, 0.5f); d->buildPeaks();
        auto s = base (d); auto p = std::make_shared<Pattern> (8); p->tracks[0].cell (0, 0) = { 60, 0, -1, 0 };
        p->tracks[0].curves[pVolume] = { { 0, 0.0f }, { 4, 0.8f } }; s->patterns[0] = p;
        auto b = renderOffline (s, sr, false, 0, 40000);
        CHECK (std::abs (b.getSample (0, 12000) - 0.125f) < 0.004f); // half way up a squared fader
        CHECK (std::abs (b.getSample (0, 30000) - 0.5f) < 0.001f);
        Rig r; r.e.prepare (sr, 512); r.e.setSong (s); r.e.touched[0] = 1 << pVolume; r.e.play(); r.run (12000, 512);
        CHECK (std::abs (r.out.getSample (0, 11000) - 0.5f) < 0.001f);
        Curve c { { 0, 0 }, { 1, 1 }, { 2, 0 }, { 5, 1 } }; writeCurve (c, 0.5, 2.5, 0.3f); CHECK (c.size() == 3 && c[1].line == 2.5);
    }
    std::cout << "Host sync\n";
    {
        auto s = base (impulse()); auto p = std::make_shared<Pattern> (4); p->tracks[0].cell (0, 0) = { 60, 0, -1, 0 }; s->patterns[0] = p;
        auto own = std::make_unique<Engine>(); auto& e = *own; e.prepare (sr, 512); e.setSong (s); juce::AudioBuffer<float> o (2, 512), in (2, 512), all (2, 512 * 100); in.clear(); juce::MidiBuffer m;
        for (int b = 0; b < 100; ++b) { HostInfo h { true, true, 100.0, b * 512 / sr * 100.0 / 60.0 }; e.process (o, in, m, h); for (int c = 0; c < 2; ++c) all.copyFrom (c, b * 512, o, c, 0, 512); }
        auto on = onsets (all); show (on); CHECK ((same (on, std::vector<int> { 0, 28800 })));
        HostInfo h { true, false, 100.0, 0 }; e.process (o, in, m, h); CHECK (! e.playing);
    }
    std::cout << "Bounce, slices, save and load, MIDI export\n";
    {
        auto s = starterSong (true);
        auto b = bounceTriggers (*s, 0, 0, sr); CHECK (b.audio.getMagnitude (0, b.audio.getNumSamples()) > 0.3f);
        auto noise = std::make_shared<SampleData>(); noise->rate = 48000; noise->name = "n"; noise->audio.setSize (2, 12000); { juce::Random q (5); for (int k = 0; k < 24000; ++k) noise->audio.setSample (k & 1, k / 2, q.nextFloat() * 0.4f - 0.2f); } noise->buildPeaks(); auto i = std::make_shared<Instrument>(); i->name = "n"; i->sample = noise; i->root = 40; i->slices = { 0, 5000, 9000 }; s->instruments.push_back (i); s->tracks[4].cols = 1;
        auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[4].cell (3, 0) = { 37, 4, -1, 0 }; Clip c; c.sample = noise; c.length = 5000; c.samplesPerLine = 4000; c.startLine = 2; p->tracks[4].overlay (c); s->patterns[0] = p;
        juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false);
        auto g = loadSong (mi); CHECK (g != nullptr);
        auto x = renderOffline (s, sr, true, 0, 200000), y = renderOffline (g, sr, true, 0, 200000); float diff = 0;
        for (int k = 0; k < 200000; ++k) diff = std::max (diff, std::abs (x.getSample (0, k) - y.getSample (0, k)));
        CHECK (diff < 1.0e-6f && x.getMagnitude (0, 200000) > 0.2f);
        std::cout << "        mix peak " << x.getMagnitude (0, 200000) << "\n";
        juce::MemoryInputStream junk ("not a project", 13, false); CHECK (loadSong (junk) == nullptr);
        auto dir = juce::File::createTempFile ("mid"); CHECK (exportMidi (*s, dir) == 5);
        juce::MidiFile mf; auto fs = dir.getChildFile ("03 Hat.mid").createInputStream(); CHECK (fs && mf.readFrom (*fs));
        int ons = 0; double lastOn = 0; auto* seq = mf.getTrack (0); for (auto* e : *seq) if (e->message.isNoteOn()) { ++ons; lastOn = e->message.getTimeStamp(); if (e->noteOffObject == nullptr) ++failures; }
        std::cout << "        hat notes " << ons << ", last at tick " << lastOn << "\n"; CHECK (lastOn < 64 * 240 && ons > 48);
        dir.deleteRecursively();
    }
    std::cout << "Effects\n";
    {
        using V = std::vector<std::pair<int, float>>;
        auto fx = [] (Song& s, int t, int c, int type, V v = {}, int target = 1) { auto x = makeFx (type, s.nextFx++, c != 0); for (auto [k, y] : v) x.v[(size_t) k] = y; x.target = target; s.chain (t, c).push_back (x); return x.id; };
        auto song = [&] (std::function<void (Song&, Pattern&)> f, SamplePtr smp = {}, int lines = 64) { auto s = base (smp ? smp : impulse()); auto p = std::make_shared<Pattern> (lines); p->tracks[0].cell (0, 0) = { 60, 0, -1, 0 }; f (*s, *p); s->patterns[0] = p; return s; };
        auto play = [&] (std::function<void (Song&, Pattern&)> f, int frames = 48000, SamplePtr smp = {}) { return renderOffline (song (f, smp), sr, false, 0, frames); };
        auto diff = [] (const juce::AudioBuffer<float>& x, const juce::AudioBuffer<float>& y, float g = 1) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < std::min (x.getNumSamples(), y.getNumSamples()); ++i) d = std::max (d, std::abs (x.getSample (c, i) - g * y.getSample (c, i))); return d; };
        auto tone = [&] (double w, float a = 0.3f) { auto d = std::make_shared<SampleData>(); d->rate = sr; d->audio.setSize (1, 48000); for (int i = 0; i < 48000; ++i) d->audio.setSample (0, i, a * (float) std::sin (i * w)); d->buildPeaks(); return d; };
        auto sine = tone (0.02);
        auto dry = play ([] (Song&, Pattern&) {});
        CHECK (dry.getSample (0, 0) == 1.0f && dry.getMagnitude (1, 47999) == 0.0f);
        bool same0 = true; for (int ty = 0; ty < kFxTypes; ++ty) same0 &= diff (dry, play ([&] (Song& s, Pattern&) { fx (s, 0, 0, ty); s.tracks[0].fx[0][0].on = false; })) == 0; CHECK (same0); // switched off = untouched
        auto echo = [&] (int n, int d, double own) { return play ([=] (Song& s, Pattern&) { auto& t = s.tracks[0]; t.num = n; t.den = d; if (own > 0) { t.ownBpm = true; t.bpm = own; } fx (s, 0, 0, fxDelay, { { 0, 0.2f }, { 1, 0.5f }, { kMix, 1 } }); }); };
        auto a = onsets (echo (1, 1, 0), 0.25f), b = onsets (echo (3, 2, 0), 0.25f), c = onsets (echo (1, 1, 90), 0.25f);
        CHECK (a.size() >= 2 && std::abs (a[1] - 6000) <= 1); CHECK (b.size() >= 2 && std::abs (b[1] - 4000) <= 1); CHECK (c.size() >= 2 && std::abs (c[1] - 8000) <= 1);
        auto thrown = play ([&] (Song& s, Pattern& p) { p.tracks[0].cell (4, 0) = { 60, 0, -1, 0 }; const int id = fx (s, 0, 0, fxDelay, { { 0, 0.2f }, { 1, 0 } }); p.tracks[0].curves[fxKey (id, kMix)] = { { 0, 1 }, { 1, 1 }, { 1.01, 0 } }; });
        CHECK (thrown.getMagnitude (5990, 20) > 0.9f && thrown.getMagnitude (29990, 20) < 0.01f); // automating a send throws one hit

        std::cout << " stacking and parallel paths\n";
        auto df = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxDrive, { { 0, 0.8f } }); fx (s, 0, 0, fxFilter, { { 0, 0.4f } }); }, 40000, sine), fd = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxFilter, { { 0, 0.4f } }); fx (s, 0, 0, fxDrive, { { 0, 0.8f } }); }, 40000, sine);
        CHECK (diff (df, fd) > 0.01f); // order matters
        auto clean = play ([] (Song&, Pattern&) {}, 40000, sine);
        CHECK (diff (play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend); }, 40000, sine), clean, 2) < 1e-6f);              // send to an empty path, joined at the end: doubles
        CHECK (diff (play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend, { { 0, 0 } }); }, 40000, sine), clean) < 1e-6f);     // dry 0: moved, not copied
        CHECK (diff (play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend, {}, 1); fx (s, 0, 0, fxSend, { { 0, 0 } }, 2); fx (s, 0, 0, fxReturn, { { kMix, 0.5f } }, 1); fx (s, 0, 0, fxReturn, { { kMix, 1 } }, 2); }, 40000, sine), clean, 1.5f) < 1e-6f); // three-way split, collected by level
        const auto low = V { { 0, 0.35f }, { 1, 0 } }, high = V { { 0, 0.35f }, { 1, 0 }, { 2, 0.6f } };
        auto notchlike = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend, { { 0, 0 } }, 1); fx (s, 0, 1, fxFilter, low); }, 40000, sine), serial = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxFilter, low); }, 40000, sine);
        CHECK (diff (notchlike, serial) < 1e-5f); // the same effect on a path gives the same sound
        CHECK (diff (play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend, {}, 3); }, 40000, sine), clean, 2) < 1e-5f);          // shared return
        CHECK (play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend, {}, 3); s.tracks[0].mute = true; }, 40000, sine).getMagnitude (0, 40000) == 0.0f); // muting the lane mutes its send
        CHECK (diff (play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxSend, {}, 3); fx (s, 0, 3, fxSend, { { 0, 0 } }, 5); }, 40000, sine), clean, 2) < 1e-5f); // return feeding a later return
        auto twoLanes = song ([&] (Song& s, Pattern& p) { p.tracks[1].cell (4, 0) = { 60, 0, -1, 0 }; for (int t : { 0, 1 }) fx (s, t, 0, fxSend, { { 0, 0 } }, 4); const int d = fx (s, 0, 4, fxDelay, { { 0, 0.2f }, { 1, 0 } }); p.tracks[5].curves[fxKey (d, kMix)] = { { 0, 1 }, { 2, 1 }, { 2.01, 0 } }; });
        auto tl2 = onsets (renderOffline (twoLanes, sr, false, 0, 48000), 0.3f); show (tl2); CHECK (same (tl2, { 6000 })); // both lanes share one delay; lane 6 automates it

        std::cout << " cabinet\n";
        auto rate = [&] (double hz, V v) { auto x = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxCab, v); }, 40000, tone (hz * 2 * juce::MathConstants<double>::pi / sr)); return 20 * std::log10 (x.getRMSLevel (0, 10000, 30000) / 0.2121f); };
        for (int m = 0; m < 5; ++m) { const V v { { 0, (m + 0.5f) / 6 } }; std::cout << "        model " << m << ": 40 Hz " << rate (40, v) << "  120 Hz " << rate (120, v) << "  500 Hz " << rate (500, v) << "  2.7k " << rate (2700, v) << "  8k " << rate (8000, v) << " dB\n"; CHECK (rate (8000, v) < rate (2700, v) - 15); }
        CHECK (rate (3500, { { 0, 0.4f }, { 1, 1 } }) < rate (3500, { { 0, 0.4f }, { 1, 0 } }) - 4); // edge of the cone is darker
        auto ir = std::make_shared<SampleData>(); ir->rate = sr; ir->audio.setSize (1, 5000); juce::Random rnd (3); double en = 0; for (int i = 0; i < 5000; ++i) { const float y = (rnd.nextFloat() * 2 - 1) * std::exp (-i / 900.0f) * (i > 4500 ? (5000 - i) / 500.0f : 1.0f); ir->audio.setSample (0, i, y); }
        auto cabSong = song ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxCab, { { 0, 1 }, { 3, 0 }, { 4, 1 } }); s.tracks[0].fx[0][0].ir = ir; });
        for (int i = 0; i < 5000; ++i) { const float y = ir->audio.getSample (0, i) * (i > 4500 ? (5000 - i) / 500.0f : 1.0f); en += (double) ir->audio.getSample (0, i) * ir->audio.getSample (0, i); juce::ignoreUnused (y); }
        auto h = renderOffline (cabSong, sr, false, 0, 9000); double dot = 0, e1 = 0, e2 = 0; for (int i = 0; i < 4400; ++i) { const double x = ir->audio.getSample (0, i) / std::sqrt (en), y = h.getSample (0, i); dot += x * y; e1 += x * x; e2 += y * y; }
        std::cout << "        own file: match " << dot / std::sqrt (e1 * e2) << ", level " << std::sqrt (e2 / e1) << "\n"; CHECK (dot / std::sqrt (e1 * e2) > 0.97 && std::abs (std::sqrt (e2 / e1) - 1) < 0.1); // lined up to the sample: no latency
        CHECK (h.getMagnitude (6000, 3000) < 0.02f);

        std::cout << " limits and edits\n";
        juce::Random dice (11); float worst = 0; bool finite = true;
        for (int round = 0; round < 60; ++round)
        {
            auto s = song ([&] (Song& g, Pattern& p) { for (int i = 0; i < 6; ++i) { const int ty = dice.nextInt (kFxTypes), path = dice.nextInt (3); V v; for (int k = 0; k < 8; ++k) v.push_back ({ k, dice.nextInt (3) == 0 ? (float) dice.nextInt (2) : dice.nextFloat() }); const int id = fx (g, 0, path, ty, v, 1 + dice.nextInt (6)); g.tracks[0].fx[(size_t) path].back().ir = ir; p.tracks[0].curves[fxKey (id, dice.nextInt (8))] = { { 0, dice.nextFloat() }, { 3, dice.nextFloat() }, { 3.001, dice.nextFloat() } }; } fx (g, 0, 3, fxReverb); }, round % 2 ? sine : tone (0.3, 1.0f));
            auto x = renderOffline (s, sr, false, 0, 30000); for (int i = 0; i < 30000; ++i) finite &= std::isfinite (x.getSample (0, i)) && std::isfinite (x.getSample (1, i)); worst = std::max (worst, x.getMagnitude (0, 30000));
        }
        std::cout << "        60 random racks, loudest peak " << worst << "\n"; CHECK (finite && worst < 3000);
        for (int ty = 0; ty < fxSend; ++ty) for (float e : { 0.0f, 1.0f }) { V v; for (int k = 0; k < 6; ++k) v.push_back ({ k, e }); v.push_back ({ kMix, 1 }); auto x = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, ty, v); }, 480000, sine); const bool ok2 = std::isfinite (x.getMagnitude (0, 480000)) && x.getMagnitude (400000, 80000) <= std::max (1.0f, x.getMagnitude (0, 400000)) * 1.2f; if (! ok2) { std::cout << "  FAIL  " << fxSpec (ty).name << " at " << e << " peak " << x.getMagnitude (0, 480000) << "\n"; ++failures; } }
        for (int ty : { (int) fxDrive, (int) fxFilter, (int) fxDelay, (int) fxReverb, (int) fxCab }) { auto x = play ([&] (Song& s, Pattern& p) { const int id = fx (s, 0, 0, ty); p.tracks[0].curves[fxKey (id, kMix)] = { { 0, 0 }, { 2, 1 }, { 4, 0 } }; }, 40000, sine); float jump = 0; for (int i = 1; i < 40000; ++i) jump = std::max (jump, std::abs (x.getSample (0, i) - x.getSample (0, i - 1))); if (jump > 0.12f) { std::cout << "  FAIL  click in " << fxSpec (ty).name << " " << jump << "\n"; ++failures; } }
        {
            Rig g; g.e.prepare (sr, 256); auto s = song ([&] (Song& x, Pattern&) { fx (x, 0, 0, fxDelay, { { 0, 0.2f }, { 1, 0 }, { kMix, 1 } }); }); g.e.setSong (s); g.e.play(); g.run (3000, 256);
            auto s2 = std::make_shared<Song> (*s); s2->tracks[0].fx[0].insert (s2->tracks[0].fx[0].begin(), makeFx (fxEq, 50)); s2->bpm = 120; g.e.setSong (s2); g.run (4000, 256);
            CHECK (g.out.getMagnitude (0, 5990, 20) > 0.9f); // adding an effect while playing does not cut the echo
        }
        {
            Rig g; g.e.prepare (sr, 256); auto dc = std::make_shared<SampleData>(); dc->rate = sr; dc->audio.setSize (1, 100000); for (int i = 0; i < 100000; ++i) dc->audio.setSample (0, i, 0.5f); g.e.setSong (song ([] (Song&, Pattern&) {})); g.e.audition (dc);
            g.e.capturing = true; g.e.captureActive = Engine::fromOutput; g.e.play(); g.run (12000, 256); std::vector<float> l, r; g.e.readCapture (l, r);
            CHECK (l.size() == 12000 && l[0] == 1.0f && std::abs (l[9000]) < 1e-6f && g.out.getSample (0, 9000) > 0.3f); // recorder hears the song, not the browser
            CHECK (g.e.captureLine == 0.0 && std::abs (g.e.captureLinc - 1 / 6000.0) < 1e-9 && g.e.auditioning); g.e.audition (nullptr); g.run (256, 256); CHECK (! g.e.auditioning);
            g.e.capturing = false; g.run (256, 256); g.e.captureActive = Engine::fromInput; g.e.capturing = true; l.clear(); r.clear(); g.e.readCapture (l, r); l.clear(); r.clear(); g.run (1000, 256, [] (int i) { return (float) (i % 7); }); g.e.readCapture (l, r); CHECK (l.size() == 1000 && l[3] == (float) ((12512 + 3) % 7));
        }
        auto lv = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxCrush, { { 0, 0.8f } }); }, 40000, sine); std::vector<float> u; for (int i = 1000; i < 39000; ++i) u.push_back (lv.getSample (0, i)); std::sort (u.begin(), u.end()); u.erase (std::unique (u.begin(), u.end(), [] (float x, float y) { return std::abs (x - y) < 1.0e-4f; }), u.end()); CHECK (u.size() < 60);
        auto comp = play ([&] (Song& s, Pattern&) { fx (s, 0, 0, fxComp, { { 0, 0.6f }, { 1, 1 } }); }, 40000, tone (0.05, 1.0f)); std::cout << "        compressor: 0 dB in, " << 20 * std::log10 (comp.getMagnitude (20000, 10000)) << " dB out at -20 threshold\n"; CHECK (comp.getMagnitude (20000, 10000) < 0.2f);

        std::cout << " saving\n";
        auto full = starterSong (true); full->tracks[4].fx[0].push_back (makeFx (fxCab, full->nextFx++)); full->tracks[4].fx[0][0].ir = ir; full->returns[1].level = 0.3f;
        juce::MemoryOutputStream mo; saveSong (*full, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto back = loadSong (mi);
        CHECK (back && back->nextFx == full->nextFx && back->tracks[1].fx[1].size() == 2 && back->returns[0].fx.size() == 2 && back->returns[1].level == 0.3f && back->tracks[4].fx[0][0].ir && back->tracks[4].fx[0][0].ir->length() == 5000);
        if (back) CHECK (diff (renderOffline (full, sr, true, 0, 300000), renderOffline (back, sr, true, 0, 300000)) < 1e-5f);
        { auto d = renderOffline (starterSong (true), sr, true, 0, 600000); std::cout << "        demo peak " << d.getMagnitude (0, 600000) << "\n"; CHECK (d.getMagnitude (0, 600000) < 1.0f); }
        const juce::File v02 (juce::SystemStats::getEnvironmentVariable ("TWINLANE_V02", {}).isEmpty() ? "/nonexistent" : juce::SystemStats::getEnvironmentVariable ("TWINLANE_V02", {}));
        if (v02.getChildFile ("song.twinlane").existsAsFile())
        {
            juce::FileInputStream in (v02.getChildFile ("song.twinlane")); auto o = loadSong (in); auto w = loadAudioFile (v02.getChildFile ("song.wav")); CHECK (o && w && o->tracks[1].fx[0].size() == 2 && o->tracks[3].fx[0].size() == 2);
            auto x = renderOffline (o, sr, true, 0, w->length()); double d = 0, p = 0; for (int i = 0; i < w->length(); ++i) { d += std::pow (x.getSample (0, i) - w->audio.getSample (0, i), 2); p += std::pow (w->audio.getSample (0, i), 2); }
            
            std::cout << "        0.2 project: difference " << 10 * std::log10 (d / p) << " dB\n"; double q = 0; for (int i = 0; i < w->length(); ++i) q += std::pow (x.getSample (0, i), 2); CHECK (d / p < 0.05 && std::abs (10 * std::log10 (q / p)) < 0.2); // what is left is which samples the crusher holds
        }
        auto s = song ([&] (Song& g, Pattern& p) { p = Pattern (4); p.tracks[0].cell (3, 0) = { 60, 0, -1, 0 }; fx (g, 0, 0, fxReverb, { { kMix, 0.5f } }); }); auto dir = juce::File::createTempFile ("stems"); CHECK (exportStems (*s, dir, sr) == 2);
        auto w = loadAudioFile (dir.getChildFile ("00 Mix.wav")); CHECK (w && w->length() > 30000 && w->length() < 24000 + 12 * 48000); dir.deleteRecursively();
    }
    std::cout << "Modular synth\n";
    {
        auto song = [&] (InstPtr in, int note, int len = 8, int col2 = -1) { auto s = std::make_shared<Song>(); s->bpm = 120; s->instruments = { in }; auto p = std::make_shared<Pattern> (128); p->tracks[0].cell (0, 0) = { note, 0, 127, 0 }; p->tracks[0].cell (len, 0) = { kOff, -1, -1, 0 }; if (col2 > 0) { s->tracks[0].cols = 2; p->tracks[0].cell (0, 1) = { col2, 0, 127, 0 }; p->tracks[0].cell (len, 1) = { kOff, -1, -1, 0 }; } s->patterns[0] = p; return s; };
        auto patch = [] (std::function<void (SynthPatch&)> f) { auto sp = std::make_shared<SynthPatch>(); f (*sp); auto i = std::make_shared<Instrument>(); i->synth = sp; i->oneShot = false; return i; };
        auto finiteAll = [] (const juce::AudioBuffer<float>& b) { for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; };
        // Frequency by normalised autocorrelation, refined between samples.
        auto freq = [&] (const juce::AudioBuffer<float>& b, int from, double guess)
        {
            const int n = 8000, lo = (int) (sr / guess * 0.8), hi = (int) (sr / guess * 1.25); std::vector<double> c ((size_t) hi + 2); const float* d = b.getReadPointer (0, from); int best = lo;
            for (int L = lo - 1; L <= hi + 1; ++L) { double s = 0, e = 1e-12; for (int i = 0; i < n; ++i) { s += d[i] * d[i + L]; e += d[i + L] * d[i + L]; } c[(size_t) L] = s / std::sqrt (e); } for (int L = lo; L <= hi; ++L) if (c[(size_t) L] > c[(size_t) best]) best = L;
            const double a = c[(size_t) best - 1], m = c[(size_t) best], z = c[(size_t) best + 1]; return sr / (best + 0.5 * (a - z) / (a - 2 * m + z));
        };
        for (int k = 0; k < synthPresetNames().size(); ++k)
        {
            const bool ext = k == 11 || k == 12 || (k >= 14 && k <= 17), drum = k >= 8 && k <= 10; auto s = song (makeSynth (k), 60);
            Rig g; g.e.prepare (sr, 512); g.e.setSong (s); g.e.play(); g.run (48000 * 12, 512, ext ? std::function<float (int)> ([] (int i) { return 0.3f * (float) std::sin (i * 0.03); }) : std::function<float (int)>());
            juce::AudioBuffer<float> v (g.out.getArrayOfWritePointers(), 2, 48000 * 12); const float pk = v.getMagnitude (0, 60000), late = v.getMagnitude (48000 * 11, 48000);
            std::cout << "        " << synthPresetNames()[k].paddedRight (' ', 16) << " peak " << pk << "  rms " << v.getRMSLevel (0, 2000, drum ? 6000 : 40000) << "\n";
            const bool ok = finiteAll (v) && late == 0 && (k == 13 ? pk == 0 : pk > 0.08f && pk < 1.3f); if (! ok) { std::cout << "  FAIL  preset " << synthPresetNames()[k] << " late " << late << "\n"; ++failures; }
        }
        for (int shape = 0; shape < 5; ++shape) for (int note : { 45, 69, 81 })
        {
            auto in = patch ([&] (SynthPatch& q) { q.modules = { makeModule (mKeys, 0), makeModule (mOsc, 1), makeModule (mOut, 2) }; q.modules[1].v[0] = (shape + 0.5f) / 5; q.modules[1].v[4] = shape == 4 ? 0.0f : 0.5f; q.cables = { { 1, 0, 2, 0, 1 } }; });
            const double want = 440 * std::pow (2.0, (note - 69) / 12.0), got = freq (renderOffline (song (in, note), sr, false, 0, 40000), 5000, want); if (std::abs (1200 * std::log2 (got / want)) > 3) { std::cout << "  FAIL  osc " << shape << " note " << note << " " << got << " vs " << want << "\n"; ++failures; }
        }
        for (int note : { 40, 52, 64, 76 }) { const double want = 440 * std::pow (2.0, (note - 69) / 12.0), got = freq (renderOffline (song (makeSynth (7), note), sr, false, 0, 40000), 6000, want), cents = 1200 * std::log2 (got / want); std::cout << "        string note " << note << ": " << cents << " cents off\n"; CHECK (std::abs (cents) < 6); }
        { // an envelope opening a VCA, a keyed pitch cable, and cable amounts
            auto in = patch ([&] (SynthPatch& q) { q.modules = { makeModule (mKeys, 0), makeModule (mOsc, 1), makeModule (mOut, 2) }; q.modules[1].v[0] = 0.1f; q.modules[1].v[5] = 0; q.cables = { { 1, 0, 2, 0, 1 }, { 0, 0, 1, 0, 1 } }; });
            CHECK (std::abs (freq (renderOffline (song (in, 72), sr, false, 0, 40000), 5000, 523.25) - 523.25) < 0.8); // Keys > Pitch by cable tracks exactly
            auto one = renderOffline (song (makeSynth (0), 60), sr, false, 0, 40000), two = renderOffline (song (makeSynth (0), 60, 8, 67), sr, false, 0, 40000); CHECK (two.getRMSLevel (0, 5000, 30000) > one.getRMSLevel (0, 5000, 30000) * 1.2f); // chords
        }
        { // automation, live edits while a note is held, and the strip's pitch
            auto s = song (makeSynth (0), 48, 64); int filter = -1; for (auto& m : s->instruments[0]->synth->modules) if (m.type == mFilter) filter = m.id;
            auto bright = [] (const juce::AudioBuffer<float>& b, int from) { double d = 0, e = 0; for (int i = from; i < from + 9000; ++i) { d += std::pow (b.getSample (0, i + 1) - b.getSample (0, i), 2); e += std::pow (b.getSample (0, i), 2); } return d / e; };
            auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[0].curves[synKey (0, filter, 1)] = { { 0, 0.2f }, { 8, 0.2f }, { 16, 0.95f } }; auto a = std::make_shared<Song> (*s); a->patterns[0] = p; auto x = renderOffline (a, sr, false, 0, 130000); CHECK (bright (x, 110000) > bright (x, 30000) * 5);
            Rig g; g.e.prepare (sr, 256); g.e.setSong (s); g.e.play(); g.run (48000, 256); auto q = std::make_shared<SynthPatch> (*s->instruments[0]->synth); q->find (filter)->v[1] = 0.05f; const int eq = q->freeId(); q->modules.push_back (makeModule (mShaper, eq)); auto in = std::make_shared<Instrument> (*s->instruments[0]); in->synth = q; auto s2 = std::make_shared<Song> (*s); s2->instruments[0] = in; g.e.setSong (s2); g.run (48000, 256);
            juce::AudioBuffer<float> v (g.out.getArrayOfWritePointers(), 2, 96000); CHECK (bright (v, 80000) < bright (v, 30000) * 0.5 && v.getMagnitude (60000, 30000) > 0.02f); // the held note follows the knob
            auto s3 = std::make_shared<Song> (*s2); s3->instruments[0] = nullptr; g.e.setSong (s3); g.run (9600, 256); CHECK (g.out.getMagnitude (0, 97000, 8000) == 0.0f); // removing the synth ends it
        }
        { juce::MidiBuffer m; Rig g; g.e.prepare (sr, 256); g.e.setSong (song (makeSynth (3), 60)); for (int n = 40; n < 60; ++n) g.midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); g.run (24000, 256); for (int n = 40; n < 60; ++n) g.midi.addEvent (juce::MidiMessage::noteOff (1, n), 0); g.run (48000 * 5, 256); CHECK (g.out.getMagnitude (0, 5000, 10000) > 0.1f && g.out.getMagnitude (0, 24000 + 48000 * 4, 48000) == 0.0f); } // twenty keys at once, none stuck
        juce::Random d (21); bool ok = true; float worst = 0;
        for (int round = 0; round < 150; ++round) // any patch at all, loops included, stays finite and ends
        {
            auto in = patch ([&] (SynthPatch& q) { q.modules.push_back (makeModule (mOut, 0)); const int n = 3 + d.nextInt (12); for (int i = 1; i <= n; ++i) { q.modules.push_back (makeModule (d.nextInt (kModTypes), i)); for (auto& v : q.modules.back().v) v = d.nextInt (4) == 0 ? (float) d.nextInt (2) : d.nextFloat(); }
                for (auto& m : q.modules) for (size_t i = 0; i < modSpec (m.type).ins.size(); ++i) { const auto& f = q.modules[(size_t) d.nextInt ((int) q.modules.size())]; if (! modSpec (f.type).outs.empty()) q.cables.push_back ({ f.id, d.nextInt ((int) modSpec (f.type).outs.size()), m.id, (int) i, d.nextFloat() * 2 - 1 }); } });
            auto x = renderOffline (song (in, 30 + d.nextInt (70)), sr, false, 0, 48000 * 2); ok &= finiteAll (x); worst = std::max (worst, x.getMagnitude (0, 48000));
            Rig* g = nullptr; juce::ignoreUnused (g);
        }
        std::cout << "        150 random patches, loudest " << worst << "\n"; CHECK (ok && worst < 8);
        auto s = song (makeSynth (6), 60); s->instruments.push_back (makeSynth (8)); juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto g = loadSong (mi); CHECK (g && g->instruments[0]->synth && g->instruments[1]->synth->cables.size() == s->instruments[1]->synth->cables.size());
        if (g) { auto x = renderOffline (s, sr, false, 0, 60000), y = renderOffline (g, sr, false, 0, 60000); float df = 0; for (int i = 0; i < 60000; ++i) df = std::max (df, std::abs (x.getSample (0, i) - y.getSample (0, i))); CHECK (df < 1e-6f); }
        CHECK (starterSong (false)->instruments.size() == 1);
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto heavy = song (makeSynth (3), 60, 100); for (int t = 0; t < 8; ++t) { heavy->tracks[(size_t) t].cols = 4; auto p = std::make_shared<Pattern> (*heavy->patterns[0]); for (int c = 0; c < 4; ++c) p->tracks[(size_t) t].cell (0, c) = { 48 + c * 4 + t, 0, 100, 0 }; heavy->patterns[0] = p; } renderOffline (heavy, sr, false, 0, 48000 * 2);
        std::cout << "        32 pad voices: " << (juce::Time::getMillisecondCounterHiRes() - t0) / 20 << "% of one core here\n";
    }
    std::cout << "Audio past the end of a pattern\n";
    {
        // A clip holding impulses at chosen lines (6000 samples each), so every hit shows where it landed.
        auto clip = [] (double start, std::vector<double> hits, double lines) { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, (int) (lines * 6000)); d->audio.clear(); for (double h : hits) d->audio.setSample (0, (int) (h * 6000), 1.0f); d->buildPeaks(); Clip c; c.sample = d; c.length = d->length(); c.samplesPerLine = 6000; c.startLine = c.origin = start; return c; };
        auto song = [&] (int mode, int to, bool end, std::vector<int> order, Clip c, std::vector<int> lens = { 4, 4, 8 }) { auto s = std::make_shared<Song>(); s->bpm = 120; s->patterns.clear(); for (int n : lens) s->patterns.push_back (std::make_shared<Pattern> (n)); auto p = std::make_shared<Pattern> (*s->patterns[0]); p->tracks[0].clips = { c }; s->patterns[0] = p; s->order = order; auto& tr = s->tracks[0]; tr.overflow = mode; tr.sendTo = to; tr.sendToEnd = end; return s; };
        auto hits = [&] (SongPtr s, bool songMode, double lines) { auto o = onsets (renderOffline (s, sr, songMode, 0, (juce::int64) (lines * 6000)), 0.5f); std::vector<int> r2; for (int x : o) r2.push_back ((int) std::lround (x / 60.0)); show (r2); return r2; }; // in hundredths of a line
        using H = std::vector<int>;
        const auto c = clip (2, { 1, 3, 4.5 }, 5); // lines 3, 5, 6.5 of a 4-line pattern: two hits lie past the end
        CHECK (hits (song (ovStay, 0, false, { 0, 1 }, c), true, 8) == (H { 300 }));
        CHECK (hits (song (ovWrap, 0, false, { 0, 1 }, c), true, 8) == (H { 100, 250, 300 }));
        CHECK (hits (song (ovWrap, 0, false, { 0 }, c), false, 8) == (H { 100, 250, 300, 500, 650, 700 }));
        CHECK (hits (song (ovSend, 0, false, { 0, 1 }, c), true, 8) == (H { 300, 500, 650 }));
        CHECK (hits (song (ovSend, 0, false, { 0, 0, 1 }, c), true, 12) == (H { 300, 500, 650, 700, 900, 1050 }));
        CHECK (hits (song (ovSend, 0, false, { 0 }, c), false, 8) == (H { 300, 500, 650, 700 }));                  // looping one pattern: it flows into the next time round
        CHECK (hits (song (ovSend, 2, false, { 0, 2, 1 }, c), true, 16) == (H { 300, 1300, 1450 }));               // pattern 2, start
        CHECK (hits (song (ovSend, 3, true, { 0, 1, 2 }, c), true, 16) == (H { 300, 1400, 1550 }));                // pattern 3, end: the last half line of the clip touches line 16
        CHECK (hits (song (ovSend, 3, false, { 0, 1, 2 }, c), true, 16) == (H { 300, 900, 1050 }));
        CHECK (hits (song (ovSend, 1, false, { 0, 1 }, c), true, 8) == (H { 100, 250, 300 }));                    // its own number: same as wrap
        CHECK (hits (song (ovSend, 9, false, { 0, 1 }, c), true, 8) == (H { 300 }));                              // a pattern that does not exist
        const auto lng = clip (0, { 1, 5, 9, 13 }, 14); CHECK (hits (song (ovSend, 0, false, { 0, 1, 1, 2 }, lng), true, 20) == (H { 100, 500, 900, 1300 })); // across several blocks
        { auto s = song (ovSend, 0, false, { 0, 1 }, c); s->tracks[0].num = 2; CHECK (hits (s, true, 8) == (H { 150, 250, 325, 350, 450, 525 })); } // a lane at double speed plays twice per block
        { auto s = song (ovSend, 0, false, { 0, 1 }, c); s->tracks[0].mute = true; CHECK (hits (s, true, 8).empty()); s->tracks[0].mute = false; s->tracks[0].audio = false; CHECK (hits (s, true, 8).empty()); }
        { // starting in the second block picks up what the first left ringing; Stop ends it; deleting the clip meanwhile is safe
            auto s = song (ovSend, 0, false, { 0, 1 }, c); Rig g; g.e.prepare (sr, 512); g.e.setSong (s); g.e.songMode = true; g.e.seqPos = 1; g.e.play(); g.run (6000 * 2, 512); juce::AudioBuffer<float> v (g.out.getArrayOfWritePointers(), 2, 12000); CHECK (same (onsets (v), { 6000 }));
            auto s2 = std::make_shared<Song> (*s); s2->patterns[0] = std::make_shared<Pattern> (4); s.reset(); g.e.setSong (s2); g.run (6000, 512); CHECK (g.out.getMagnitude (0, 14900, 200) > 0.9f);
        }
        { auto dc = clip (0, {}, 9); auto d = std::make_shared<SampleData> (*dc.sample); for (int i = 0; i < d->length(); ++i) d->audio.setSample (0, i, 0.5f); dc.sample = d; auto flat = [&] (std::shared_ptr<Song> s, bool sm, int from, int to) { auto x = renderOffline (s, sr, sm, 0, to); float worst = 0; for (int i = from + 1; i < to; ++i) worst = std::max (worst, std::abs (x.getSample (0, i) - x.getSample (0, i - 1))); return worst; };
          CHECK (flat (song (ovSend, 0, false, { 0, 1, 1 }, dc), true, 0, 54000 - 200) < 1e-4f);                  // no seam at either join
          CHECK (flat (song (ovStay, 0, false, { 0, 1 }, dc), true, 0, 48000) < 0.01f);                          // a cut is a short fade, not a click
          CHECK (flat (song (ovSend, 2, false, { 0, 1 }, dc), true, 0, 48000) < 0.01f); }
        auto s = song (ovSend, 3, true, { 0, 1 }, c); juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto g = loadSong (mi); CHECK (g && g->tracks[0].overflow == ovSend && g->tracks[0].sendTo == 3 && g->tracks[0].sendToEnd && g->tracks[1].overflow == ovStay);
        auto dir = juce::File::createTempFile ("ov"); exportStems (*song (ovSend, 0, false, { 1, 0 }, c), dir, sr); auto w = loadAudioFile (dir.getChildFile ("00 Mix.wav")); CHECK (w && w->length() > 48000 + 15000 && std::abs (w->audio.getSample (0, 24000 + 39000)) > 0.9f); dir.deleteRecursively(); // export keeps what runs past the song's end
    }
    std::cout << "Tracks, groups, width and surround\n";
    {
        auto tone = std::make_shared<SampleData>(); tone->rate = sr; tone->audio.setSize (1, 96000); for (int i = 0; i < 96000; ++i) tone->audio.setSample (0, i, 0.4f * (float) std::sin (i * 0.05) + 0.2f * (float) std::sin (i * 0.31)); tone->buildPeaks();
        auto song = [&] (int tracks) { auto s = base (tone); s->layout.clear(); for (int t = 0; t < tracks; ++t) s->addTrack (t); auto p = std::make_shared<Pattern> (*s->patterns[0]); for (int t : s->layout) p->tracks[(size_t) t].cell (0, 0) = { 60, 0, -1, 0 }; s->patterns[0] = p; return s; };
        auto play = [&] (SongPtr s, int ch = 2) { return renderOffline (s, sr, false, 0, 48000, 0, ch); };
        auto rms = [] (const juce::AudioBuffer<float>& b, int c) { return b.getRMSLevel (c, 20000, 20000); };
        auto one = play (song (1)); const float ref = rms (one, 0);
        { auto s = song (3); CHECK (s->layout.size() == 3 && s->tracks[2].name == "Track 3"); s->removeTrack (1); CHECK ((s->layout == std::vector<int> { 0, 2 }) && s->patterns[0]->tracks[1].cell (0, 0).empty()); const int t = s->addTrack (1); CHECK (t == 1 && (s->layout == std::vector<int> { 0, 1, 2 }) && s->tracks[1].name == "Track 4"); CHECK (std::abs (rms (play (s), 0) / ref - 2) < 0.01f); s->removeTrack (0); s->removeTrack (1); s->removeTrack (2); CHECK (s->layout.size() == 1); } // the last one stays
        { auto s = song (1); while (s->addTrack (99) >= 0) {} CHECK (s->layout.size() == kTracks); }
        { // removing and adding tracks while playing leaves the others running, and nothing stuck
            Rig g; g.e.prepare (sr, 256); auto s = song (2); g.e.setSong (s); g.e.play(); g.run (12000, 256); auto s2 = std::make_shared<Song> (*s); s2->removeTrack (1); g.e.setSong (s2); g.run (12000, 256); auto s3 = std::make_shared<Song> (*s2); s3->addTrack (1); auto p = std::make_shared<Pattern> (*s3->patterns[0]); p->tracks[1].cell (6, 0) = { 60, 0, -1, 0 }; s3->patterns[0] = p; g.e.setSong (s3); g.run (24000, 256);
            const float a = g.out.getRMSLevel (0, 4000, 8000), b = g.out.getRMSLevel (0, 14000, 8000), c = g.out.getRMSLevel (0, 26000, 9000), d = g.out.getRMSLevel (0, 37000, 9000); std::cout << "        " << a << " " << b << " " << c << " " << d << "\n"; CHECK (std::abs (a / b - 2) < 0.05f && std::abs (b / c - 1) < 0.05f && std::abs (d / c - 1) > 0.1f); // the new track comes in on its line
        }
        { // groups
            auto s = song (3); s->groups[0].used = true; s->tracks[0].group = s->tracks[2].group = 0; s->tidyGroups(); CHECK ((s->layout == std::vector<int> { 0, 2, 1 })); const float all = rms (play (s), 0); CHECK (std::abs (all / ref - 3) < 0.01f);
            auto v = std::make_shared<Song> (*s); v->groups[0].mute = true; CHECK (std::abs (rms (play (v), 0) / ref - 1) < 0.01f); v = std::make_shared<Song> (*s); v->groups[0].solo = true; CHECK (std::abs (rms (play (v), 0) / ref - 2) < 0.01f); v->tracks[0].mute = true; CHECK (std::abs (rms (play (v), 0) / ref - 1) < 0.01f);
            v = std::make_shared<Song> (*s); v->groups[0].level = 0.8f * std::sqrt (0.5f); CHECK (std::abs (rms (play (v), 0) / ref - 2) < 0.01f);
            v = std::make_shared<Song> (*s); auto x = makeFx (fxFilter, v->nextFx++); x.v[0] = 0; x.v[1] = 0; v->groups[0].fx.push_back (x); CHECK (std::abs (rms (play (v), 0) / ref - 1) < 0.05f); // the filter on the group takes both its tracks away
            v = std::make_shared<Song> (*s); auto y = makeFx (fxSend, v->nextFx++); y.target = 3; v->groups[0].fx.push_back (y); CHECK (std::abs (rms (play (v), 0) / ref - 5) < 0.02f); v->groups[0].mute = true; CHECK (std::abs (rms (play (v), 0) / ref - 1) < 0.02f); // group to a return, following its mute
            v = std::make_shared<Song> (*s); v->tracks[0].group = v->tracks[2].group = -1; v->tidyGroups(); CHECK (! v->groups[0].used);
            s->groups[0].name = "Band"; s->groups[0].level = 0.6f; s->groups[0].fx.push_back (x); s->nextFx = x.id + 1; juce::MemoryOutputStream mo; saveSong (*s, mo); juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); auto g = loadSong (mi); CHECK (g && g->layout == s->layout && g->groups[0].name == "Band" && g->groups[0].fx.size() == 1 && g->tracks[2].group == 0 && g->nextFx == s->nextFx);
        }
        { // width
            auto wide = [&] (float w) { auto s = song (1); s->tracks[0].params[pWidth] = w; return play (s); }; auto side = [] (const juce::AudioBuffer<float>& b) { double m = 0, d = 0; for (int i = 20000; i < 40000; ++i) { m += std::pow (b.getSample (0, i) + b.getSample (1, i), 2); d += std::pow (b.getSample (0, i) - b.getSample (1, i), 2); } return std::sqrt (d / m); };
            auto w100 = wide (0.5f), w200 = wide (1), w0 = wide (0); float df = 0, mono = 0; for (int i = 0; i < 48000; ++i) { df = std::max (df, std::abs (w100.getSample (0, i) - one.getSample (0, i))); mono = std::max (mono, std::abs (w200.getSample (0, i) + w200.getSample (1, i) - one.getSample (0, i) - one.getSample (1, i))); }
            std::cout << "        side against middle, mono sound: 100% " << side (w100) << ", 200% " << side (w200) << "\n"; CHECK (df == 0 && side (w200) > 0.25 && mono < 1e-5f && side (w0) < 1e-6); // 200% widens even a mono sound, and folds back to mono unchanged
        }
        { // surround
            auto at = [&] (float v, int ch, int group = -1) { auto s = song (1); s->tracks[0].params[pSurround] = v; if (group >= 0) { s->groups[0].used = true; s->tracks[0].group = 0; } return play (s, ch); };
            auto f = at (0, 6), b = at (1, 6), m = at (0.5f, 6), gb = at (1, 6, 0), st = at (1, 2); std::cout << "        5.1 behind: front " << rms (b, 0) << " rear " << rms (b, 4) << ";  halfway " << rms (m, 0) << " / " << rms (m, 4) << ";  on stereo, behind " << rms (st, 0) << " of " << ref << "\n";
            CHECK (std::abs (rms (f, 0) / ref - 1) < 1e-4f && rms (f, 4) == 0); CHECK (rms (b, 0) < 1e-4f && std::abs (rms (b, 4) / ref - 1) < 0.01f && rms (b, 2) == 0 && rms (b, 3) == 0); CHECK (std::abs (rms (m, 0) - rms (m, 4)) < 1e-3f); CHECK (std::abs (rms (gb, 4) / ref - 1) < 0.01f && rms (gb, 0) < 1e-4f);
            CHECK (rms (st, 0) > ref * 0.4f && rms (st, 1) > ref * 0.4f); double dot = 0, e = 0; for (int i = 20000; i < 40000; ++i) { dot += st.getSample (0, i) * st.getSample (1, i); e += std::pow (st.getSample (0, i), 2); } CHECK (std::abs (dot / e) < 0.15); // left and right a quarter turn apart
            auto s = song (1); s->tracks[0].params[pSurround] = 0.7f; auto dir = juce::File::createTempFile ("sur"); CHECK (exportStems (*s, dir, sr) == 3); auto fs = dir.getChildFile ("00 Mix 5.1.wav").createInputStream(); juce::WavAudioFormat wf; std::unique_ptr<juce::AudioFormatReader> rd (wf.createReaderFor (fs.release(), true)); CHECK (rd && rd->numChannels == 6 && rd->getChannelLayout() == juce::AudioChannelSet::create5point1()); rd.reset(); dir.deleteRecursively();
        }
        CHECK (starterSong (false)->layout.size() == 1);
    }
    std::cout << "Synth patches as text\n";
    {
        auto same2 = [] (const SynthPatch& a, const SynthPatch& b, float tol) { if (a.modules.size() != b.modules.size() || a.cables.size() != b.cables.size()) return false; for (size_t i = 0; i < a.modules.size(); ++i) { if (a.modules[i].type != b.modules[i].type || a.modules[i].num != b.modules[i].num) return false; for (size_t k = 0; k < 6; ++k) { const auto& ks = modSpec (a.modules[i].type).knobs; if (tol == 0 ? a.modules[i].v[k] != b.modules[i].v[k] : k < ks.size() && ks[k].text (a.modules[i].v[k]) != ks[k].text (b.modules[i].v[k])) return false; } }
            for (auto& c : a.cables) { bool f = false; for (auto& d : b.cables) f |= moduleName (a, c.from) == moduleName (b, d.from) && moduleName (a, c.to) == moduleName (b, d.to) && c.in == d.in && c.out == d.out && std::abs (c.amount - d.amount) < 0.0006f; if (! f) return false; } return true; };
        std::cout << patchText (*makeSynth (0)->synth);
        for (int k = 0; k < synthPresetNames().size(); ++k)
        {
            const auto p = *makeSynth (k)->synth; SynthPatch q, z; juce::String e; const bool ok = patchFromText (p, patchText (p), q, e); if (! ok || ! same2 (p, q, 0)) { std::cout << "  FAIL  " << synthPresetNames()[k] << " over itself: " << e << "\n"; ++failures; } // exact when nothing was typed
            SynthPatch none; if (! patchFromText (none, patchText (p), z, e) || ! same2 (p, z, 0.012f)) { std::cout << "  FAIL  " << synthPresetNames()[k] << " from nothing: " << e << "\n"; ++failures; } // pasted into an empty patch
        }
        auto p = *makeSynth (0)->synth; juce::String e; int filter = -1; for (auto& m : p.modules) if (m.type == mFilter) filter = m.id;
        CHECK (setSources (p, filter, 1, "env2 28% + lfo.0to1 -10 + keys.vel", e) && sourcesText (p, filter, 1) == "env2 28% + lfo.0to1 -10% + keys.vel");
        CHECK (! setSources (p, filter, 1, "osc9", e) && e == "there is no \"osc9\"" && sourcesText (p, filter, 1).startsWith ("env2")); CHECK (! setSources (p, filter, 1, "keys.volume", e)); std::cout << "        " << e << "\n"; CHECK (! setSources (p, filter, 1, "env2 lots", e)); CHECK (setSources (p, filter, 1, "", e) && sourcesText (p, filter, 1).isEmpty());
        SynthPatch q; CHECK (patchFromText ({}, "osc: shape square, octave -1\nout: level 50%   # comment\n\nout.in = osc 50% + osc2\nosc2:", q, e) && q.modules.size() == 3 && q.cables.size() == 2);
        for (auto [bad, why] : std::initializer_list<std::pair<const char*, const char*>> { { "ocs1:\nout:", "Line 1" }, { "osc1: shpe saw\nout:", "Line 1" }, { "osc1:\nout:\nout.in = osc7", "Line 3" }, { "osc1:", "needs an out" }, { "out:\nosc1: shape blue", "Line 2" }, { "out:\nout.side = osc", "Line 2" } }) { const bool ok = ! patchFromText ({}, bad, q, e) && e.contains (why); std::cout << "        " << e << "\n"; CHECK (ok); }
        { SynthPatch q2; juce::String past; CHECK (! patchFromText ({}, "osc: shape sqare\nout:", q2, e) && e.contains ("sine, triangle, saw, square, super")); CHECK (! patchFromText ({}, "osc: width\nout:", q2, e) && e.contains ("0% to 100%")); CHECK (patchFromText ({}, "osc: width 140%\nout:", q2, e, &past) && past.contains ("Line 1") && past.contains ("0% to 100%")); CHECK (patchFromText ({}, "osc: width 100%, fine -50 ct\nout: pan l100\nfilter: cutoff 100\nenv: attack 5 ms", q2, e, &past) && past.isEmpty());
          for (int k = 0; k < synthPresetNames().size(); ++k) { const auto p = *makeSynth (k)->synth; if (! patchFromText (p, patchText (p), q2, e, &past) || past.isNotEmpty()) { std::cout << "  FAIL  " << synthPresetNames()[k] << ": " << past << "\n"; ++failures; } }
          const juce::String txt ("osc1: shape saw, width 50%\n  osc1.pitch = lfo 2%\n# hello"); std::cout << "        " << settingInfo (txt, 20) << " | " << settingInfo (txt, 2) << " | " << settingInfo (txt, 40) << "\n"; CHECK (settingInfo (txt, 20).startsWith ("Width: 0% to 100%") && settingInfo (txt, 10).startsWith ("Shape: sine, ") && settingInfo (txt, 40).contains ("-100% to 100%") && settingInfo (txt, txt.length()).isEmpty()); }
        auto knob = [&] (int type, int k, const char* txt) { float v = 0.123f; const bool ok = knobFromText (modSpec (type).knobs[(size_t) k], txt, 0.123f, v); return ok ? modSpec (type).knobs[(size_t) k].text (v) : juce::String ("no"); };
        CHECK (knob (mFilter, 1, "632 hz") == "632 Hz" && knob (mFilter, 1, "2k") == "2.0 k" && knob (mFilter, 1, "440") == "440 Hz" && knob (mEnv, 0, "250") == "250 ms" && knob (mEnv, 0, "1.5 s") == "1.5 s" && knob (mOut, 1, "l30") == "L30" && knob (mOut, 1, "c") == "C" && knob (mOsc, 1, "2") == "+2" && knob (mKeys, 0, "off") == "Off" && knob (mAudioIn, 0, "6 db").startsWith ("6.0") && knob (mOsc, 0, "blue") == "no");
        { // several sources on one input add up
            auto i = std::make_shared<Instrument>(); auto sp = std::make_shared<SynthPatch>(); patchFromText ({}, "osc: shape sine\nout: level 60%\nout.in = osc + osc", *sp, e); i->synth = sp; auto one = std::make_shared<Instrument> (*i); auto s1 = std::make_shared<SynthPatch>(); patchFromText ({}, "osc: shape sine\nout: level 60%\nout.in = osc 50%", *s1, e); one->synth = s1;
            auto song = [&] (InstPtr in) { auto s = std::make_shared<Song>(); s->instruments = { in }; auto pt = std::make_shared<Pattern> (64); pt->tracks[0].cell (0, 0) = { 60, 0, 60, 0 }; s->patterns[0] = pt; return renderOffline (s, sr, false, 0, 20000).getRMSLevel (0, 5000, 10000); }; const float a = song (i), b = song (one); CHECK (a / b > 2.2f && a / b < 4.1f);
        }
    }
    std::cout << "10-band EQ\n";
    {
        auto x = makeFx (fxEq10, 7); auto put = [&] (int b, float db, double hz, float width) { x.v[(size_t) (eqGain + b)] = db / 36 + 0.5f; x.v[(size_t) (eqFreq + b)] = (float) (std::log10 (hz / 20) / 3); x.v[(size_t) (eqWidth + b)] = width; };
        auto measure = [&] (const FxSlot& s, double hz) { auto d = makeDevice (fxEq10, sr); std::vector<float> l (48000), r; for (int i = 0; i < 48000; ++i) l[(size_t) i] = 0.1f * (float) std::sin (2 * 3.14159265358979 * hz * i / sr); r = l; for (int i = 0; i + 32 <= 48000; i += 32) runDevice (*d, true, s.v.data(), l.data() + i, r.data() + i, 32, sr, { 0.001, -1, 0, 0, nullptr }); double e = 0; for (int i = 23900; i < 47900; ++i) e += l[(size_t) i] * l[(size_t) i]; return 20 * std::log10 (std::sqrt (e / 24000) * std::sqrt (2.0) / 0.1); };
        for (double f : { 40.0, 1000.0, 12000.0 }) CHECK (std::abs (measure (x, f)) < 0.01); // flat to begin with
        put (2, 9, 125, 0.5f); put (5, -12, 1000, 0.3f); put (8, 6, 7000, 0.7f); x.v[eqLowType] = 0.9f; x.v[eqFreq] = (float) (std::log10 (45.0 / 20) / 3); put (9, 4, 12000, 0.6f); bool all = true; for (double f : { 25.0, 60.0, 125.0, 300.0, 700.0, 1000.0, 1500.0, 7000.0, 15000.0 }) { const double m = measure (x, f), d = eq10Db (x.v.data(), f, sr); std::cout << "        " << f << " Hz: sound " << m << " dB, graph " << d << " dB\n"; all &= std::abs (m - d) < 0.15; } CHECK (all);
        auto s = base (impulse()); s->tracks[0].fx[0].push_back (makeFx (fxEq10, s->newFx (fxEq10))); s->tracks[0].fx[0].push_back (makeFx (fxDrive, s->newFx (fxDrive))); const int eq = s->tracks[0].fx[0][0].id, dr = s->tracks[0].fx[0][1].id; s->tracks[0].fx[0][0].v[eqGain + 9] = 0.9f; CHECK (dr == eq + 5 && s->slot (eq + 4)->type == fxEq10 && s->slot (dr)->type == fxDrive);
        auto p = std::make_shared<Pattern> (4); p->tracks[0].curves[fxKey (eq, eqWidth + 9)] = { { 0, 0.2f } }; s->patterns[0] = p; juce::MemoryOutputStream o; saveSong (*s, o); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); auto t = loadSong (in); CHECK (t && t->tracks[0].fx[0].size() == 2 && t->tracks[0].fx[0][0].v == s->tracks[0].fx[0][0].v && t->nextFx == s->nextFx && ! std::as_const (*t->patterns[0]).tracks[0].curves[fxKey (eq, eqWidth + 9)].empty());
    }
    std::cout << "Code blocks\n";
    {
        const juce::String t ("x = 1;\n(\nPbind(\n\t\\dur, 1 // )\n).play;\n)\ny = \")\";\n(a.b)\n(\n$) ++ \"(\"\n)\n");
        CHECK (codeBlockAt (t, 0).isEmpty()); for (int l = 1; l <= 5; ++l) CHECK (codeBlockAt (t, l).startsWith ("(\nPbind(") && codeBlockAt (t, l).endsWith (").play;\n)")); CHECK (codeBlockAt (t, 6).isEmpty() && codeBlockAt (t, 7) == "(a.b)" && codeBlockAt (t, 9).endsWith ("\"(\"\n)"));
    }
    std::cout << "Step settings\n";
    {
        auto dc = [] { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (2, 48000); for (int c = 0; c < 2; ++c) for (int i = 0; i < 48000; ++i) d->audio.setSample (c, i, 0.5f); d->buildPeaks(); return d; };
        auto play = [&] (std::function<void (Pattern&)> f, int lines = 8, int frames = 48000, SamplePtr smp = nullptr) { auto s = base (smp ? smp : dc()); s->layout = { 0 }; auto p = std::make_shared<Pattern> (lines); p->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; f (*p); s->patterns[0] = p; return renderOffline (s, sr, false, 0, frames); };
        auto lev = [] (const juce::AudioBuffer<float>& b, int c, int at) { return b.getRMSLevel (c, at, 500); };
        { auto b = play ([] (Pattern& p) { p.tracks[0].cell (0, 0).step.len = 1.5f; }); CHECK (std::abs (b.getSample (0, 8900) - 0.5f) < 0.01f && lev (b, 0, 12000) < 1.0e-4f); } // 1.5 lines = 9000 samples, then the release
        { auto b = play ([] (Pattern& p) { p.tracks[0].cell (0, 0).step.pan = 1; }); CHECK (lev (b, 0, 4000) < 1.0e-5f && std::abs (lev (b, 1, 4000) - 0.5f) < 0.01f); }
        { auto b = play ([] (Pattern& p) { p.tracks[0].cell (0, 0).step.dec = 0.3f; }); CHECK (lev (b, 0, 0) > 0.35f && lev (b, 0, 20000) < 0.01f); }
        { auto s = std::make_shared<SampleData>(); s->rate = sr; s->audio.setSize (1, 48000); for (int i = 0; i < 48000; ++i) s->audio.setSample (0, i, 0.5f * (float) std::sin (i * 2 * 3.14159265 * 5000 / sr)); s->buildPeaks(); const float open = lev (play ([] (Pattern&) {}, 8, 48000, s), 0, 6000), cut = lev (play ([] (Pattern& p) { p.tracks[0].cell (0, 0).step.cut = 0.5f; }, 8, 48000, s), 0, 6000); CHECK (cut < open * 0.05f && open > 0.3f); }
        { auto s = base (impulse()); auto p = std::make_shared<Pattern> (4); for (int l = 0; l < 4; ++l) { p->tracks[0].cell (l, 0) = { 60, 0, 127, 0 }; p->tracks[0].cell (l, 0).step.prob = 0.25f; } s->patterns[0] = p; auto o = onsets (renderOffline (s, sr, false, 0, 6000 * 400)); std::cout << "        a 25% chance played " << o.size() << " of 400\n"; CHECK (o.size() > 70 && o.size() < 130); }
        { // speed: from line 2 at double speed, back to normal when the pattern restarts
            auto f = [] (Pattern& p) { for (int l = 0; l < 4; ++l) p.tracks[0].cell (l, 0) = { 60, 0, 127, 0 }; p.tracks[0].cell (2, 0).step.speed = 2; };
            for (int bs : { 64, 512, 777 }) { auto s = base (impulse()); auto p = std::make_shared<Pattern> (4); f (*p); s->patterns[0] = p; s->tracks[0].sync = false; Rig r; r.e.prepare (sr, bs); r.e.setSong (s); r.e.play(); r.run (59990, bs); juce::AudioBuffer<float> v (r.out.getArrayOfWritePointers(), 2, 59990); auto o = onsets (v); show (o); CHECK ((same (o, std::vector<int> { 0, 6000, 12000, 15000, 18000, 24000, 30000, 33000, 36000, 42000, 48000, 51000, 54000 }))); }
            auto s = base (impulse()); auto p = std::make_shared<Pattern> (8); p->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; p->tracks[0].cell (4, 0) = { 60, 0, 127, 0 }; p->tracks[0].cell (2, 0).step.speed = 2; s->patterns[0] = p; auto b = bounceTriggers (*s, 0, 0, sr); auto o = onsets (b.audio); show (o); CHECK ((same (o, std::vector<int> { 0, 18000 })) && b.warp && b.audio.getNumSamples() == 30000);
            auto dir = juce::File::createTempFile ("mid"); s->tracks[0].sync = false; CHECK (exportMidi (*s, dir) == 1); juce::MidiFile mf; { auto in = dir.findChildFiles (2, false)[0].createInputStream(); mf.readFrom (*in); } std::vector<int> ons; for (auto* m : *mf.getTrack (0)) if (m->message.isNoteOn()) ons.push_back ((int) m->message.getTimeStamp()); show (ons); CHECK (ons.size() == 3 && ons[0] == 0 && std::abs (ons[1] - 720) <= 1 && std::abs (ons[2] - 1200) <= 1); dir.deleteRecursively();
        }
    }
    std::cout << "Exporting some tracks and some patterns\n";
    {
        auto n = std::make_shared<SampleData>(); n->rate = sr; n->audio.setSize (1, 24000); for (int i = 0; i < 24000; ++i) n->audio.setSample (0, i, 0.5f); n->buildPeaks(); auto s = base (n); s->layout = { 0, 1 }; s->bpm = 120; auto a = std::make_shared<Pattern> (8), b = std::make_shared<Pattern> (16); a->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; b->tracks[1].cell (0, 0) = { 60, 0, 127, 0 }; Clip c; c.sample = n; c.length = 12000; c.startLine = 4; c.samplesPerLine = 6000; a->tracks[0].clips.push_back (c); s->patterns = { a, b }; s->order = { 0, 1, 0 };
        const auto dir = juce::File::createTempFile (""); auto names = [&] { juce::StringArray v; for (auto& f : dir.findChildFiles (juce::File::findFiles, true)) v.add (f.getFileName()); v.sort (false); auto t = v.joinIntoString ("|"); std::cout << "        " << t << "\n"; dir.deleteRecursively(); return t; }; auto frames = [&] (const char* f) { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (dir.getChildFile (f))); return r ? (int) r->lengthInSamples : -1; };
        ExportJob j; j.split = true; exportFiles (*s, dir, sr, j); const auto one = names(); CHECK (one.contains ("grid.wav") && one.contains ("twinlane.wav") && one.contains ("00 Mix.wav"));
        j = {}; j.tracks = { 1 }; j.patterns = { 1 }; j.mix = false; exportFiles (*s, dir, sr, j); const auto files = dir.findChildFiles (juce::File::findFiles, false); CHECK (files.size() == 1 && std::abs (frames (files[0].getFileName().toRawUTF8()) - 16 * 6000) < 200); names();
        j = {}; j.patterns = { 0, 1 }; j.each = true; j.stems = false; j.midi = true; exportFiles (*s, dir, sr, j); CHECK (std::abs (frames ("00 Mix - Pattern 1.wav") - 48000) < 200 && std::abs (frames ("00 Mix - Pattern 2.wav") - 96000) < 200); CHECK (names().contains (".mid"));
        // the outputs a DAW gets: each track by itself, and out of the mix when it asks for that
        auto engine = std::make_unique<Engine>(); auto& e = *engine; e.prepare (sr, 512); s->tracks[1].direct = true; s->order = { 1 }; b->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; e.setSong (s); e.songMode = true; juce::AudioBuffer<float> mix (2, 512), own (4, 512), in (0, 512); juce::MidiBuffer none; e.play(); for (int k = 0; k < 6; ++k) { own.clear(); e.direct[0] = { own.getWritePointer (0), own.getWritePointer (1) }; e.direct[1] = { own.getWritePointer (2), own.getWritePointer (3) }; e.process (mix, in, none, {}); } const float m = mix.getMagnitude (0, 0, 512), x = own.getMagnitude (0, 0, 512), y = own.getMagnitude (2, 0, 512); std::cout << "        mix " << m << ", track 1 " << x << ", track 2 " << y << "\n"; CHECK (x > 0.1f && y > 0.1f && std::abs (m - x) < 0.01f);
    }
    std::cout << "Master channel, code cells and saving\n";
    {
        auto s = base (impulse()); s->patterns[0] = [] { auto p = std::make_shared<Pattern> (8); auto& c = p->tracks[0].cell (0, 0); c = { 60, 0, 127, 0 }; c.step = { 0.5f, 2, 0.4f, 0.6f, -0.25f, 7, 1.5f }; return p; }();
        s->master.level = 0.4f; s->master.fx.push_back (makeFx (fxDrive, s->nextFx++)); s->master.code.text[2] = "// hey\n{ }"; s->master.code.playing = 2; s->tracks[0].code.text[(size_t) kFxRow] = "{ |in| in }"; s->tracks[0].code.setFx (kFxRow, true);
        juce::MemoryOutputStream o; saveSong (*s, o); juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); auto t = loadSong (in); CHECK (t != nullptr);
        const auto& c = t->patterns[0]->tracks[0].cell (0, 0).step; CHECK (c.prob == 0.5f && c.len == 2 && c.cut == 0.4f && c.dec == 0.6f && c.pan == -0.25f && c.bend == 7 && c.speed == 1.5f);
        CHECK (t->master.level == 0.4f && t->master.fx.size() == 1 && t->master.code.name (2) == "hey" && t->master.code.playing == 2 && t->tracks[0].code.runs (kFxRow) && t->tracks[0].code.text[(size_t) kFxRow] == "{ |in| in }");
        { // stacks of blocks: their order and switches are kept, and a song from before them opens with its clips and its effect
            auto q = std::make_shared<Song> (*s); auto& x = q->tracks[1].code; x.order = { kFxRow + 1, 4, kFxRow, 0 }; x.text[4] = "4"; x.text[0] = "0"; x.text[(size_t) kFxRow] = "f"; x.setFx (kFxRow + 1, true); x.playing = 4; juce::MemoryOutputStream o2; saveSong (*q, o2); juce::MemoryInputStream i2 (o2.getData(), o2.getDataSize(), false); auto y = loadSong (i2); CHECK (y && y->tracks[1].code.blocks() == x.order && y->tracks[1].code.text[4] == "4" && y->tracks[1].code.runs (kFxRow + 1) && ! y->tracks[1].code.runs (kFxRow) && y->tracks[1].code.playing == 4);
            CodeCells z; CHECK (z.blocks() == (std::vector<int> { 0, kFxRow }) && z.freeRow (false) == 1 && z.freeRow (true) == kFxRow + 1); z.text[3] = "x"; z.text[(size_t) kFxRow + 2] = "y"; CHECK (z.blocks() == (std::vector<int> { 0, 3, kFxRow, kFxRow + 2 }));
            juce::MemoryInputStream i3 (o2.getData(), o2.getDataSize(), false); juce::GZIPDecompressorInputStream gz (i3); auto tree = juce::ValueTree::readFromStream (gz); for (auto t2 : tree) if (auto k = t2.getChildWithName ("CODE"); k.isValid()) { for (auto* n : { "order", "effects", "b0", "b4", "b12" }) k.removeProperty (n, nullptr); k.setProperty ("c1", "one", nullptr).setProperty ("c3", "three", nullptr).setProperty ("c4", "effect", nullptr).setProperty ("fx", true, nullptr).setProperty ("playing", 3, nullptr); }
            juce::MemoryOutputStream o4; { juce::GZIPCompressorOutputStream zip (o4); tree.writeToStream (zip); } juce::MemoryInputStream i4 (o4.getData(), o4.getDataSize(), false); auto old = loadSong (i4); bool found = false; for (auto& t2 : old->tracks) if (t2.code.text[1] == "one") { found = true; CHECK (t2.code.blocks() == (std::vector<int> { 1, 3, kFxRow }) && t2.code.text[3] == "three" && t2.code.text[(size_t) kFxRow] == "effect" && t2.code.runs (kFxRow) && t2.code.playing == 3); } CHECK (found);
        }
        auto g = base (impulse()); g->patterns[0] = [] { auto p = std::make_shared<Pattern> (8); p->tracks[0].cell (0, 0) = { 60, 0, 127, 0 }; return p; }(); const float full = renderOffline (g, sr, false, 0, 2000).getMagnitude (0, 2000); g = std::make_shared<Song> (*g); g->master.level = 0.4f; const float half = renderOffline (g, sr, false, 0, 2000).getMagnitude (0, 2000); g = std::make_shared<Song> (*g); g->master.mute = true; CHECK (full > 0.9f && std::abs (half / full - 0.25f) < 0.01f && renderOffline (g, sr, false, 0, 2000).getMagnitude (0, 2000) == 0);
    }
    std::cout << "Library synths and pads with synths\n";
    {
        const double sr = 48000; const auto& all = synthLibrary(); std::cout << "        " << all.size() << " synths\n"; CHECK (all.size() > 150 && librarySynth ("superSaw") >= 0 && librarySynth ("nothing") < 0); const int k = librarySynth ("sonic-pi-saw_gated"); CHECK (k >= 0); const auto in = makeLibrary (k);
        auto on = [] (int n, int v = 127) { return juce::MidiMessage::noteOn (1, n, (juce::uint8) v); }; auto s = base (impulse()); s->instruments = { in };
        auto pitch = [&] (const juce::AudioBuffer<float>& b, int from, double lo, double hi) { double best = 0, hz = 0; for (double q = lo; q < hi; q += 0.25) { double re = 0, im = 0; for (int i = 0; i < 16000; ++i) { const double x = b.getSample (0, from + i), w = 2 * 3.14159265358979 * q * i / sr; re += x * std::cos (w); im += x * std::sin (w); } if (re * re + im * im > best) { best = re * re + im * im; hz = q; } } return hz; };
        { Rig r; r.e.prepare (sr, 256); auto h = LibraryHost::create (sr); h->ensure (*s, true); r.e.setHost (h); r.e.setSong (s); r.midi.addEvent (on (69), 100); r.run (48000, 256); int first = -1; for (int i = 0; i < 4000 && first < 0; ++i) if (std::abs (r.out.getSample (0, i)) > 1e-4f) first = i; const double hz = pitch (r.out, 12000, 380, 500); std::cout << "        A4: " << hz << " Hz, level " << r.out.getMagnitude (0, 48000) << ", starts at " << first << "\n"; CHECK (std::abs (hz - 440) < 2 && r.out.getMagnitude (0, 48000) > 0.1f && first >= 128 && first < 260);
          r.midi.addEvent (juce::MidiMessage::noteOff (1, 69), 0); r.run (96000, 256); CHECK (r.out.getMagnitude (120000, 20000) < 1.0e-4f); }
        { auto p = std::make_shared<Pattern> (16); p->tracks[0].cell (0, 0) = { 69, 0, 127, 0 }; p->tracks[0].cell (4, 0) = { kOff, -1, -1, 0 }; s->patterns[0] = p; auto f = makeFx (fxDelay, s->nextFx++); juce::ignoreUnused (f); auto b = renderOffline (s, sr, false, 0, 96000); CHECK (std::abs (pitch (b, 12000, 380, 500) - 440) < 2 && b.getMagnitude (86000, 10000) < 2.0e-3f); // in an export too
          const int k = librarySynth ("sonic-pi-tb303_gated"); s = std::make_shared<Song> (*s); s->instruments = { makeLibrary (k) }; p = std::make_shared<Pattern> (*p); p->tracks[0].cell (4, 0) = {};
          int cut = -1; for (size_t i = 0; i < all[(size_t) k].params.size(); ++i) if (all[(size_t) k].params[i].name == "cutoff") cut = (int) i; CHECK (cut >= 0); auto q = std::make_shared<Pattern> (*p); q->tracks[0].curves[synKey (0, cut / 6, cut % 6)] = { { 0, 1 }, { 3, 1 }, { 4, 0 }, { 16, 0 } }; auto s2 = std::make_shared<Song> (*s); s2->patterns[0] = q; auto c = renderOffline (s2, sr, false, 0, 96000); auto bright = [&] (int from) { double d = 0, e = 0; for (int i = from; i < from + 6000; ++i) { const double y = c.getSample (0, i), z = c.getSample (0, i - 1); d += (y - z) * (y - z); e += y * y; } return d / juce::jmax (1.0e-9, e); }; std::cout << "        filter open " << bright (10000) << ", closed " << bright (36000) << "\n"; CHECK (bright (36000) < bright (10000) * 0.2 && c.getMagnitude (10000, 6000) > 0.05f); /* it evens its own level out: brightness is what the filter changes */ }
        { auto rk = std::make_shared<Rack>(); auto& a = rk->pads[0]; a.lib = makeLibrary (librarySynth ("kick808"))->lib; a.plays = padSynth; auto flat = std::make_shared<SampleData>(); flat->rate = sr; flat->audio.setSize (1, 24000); for (int i = 0; i < 24000; ++i) flat->audio.setSample (0, i, 0.25f); flat->buildPeaks(); auto& b2 = rk->pads[1]; b2.sample = flat; b2.lib = in->lib; b2.plays = padBoth; b2.level = 0.8f; rk->pads[2] = b2; rk->pads[2].plays = padSample;
          auto i = std::make_shared<Instrument>(); i->rack = rk; auto g = base (impulse()); g->instruments = { i }; g->layout = { 0, 2 }; auto lev = [&] (int note, int out) { auto x = std::make_shared<Song> (*g); auto rr = std::make_shared<Rack> (*rk); rr->pads[(size_t) (note - 36)].out = out; auto ii = std::make_shared<Instrument> (*i); ii->rack = rr; x->instruments = { ii }; x->tracks[2].mute = true; Rig r; r.e.prepare (sr, 256); auto h = LibraryHost::create (sr); h->ensure (*x, true); r.e.setHost (h); r.e.setSong (x); r.midi.addEvent (on (note), 0); r.run (96000, 256); double m = 0; for (int q = 4000; q < 12000; ++q) m += r.out.getSample (0, q) * r.out.getSample (0, q); if (r.out.getMagnitude (0, 80000, 16000) > 1e-3f) m = -1; return m; };
          const double kick = lev (36, -1), both = lev (37, -1), only = lev (38, -1); std::cout << "        kick " << kick << ", both " << both << ", sample alone " << only << "\n"; CHECK (kick > 1 && both > only * 1.05 && std::abs (only - 8000 * 0.0625) < 5 && lev (36, 2) == 0); // and it goes where the pad goes
          rk->pads[3].code = "{ }"; rk->pads[3].useCode = true; rk->pads[3].plays = padBoth; rk->pads[3].keys = 7; juce::MemoryOutputStream o; saveSong (*g, o); juce::MemoryInputStream is (o.getData(), o.getDataSize(), false); auto t = loadSong (is); const auto& x = *t->instruments[0]->rack; CHECK (x.pads[0].lib && x.pads[0].lib->name == "kick808" && x.pads[1].plays == padBoth && x.pads[3].code == "{ }" && x.pads[3].useCode && x.pads[3].keys == 7); auto w = std::make_shared<LibPatch> (*in->lib); w->v[0] = 0.77f; auto wi = std::make_shared<Instrument> (*in); wi->lib = w; auto s3 = std::make_shared<Song> (*s); s3->instruments = { wi }; juce::MemoryOutputStream o2; saveSong (*s3, o2); juce::MemoryInputStream i2 (o2.getData(), o2.getDataSize(), false); auto t2 = loadSong (i2); CHECK (t2->instruments[0]->lib && std::abs (t2->instruments[0]->lib->v[0] - 0.77f) < 1e-5f); }
    }
    std::cout << "A group's own lane\n";
    { // automation held by the first track of the group moves the group's effect, for every track in it and no other
        auto tone = std::make_shared<SampleData>(); tone->rate = 48000; tone->audio.setSize (1, 96000); for (int i = 0; i < 96000; ++i) tone->audio.setSample (0, i, 0.25f * (float) std::sin (i * 2 * 3.14159265 * 3000 / 48000)); tone->buildPeaks();
        for (int playing : { 0, 1, 2 }) { auto s = base (tone); s->layout = { 0, 1, 2 }; s->tracks[0].group = s->tracks[1].group = 0; s->groups[0].used = true; auto f = makeFx (fxFilter, s->nextFx++); f.v[0] = 1; s->groups[0].fx.push_back (f); auto p = std::make_shared<Pattern> (16); p->tracks[(size_t) playing].cell (0, 0) = { 60, 0, 127, 0 }; p->tracks[0].curves[fxKey (f.id, 0)] = { { 0, 1 }, { 6, 1 }, { 8, 0.1f }, { 16, 0.1f } }; s->patterns[0] = p;
            const auto b = renderOffline (s, 48000, false, 0, 90000); const float early = b.getMagnitude (0, 10000, 10000), late = b.getMagnitude (0, 70000, 10000); std::cout << "        track " << playing << ": " << early << " then " << late << "\n"; CHECK (early > 0.2f && (playing < 2 ? late < 0.02f : late > 0.2f)); }
    }
    std::cout << "Blocks of the song\n";
    {
        auto s = base (impulse()); s->patterns.clear(); for (int i = 0; i < 4; ++i) { auto p = std::make_shared<Pattern> (16 + i); s->patterns.push_back (p); } s->order = { 0, 1, 1, 2, 3 }; s->tracks[0].sendTo = 2; s->tracks[1].sendTo = 4; s->tracks[2].sendTo = 1;
        auto len = [] (const Song& x) { std::vector<int> v; for (int o : x.order) v.push_back (x.patterns[(size_t) o]->lines); return v; }; using V = std::vector<int>;
        { Song x = *s; CHECK (x.duplicateBlocks ({ 1, 2, 3 }, true) == 4 && x.order == V ({ 0, 1, 1, 2, 4, 4, 5, 3 }) && len (x) == V ({ 16, 17, 17, 18, 17, 17, 18, 19 })); }
        { Song x = *s; CHECK (x.duplicateBlocks ({ 0, 3 }, false) == 4 && x.order == V ({ 0, 1, 1, 2, 0, 2, 3 }) && x.patterns.size() == 4); }
        { Song x = *s; auto m = x.removeBlocks ({ 1, 3 }, false); CHECK (len (x) == V ({ 16, 17, 19 }) && x.patterns.size() == 3 && m == V ({ 0, 1, -1, 2 }) && x.tracks[0].sendTo == 2 && x.tracks[1].sendTo == 3); }
        { Song x = *s; x.removeBlocks ({ 1, 2 }, false); CHECK (len (x) == V ({ 16, 18, 19 }) && x.tracks[0].sendTo == 0 && x.tracks[1].sendTo == 3 && x.tracks[2].sendTo == 1); }
        { Song x = *s; auto m = x.removeBlocks ({ 0, 1, 2, 3, 4 }, false); CHECK (len (x) == V ({ 16 }) && x.patterns.size() == 1 && m == V ({ -1, -1, -1, -1 })); }
        { Song x = *s; x.removeBlocks ({ 0, 4 }, true); CHECK (x.order == V ({ 1, 1, 2 }) && x.patterns.size() == 4); }
    }
    std::cout << "Drum rack, piano and keyboards\n";
    {
        const double sr = 48000; auto flat = [] (float v, int n = 48000) { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->audio.setSize (1, n); for (int i = 0; i < n; ++i) d->audio.setSample (0, i, v); d->buildPeaks(); return SamplePtr (d); };
        auto song = [&] (std::function<void (Rack&)> f) { auto s = base (impulse()); s->layout = { 0, 3, 5 }; auto k = std::make_shared<Rack>(); for (auto& x : k->pads) { x.level = 0.8f; x.release = 0; } k->pads[0].sample = flat (0.5f); k->pads[1].sample = flat (0.25f); f (*k); auto i = std::make_shared<Instrument>(); i->rack = k; s->instruments = { i, s->instruments[0] }; return s; };
        auto at = [] (Rig& r, int i) { return r.out.getSample (0, i); }; auto on = [] (int n, int v = 127) { return juce::MidiMessage::noteOn (1, n, (juce::uint8) v); }; auto off = [] (int n) { return juce::MidiMessage::noteOff (1, n); };
        for (int bs : { 64, 512, 777 })
        { // a pad sent to another track: heard with that track's settings, on the exact sample
            auto s = song ([] (Rack& k) { k.pads[1].out = 3; }); s->tracks[3].params[pVolume] = 0; Rig r; r.e.prepare (sr, bs); r.e.setSong (s); r.midi.addEvent (on (37), 10); r.run (4000, bs); CHECK (r.out.getMagnitude (0, 4000) == 0.0f);
            r.midi.addEvent (on (36), 10); r.run (4000, bs); CHECK (at (r, 4009) == 0.0f && std::abs (r.out.getSample (0, 4600) - 0.5f) < 0.01f);
        }
        { // the same from the pattern, on a track before and after the rack's
            for (int from : { 0, 5 }) { auto s = song ([] (Rack& k) { k.pads[0].out = 3; k.pads[0].sample = impulse(); }); auto p = std::make_shared<Pattern> (4); for (int l = 0; l < 4; ++l) p->tracks[(size_t) from].cell (l, 0) = { 36, 0, 127, l == 1 ? 128 : 0 }; s->patterns[0] = p; Rig r; r.e.prepare (sr, 512); r.e.setSong (s); r.e.play(); r.run (24000, 512); auto h = onsets (r.out); show (h); CHECK (same (h, { 0, 9000, 12000, 18000 })); s->tracks[3].mute = true; Rig q; q.e.prepare (sr, 512); q.e.setSong (s); q.e.play(); q.run (24000, 512); CHECK (onsets (q.out).empty()); }
        }
        { auto s = song ([] (Rack& k) { k.pads[0].choke = k.pads[1].choke = 2; k.pads[0].out = 3; }); Rig r; r.e.prepare (sr, 256); r.e.setSong (s); r.midi.addEvent (on (36), 0); r.run (4096, 256); r.midi.addEvent (on (37), 0); r.run (4096, 256); CHECK (std::abs (at (r, 4000) - 0.5f) < 0.01f && std::abs (at (r, 7000) - 0.25f) < 0.01f); } // choked across tracks
        { auto s = song ([] (Rack& k) { k.pads[0].mode = padGate; k.pads[1].mode = padToggle; }); Rig r; r.e.prepare (sr, 256); r.e.setSong (s); auto step = [&] (juce::MidiMessage m) { r.midi.addEvent (m, 0); r.run (4096, 256); return r.out.getSample (0, r.pos - 100); };
          CHECK (std::abs (step (on (36)) - 0.5f) < 0.01f); CHECK (step (off (36)) == 0.0f); CHECK (std::abs (step (on (37)) - 0.25f) < 0.01f); CHECK (std::abs (step (off (37)) - 0.25f) < 0.01f); CHECK (step (on (37)) == 0.0f); CHECK (step (off (37)) == 0.0f); CHECK (std::abs (step (on (37)) - 0.25f) < 0.01f); }
        { auto s = song ([] (Rack& k) { k.pads[0].mode = padGate; k.pads[0].loop = true; k.pads[0].pitch = 12; k.pads[0].pan = 1; }); Rig r; r.e.prepare (sr, 256); r.e.setSong (s); r.midi.addEvent (on (36), 0); r.run (96000, 256); CHECK (r.out.getMagnitude (0, 60000, 30000) < 1.0e-4f && std::abs (r.out.getSample (1, 90000) - 0.5f) < 0.02f); }
        { // two keyboards on two tracks at once, and the sustain pedal of one leaves the other alone
            auto s = song ([] (Rack& k) { k.pads[0].mode = padGate; }); s->instruments[1] = [&] { auto i = std::make_shared<Instrument>(); i->sample = flat (0.25f, 480000); i->gain = 1; i->oneShot = false; i->release = 0; return i; }(); Rig r; r.e.prepare (sr, 256); r.e.setSong (s); juce::MidiBuffer a, b; r.e.numPlayers = 2; r.e.players[0] = { &a, 3, 0 }; r.e.players[1] = { &b, 5, 1 }; r.e.midiTrack = 0;
            auto go = [&] { r.run (256, 256); a.clear(); b.clear(); r.run (4096, 256); return r.out.getSample (0, r.pos - 100); }; auto cc = [] (int v) { return juce::MidiMessage::controllerEvent (1, 64, v); };
            a.addEvent (on (36), 0); b.addEvent (on (60), 0); CHECK (std::abs (go() - 0.75f) < 0.01f); b.addEvent (cc (127), 0); b.addEvent (off (60), 1); a.addEvent (off (36), 1); CHECK (std::abs (go() - 0.25f) < 0.01f); b.addEvent (cc (0), 0); CHECK (go() == 0.0f);
            r.e.recording = true; r.e.play(); a.addEvent (on (36), 0); b.addEvent (on (60), 0); go(); NoteEvent n; int seen = 0; while (r.e.popNote (n)) seen += (n.track == 3 && n.inst == 0 && n.note == 36) || (n.track == 5 && n.inst == 1 && n.note == 60); CHECK (seen == 2);
            r.e.armed[3] = true; a.addEvent (on (36), 0); b.addEvent (on (60), 0); go(); seen = 0; while (r.e.popNote (n)) seen += n.on ? (n.track == 3 ? 100 : 1) : 0; CHECK (seen == 1); // a track that records to its twinlane writes no notes
        }
        { // OSC packets: pads are taken out, the rest is passed on untouched
            juce::MemoryOutputStream o; auto text = [] (juce::MemoryOutputStream& m, const char* t) { const int n = (int) std::strlen (t); m.write (t, (size_t) n); for (int i = 0; i < 4 - n % 4; ++i) m.writeByte (0); };
            juce::MemoryOutputStream pad, other; text (pad, "/twinlane/pad"); text (pad, ",ifi"); pad.writeIntBigEndian (5); pad.writeFloatBigEndian (90); pad.writeIntBigEndian (2); text (other, "/s_new"); text (other, ",s"); text (other, "abc");
            std::vector<PadCall> f; CHECK (takePads ((const char*) pad.getData(), (int) pad.getDataSize(), 0, f).getSize() == 0 && f.size() == 1 && f[0].pad == 4 && f[0].velocity == 90 && f[0].track == 1 && f[0].on);
            text (o, "#bundle"); o.writeInt64BigEndian (12345); for (auto* m : { &other, &pad }) { o.writeIntBigEndian ((int) m->getDataSize()); o.write (m->getData(), m->getDataSize()); } f.clear(); auto rest = takePads ((const char*) o.getData(), (int) o.getDataSize(), 0, f); CHECK (f.size() == 1 && f[0].time == 12345 && rest.getSize() == 20 + other.getDataSize());
            juce::Random rnd (1); for (int i = 0; i < 20000; ++i) { juce::MemoryBlock m (o.getData(), o.getDataSize()); for (int k = 0; k < 3; ++k) m[rnd.nextInt ((int) m.getSize())] = (char) rnd.nextInt (256); juce::HeapBlock<char> exact (m.getSize()); const int n = rnd.nextInt ((int) m.getSize() + 1); std::memcpy (exact, m.getData(), (size_t) n); f.clear(); takePads (exact, n, 0, f); for (auto& c : f) if (c.pad < 0 || c.pad >= kPads) ++failures; } CHECK (true); // damaged packets do no harm
        }
        { auto i = makePiano(); CHECK (i->zones && i->zones->size() == 30 && i->zones->front().lo == 0 && i->zones->back().hi == 127); bool whole = true; for (size_t k = 1; k < i->zones->size(); ++k) whole &= (*i->zones)[k].lo == (*i->zones)[k - 1].hi + 1; CHECK (whole);
          auto s = base (impulse()); s->instruments = { i }; float last = 0; for (int v : { 20, 64, 127 }) { Rig r; r.e.prepare (sr, 256); r.e.setSong (s); r.midi.addEvent (on (60, v), 0); r.run (48000, 256); const float m = r.out.getMagnitude (0, 48000); std::cout << "        piano C4 at velocity " << v << ": " << m << "\n"; CHECK (m > last * 1.3f && m < 1); last = m; if (v == 127) { auto pitch = [&] (int from) { double best = 0, hz = 0; for (double q = 255; q < 268; q += 0.1) { double re = 0, im = 0; for (int k = 0; k < 24000; ++k) { const double x = r.out.getSample (0, from + k), w = 2 * 3.14159265358979 * q * k / sr; re += x * std::cos (w); im += x * std::sin (w); } if (re * re + im * im > best) { best = re * re + im * im; hz = q; } } return hz; }; const double hz = pitch (6000); std::cout << "        " << hz << " Hz\n"; CHECK (std::abs (hz - 261.6) < 1.6); r.midi.addEvent (off (60), 0); r.run (48000, 256); CHECK (r.out.getMagnitude (90000, 6000) < 1.0e-4f); } } }
        { auto s = song ([&] (Rack& k) { k.pads[1] = { "Snare", flat (0.3f, 500), padToggle, 3, 5, true, true, 0.5f, -7.0f, 0.25f, 0.1f, 0.3f, 0.2, 0.9 }; k.notes[1] = 99; k.home = 3; }); s->instruments.push_back (makePiano()); s->boards = { { "MPD226", 3, 0 }, { "MPK mini", 3, 2 } }; juce::MemoryOutputStream o; saveSong (*s, o); std::cout << "        saved size " << o.getDataSize() << "\n"; CHECK (o.getDataSize() < 400000);
          juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); auto t = loadSong (in); CHECK (t && t->instruments[0]->rack && t->instruments[2]->zones && t->instruments[2]->piano && t->boards.size() == 2 && t->boardOf ("MPD226") && t->boardOf ("MPD226")->track == 3 && t->boardOf ("MPD226")->inst == 0 && t->boardOf ("MPK mini")->inst == 2); const auto& x = t->instruments[0]->rack->pads[1]; CHECK (x.name == "Snare" && x.sample->length() == 500 && x.mode == padToggle && x.choke == 3 && x.out == 5 && x.loop && x.reverse && x.level == 0.5f && x.pitch == -7 && x.pan == 0.25f && x.attack == 0.1f && x.release == 0.3f && x.start == 0.2 && x.end == 0.9 && t->instruments[0]->rack->padFor (99) == 1 && t->instruments[0]->rack->home == 3);
          t->removeTrack (5); CHECK (t->instruments[0]->rack->pads[1].out == -1); }
        { auto s = song ([] (Rack& k) { k.pads[0].out = 3; k.pads[0].sample = impulse(); }); auto p = std::make_shared<Pattern> (4); p->tracks[0].cell (1, 0) = { 36, 0, 127, 0 }; s->patterns[0] = p; auto b = bounceTriggers (*s, 0, 0, sr); CHECK (same (onsets (b.audio), { 6000 })); }
        { auto s = base (impulse()); s->instruments = { makeRack (true) }; for (int i = 0; i < 16; ++i) { Rig r; r.e.prepare (sr, 256); r.e.setSong (s); r.midi.addEvent (on (36 + i), 0); r.run (24000, 256); const float m = r.out.getMagnitude (0, 24000); std::cout << "        " << s->instruments[0]->rack->pads[(size_t) i].name << " " << m << "\n"; CHECK (m > 0.2f && m < 1); } }
    }
    {
        std::cout << "Clip overlay keeps the uncovered parts\n";
        PatternTrack pt; Clip a; a.sample = impulse (8000); a.length = 8000; a.samplesPerLine = 1000; pt.overlay (a);
        Clip n = a; n.startLine = 2; n.length = 2000; pt.overlay (n);
        CHECK (pt.clips.size() == 3 && pt.clips[0].length == 2000 && pt.clips[1].startLine == 4.0 && pt.clips[1].offset == 4000 && pt.clips[1].length == 4000);
    }
    testPatches (false);
    std::cout << (failures ? "FAILURES: " : "All passed") << (failures ? juce::String (failures) : juce::String()) << "\n";
    return failures;
}
