// Drives the program itself, as a controller and a person would, without opening its window.
#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include "../Source/Patch.h"
#include "../Source/Kits.h"
#include "../Source/ProjectIO.h"
#include "../Source/Shared.h"
#include <iostream>
using namespace tl;

static int failures = 0;
#define CHECK(x) do { const bool ok_ = (x); failures += ! ok_; std::cout << (ok_ ? "  ok    " : "  FAIL  ") << #x << "\n"; } while (0)
static const char* const kMpd = "MPD226"; static const char* const kMini = "MPK mini 3";

struct AppTest
{
    Processor& p;
    void plug (const char* name, int k) { p.boards[(size_t) k].id = juce::String ("test-") + name; p.boards[(size_t) k].name = name; p.boards[(size_t) k].collector.reset (p.rate()); p.routeKeyboards(); }
    struct Result { float peak = 0; int note = -1, inst = -1; };
    // One hit on a controller; what it sounds like, and what the program says it was.
    Result hit (int board, int channel, int note, double secs = 0.25)
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001; auto& b = p.boards[(size_t) board]; for (int i = 0; i < 40; ++i) block(); // let the last one die away
        b.collector.reset (p.rate()); b.collector.addMessageToQueue (juce::MidiMessage::noteOn (channel, note, (juce::uint8) 110).withTimeStamp (std::max (now, juce::Time::getMillisecondCounterHiRes() * 0.001) + 0.001)); Result r; const int before = p.engine.heardCount; for (int i = 0; i < (int) (secs * p.rate() / 256); ++i) { r.peak = std::max (r.peak, block()); if (p.engine.heardCount != before && r.note < 0) r.note = p.engine.heardNote; juce::Thread::sleep (1); }
        b.collector.addMessageToQueue (juce::MidiMessage::noteOff (channel, note).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001 + 0.001)); for (int i = 0; i < 60; ++i) { block(); if ((i & 3) == 0) juce::Thread::sleep (1); } return r;
    }
    float block() { juce::AudioBuffer<float> x (p.getTotalNumOutputChannels(), 256); x.clear(); juce::MidiBuffer m; p.processBlock (x, m); return x.getMagnitude (0, 256); }
    static SamplePtr tone (double hz) { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->name = "tone " + juce::String (hz); d->audio.setSize (1, 24000); for (int i = 0; i < 24000; ++i) d->audio.setSample (0, i, 0.7f * (float) std::sin (i * hz * 0.1308996939 / 1000)); d->buildPeaks(); return d; }
    int rackWith (std::vector<int> pads) { auto i = std::make_shared<Instrument> (*makeRack (false)); auto r = std::make_shared<Rack> (*i->rack); for (auto& x : r->pads) x.sample = nullptr; for (int k : pads) { r->pads[(size_t) k].sample = tone (300 + 40 * k); r->pads[(size_t) k].name = "tone"; } r->home = p.ui.track; i->rack = r; return p.addInstrument (i); }

    void run()
    {
        std::cout << "Keys on a drum rack, with an MPD and an MPK\n"; p.boardsOn = p.plugins.windowless = true; plug (kMpd, 0); plug (kMini, 1); const int rack = rackWith ({ 5 }); p.selectInstrument (rack); CHECK (p.song().boards.empty()); // nothing is taken by itself: both play the one that is clicked
        auto sounding = [&] (int board, int first) { int n = 0; for (int k = 0; k < 16; ++k) n += hit (board, 1, first + k, 0.06).peak > 0.02f; return n; };
        CHECK (sounding (0, 36) == 1); PadsView v (p); p.ui.inst = rack; v.sel = 5; v.playKeys(); CHECK (v.keysOn()); CHECK (p.ui.inst == rack); std::cout << "        pads that sound with Keys on: " << sounding (0, 36) << "\n"; CHECK (sounding (0, 36) == 16);
        const auto low = hit (0, 1, 36), high = hit (0, 1, 43); CHECK (low.note == p.engine.keysBase && high.note == low.note + 7); CHECK (sounding (1, 60) == 16); // the MPK plays the same sound
        CHECK (hit (1, 1, 65).note == 65); v.keysB.onClick(); CHECK (! v.keysOn()); CHECK (sounding (0, 36) == 1); // drums again
        std::cout << "A second rack\n"; const int two = rackWith ({ 0, 1, 2 }); p.selectInstrument (two); CHECK (sounding (0, 36) == 3); p.selectInstrument (rack); CHECK (sounding (0, 36) == 1); p.claimKeyboard (kMpd, p.ui.track, two); p.selectInstrument (rack); CHECK (sounding (0, 36) == 3); // kept on one by hand, it stays there
        v.sel = 5; v.playKeys(); CHECK (sounding (0, 36) == 16); p.selectInstrument (two); CHECK (! v.keysOn() && p.engine.keysInst < 0); p.replaceSong (starterSong (false)); CHECK (p.song().boards.empty()); // a new project forgets it
        std::cout << "Library synths opened as code\n"; const int lib = p.addInstrument (makeLibrary (librarySynth ("FMRhodes1"))); CHECK (lib >= 0); auto loudest = [&] { Result z; for (int i = 0; i < 3; ++i) { const auto x = hit (1, 1, 60, 0.4); if (x.peak > z.peak) z = x; } return z; }; const auto a = loudest(); CHECK (p.libraryToCode (lib)); CHECK (p.song().instruments[(size_t) lib]->plugin != nullptr && p.song().instruments[(size_t) lib]->lib == nullptr); const auto b = loudest(); std::cout << "        library " << a.peak << ", code " << b.peak << "\n"; CHECK (a.peak > 0.02f && b.peak > a.peak * 0.5f && b.peak < a.peak * 2.0f);
        oldPlug(); blocks();
    }
    void oldPlug() // a plug-in of the older kind, with its sound on extra outputs
    {
        std::cout << "A VST2 plug-in\n"; juce::VSTPluginFormat f; juce::OwnedArray<juce::PluginDescription> ds; f.findAllTypesForFile (ds, OLD_PLUG); CHECK (ds.size() == 1 && ds[0]->isInstrument); if (ds.isEmpty()) return; const bool was = std::exchange (p.plugins.vst, true); const int slot = p.emptySlot (-1); p.addPlugin (*ds[0], slot); CHECK (p.song().instruments[(size_t) slot] && p.song().instruments[(size_t) slot]->plugin); p.selectInstrument (slot);
        for (int i = 0; i < 20; ++i) block(); const auto a = hit (1, 1, 60, 0.3); std::cout << "        it sounds at " << a.peak << "\n"; CHECK (a.peak > 0.05f); juce::MemoryBlock m; p.getStateInformation (m); p.setStateInformation (m.getData(), (int) m.getSize()); p.selectInstrument (slot); for (int i = 0; i < 20; ++i) block(); const auto b = hit (1, 1, 60, 0.3); CHECK (b.peak > a.peak * 0.7f && b.peak < a.peak * 1.4f); p.plugins.vst = was; fresh();
    }

    // Blocks of code in the other languages. Everything is measured on what comes out of the program.
    std::vector<float> hear (double secs) { std::vector<float> v; for (int i = 0; i < (int) (secs * p.rate() / 256); ++i) { if (i % 3 == 0) { p.timerCallback(); } juce::AudioBuffer<float> x (p.getTotalNumOutputChannels(), 256); x.clear(); juce::MidiBuffer m; p.processBlock (x, m); v.insert (v.end(), x.getReadPointer (0), x.getReadPointer (0) + 256); } return v; }
    static float top (const std::vector<float>& v, size_t a = 0, size_t b = ~size_t (0)) { float m = 0; for (size_t i = a; i < std::min (b, v.size()); ++i) m = std::max (m, std::abs (v[i])); return m; }
    static std::vector<int> hits (const std::vector<float>& v, float over) { std::vector<int> h; for (int i = 0; i < (int) v.size(); ++i) if (std::abs (v[(size_t) i]) > over && (h.empty() || i - h.back() > 2000)) h.push_back (i); return h; }
    int fresh() { auto s = std::make_shared<Song>(); s->layout = { 0, 1 }; s->bpm = 120; s->lpb = 4; p.replaceSong (s); hear (0.3); return 0; }
    void blocks()
    {
        std::cout << "Blocks of code in ChucK, Csound and Pure Data\n"; const juce::String click ("// click\nImpulse i => dac; while (true) { 0.9 => i.next; TL.sync(1); }"); p.code.quantBars = 1; fresh(); CHECK (top (hear (0.3)) < 0.001f);
        int r = p.addBlock (0, false, 0, click, "ck"); p.launchCode (0, r); auto v = hear (2.1); { int n = 0; for (float x : v) n += std::abs (x) > 0.2f; CHECK (n <= 6); } /* one click a beat, not a burst */ CHECK (p.code.cells[0][(size_t) r] == CodeBridge::playing); CHECK (hits (v, 0.2f).size() >= 4); // with the song stopped it plays at once
        p.stopCode (0, r); hear (0.2); CHECK (top (hear (1)) < 0.001f && p.code.cells[0][(size_t) r] == CodeBridge::stopped);
        { // the block clicks on the beat, a note clicks half a beat later: in one take, so that nothing else can come between them
            auto d = std::make_shared<SampleData>(); d->rate = 48000; d->name = "tick"; d->audio.setSize (1, 200); d->audio.clear(); d->audio.setSample (0, 0, 0.9f); d->buildPeaks(); const int k = p.addInstrument (makeInstrument (d)); p.editPattern ([k] (Pattern& q) { for (int l = 2; l < q.lines; l += 4) q.tracks[0].cell (l, 0) = { 60, k, 127, 0 }; });
            p.launchCode (0, r); hear (0.2); p.togglePlay (0); v = hear (6); const auto h = hits (v, 0.05f); int worst = 0; for (size_t i = 1; i < h.size(); ++i) worst = std::max (worst, std::abs (h[i] - h[i - 1] - 12000)); if (worst > 4) { for (int x : h) std::cout << x << " "; std::cout << "\n"; } std::cout << "        first at " << (h.empty() ? -1 : h[0]) << ", " << h.size() << " clicks, block and notes at most " << worst << " samples off\n"; CHECK (h.size() >= 23 && h[0] < 3000 && worst <= 4); p.stopSong(); p.editPattern ([] (Pattern& q) { for (int l = 0; l < q.lines; ++l) q.tracks[0].cell (l, 0) = {}; });
        }
        hear (0.3); p.launchCode (0, r); p.togglePlay (0); hear (1.1); p.stopSong(); hear (0.2); CHECK (p.code.cells[0][(size_t) r] == CodeBridge::armed && top (hear (0.5)) < 0.001f); p.togglePlay (0); CHECK (hits (hear (2.1), 0.2f).size() >= 4); // Play brings it back
        const int fx = p.addBlock (0, true, 1, "// quiet\nadc.left => Gain l => dac.left; adc.right => Gain r => dac.right; 0.25 => l.gain => r.gain; while (true) 1::day => now;", "ck"); const float loud = top (hear (1.1)); p.launchCode (0, fx); hear (0.3); const float soft = top (hear (1.1)); std::cout << "        an effect takes " << loud << " to " << soft << "\n"; CHECK (std::abs (soft / loud - 0.25f) < 0.02f); p.stopCode (0, fx); hear (0.3); CHECK (std::abs (top (hear (1.1)) - loud) < 0.02f);
        const int two = p.addBlock (0, false, 0, "; tone\ninstr 1\n outs poscil:a(0.3, 440), poscil:a(0.3, 440)\nendin\nschedule(1, 0, -1)\n", "cs"); p.launchCode (0, two); CHECK (p.code.cells[0][(size_t) two] != CodeBridge::broken); hear (2.2); CHECK (p.code.cells[0][(size_t) two] == CodeBridge::playing && p.code.cells[0][(size_t) r] == CodeBridge::stopped); v = hear (0.5); CHECK (top (v) > 0.05f && top (v) < 0.31f); // one instrument at a time, from the next bar on
        p.setCodeText (0, two, "instr 1\n outs nonsense(\nendin\n"); p.launchCode (0, two); hear (0.5); CHECK (p.code.cells[0][(size_t) two] == CodeBridge::broken && top (hear (0.5)) > 0.05f); // a mistake never stops what plays
        const auto pd = *patchLanguage ("pd"); const int three = p.addBlock (1, false, 0, pd.blankBlock, "pd", "note"); p.stopCode (0, two); p.launchCode (1, three); hear (2.4); CHECK (p.code.cells[1][(size_t) three] == CodeBridge::playing && top (hear (0.5)) > 0.02f); p.stopCode (1, three); hear (0.5);
        // steps in the code lane start a block on the dot
        const int later = p.addBlock (1, false, 1, click, "ck"); p.stopSong(); p.launchCode (1, later); p.stopCode (1, later); p.editPattern ([later] (Pattern& q) { q.tracks[1].code = { { 8, later }, { 24, -1 } }; }); hear (0.5); p.togglePlay (0); v = hear (4); const auto h = hits (v, 0.2f); for (int x : h) std::cout << " " << x; std::cout << "\n        started by a step at " << (h.empty() ? -1.0 : h[0] / p.rate()) << " s, " << h.size() << " beats\n"; CHECK (! h.empty() && std::abs (h[0] / p.rate() - 0.2 - 1.0) < 0.01 && h.size() == 4 && std::abs (h[1] - h[0] - 24000) <= 1); p.stopSong(); hear (0.3);
        p.edit ([] (Song& s) { s.master.docs = { { "mine", "; x", "", 0, -1, "cs" } }; }); juce::MemoryBlock m; p.getStateInformation (m); fresh(); p.setStateInformation (m.getData(), (int) m.getSize()); hear (0.5); CHECK (p.song().master.docs.size() == 1 && p.song().master.docs[0].lang == "cs"); CHECK (p.song().codeOf (0).lang[(size_t) two] == "cs" && p.song().codeOf (1).names[(size_t) three] == "note");
        const int to = p.moveBlock (1, three, 0, 0, false); CHECK (to >= 0 && p.song().codeOf (0).lang[(size_t) to] == "pd" && p.song().codeOf (1).lang[(size_t) three].isEmpty());
        std::cout << "Blocks that talk to each other\n"; fresh(); p.code.quantBars = 0; const int say = p.addBlock (0, false, 0, "// boss\n0.1 => float v; while (true) { TL.send(\"loud\", v); 1::second => now; 0.4 => v; }", "ck"), low = p.addBlock (1, false, 0, "; listener\ninstr 1\n asig = a(chnget:k(\"@loud\"))\n outs asig, asig\n chnset chnget:k(\"@loud\") * 2, \"@double\"\nendin\nschedule(1, 0, -1)\n", "cs"); p.launchCode (0, say); p.launchCode (1, low); v = hear (0.8); const float one = std::abs (v.back()); v = hear (1); const float four = std::abs (v.back()); std::cout << "        ChucK says 0.1, then 0.4; Csound plays " << one << ", then " << four << "\n"; CHECK (one > 0.05f && std::abs (four / one - 4) < 0.05f);
        auto& sh = Shared::all(); CHECK (std::abs (sh.get (sh.find ("double")) - 0.8f) < 0.001f); const int box = p.addBlock (1, true, 1, "#N canvas 0 0 400 300 12;\n#X obj 20 20 r @double;\n#X obj 20 60 + 1;\n#X obj 20 100 s @more;\n#X obj 120 20 adc~;\n#X obj 120 60 dac~;\n#X connect 0 0 1 0;\n#X connect 1 0 2 0;\n#X connect 3 0 4 0;\n#X connect 3 1 4 1;\n", "pd"); p.launchCode (1, box); hear (0.5); CHECK (std::abs (sh.get (sh.find ("more")) - 1.8f) < 0.001f); // and Pure Data adds one
        std::cout << "Documents of the main terminal\n"; fresh(); CHECK (p.playTerm ("a", "ck", click, -1).isEmpty()); v = hear (2.1); std::cout << "        a document clicks at " << top (v) << ", " << hits (v, 0.1f).size() << " times, slot " << p.termOf ("a") << "\n"; CHECK (hits (v, 0.1f).size() >= 4 && p.termOf ("a") >= 0); CHECK (p.playTerm ("b", "cs", "instr 1\n outs poscil:a(0.05, 440), poscil:a(0.05, 440)\nendin\nschedule(1, 0, -1)\n", 1).isEmpty()); p.togglePlay (0); hear (0.5); p.stopSong(); hear (0.3); CHECK (p.termOf ("a") >= 0 && p.termOf ("b") >= 0 && top (hear (1.1)) > 0.12f); // the song has no hold over them
        p.setTerminalOff (true); hear (0.3); CHECK (top (hear (1.1)) < 0.001f); p.setTerminalOff (false); hear (0.3); p.stopTerm ("a"); hear (0.2); { const float t = top (hear (1.1)); CHECK (t > 0.01f && t < 0.2f); } CHECK (p.playTerm ("b", "cs", "instr 1\n outs nonsense(\nendin\n", 1).isNotEmpty() && p.termOf ("b") >= 0); p.stopTerm(); hear (0.3); CHECK (top (hear (0.5)) < 0.001f && p.termOf ("b") < 0);
        std::cout << "Every block that comes with the program\n"; for (const bool song : { true, false }) { std::cout << (song ? "  while the song plays\n" : "  with the song stopped\n"); fresh(); if (song) p.togglePlay (0); for (auto& l : patchLanguages()) if (l.blocks) for (auto& e : l.blocks()) if (! e.effect) { const int q = p.addBlock (0, false, 0, e.text, l.key, e.name); p.code.quantBars = 0; p.launchCode (0, q); v = hear (3); const float t = top (v); const bool good = p.code.cells[0][(size_t) q] == CodeBridge::playing && t > 0.01f && t < 1.6f; failures += ! good; std::cout << (good ? "  ok    " : "  FAIL  ") << l.name << ": " << e.name << "  peak " << t << (good ? "" : "   " + p.made[(size_t) q].error + p.code.log.substring (std::max (0, p.code.log.length() - 600))) << "\n"; p.removeBlock (0, q); hear (0.2); } p.stopSong(); }
    }
};

int main()
{
    void reportCrashes(); reportCrashes(); std::cout << std::unitbuf; juce::ScopedJuceInitialiser_GUI gui;
    {
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone); auto p = std::make_unique<Processor>(); juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined); p->setPlayConfigDetails (0, 2, 48000, 256); p->prepareToPlay (48000, 256); AppTest t { *p }; t.run();
    }
    std::cout << (failures ? "FAILURES: " : "All passed") << (failures ? juce::String (failures) : juce::String()) << "\n"; return failures;
}
