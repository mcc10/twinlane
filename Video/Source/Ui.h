#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
namespace tv // Twinlane has a Look and a Btn of its own
{
// The colours of Twinlane. Blue is chosen or on, green is playing, red is recording or wrong.
namespace col { const juce::Colour bg { 0xff17181a }, panel { 0xff222326 }, raised { 0xff383a3f }, line { 0xff494c53 }, text { 0xffeeeeee }, dim { 0xff9a9ca2 }, bar { 0xff313338 }, play { 0xff35c46a }, blue { 0xff4d8dff }, rec { 0xffff4b55 }; }
inline juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
inline bool& plainWanted() { static bool b = true; return b; } // tests turn it off
inline void plainDrawing (juce::Component& c) // Windows: pictures made by the processor did not reach the screen through Direct2D, so these windows are drawn without it
{
   #if JUCE_WINDOWS
    if (auto* p = c.getPeer(); p != nullptr && plainWanted() && p->getCurrentRenderingEngine() != 0) { p->setCurrentRenderingEngine (0); c.repaint(); }
   #else
    juce::ignoreUnused (c);
   #endif
}
struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::TextButton::buttonColourId, col::raised); setColour (juce::TextButton::textColourOffId, col::text); setColour (juce::TextButton::textColourOnId, col::bg); setColour (juce::PopupMenu::backgroundColourId, col::raised); setColour (juce::PopupMenu::textColourId, col::text); setColour (juce::PopupMenu::headerTextColourId, col::dim); setColour (juce::PopupMenu::highlightedBackgroundColourId, col::blue); setColour (juce::PopupMenu::highlightedTextColourId, col::bg);
        setColour (juce::AlertWindow::backgroundColourId, col::panel); setColour (juce::AlertWindow::textColourId, col::text); setColour (juce::AlertWindow::outlineColourId, col::line); setColour (juce::TextEditor::backgroundColourId, col::bg); setColour (juce::TextEditor::textColourId, col::text); setColour (juce::TextEditor::outlineColourId, col::line); setColour (juce::TextEditor::focusedOutlineColourId, col::blue); setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff7a8296)); setColour (juce::ScrollBar::trackColourId, juce::Colour (0xff101113)); setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    }
    void drawCallOutBoxBackground (juce::CallOutBox&, juce::Graphics& g, const juce::Path& p, juce::Image&) override { g.setColour (col::panel); g.fillPath (p); g.setColour (col::line); g.strokePath (p, juce::PathStrokeType (1.5f)); }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down) override { g.setColour ((down ? c.darker (0.2f) : over ? c.brighter (0.12f) : c).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f)); g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 1.5f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return sans (13); }
};
struct Btn : juce::TextButton { Btn (const juce::String& t = {}, juce::Colour on = col::blue) : TextButton (t) { setColour (buttonOnColourId, on); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); } int wide() const { return juce::GlyphArrangement::getStringWidthInt (sans (13), getButtonText()) + 20; } };
struct Dial : juce::Component, juce::SettableTooltipClient // a setting: its name, a bar and its value. Drag, double-click resets, right-click for more
{
    juce::String name; float lo = 0, hi = 1, def = 0, value = 0, live = -1.0e9f, skew = 1; /* live: where its LFOs have it now */ bool canAuto = false, isAuto = false, shown = false; std::function<juce::String (float)> text; std::function<void (float, bool first)> onChange; std::function<void()> onAuto; std::function<void (juce::PopupMenu&)> onMenu;
    float pos (float v) const { const float t = (v - lo) / std::max (1.0e-6f, hi - lo); return lo < 0 ? t : std::pow (juce::jlimit (0.0f, 1.0f, t), 1 / skew); } float val (float t) const { t = juce::jlimit (0.0f, 1.0f, t); return lo + (hi - lo) * (lo < 0 ? t : std::pow (t, skew)); }
    juce::Rectangle<int> box() const { return getLocalBounds().withTrimmedRight (canAuto ? 24 : 0).reduced (0, 1); }
    void paint (juce::Graphics& g) override
    {
        const auto r = box(); g.setColour (col::raised); g.fillRoundedRectangle (r.toFloat(), 1.5f); const float a = (float) r.getWidth() * pos (value), z = (float) r.getWidth() * pos (juce::jlimit (lo, hi, lo < 0 ? 0.0f : lo)); g.setColour (isAuto ? juce::Colour (0xff35588f) : juce::Colour (0xff55585f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (a, z), (float) r.getY(), std::max (a, z), (float) r.getBottom())); g.setColour (isAuto ? col::blue : col::text); g.fillRect (a - 1, (float) r.getY(), 2.0f, (float) r.getHeight());
        if (live > -1.0e8f && std::abs (live - value) > (hi - lo) * 0.002f) { g.setColour (col::play); g.fillRect ((float) r.getX() + (float) r.getWidth() * pos (live) - 1, (float) r.getY(), 2.0f, (float) r.getHeight()); }
        const auto t = r.reduced (8, 0); g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.85f)); g.drawText (name, t, juce::Justification::centredLeft); g.setColour (col::text); g.setFont (sans (13, true)); g.drawText (text ? text (value) : juce::String (value, 2), t, juce::Justification::centredRight);
        if (canAuto) { auto q = getLocalBounds().removeFromRight (21).reduced (0, 1); g.setColour (isAuto && shown ? col::blue : col::raised); g.fillRoundedRectangle (q.toFloat(), 1.5f); g.setColour (isAuto && shown ? col::bg : isAuto ? col::blue : col::dim); g.setFont (sans (12, true)); g.drawText ("A", q, juce::Justification::centred); }
    }
    void set (float v, bool first) { v = juce::jlimit (lo, hi, v); value = v; if (onChange) onChange (v, first); repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { moving = false; if (canAuto && e.x > box().getRight()) { if (onAuto) onAuto(); return; } if (e.mods.isPopupMenu()) { juce::PopupMenu m; juce::Component::SafePointer<Dial> me (this); m.addItem ("Type a value...", [me] { if (me) me->type(); }); m.addItem ("Reset", [me] { if (me) me->set (me->def, true); }); if (onMenu) onMenu (m); m.showMenuAsync (juce::PopupMenu::Options()); return; } from = pos (value); moving = true; first = true; last = e.x; }
    void mouseDrag (const juce::MouseEvent& e) override { if (! moving || (first && std::abs (e.getDistanceFromDragStartX()) < 2)) return; from = juce::jlimit (0.0f, 1.0f, from + (float) (e.x - last) / (float) std::max (1, box().getWidth()) * (e.mods.isShiftDown() ? 0.1f : 1.0f)); last = e.x; set (val (from), first); first = false; }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (e.x <= box().getRight() && ! e.mods.isPopupMenu()) set (def, true); }
    void type()
    {
        auto* e = new juce::TextEditor(); addAndMakeVisible (e); e->setBounds (box()); e->setText (text ? text (value) : juce::String (value)); e->selectAll(); e->grabKeyboardFocus(); juce::Component::SafePointer<Dial> me (this); auto end = [me, e] (bool ok) { if (! me) return; const auto t = e->getText(); e->onFocusLost = nullptr; juce::MessageManager::callAsync ([s = juce::Component::SafePointer<juce::TextEditor> (e)] { delete s.getComponent(); }); if (ok && t.containsAnyOf ("0123456789")) me->set (t.retainCharacters ("-.0123456789").getFloatValue() / (t.contains ("%") || (me->text && me->text (0.5f).contains ("%")) ? 100.0f : 1.0f), true); }; e->onReturnKey = [end] { end (true); }; e->onEscapeKey = [end] { end (false); }; e->onFocusLost = [end] { end (true); };
    }
    float from = 0; int last = 0; bool moving = false, first = false;
};
struct PickColour : juce::ColourSelector, juce::ChangeListener { std::function<void (juce::Colour, bool)> on; bool first = true; PickColour (juce::Colour c, std::function<void (juce::Colour, bool)> f) : ColourSelector (showColourAtTop | editableColour | showSliders | showColourspace), on (std::move (f)) { setCurrentColour (c, juce::dontSendNotification); addChangeListener (this); setSize (280, 320); } ~PickColour() override { removeChangeListener (this); } void changeListenerCallback (juce::ChangeBroadcaster*) override { on (getCurrentColour(), first); first = false; } };
inline void pickColour (juce::Component& at, juce::Rectangle<int> area, juce::Colour c, std::function<void (juce::Colour, bool)> f) { auto p = std::make_unique<PickColour> (c, std::move (f)); auto* top = at.getTopLevelComponent(); juce::CallOutBox::launchAsynchronously (std::move (p), top->getLocalArea (&at, area), top); }
struct Swatch : juce::Component { juce::String name; juce::Colour colour; std::function<void (juce::Colour, bool)> on; void paint (juce::Graphics& g) override { auto r = getLocalBounds().reduced (0, 1); g.setColour (col::raised); g.fillRoundedRectangle (r.toFloat(), 1.5f); g.setColour (col::text.withAlpha (0.85f)); g.setFont (sans (13)); g.drawText (name, r.reduced (8, 0), juce::Justification::centredLeft); g.setColour (colour); g.fillRect (r.removeFromRight (70).reduced (4)); } void mouseUp (const juce::MouseEvent&) override { pickColour (*this, getLocalBounds(), colour, on); } };
struct Choice : juce::Component, juce::SettableTooltipClient { juce::String name, value; std::function<void (juce::PopupMenu&)> fill; void paint (juce::Graphics& g) override { auto r = getLocalBounds().reduced (0, 1); g.setColour (isMouseOver() ? col::raised.brighter (0.1f) : col::raised); g.fillRoundedRectangle (r.toFloat(), 1.5f); r.reduce (8, 0); juce::Path p; p.addTriangle (0, 0, 8, 0, 4, 5); g.setColour (col::dim); g.fillPath (p, juce::AffineTransform::translation ((float) r.getRight() - 8, (float) r.getCentreY() - 2)); r.removeFromRight (14); g.setColour (col::text.withAlpha (0.85f)); g.setFont (sans (13)); g.drawText (name, r, juce::Justification::centredLeft); const int w = juce::GlyphArrangement::getStringWidthInt (sans (13), name) + 10; g.setColour (col::text); g.setFont (sans (13, true)); g.drawText (value, r.withTrimmedLeft (w), juce::Justification::centredRight); } void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseUp (const juce::MouseEvent&) override { juce::PopupMenu m; fill (m); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)); } };
struct Label2 : juce::Component { juce::String text; bool head = false, wrong = false; void paint (juce::Graphics& g) override { g.setColour (wrong ? col::rec : head ? col::text : col::dim); g.setFont (sans (head ? 13.0f : 12.5f, head)); g.drawFittedText (text, getLocalBounds().withTrimmedTop (head ? 6 : 0), head ? juce::Justification::centredLeft : juce::Justification::topLeft, 5, 1.0f); } };
} // namespace tv
