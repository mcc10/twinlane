#include "SongClock.h"
#include "Editor.h"

namespace tl
{
juce::String clockText (double seconds, int unit, bool ms)
{
    if (! std::isfinite (seconds)) seconds = 0; const auto all = (juce::int64) std::floor (std::max (0.0, seconds) * 1000 + 1.0e-6); juce::int64 left = all; juce::String s;
    static const struct { int unit; juce::int64 size; const char* name; } big[] = { { clockYears, 31557600000, "y" }, { clockMonths, 2629800000, "mo" }, { clockWeeks, 604800000, "w" }, { clockDays, 86400000, "d" } }; // a year of 365.25 days, a month of a twelfth of that
    if (unit == clockAuto) { unit = all >= 3600000 ? clockHours : clockMinutes; for (auto& b : big) if (all >= b.size) { unit = b.unit; break; } }
    for (auto& b : big) if (b.unit <= unit) { s << (left / b.size) << b.name << " "; left %= b.size; }
    auto two = [] (juce::int64 n) { return juce::String (n).paddedLeft ('0', 2); };
    if (unit >= clockHours) { s << two (left / 3600000) << ":"; left %= 3600000; } s << two (left / 60000) << ":" << two (left / 1000 % 60); if (ms) s << "." << juce::String (left % 1000).paddedLeft ('0', 3); return s;
}
}
SongClock::SongClock (Processor& q) : p (q)
{
    left = settings().getBoolValue ("clockLeft"); ms = settings().getBoolValue ("clockMs"); unit = juce::jlimit (0, tl::kClockUnits - 1, settings().getIntValue ("clockUnit")); setTooltip ("How much of the song has played, or how much is left, and how long it is. Click to switch between them. Right-click for hours, days, weeks, months, years and milliseconds");
    setMouseCursor (juce::MouseCursor::PointingHandCursor); text = now(); startTimerHz (30);
}
juce::String SongClock::now() const
{
    const auto& s = p.song(); const double per = tl::samplesPerLine (s, 1), all = tl::songLines (s) * per, at = juce::jlimit (0.0, all, p.engine.songLine.load() * per); int u = unit; if (u == tl::clockAuto) { u = all >= 3600 ? tl::clockHours : tl::clockMinutes; for (auto [least, big] : { std::pair (86400.0, tl::clockDays), std::pair (604800.0, tl::clockWeeks), std::pair (2629800.0, tl::clockMonths), std::pair (31557600.0, tl::clockYears) }) if (all >= least) u = big; } // both in the same units
    return (left ? "-" : "") + tl::clockText (left ? all - at : at, u, ms) + "  /  " + tl::clockText (all, u, ms);
}
int SongClock::wide() const { return juce::jlimit (90, 420, juce::roundToInt (juce::GlyphArrangement::getStringWidth (sans (12), (left ? juce::String() : juce::String ("-")) + text)) + 16); }
void SongClock::timerCallback()
{
    if (! isShowing() || (Processor::audioOnly() && (++turn & 1) != 0)) return; const auto t = now(); if (t == text) return; text = t; if (const int w = wide(); std::abs (w - was) > 6) { was = w; if (onWidth) onWidth(); } repaint();
}
void SongClock::paint (juce::Graphics& g) { g.setFont (sans (12)); g.setColour (isMouseOver() || p.engine.playing ? col::text : col::text.withAlpha (0.8f)); g.drawText (text, getLocalBounds(), juce::Justification::centredRight); }
void SongClock::keep() { settings().setValue ("clockLeft", left); settings().setValue ("clockMs", ms); settings().setValue ("clockUnit", unit); timerCallback(); }
void SongClock::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return menu(); left = ! left; keep(); }
void SongClock::menu()
{
    juce::PopupMenu m; auto me = juce::Component::SafePointer<SongClock> (this); m.addItem ("Time played", true, ! left, [me] { if (me) { me->left = false; me->keep(); } }); m.addItem ("Time left", true, left, [me] { if (me) { me->left = true; me->keep(); } }); m.addSeparator();
    static const char* const names[] = { "As long as the song needs", "Minutes and seconds", "From hours", "From days", "From weeks", "From months", "From years" }; for (int k = 0; k < tl::kClockUnits; ++k) m.addItem (names[k], true, unit == k, [me, k] { if (me) { me->unit = k; me->keep(); } });
    m.addSeparator(); m.addItem ("Milliseconds", true, ms, [me] { if (me) { me->ms = ! me->ms; me->keep(); } }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
}
