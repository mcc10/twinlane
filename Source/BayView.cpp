#include "BayView.h"
using namespace tl; using juce::String; using juce::Colour;
constexpr float mw = 186, mh = 214, gap = 5; constexpr int kAcross = 7;
std::function<bool (bool)>& guitarToTrack() { static std::function<bool (bool)> f; return f; }
static int rows() { return ((int) bayModules().size() + kAcross - 1) / kAcross; }
BayPane::BayPane (PatchPlug& p) : plug (p)
{
    for (juce::Component* c : { (juce::Component*) &testB, (juce::Component*) &hearB, (juce::Component*) &textB, (juce::Component*) &undoB, (juce::Component*) &unplugB, (juce::Component*) &amount }) addAndMakeVisible (c); addChildComponent (words); words.setMultiLine (true); words.setReturnKeyStartsNewLine (true); words.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 15, juce::Font::plain)));
    testB.setTooltip ("A plucked string that is built in, to try patches without a guitar"); testB.onClick = [this] { const int m = bayModule ("gtr"); turn (m, 3, valueOf (m, 3) > 0.5f ? 0.0f : 1.0f, true); }; hearB.setTooltip ("Sends your input on the chosen track into this patch (the same as hear in on that track). With a microphone, use headphones"); hearB.onClick = [this] { if (guitarToTrack()) guitarToTrack() (true); timerCallback(); }; hearB.setVisible (p.getPluginDescription().isInstrument);
    textB.setTooltip ("The same patch as text: change it, and press this again"); textB.onClick = [this] { if (asText) { asText = false; past.push_back (text()); if (onChange) onChange (words.getText()); show(); if (! pat.wrong.isEmpty() && onSay) onSay ("Not understood: " + pat.wrong[0]); } else { asText = true; words.setText (text(), false); } textB.setButtonText (asText ? "Play this text" : "As text"); words.setVisible (asText); resized(); repaint(); };
    undoB.onClick = [this] { undo(); }; unplugB.onClick = [this] { if (chosen < 0) return; past.push_back (text()); pat.cables.erase (pat.cables.begin() + chosen); chosen = -1; change (false); };
    amount.name = "Cable"; amount.nameW = 210; amount.valueW = 64; amount.centred = true; amount.reset = 0.75f; amount.text = [] (float v) { const float x = (v - 0.5f) * 2; return String (2 * x * x * x, 3); }; amount.reset = 0.5f + 0.5f * std::cbrt (0.5f); amount.onTouch = [this] (bool down) { if (down) past.push_back (text()); }; amount.onChange = [this] (float v) { if (chosen < 0) return; const float x = (v - 0.5f) * 2; pat.cables[(size_t) chosen].amount = std::abs (x) < 0.02f ? 0 : 2 * x * x * x; change (false); };
    show(); startTimerHz (20);
}
void BayPane::show() { pat = BayPatch::read (plug.text()); shown = plug.text(); if (chosen >= (int) pat.cables.size()) chosen = -1; look(); repaint(); }
String BayPane::text() const { auto p = pat; for (size_t m = 0; m < p.knobs.size(); ++m) for (size_t k = 0; k < p.knobs[m].size(); ++k) p.knobs[m][k] = valueOf ((int) m, (int) k); return p.write(); }
float BayPane::valueOf (int m, int k) const { if (auto* c = core()) if (const int i = c->knobOf (m, k); i >= 0 && i < plug.knobCount()) return plug.knob (i).value (plug.knobValue (i)); return pat.knobs[(size_t) m][(size_t) k]; }
void BayPane::change (bool step) { if (step) past.push_back (shown); if (past.size() > 100) past.erase (past.begin()); const auto t = text(); shown = t; if (onChange) onChange (t); look(); repaint(); }
void BayPane::turn (int m, int k, float v, bool step)
{
    const auto& q = bayModules()[(size_t) m].knobs[(size_t) k]; v = juce::jlimit (std::min (q.lo, q.hi), std::max (q.lo, q.hi), v); if (step) { past.push_back (text()); if (past.size() > 100) past.erase (past.begin()); } if (auto* c = core()) if (const int i = c->knobOf (m, k); i >= 0) { plug.setKnob (i, plug.knob (i).knob (v)); repaint(); return; } if (pat.knobs[(size_t) m][(size_t) k] == v) return; pat.knobs[(size_t) m][(size_t) k] = v; change (false);
}
void BayPane::undo() { if (past.empty()) return; const auto t = past.back(); past.pop_back(); const auto p = BayPatch::read (t); if (auto* c = core()) for (int m = 0; m < (int) p.knobs.size(); ++m) for (int k = 0; k < (int) p.knobs[(size_t) m].size(); ++k) if (const int i = c->knobOf (m, k); i >= 0) plug.setKnob (i, plug.knob (i).knob (p.knobs[(size_t) m][(size_t) k])); chosen = -1; if (onChange) onChange (t); show(); }
String BayPane::keepSetup (const String& a, const String& b) { auto x = BayPatch::read (a), y = BayPatch::read (b); for (auto* s : { "gtr.gain", "gtr.gate", "gtr.lowcut", "gtr.test", "track.sens", "track.pick", "out.master" }) { const String n (s); const int m = bayModule (n.upToFirstOccurrenceOf (".", false, false)); if (m < 0) continue; const auto& ks = bayModules()[(size_t) m].knobs; for (size_t k = 0; k < ks.size(); ++k) if (ks[k].name == n.fromFirstOccurrenceOf (".", false, false)) y.knobs[(size_t) m][k] = x.knobs[(size_t) m][k]; } return y.write(); }
void BayPane::look()
{
    const bool on = chosen >= 0 && chosen < (int) pat.cables.size(); amount.setEnabled (on); amount.setAlpha (on ? 1.0f : 0.35f); unplugB.setEnabled (on); if (on) { const auto& c = pat.cables[(size_t) chosen]; const auto& ms = bayModules(); amount.name = ms[(size_t) c.from].name + "." + ms[(size_t) c.from].outs[c.out] + " > " + ms[(size_t) c.to].name + "." + ms[(size_t) c.to].ins[c.in]; amount.set (0.5f + 0.5f * std::cbrt (juce::jlimit (-2.0f, 2.0f, c.amount) / 2)); } else amount.name = "Click a plugged input to set its cable"; amount.repaint();
}
void BayPane::timerCallback()
{
    if (plug.text() != shown && drag == nothing) show(); testB.setToggleState (valueOf (bayModule ("gtr"), 3) > 0.5f, juce::dontSendNotification); undoB.setEnabled (! past.empty()); if (guitarToTrack()) hearB.setToggleState (guitarToTrack() (false), juce::dontSendNotification); repaint();
}

