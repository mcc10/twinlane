// Drives the program itself, as a controller and a person would, without opening its window.
#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include "../Source/Patch.h"
#include "../Source/Kits.h"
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
    int rackWith (std::vector<int> pads) { auto i = std::make_shared<Instrument> (*makeRack (false)); auto r = std::make_shared<Rack> (*i->rack); for (auto& x : r->pads) x.sample = nullptr; for (int k : pads) { r->pads[(size_t) k].sample = tone (300 + 40 * k); r->pads[(size_t) k].name = "tone"; } r->home = p.ui.track; i->rack = r; const int k = p.addInstrument (i); p.claimPads (k); return k; }

    void run()
    {
        std::cout << "Keys on a drum rack, with an MPD and an MPK\n"; p.boardsOn = p.plugins.windowless = true; plug (kMpd, 0); plug (kMini, 1); const int rack = rackWith ({ 5 }); CHECK (p.song().boardOf (kMpd) != nullptr); // the rack takes the MPD
        auto sounding = [&] (int board, int first) { int n = 0; for (int k = 0; k < 16; ++k) n += hit (board, 1, first + k, 0.06).peak > 0.02f; return n; };
        CHECK (sounding (0, 36) == 1); PadsView v (p); p.ui.inst = rack; v.sel = 5; v.playKeys(); CHECK (v.keysOn()); CHECK (p.ui.inst == rack); std::cout << "        pads that sound with Keys on: " << sounding (0, 36) << "\n"; CHECK (sounding (0, 36) == 16);
        const auto low = hit (0, 1, 36), high = hit (0, 1, 43); CHECK (low.note == p.engine.keysBase && high.note == low.note + 7); CHECK (sounding (1, 60) == 16); // the MPK plays the same sound
        CHECK (hit (1, 1, 65).note == 65); v.keysB.onClick(); CHECK (! v.keysOn()); CHECK (sounding (0, 36) == 1); // drums again
        std::cout << "A second rack\n"; const int two = rackWith ({ 0, 1, 2 }); p.selectInstrument (two); CHECK (sounding (0, 36) == 3); p.selectInstrument (rack); CHECK (sounding (0, 36) == 1); p.claimKeyboard (kMpd, p.ui.track, two); p.selectInstrument (rack); CHECK (sounding (0, 36) == 3); // kept on one by hand, it stays there
        v.sel = 5; v.playKeys(); CHECK (sounding (0, 36) == 16); p.selectInstrument (two); CHECK (! v.keysOn() && p.engine.keysInst < 0);
        std::cout << "Library synths opened as code\n"; const int lib = p.addInstrument (makeLibrary (librarySynth ("FMRhodes1"))); CHECK (lib >= 0); const auto a = hit (1, 1, 60, 0.4); CHECK (p.libraryToCode (lib)); CHECK (p.song().instruments[(size_t) lib]->plugin != nullptr && p.song().instruments[(size_t) lib]->lib == nullptr); const auto b = hit (1, 1, 60, 0.4); std::cout << "        library " << a.peak << ", code " << b.peak << "\n"; CHECK (a.peak > 0.02f && b.peak > a.peak * 0.6f && b.peak < a.peak * 1.6f);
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
