#pragma once
#include <juce_core/juce_core.h>
#include <memory>

// The link to Blender: Twinlane says where it is, what each channel plays and how loud it is, and lets Blender start and stop it. One line of JSON at a
// time, over a port that only programs on this computer can reach. Off until it is switched on.
class Processor;
class Bridge
{
public:
    static constexpr int kPort = 49317;
    explicit Bridge (Processor&, int port = kPort); ~Bridge();
    bool listening() const; int friends() const; // how many are connected
    static bool saveAddOn (const juce::File&);
private:
    struct Inside; std::unique_ptr<Inside> in;
};
// The same as OSC, for ossia score, Godot, TouchDesigner and whatever else takes it. It also takes play, stop, a position and events for code.
class OscBridge
{
public:
    static constexpr int kSend = 49318, kTake = 49319;
    OscBridge (Processor&, const juce::String& to /* address:port, or several with commas */, int take = kTake); ~OscBridge(); // take: only programs on this computer can reach it
    bool listening() const, sending() const; static bool saveScript (const juce::File&), saveSketch (const juce::File&); // for Godot, for Processing
private:
    struct Inside; std::unique_ptr<Inside> in;
};
void songGoTo (Processor&, double seconds); void songPlay (Processor&, double seconds = -1 /* from where it is */); void songStop (Processor&);
