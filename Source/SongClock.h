#pragma once
#include "Processor.h"

// How far the song is: from its start or to its end, and how long it is.
namespace tl
{
enum ClockUnit { clockAuto, clockMinutes, clockHours, clockDays, clockWeeks, clockMonths, clockYears, kClockUnits };
juce::String clockText (double seconds, int unit, bool ms); // unit: the biggest one that is shown; clockAuto: what the time needs
}
struct SongClock : juce::Component, juce::SettableTooltipClient, private juce::Timer
{
    explicit SongClock (Processor&); int wide() const; std::function<void()> onWidth;
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override;
private:
    Processor& p; juce::String text; bool left = false, ms = false; int unit = tl::clockAuto; mutable int was = 0; unsigned turn = 0; void timerCallback() override; juce::String now() const; void keep(), menu();
};
