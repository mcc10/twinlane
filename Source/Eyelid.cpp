#include "Editor.h"
using juce::String;

// The eyelid: every screen goes black until a key, a click or the mouse, to hear a song without looking at it. The song plays on, and MIDI does not wake it.
struct Lid : juce::Component, private juce::Timer
{
    Lid (juce::Rectangle<int> area, std::function<void()> wake) : onWake (std::move (wake))
    {
        setOpaque (false); setWantsKeyboardFocus (true); setMouseCursor (juce::MouseCursor::NoCursor); setBounds (area); setAlwaysOnTop (true); addToDesktop (juce::ComponentPeer::windowIsTemporary); setBounds (area); setVisible (true); toFront (true); from = juce::Desktop::getMousePosition(); began = juce::Time::getMillisecondCounter(); startTimerHz (60);
    }
    float shut() const { const float t = juce::jlimit (0.0f, 1.0f, (float) (juce::Time::getMillisecondCounter() - began) / 380.0f); return t * t * (3 - 2 * t); }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::black); const float k = shut(), w = (float) getWidth(), h = (float) getHeight(); if (k >= 1) return g.fillAll();
        juce::Path top, low; const float mid = h * 0.62f, a = mid * k, b = h - (h - mid) * k, bow = h * 0.16f * (1 - k); top.startNewSubPath (0, 0); top.lineTo (w, 0); top.lineTo (w, a); top.quadraticTo (w / 2, a - bow, 0, a); top.closeSubPath(); low.startNewSubPath (0, h); low.lineTo (w, h); low.lineTo (w, b); low.quadraticTo (w / 2, b + bow, 0, b); low.closeSubPath(); g.fillPath (top); g.fillPath (low);
    }
    bool settled() const { return juce::Time::getMillisecondCounter() - began > 600; } // the click that closed it, and the hand leaving the mouse, do not open it
    void timerCallback() override
    {
        if (! done) { repaint(); done = shut() >= 1; } const auto now = juce::Desktop::getMousePosition(); if (! settled()) { from = now; return; } startTimerHz (25); if (now.getDistanceFrom (from) > 6) wakeUp();
    }
    bool keyPressed (const juce::KeyPress&) override { wakeUp(); return true; } void modifierKeysChanged (const juce::ModifierKeys& m) override { if (settled() && m.isAnyModifierKeyDown()) wakeUp(); } void mouseDown (const juce::MouseEvent&) override { if (settled()) wakeUp(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { if (settled()) wakeUp(); }
    void wakeUp() { if (std::exchange (woken, true)) return; juce::MessageManager::callAsync (onWake); }
    std::function<void()> onWake; juce::Point<int> from; juce::uint32 began = 0; bool done = false, woken = false;
};
static std::vector<std::unique_ptr<Lid>>& lids() { static std::vector<std::unique_ptr<Lid>> v; return v; }
bool eyesShut() { return ! lids().empty(); }
void openEyes() { lids().clear(); }
void shutEyes (juce::Component& back) // back: what has the keyboard afterwards
{
    if (eyesShut()) return; juce::Component::SafePointer<juce::Component> to (&back); auto wake = [to] { openEyes(); if (to) { if (auto* t = to->getTopLevelComponent()) t->toFront (true); to->grabKeyboardFocus(); } };
    for (auto& d : juce::Desktop::getInstance().getDisplays().displays) lids().push_back (std::make_unique<Lid> (d.totalArea, wake)); if (! lids().empty()) lids().front()->grabKeyboardFocus();
}
void EyeButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat(); g.setColour (findColour (buttonColourId).brighter (down ? 0.3f : over ? 0.15f : 0.0f)); g.fillRect (r); r = r.withSizeKeepingCentre (18, 12); g.setColour (juce::Colours::white.withAlpha (0.9f)); juce::Path lid; lid.startNewSubPath (r.getX(), r.getY() + 2); lid.quadraticTo (r.getCentreX(), r.getBottom() + 2, r.getRight(), r.getY() + 2); g.strokePath (lid, juce::PathStrokeType (1.6f)); // a closed eye with its lashes
    for (float a : { 0.12f, 0.37f, 0.63f, 0.88f }) { const float x = r.getX() + a * r.getWidth(), bend = 4 * a * (1 - a), y = r.getY() + 2 + bend * (r.getHeight() / 2); g.drawLine (x, y, x + (a - 0.5f) * 6, y + 4, 1.4f); }
}
