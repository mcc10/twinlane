#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// The microphone of a phone that runs Twinlane Camera, for recording into a slot or a pad. It uses the video editor's connection to phones,
// but no pictures. Nothing is asked of the network until somebody wants a phone. For the message thread.
class PhoneMic
{
public:
    PhoneMic(); ~PhoneMic();
    struct Phone { juce::String id, name; bool paired = false; }; // paired: its code is known
    void look(); std::vector<Phone> phones() const;               // the ones known, and the ones that answered. Empty until look() has been called
    void use (const Phone&, const juce::String& code = {}); void useAddress (const juce::String& address, const juce::String& code); void leave();
    bool chosen() const { return id.isNotEmpty(); } juce::String name() const, says() const; bool ready() const; // says: why it is not ready, in words
    void tick(); float level = 0;                                 // keeps the phone, and measures it
    void clear(); void read (std::vector<float>& l, std::vector<float>& r); static constexpr double rate = 48000;
private:
    struct Impl; std::unique_ptr<Impl> in; juce::String id; juce::uint32 heard = 0, asked = 0; std::vector<float> kept[2]; void join (const juce::String&);
};
