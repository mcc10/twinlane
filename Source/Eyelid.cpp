#include "Eyes.h"
using juce::String;
void letThrough (void* window); bool letsThrough (void* window); bool escapeIsDown(); bool invertScreen (float); bool canInvertScreen(); // see ClickThrough.cpp

// The windows of the two eyes. MIDI does not close them, and the song plays on.
namespace eyes
{
static void lookForEscape() { static bool was = false; const bool now = escapeIsDown(); if (now && ! was) juce::MessageManager::callAsync ([] { escape(); }); was = now; }
struct Lid : juce::Component, private juce::Timer
{
    Lid (int w, juce::Rectangle<int> area, std::shared_ptr<Picture> pic, std::function<void()> wake, std::function<juce::Rectangle<int>()> keep) : which (w), stays (locked (w)), picture (std::move (pic)), onWake (std::move (wake)), hole (std::move (keep))
    {
        setOpaque (false); setBounds (area); setAlwaysOnTop (true); if (stays) { setInterceptsMouseClicks (false, false); addToDesktop (juce::ComponentPeer::windowIsTemporary | juce::ComponentPeer::windowIgnoresMouseClicks | juce::ComponentPeer::windowIgnoresKeyPresses); } else { setWantsKeyboardFocus (true); setMouseCursor (juce::MouseCursor::NoCursor); addToDesktop (juce::ComponentPeer::windowIsTemporary); }
        setBounds (area); setVisible (true); if (stays) { if (auto* peer = getPeer()) letThrough (peer->getNativeHandle()); } else toFront (true); from = juce::Desktop::getMousePosition(); began = juce::Time::getMillisecondCounter(); startTimerHz (which == eyes::shut ? 60 : 25);
    }
    static juce::Colour shade() { if (! negative()) return tint(); const float a = negativeOpacity(); auto un = [a] (float v) { return juce::jlimit (0.0f, 1.0f, (v - a) / (1 - 2 * a)); }; return juce::Colour::fromFloatRGBA (un (tint().getFloatRed()), un (tint().getFloatGreen()), un (tint().getFloatBlue()), 1.0f); } // so that the negative leaves the tint as it was chosen
    float moved() const { const float t = juce::jlimit (0.0f, 1.0f, (float) (juce::Time::getMillisecondCounter() - began) / 380.0f); return t * t * (3 - 2 * t); }
    void paint (juce::Graphics& g) override
    {
        const float k = moved(), w = (float) getWidth(), h = (float) getHeight(), o = opacity (which); shownAt = o; if (which == eyes::open) { if (picture) if (const auto i = picture->get(); i.isValid()) { g.setOpacity (o * k); g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality); g.drawImage (i, getLocalBounds().toFloat()); } return; }
        tintAt = shade(); /* turned round with the rest of the screen, it comes out as chosen */ g.setColour (tintAt.withAlpha (o)); if (k >= 1) { if (stays && o > 0.8f && hole) { const auto r = hole().translated (-getX(), -getY()).expanded (4); if (! r.isEmpty()) g.excludeClipRegion (r); } return g.fillAll(); } // the two eyes themselves stay in view, so that you can find the way back
        juce::Path top, low; const float mid = h * 0.62f, a = mid * k, b = h - (h - mid) * k, bow = h * 0.16f * (1 - k); top.startNewSubPath (0, 0); top.lineTo (w, 0); top.lineTo (w, a); top.quadraticTo (w / 2, a - bow, 0, a); top.closeSubPath(); low.startNewSubPath (0, h); low.lineTo (w, h); low.lineTo (w, b); low.quadraticTo (w / 2, b + bow, 0, b); low.closeSubPath(); g.fillPath (top); g.fillPath (low);
    }
    bool settled() const { return juce::Time::getMillisecondCounter() - began > 600; } // the click that closed it, and the hand leaving the mouse, do not open it
    void timerCallback() override
    {
        if (which == eyes::open) { if (const int n = picture ? picture->shown() : 0; n != seen || moved() < 1 || shownAt != opacity (which)) { seen = n; repaint(); } }
        else { const auto r = hole ? hole() : juce::Rectangle<int>(); if (! done || shownAt != opacity (which) || r != lastHole || tintAt != shade()) { lastHole = r; repaint(); done = moved() >= 1; if (done) startTimerHz (25); } }
        if (stays) { lookForEscape(); if (tries > 0 && juce::Time::getMillisecondCounter() - began > 150) { --tries; if (auto* q = getPeer(); q && ! letsThrough (q->getNativeHandle())) letThrough (q->getNativeHandle()); else tries = 0; } return; } /* the system may not have made the window yet when it was first asked */ const auto now = juce::Desktop::getMousePosition(); if (! settled()) { from = now; return; } if (now.getDistanceFrom (from) > 6) wakeUp();
    }
    bool keyPressed (const juce::KeyPress&) override { wakeUp(); return true; } void modifierKeysChanged (const juce::ModifierKeys& m) override { if (settled() && m.isAnyModifierKeyDown()) wakeUp(); } void mouseDown (const juce::MouseEvent&) override { if (settled()) wakeUp(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override { if (settled()) wakeUp(); }
    void wakeUp() { if (stays || std::exchange (woken, true)) return; juce::MessageManager::callAsync (onWake); }
    const int which; const bool stays; std::shared_ptr<Picture> picture; std::function<void()> onWake; std::function<juce::Rectangle<int>()> hole; juce::Rectangle<int> lastHole; juce::Colour tintAt; juce::Point<int> from; juce::uint32 began = 0; bool done = false, woken = false; int seen = -1, tries = 5; float shownAt = -1;
};
static std::array<std::vector<std::unique_ptr<Lid>>, 2>& lids() { static std::array<std::vector<std::unique_ptr<Lid>>, 2> v; return v; }
static juce::Component::SafePointer<juce::Component>& bar() { static juce::Component::SafePointer<juce::Component> b; return b; } // the eyes in the title bar
static String key (const char* n, int w) { return String (n) + (w == open ? "Open" : "Shut"); }
float opacity (int w) { return juce::jlimit (0.05f, 1.0f, (float) settings().getDoubleValue (key ("eyeOpacity", w), w == open ? 0.8 : 1.0)); } void setOpacity (int w, float v) { settings().setValue (key ("eyeOpacity", w), (double) juce::jlimit (0.05f, 1.0f, v)); }
bool locked (int w) { return settings().getBoolValue (key ("eyeLock", w), false); } bool on (int w) { return ! lids()[(size_t) w].empty(); }
static void show (int w, Processor& p, juce::Component& back)
{
    juce::Component::SafePointer<juce::Component> to (&back); auto wake = [to, w] { auto& other = lids()[(size_t) (1 - w)]; lids()[(size_t) w].clear(); if (! other.empty() && ! other.front()->stays) other.clear(); if (to) { if (auto* t = to->getTopLevelComponent()) t->toFront (true); to->grabKeyboardFocus(); } };
    auto hole = [] { return bar() && bar()->isShowing() ? bar()->getScreenBounds() : juce::Rectangle<int>(); }; auto& v = lids()[(size_t) w]; v.clear(); const auto pic = w == open ? Picture::shared (p) : nullptr; const auto& all = juce::Desktop::getInstance().getDisplays(); const auto* mine = all.getDisplayForRect (back.getScreenBounds()); const bool every = w == shut || settings().getBoolValue ("eyeEveryScreen", false);
    for (auto& d : all.displays) if (every || &d == mine) v.push_back (std::make_unique<Lid> (w, d.totalArea, pic, wake, hole)); if (v.empty()) return; if (pic) { const auto a = v.front()->getBounds(); const int h = settings().getIntValue ("eyeDetail", 720); pic->size (std::max (64, juce::roundToInt ((double) h * a.getWidth() / std::max (1, a.getHeight()))), h); }
    if (w == shut) for (auto& o : lids()[(size_t) open]) o->toFront (false); // what is to be seen goes over the black
    for (int k : { (int) open, (int) shut }) if (auto& x = lids()[(size_t) k]; ! x.empty() && ! x.front()->stays) { x.front()->grabKeyboardFocus(); break; }
}
void toggle (int w, Processor& p, juce::Component& back) { if (on (w)) { lids()[(size_t) w].clear(); back.grabKeyboardFocus(); } else show (w, p, back); }
static juce::Component::SafePointer<juce::Component> lastBack; static Processor* lastP = nullptr;
void setLocked (int w, bool b) { settings().setValue (key ("eyeLock", w), b); if (on (w) && lastBack && lastP) show (w, *lastP, *lastBack); }
bool worksThrough (int w) { for (auto& l : lids()[(size_t) w]) if (auto* q = l->getPeer(); ! q || ! letsThrough (q->getNativeHandle())) return false; return on (w); }
// The colour of the closed eye.
static const std::vector<std::pair<const char*, juce::uint32>>& tints() { static const std::vector<std::pair<const char*, juce::uint32>> t { { "Black", 0xff000000 }, { "Amber", 0xffff8c1a }, { "Red", 0xffc01818 }, { "Rose", 0xffe0608c }, { "Violet", 0xff6a30c8 }, { "Blue", 0xff1840c0 }, { "Teal", 0xff0f8c8c }, { "Green", 0xff188c38 }, { "White", 0xffffffff } }; return t; }
juce::Colour tint() { return juce::Colour ((juce::uint32) settings().getValue ("eyeTint", "ff000000").getHexValue64()).withAlpha (1.0f); } void setTint (juce::Colour c) { settings().setValue ("eyeTint", c.withAlpha (1.0f).toString()); }
juce::String tintName() { for (auto& [n, c] : tints()) if (juce::Colour (c) == tint()) return n; return "#" + tint().toDisplayString (false); }
void tintMenu (juce::PopupMenu& m)
{
    const auto now = tint(); for (auto& [n, c] : tints()) { juce::Image i (juce::Image::ARGB, 16, 16, true); { juce::Graphics g (i); g.setColour (juce::Colours::grey); g.fillRect (0, 0, 16, 16); g.setColour (juce::Colour (c)); g.fillRect (1, 1, 14, 14); } auto d = std::make_unique<juce::DrawableImage> (i); juce::PopupMenu::Item x (n); x.itemID = -1; x.isTicked = juce::Colour (c) == now; x.image = std::move (d); x.action = [c = c] { setTint (juce::Colour (c)); }; m.addItem (std::move (x)); } m.addSeparator();
    m.addItem ("Your own colour...", [] { struct Own : juce::ColourSelector, juce::ChangeListener { Own() : juce::ColourSelector (showColourAtTop | editableColour | showSliders | showColourspace) { setSize (300, 360); setCurrentColour (tint()); addChangeListener (this); } ~Own() override { removeChangeListener (this); } void changeListenerCallback (juce::ChangeBroadcaster*) override { setTint (getCurrentColour()); } }; const auto at = juce::Rectangle<int> (juce::Desktop::getMousePosition(), juce::Desktop::getMousePosition()).expanded (4); juce::CallOutBox::launchAsynchronously (std::make_unique<Own>(), at, nullptr); });
}
// The negative is a switch of its own: it stays, whatever the mouse does, until it is switched off.
struct Negative : juce::Timer { bool on = false; void timerCallback() override { lookForEscape(); } }; static Negative& theNegative() { static Negative n; return n; }
bool negative() { return theNegative().on; } void setNegative (bool b) { auto& n = theNegative(); if (n.on == b) return; if (! invertScreen (b ? negativeOpacity() : 0.0f) && b) return; n.on = b; if (b) n.startTimerHz (30); else n.stopTimer(); }
// Halfway, a picture and its negative add up to plain grey with nothing left to see, so that stretch is stepped over.
float negativeOpacity() { const auto v = juce::jlimit (0.1f, 1.0f, (float) settings().getDoubleValue ("eyeNegative", 1.0)); return v > 0.4f && v < 0.6f ? 0.6f : v; }
void setNegativeOpacity (float v) { const float was = negativeOpacity(); if (v > 0.401f && v < 0.599f) v = v < was ? 0.4f : 0.6f; settings().setValue ("eyeNegative", (double) juce::jlimit (0.1f, 1.0f, v)); if (negative()) invertScreen (negativeOpacity()); }
void negativeMenu (juce::PopupMenu& m) { for (int v : { 100, 90, 80, 70, 60, 40, 30, 20, 10 }) m.addItem (String (v) + "%" + (v == 60 ? "   (soft negative)" : v == 40 ? "   (washed out, not turned round)" : ""), true, juce::roundToInt (negativeOpacity() * 100) == v, [v] { setNegativeOpacity ((float) v / 100); }); }
void closeAll() { for (auto& v : lids()) v.clear(); setNegative (false); }
bool escape() { static juce::uint32 last = 0; const auto now = juce::Time::getMillisecondCounter(); const bool twice = now - last < 500; last = twice ? 0 : now; if (! twice || ! (on (shut) || on (open) || negative())) return false; closeAll(); return true; }
void menu (int w, Processor& p, juce::Component& back, juce::Component* at)
{
    juce::PopupMenu m, o; auto* q = &p; juce::Component::SafePointer<juce::Component> b (&back); m.addSectionHeader (w == open ? "The open eye: see the sound" : "The closed eye: a dark or tinted screen"); m.addItem (on (w) ? "Close it" : "Show it", [w, q, b] { if (b) toggle (w, *q, *b); });
    m.addItem ("Lock it: it stays, and you work through it", true, locked (w), [w] { setLocked (w, ! locked (w)); }); for (int v : { 100, 90, 80, 70, 60, 50, 40, 30, 20, 10 }) o.addItem (String (v) + "%", true, juce::roundToInt (opacity (w) * 100) == v, [w, v] { setOpacity (w, (float) v / 100); }); m.addSubMenu ("Opacity  (" + String (juce::roundToInt (opacity (w) * 100)) + "%)", o); m.addItem (canInvertScreen() ? "Negative: turn the colours of the whole screen round" : "Negative  (on Windows)", canInvertScreen(), negative(), [] { setNegative (! negative()); }); if (canInvertScreen()) { juce::PopupMenu t; negativeMenu (t); m.addSubMenu ("Negative's opacity  (" + String (juce::roundToInt (negativeOpacity() * 100)) + "%)", t); } if (w == shut) { juce::PopupMenu t; tintMenu (t); m.addSubMenu ("Tint  (" + tintName() + ")", t); } m.addSeparator(); m.addItem (w == open ? "What it shows..." : "Settings for both eyes...", [q] { showSettings (*q); });
    m.addSeparator(); m.addItem ("Esc twice, quickly, ends all of it", false, false, nullptr); m.showMenuAsync (at ? juce::PopupMenu::Options().withTargetComponent (at) : juce::PopupMenu::Options());
}
}
static juce::Path padlock (juce::Rectangle<float> r, bool shut) { juce::Path p; p.addRoundedRectangle (r.withTrimmedTop (r.getHeight() * 0.45f), 1.2f); juce::Path bow; const float x = r.getX() + 2 + (shut ? 0.0f : 3.5f), y = r.getY() + r.getHeight() * 0.5f; bow.startNewSubPath (x, y); bow.lineTo (x, r.getY() + 3); bow.quadraticTo (x, r.getY(), x + (r.getWidth() - 4) / 2, r.getY()); bow.quadraticTo (x + r.getWidth() - 4, r.getY(), x + r.getWidth() - 4, r.getY() + 3); if (shut) bow.lineTo (x + r.getWidth() - 4, y); juce::Path line; juce::PathStrokeType (1.5f).createStrokedPath (line, bow); p.addPath (line); return p; }
void LockButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    g.setColour (findColour (buttonColourId).brighter (down ? 0.3f : over ? 0.15f : 0.0f)); g.fillRect (getLocalBounds()); g.setColour (getToggleState() ? col::play : juce::Colours::white.withAlpha (0.45f)); g.fillPath (padlock (getLocalBounds().toFloat().withSizeKeepingCentre (9, 12), getToggleState()));
}
void NegativeButton::paintButton (juce::Graphics& g, bool over, bool down) // a circle, half of it filled
{
    const bool lit = getToggleState(); auto all = getLocalBounds().toFloat(); g.setColour (lit ? col::play : findColour (buttonColourId).brighter (down ? 0.3f : over ? 0.15f : 0.0f)); g.fillRect (all); if (isEnabled()) { const auto b = all.removeFromBottom (2); g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRect (b); g.setColour (juce::Colours::white.withAlpha (0.75f)); g.fillRect (b.withWidth (b.getWidth() * eyes::negativeOpacity())); } g.setColour ((lit ? juce::Colours::black : juce::Colours::white).withAlpha (isEnabled() ? 0.9f : 0.3f)); const auto r = all.withSizeKeepingCentre (12, 12); g.drawEllipse (r, 1.4f); juce::Path p; p.addPieSegment (r, 0, juce::MathConstants<float>::pi, 0); g.fillPath (p);
}
void EyeButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat(); const bool lit = getToggleState(); g.setColour (lit ? col::play : findColour (buttonColourId).brighter (down ? 0.3f : over ? 0.15f : 0.0f)); g.fillRect (r); { const auto b = r.removeFromBottom (2); g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRect (b); g.setColour (juce::Colours::white.withAlpha (0.75f)); g.fillRect (b.withWidth (b.getWidth() * eyes::opacity (which))); } // the line below it is its opacity
    r = r.withSizeKeepingCentre (18, 12); g.setColour (lit ? juce::Colours::black : which == eyes::shut && eyes::tint() != juce::Colours::black ? eyes::tint().interpolatedWith (juce::Colours::white, 0.3f) : juce::Colours::white.withAlpha (0.9f)); juce::Path lid; if (which == eyes::open) { lid.startNewSubPath (r.getX(), r.getCentreY()); lid.quadraticTo (r.getCentreX(), r.getY() - 3, r.getRight(), r.getCentreY()); lid.quadraticTo (r.getCentreX(), r.getBottom() + 3, r.getX(), r.getCentreY()); g.strokePath (lid, juce::PathStrokeType (1.5f)); g.fillEllipse (juce::Rectangle<float> (6, 6).withCentre (r.getCentre())); return; }
    lid.startNewSubPath (r.getX(), r.getY() + 2); lid.quadraticTo (r.getCentreX(), r.getBottom() + 2, r.getRight(), r.getY() + 2); g.strokePath (lid, juce::PathStrokeType (1.6f)); for (float a : { 0.12f, 0.37f, 0.63f, 0.88f }) { const float x = r.getX() + a * r.getWidth(), bend = 4 * a * (1 - a), y = r.getY() + 2 + bend * (r.getHeight() / 2); g.drawLine (x, y, x + (a - 0.5f) * 6, y + 4, 1.4f); } // a closed eye with its lashes
}
EyeBar::EyeBar (Processor& p, juce::Component& back)
{
    eyes::lastBack = &back; eyes::lastP = &p; if (! eyes::bar()) eyes::bar() = this; for (auto* b : { &shut, &open }) { addAndMakeVisible (b); b->onClick = [b, &p, &back] { eyes::toggle (b->which, p, back); }; b->onMenu = [b, &p, &back] { eyes::menu (b->which, p, back, b); }; } int w = 0; for (auto* b : { &lockShut, &lockOpen }) { addAndMakeVisible (b); b->onClick = [w] { eyes::setLocked (w, ! eyes::locked (w)); }; ++w; }
    shut.setTooltip ("Closed eye: the screen goes black, and the music plays on. The wheel sets how black. Right-click for more"); open.setTooltip ("Open eye: the sound, drawn over the screen. The wheel sets how strong. Right-click to choose what it shows"); lockShut.setTooltip ("Locked, the black stays and you can work through it. Not locked, the mouse or a key ends it"); lockOpen.setTooltip ("Locked, the picture stays and you can work through it. Not locked, the mouse or a key ends it"); addAndMakeVisible (turn); turn.onClick = [] { eyes::setNegative (! eyes::negative()); }; turn.setEnabled (canInvertScreen()); turn.setTooltip ("Negative: the colours of the whole screen, turned round. The wheel or a right-click sets how strong. Esc twice ends it"); startTimerHz (8);
}
void EyeBar::resized() { auto r = getLocalBounds(); shut.setBounds (r.removeFromLeft (34)); r.removeFromLeft (1); lockShut.setBounds (r.removeFromLeft (21)); r.removeFromLeft (4); open.setBounds (r.removeFromLeft (34)); r.removeFromLeft (1); lockOpen.setBounds (r.removeFromLeft (21)); r.removeFromLeft (4); turn.setBounds (r.removeFromLeft (22)); }
void EyeBar::timerCallback() { auto set = [] (juce::Button& b, bool v) { if (b.getToggleState() != v) b.setToggleState (v, juce::dontSendNotification); }; set (shut, eyes::on (eyes::shut)); set (open, eyes::on (eyes::open)); set (turn, eyes::negative()); set (lockShut, eyes::locked (eyes::shut)); set (lockOpen, eyes::locked (eyes::open)); static juce::Colour wasTint; if (wasTint != eyes::tint()) { wasTint = eyes::tint(); shut.repaint(); } static float wasNeg = 0; if (wasNeg != eyes::negativeOpacity()) { wasNeg = eyes::negativeOpacity(); turn.repaint(); } static float was[2] {}; for (auto* b : { &shut, &open }) if (const float o = eyes::opacity (b->which); o != was[b->which]) { was[b->which] = o; b->repaint(); } }