// ---------------------------------------------------------------- where things are
void BayPane::resized()
{
    auto r = getLocalBounds(); auto top = r.removeFromTop (30).withTrimmedBottom (4); for (auto* b : { &hearB, &testB, &textB, &undoB }) { if (! b->isVisible()) continue; b->setBounds (top.removeFromLeft (b == &hearB ? 116 : b == &textB ? 104 : b == &undoB ? 58 : 92)); top.removeFromLeft (4); } unplugB.setBounds (top.removeFromRight (70)); top.removeFromRight (6); amount.setBounds (top.removeFromRight (std::min (440, top.getWidth())));
    words.setBounds (r); const float w = kAcross * (mw + gap) + gap, h = (float) rows() * (mh + gap) + gap; scale = std::min ((float) r.getWidth() / w, (float) r.getHeight() / h); area = r.toFloat().withSizeKeepingCentre (w * scale, h * scale);
}
juce::Rectangle<float> BayPane::box (int m) const { return { gap + (float) (m % kAcross) * (mw + gap), gap + (float) (m / kAcross) * (mh + gap), mw, mh }; }
juce::Point<float> BayPane::knobPlace (int m, int k) const { const int all = (int) bayModules()[(size_t) m].knobs.size(), n = all == 4 ? 2 : 3; const auto b = box (m); return { b.getX() + mw / (float) n * ((float) (k % n) + 0.5f), b.getY() + 39 + (float) (k / n) * 47 }; }
juce::Point<float> BayPane::placeOf (Jack j) const { const auto& m = bayModules()[(size_t) j.module]; const auto b = box (j.module); const int n = j.out ? m.outs.size() : m.ins.size(); return { b.getX() + mw / (float) std::max (1, n) * ((float) j.index + 0.5f), b.getY() + (j.out ? 184.0f : 138.0f) }; }
BayPane::Jack BayPane::jackAt (juce::Point<float> p) const { const auto& ms = bayModules(); for (int m = 0; m < (int) ms.size(); ++m) if (box (m).expanded (4).contains (p)) for (const bool out : { false, true }) for (int i = 0; i < (out ? ms[(size_t) m].outs : ms[(size_t) m].ins).size(); ++i) if (placeOf ({ m, i, out }).getDistanceFrom (p) < 15) return { m, i, out }; return {}; }
bool BayPane::knobAt (juce::Point<float> p, int& m, int& k) const { const auto& ms = bayModules(); for (m = 0; m < (int) ms.size(); ++m) if (box (m).contains (p)) for (k = 0; k < (int) ms[(size_t) m].knobs.size(); ++k) if (knobPlace (m, k).getDistanceFrom (p) < 22) return true; return false; }

