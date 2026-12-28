#pragma once
#include "Media.h"
#include <juce_audio_basics/juce_audio_basics.h>
namespace tv
{
// The mixer. Every sound that can be recorded or sent to OBS has a strip with a level, a fader and a mute. What comes out goes to recordings and to OBS;
// it does not change what is heard from the speakers.
class Desk : private juce::Thread
{
public:
    struct Strip
    {
        String id, name; std::atomic<float> gain { 1 }, level { 0 }, most { 0 }; std::atomic<bool> mute { false }, over { false }, here { false }; // level: after the fader. most: the loudest that came in since it was last set to 0. here: sound is arriving
        void tap (std::shared_ptr<SoundTap> t) { const std::lock_guard<std::mutex> l (lock); if (t != source) { source = std::move (t); primed = false; } } std::shared_ptr<SoundTap> tap() const { const std::lock_guard<std::mutex> l (lock); return source; }
    private:
        friend class Desk; mutable std::mutex lock; std::shared_ptr<SoundTap> source; bool primed = false; float last = 0; int quiet = 0;
    };
    using StripPtr = std::shared_ptr<Strip>;
    Desk(); ~Desk() override { stopThread (3000); }
    StripPtr strip (const String& id, const String& name = {}); void remove (const String& id); std::vector<StripPtr> strips() const; StripPtr out; // made when it is new
    std::shared_ptr<SoundTap> listen(); // the mix, for as long as you keep it
    static constexpr float kFloor = -60, kTop = 6; static float place (float gain) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (gain, kFloor) - kFloor) / (kTop - kFloor)); } static float gainAt (float place) { return place <= 0.002f ? 0 : juce::Decibels::decibelsToGain (kFloor + juce::jlimit (0.0f, 1.0f, place) * (kTop - kFloor)); }
private:
    void run() override; mutable std::mutex lock; std::vector<StripPtr> all; std::vector<std::weak_ptr<SoundTap>> ears;
};
// The browser page's part that plays sound: 16-bit numbers as they come, a little ahead of time so that small delays on the network are not heard.
String soundScript (const String& address, int channels);
} // namespace tv
