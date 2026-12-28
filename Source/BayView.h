#pragma once
#include "Editor.h"
#include "Bay.h"
// The patchbay on the screen: every module with its knobs and sockets, and the cables between them. Or the same patch as text.
struct BayPane : juce::Component, private juce::Timer
{
    explicit BayPane (tl::PatchPlug&); void show(); std::function<void (const juce::String&)> onChange; std::function<void (const juce::String&)> onSay; void resized() override; void paint (juce::Graphics&) override; static juce::String keepSetup (const juce::String& from, const juce::String& to); // the settings that belong to your guitar, not to a patch
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMove (const juce::MouseEvent&) override;
    struct Jack { int module = -1, index = 0; bool out = false; }; Jack jackAt (juce::Point<float>) const; juce::Point<float> placeOf (Jack) const; juce::Point<float> knobPlace (int module, int knob) const; juce::Rectangle<float> box (int module) const; juce::String text() const; // in the pane's own measure
private:
    void timerCallback() override; void change (bool step = true), turn (int module, int knob, float value, bool step), look(), drawCable (juce::Graphics&, juce::Point<float>, juce::Point<float>, juce::Colour, float wide) const; bool knobAt (juce::Point<float>, int& module, int& knob) const; float valueOf (int module, int knob) const; tl::BayCore* core() const { return dynamic_cast<tl::BayCore*> (plug.playing()); } juce::Colour colourOf (const tl::BayCable&) const; void undo(); void hint (const juce::String&);
    tl::PatchPlug& plug; tl::BayPatch pat; std::vector<juce::String> past; juce::Rectangle<float> area; float scale = 1; enum { nothing, cable, lift, turning } drag = nothing; Jack from; tl::BayCable held; juce::Point<float> at, begun; int module = 0, knob = 0, chosen = -1; float was = 0; juce::String shown, under;
    Btn testB { "Test string", col::code }, hearB { "Hear my guitar", col::audio }, textB { "As text" }, undoB { "Undo" }, unplugB { "Unplug" }; Knob amount; juce::TextEditor words; bool asText = false; float seen[4] {};
};
std::function<bool (bool press)>& guitarToTrack(); // is the live input heard on the chosen track; press: switches that