// ---------------------------------------------------------------- the mouse
void BayPane::mouseDown (const juce::MouseEvent& e)
{
    drag = nothing; if (asText) return; const auto p = (e.position - area.getPosition()) / scale; begun = at = p; const auto j = jackAt (p); if (j.module >= 0)
    {
        auto touches = [&] (const BayCable& c) { return j.out ? c.from == j.module && c.out == j.index : c.to == j.module && c.in == j.index; }; if (e.mods.isPopupMenu()) { if (std::any_of (pat.cables.begin(), pat.cables.end(), touches)) { past.push_back (text()); pat.cables.erase (std::remove_if (pat.cables.begin(), pat.cables.end(), touches), pat.cables.end()); chosen = -1; change (false); } return; }
        if (! j.out) if (const auto i = std::find_if (pat.cables.begin(), pat.cables.end(), touches); i != pat.cables.end()) { const auto c = *i; pat.cables.erase (i); pat.cables.push_back (c); chosen = (int) pat.cables.size() - 1; held = c; drag = lift; look(); repaint(); return; } // to the back of the line, so the next click takes the next one
        from = j; drag = cable; repaint(); return;
    }
    if (knobAt (p, module, knob)) { if (e.mods.isPopupMenu()) { const int m = module, k = knob; juce::PopupMenu q; const auto& b = bayModules()[(size_t) m].knobs[(size_t) k]; const bool can = core() != nullptr && core()->knobOf (m, k) >= 0; q.addSectionHeader (bayModules()[(size_t) m].name + "." + b.name); q.addItem ("Type a value...", [this, m, k] { ask ("Value", "From " + String (bayModules()[(size_t) m].knobs[(size_t) k].lo) + " to " + String (bayModules()[(size_t) m].knobs[(size_t) k].hi), String (valueOf (m, k)), [me = SafePointer<BayPane> (this), m, k] (String t) { if (me) me->turn (m, k, t.getFloatValue(), true); }); }); q.addItem ("Reset", [this, m, k] { turn (m, k, bayModules()[(size_t) m].knobs[(size_t) k].start, true); }); q.addItem (can ? "The song can automate this one: Sound > Knobs" : "This one cannot be automated: patch an LFO to it", false, false, nullptr); q.showMenuAsync (juce::PopupMenu::Options()); return; } drag = turning; was = bayModules()[(size_t) module].knobs[(size_t) knob].knob (valueOf (module, knob)); past.push_back (text()); return; }
    if (chosen >= 0) { chosen = -1; look(); repaint(); }
}
void BayPane::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = (e.position - area.getPosition()) / scale; at = p; if (drag == turning) { turn (module, knob, bayModules()[(size_t) module].knobs[(size_t) knob].value (was + (begun.y - p.y) / (e.mods.isShiftDown() ? 1000.0f : 200.0f)), false); return; }
    if (drag == lift && p.getDistanceFrom (begun) > 9) { past.push_back (text()); if (chosen >= 0) pat.cables.erase (pat.cables.begin() + chosen); chosen = -1; from = { held.from, held.out, true }; drag = cable; change (false); } if (drag == cable) repaint();
}
void BayPane::mouseUp (const juce::MouseEvent& e)
{
    const auto p = (e.position - area.getPosition()) / scale; if (drag == turning && std::abs (begun.y - p.y) < 0.5f && ! past.empty()) past.pop_back(); if (drag == cable) if (auto j = jackAt (p); j.module >= 0 && j.out != from.out)
    {
        auto a = from; if (! a.out) std::swap (a, j); BayCable c; c.from = a.module; c.out = a.index; c.to = j.module; c.in = j.index; const bool again = held.from == c.from && held.out == c.out && begun.getDistanceFrom (placeOf ({ held.to, held.in, false })) < 15; c.amount = again ? held.amount : 1; int have = -1; for (int i = 0; i < (int) pat.cables.size(); ++i) if (pat.cables[(size_t) i].same (c)) have = i; if (have < 0) { past.push_back (text()); pat.cables.push_back (c); chosen = (int) pat.cables.size() - 1; drag = nothing; change (false); } else chosen = have;
    } drag = nothing; held = {}; look(); repaint();
}
void BayPane::mouseDoubleClick (const juce::MouseEvent& e) { const auto p = (e.position - area.getPosition()) / scale; int m, k; if (! asText && jackAt (p).module < 0 && knobAt (p, m, k)) turn (m, k, bayModules()[(size_t) m].knobs[(size_t) k].start, true); drag = nothing; }
void BayPane::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { const auto p = (e.position - area.getPosition()) / scale; int m, k; if (asText || ! knobAt (p, m, k)) return; const auto& q = bayModules()[(size_t) m].knobs[(size_t) k]; turn (m, k, q.step > 0 ? valueOf (m, k) + (w.deltaY > 0 ? q.step : -q.step) : q.value (q.knob (valueOf (m, k)) + w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.12f)), false); }
void BayPane::mouseMove (const juce::MouseEvent& e) { const auto p = (e.position - area.getPosition()) / scale; int m, k; const auto j = jackAt (p); setMouseCursor (j.module >= 0 ? juce::MouseCursor::PointingHandCursor : knobAt (p, m, k) ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }

// ---------------------------------------------------------------- drawing
Colour BayPane::colourOf (const BayCable& c) const { return Colour::fromHSV (std::fmod ((float) c.from * 0.13f + (float) c.out * 0.05f, 1.0f), 0.6f, 0.95f, 1); }
void BayPane::drawCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, Colour c, float w) const { const float sag = 16 + a.getDistanceFrom (b) * 0.13f; juce::Path p; p.startNewSubPath (a); p.cubicTo (a.x, a.y + sag, b.x, b.y + sag, b.x, b.y); g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
void BayPane::paint (juce::Graphics& g)
{
    if (asText) return; const auto& ms = bayModules(); g.setColour (Colour (0xff131416)); g.fillRect (area); juce::Graphics::ScopedSaveState keep (g); g.addTransform (juce::AffineTransform::scale (scale).translated (area.getX(), area.getY()));
    for (int m = 0; m < (int) ms.size(); ++m)
    {
        const auto& q = ms[(size_t) m]; const auto b = box (m); g.setColour (Colour::fromHSV (q.hue, 0.16f, 0.2f, 1)); g.fillRoundedRectangle (b, 5); g.setColour (Colour::fromHSV (q.hue, 0.55f, 0.65f, 1)); g.fillRect (b.getX() + 8, b.getY() + 19, mw - 16, 1.0f); g.setColour (col::text); g.setFont (sans (12.5f, true)); g.drawText (q.title, b.withHeight (19), juce::Justification::centred); if (! q.outs.isEmpty()) { g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (b.getX() + 4, b.getY() + 168, mw - 8, 42, 4); }
        for (int k = 0; k < (int) q.knobs.size(); ++k)
        {
            const auto& n = q.knobs[(size_t) k]; const float v = valueOf (m, k), u = juce::jlimit (0.0f, 1.0f, n.knob (v)), a0 = -2.356f, a1 = a0 + u * 4.712f; const auto p = knobPlace (m, k); auto arc = [&] (float to, Colour c) { juce::Path x; x.addCentredArc (p.x, p.y, 14, 14, 0, a0, to, true); g.setColour (c); g.strokePath (x, juce::PathStrokeType (3)); }; arc (a0 + 4.712f, Colour (0xff55585f)); arc (std::max (a0 + 0.02f, a1), Colour::fromHSV (q.hue, 0.6f, 0.95f, 1)); g.setColour (Colour (0xff1e1f22)); g.fillEllipse (p.x - 10, p.y - 10, 20, 20); g.setColour (juce::Colours::white); g.drawLine (p.x + std::sin (a1) * 3, p.y - std::cos (a1) * 3, p.x + std::sin (a1) * 10, p.y - std::cos (a1) * 10, 2);
            g.setFont (sans (11)); g.setColour (col::text.withAlpha (0.9f)); g.drawText (n.name + " " + bayText (m, k, v), juce::Rectangle<float> (p.x - 46, p.y + 14, 92, 14), juce::Justification::centred);
        }
        for (const bool out : { false, true }) { const auto& names = out ? q.outs : q.ins; for (int i = 0; i < names.size(); ++i) { const auto p = placeOf ({ m, i, out }); g.setColour (out ? Colour (0xffedc26b) : Colour (0xff9ea2a8)); g.fillEllipse (p.x - 9, p.y - 9, 18, 18); g.setColour (Colour (0xff0d0e0f)); g.fillEllipse (p.x - 5, p.y - 5, 10, 10); g.setFont (sans (11)); g.setColour (col::text.withAlpha (0.9f)); g.drawText (names[i], juce::Rectangle<float> (p.x - 26, p.y + 10, 52, 13), juce::Justification::centred); } }
    }
    for (int i = 0; i < (int) pat.cables.size(); ++i) { const auto& c = pat.cables[(size_t) i]; const auto a = placeOf ({ c.from, c.out, true }), b = placeOf ({ c.to, c.in, false }); const auto k = colourOf (c); if (i == chosen) drawCable (g, a, b, juce::Colours::white, 7.5f); drawCable (g, a, b, k.withAlpha (i == chosen || chosen < 0 ? 0.8f : 0.45f), 3.5f); g.setColour (k); for (auto p : { a, b }) g.fillEllipse (p.x - 5, p.y - 5, 10, 10); } if (drag == cable) drawCable (g, placeOf (from), at, juce::Colours::white.withAlpha (0.85f), 3.5f);
    // what it hears, in the places that are left
    const int n = (int) ms.size(), left = rows() * kAcross - n; auto* c = core(); if (left < 1 || c == nullptr) return; auto r = box (n).withRight (box (rows() * kAcross - 1).getRight()).reduced (12, 8); auto& h = c->heard; const float note = h.note + 60, near = std::round (note), cents = (note - near) * 100; const bool on = h.gate > 0.5f; g.setColour (col::text); g.setFont (sans (12.5f, true)); g.drawText (h.keys > 0.5f ? "PLAYED BY NOTES" : "WHAT IT HEARS", r.removeFromTop (18), juce::Justification::centredLeft);
    auto big = r.removeFromTop (64); g.setFont (sans (46, true)); g.setColour (on ? juce::Colours::white : col::dim.withAlpha (0.5f)); g.drawText (juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, (int) near), true, true, 4), big.removeFromLeft (110), juce::Justification::centredLeft); big = big.withSizeKeepingCentre (big.getWidth(), 30); g.setColour (col::raised); g.fillRect (big.getX(), big.getCentreY() - 2, big.getWidth(), 4.0f); g.fillRect (big.getCentreX() - 1, big.getY(), 2.0f, 30.0f); if (on) { g.setColour (std::abs (cents) < 6 ? col::audio : Colour (0xffffc04d)); g.fillEllipse (big.getCentreX() - 7 + juce::jlimit (-50.0f, 50.0f, cents) / 100 * big.getWidth(), big.getCentreY() - 7, 14, 14); }
    auto meter = [&] (const String& t, float v) { auto m = r.removeFromTop (24).withTrimmedBottom (8); g.setColour (col::text.withAlpha (0.8f)); g.setFont (sans (12)); g.drawText (t, m.removeFromLeft (60), juce::Justification::centredLeft); g.setColour (col::raised); g.fillRect (m); g.setColour (v > 0.8f ? col::rec : col::audio); g.fillRect (m.withWidth (m.getWidth() * juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 60) / 60))); }; r.removeFromTop (4); meter ("guitar", h.in); meter ("output", h.out);
    g.setColour (col::text.withAlpha (0.75f)); g.setFont (sans (12.5f)); g.drawFittedText ("Drag from socket to socket for a cable. Drag a plug out to move it, right-click a socket to empty it. Several cables may share one socket, and loops are fine.", r.toNearestInt(), juce::Justification::topLeft, 4, 1);
}
