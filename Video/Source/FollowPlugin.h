#pragma once
#include "Link.h"
#include "Ui.h"
#include <juce_audio_processors/juce_audio_processors.h>
namespace tv
{
// An effect for a track in Twinlane. The sound goes through as it is; how loud it is and which note it plays go to the video synth.
class PitchFinder // one note at a time, from about 40 to 1500 Hz
{
public:
    void prepare (double rate); void put (const float* l, const float* r, int n); float find (float& sure); // the note as a MIDI number, or -1. put: the audio thread. find: another
private:
    static constexpr int kRing = 4096, kLag = 330, kWindow = 640; std::array<std::atomic<float>, kRing> ring {}; std::atomic<int> at { 0 }; int down = 4, step = 0; float a = 0, b = 0, sum = 0, k = 0.2f; std::atomic<double> rate { 12000 };
};
class FollowPlugin : public juce::AudioProcessor, private juce::Thread
{
public:
    enum K { kTrack, kGain, kAttack, kRelease, kLow, kHigh, kGlide, kCount }; FollowPlugin(); ~FollowPlugin() override { stopThread (2000); } juce::AudioParameterFloat* knob (int i) const { return knobs[(size_t) i]; } static String valueText (int k, float v); std::atomic<float> loud { 0 }, pitch { 0 }, note { -1 };
    void prepareToPlay (double r, int) override { rate = r; finder.prepare (r); } void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o; } juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const String getName() const override { return "Twinlane Video Follow"; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return {}; } void changeProgramName (int, const String&) override {}
    void getStateInformation (juce::MemoryBlock& m) override { juce::XmlElement x ("VIDEOFOLLOW"); for (auto* k : knobs) x.setAttribute (k->paramID, k->get()); copyXmlToBinary (x, m); } void setStateInformation (const void* d, int n) override { if (const auto x = getXmlFromBinary (d, n); x && x->hasTagName ("VIDEOFOLLOW")) for (auto* k : knobs) if (x->hasAttribute (k->paramID)) *k = (float) x->getDoubleAttribute (k->paramID); }
private:
    void run() override; std::array<juce::AudioParameterFloat*, kCount> knobs {}; PitchFinder finder; FollowLink link; double rate = 48000; float env = 0;
};
} // namespace tv
