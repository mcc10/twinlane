#pragma once
#include "Desk.h"
#include "Ui.h"
namespace tv
{
struct MixerView : juce::Component, juce::TooltipClient // one strip for each sound: name, mute, and a meter that is its fader too
{
    explicit MixerView (Desk& d) : desk (d) { setOpaque (true); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; juce::String getTooltip() override; void tick() { repaint(); } static constexpr int kHigh = 50; std::vector<Desk::StripPtr> shown() const; juce::Rectangle<int> cell (int i, int n) const, muteBox (juce::Rectangle<int>) const, meterBox (juce::Rectangle<int>) const;
private:
    Desk& desk; Desk::StripPtr held; juce::Rectangle<int> bar;
};
} // namespace tv
