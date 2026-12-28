#pragma once
#include "Link.h"
#include "Render.h"
#include "Ui.h"
#include "Help.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
namespace tv
{
// The video synth as an instrument: notes from a track play its picture. The Video editor shows it in a synth clip set to the same channel.
class SynthPlugin : public juce::AudioProcessor, private juce::Timer
{
public:
    enum K { kShape, kFx, kFy, kWarpK, kHueK, kSpreadK, kRateK, kReleaseK, kFoldK, kMirrorK, kPixelK, kSatK, kLightK, kAttackK, kNotesK, kChannelK, kCount, kLfos = 4, kLfoKnobs = 5, kAll = kCount + kLfos * kLfoKnobs }; SynthPlugin(); ~SynthPlugin() override { stopTimer(); } SynthState state() const; juce::AudioParameterFloat* knob (int i) const { return knobs[(size_t) i]; } static String valueText (int k, float v); static int target (float v); float value (int k) const, lfoOn (int target, unsigned busy) const, lfoValue (int l, unsigned busy) const; static constexpr int amountOf (int l) { return kAll + l * 2; } static constexpr int speedOf (int l) { return kAll + l * 2 + 1; } // value: with its LFOs
    juce::MidiKeyboardState keys;
    void prepareToPlay (double r, int) override { rate = r; } void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); } juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const String getName() const override { return "Twinlane Video Synth"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return {}; } void changeProgramName (int, const String&) override {}
    void getStateInformation (juce::MemoryBlock& m) override { juce::XmlElement x ("VIDEOSYNTH"); for (auto* k : knobs) x.setAttribute (k->paramID, k->get()); copyXmlToBinary (x, m); } void setStateInformation (const void* d, int n) override { if (const auto x = getXmlFromBinary (d, n); x && x->hasTagName ("VIDEOSYNTH")) for (auto* k : knobs) if (x->hasAttribute (k->paramID)) *k = (float) x->getDoubleAttribute (k->paramID); }
private:
    void timerCallback() override; std::array<juce::AudioParameterFloat*, kAll> knobs {}; std::atomic<double> beat { 0 }; std::array<std::atomic<double>, kLfos> ahead {}; FollowLink followLink; Follow heard; std::array<std::atomic<float>, (size_t) kTracks * 2> follow {}; struct Voice { int note = -1; bool held = false; float env = 0, vel = 0; juce::uint32 age = 0; }; std::array<Voice, 4> v; juce::uint32 count = 0; std::array<std::atomic<float>, 4> level {}, pitch {}; std::atomic<double> phase { 0 }; double rate = 48000; SynthLink link; bool wasOn = false; double lastBeat = 0;
};
} // namespace tv
