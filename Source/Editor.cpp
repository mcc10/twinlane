#include "Editor.h"
#include "Eyes.h"
#include "InstFinder.h"
#include "BayView.h"
#include "Carry.h"
#include "SampleEdit.h"
#include "Kits.h"
#include "Font.h"
#include "AddOns.h"
using namespace tl; using juce::String; using juce::Colour; using juce::PopupMenu; using juce::Rectangle;

void ask (const String& title, const String& message, const String& initial, std::function<void (String)> done)
{
    auto* w = new juce::AlertWindow (title, message, juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("t", initial);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w, done] (int r) { if (r == 1) done (w->getTextEditorContents ("t")); }), true);
}
void tell (const String& title, const String& m) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, title, m); }


Look::Look()
{
    setColour (juce::TextButton::buttonColourId, col::raised); setColour (juce::TextButton::textColourOffId, col::text); setColour (juce::TextButton::textColourOnId, col::bg);
    setColour (PopupMenu::backgroundColourId, col::raised); setColour (PopupMenu::textColourId, col::text); setColour (PopupMenu::headerTextColourId, col::dim);
    setColour (PopupMenu::highlightedBackgroundColourId, col::play); setColour (PopupMenu::highlightedTextColourId, col::bg);
    setColour (juce::AlertWindow::backgroundColourId, col::panel); setColour (juce::AlertWindow::textColourId, col::text); setColour (juce::AlertWindow::outlineColourId, col::line);
    setColour (juce::TextEditor::backgroundColourId, col::bg); setColour (juce::TextEditor::textColourId, col::text); setColour (juce::ScrollBar::thumbColourId, Colour (0xff7a8296)); setColour (juce::ScrollBar::trackColourId, Colour (0xff101113));
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const Colour& c, bool over, bool down)
{
    g.setColour (down ? c.darker (0.2f) : over ? c.brighter (0.12f) : c);
    g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 1.5f);
}

// ---------------------------------------------------------------- small controls
void NumberBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (col::raised); g.fillRoundedRectangle (r.toFloat(), 1.5f);
    r.reduce (8, 0);
    g.setFont (sans (12)); g.setColour (col::dim); g.drawText (label, r, juce::Justification::centredLeft);
    g.setFont (sans (14, true)); g.setColour (col::text); g.drawText (String (value, decimals), r, juce::Justification::centredRight);
}
void NumberBox::mouseDrag (const juce::MouseEvent& e)
{
    const double d = -e.getDistanceFromDragStartY() / 4;
    push (dragFrom + std::trunc (d) * (e.mods.isShiftDown() && decimals > 0 ? step / 10 : step));
}
void NumberBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { push (value + (w.deltaY > 0 ? step : -step)); }
void NumberBox::mouseDoubleClick (const juce::MouseEvent&)
{
    ask (label, {}, String (value, decimals), [s = SafePointer<NumberBox> (this)] (String t) { if (s && t.containsAnyOf ("0123456789")) s->push (t.getDoubleValue()); });
}

// Units in full, so nobody has to guess.
String Knob::clear (String s)
{
    if (s == "-inf") return "silent"; if (s.endsWith (" dB") && s.getDoubleValue() > 0 && ! s.startsWithChar ('+')) s = "+" + s;
    for (auto [a, b] : { std::pair (" k", " kHz"), std::pair (" st", " semitones"), std::pair (" ct", " cents") }) if (s.endsWith (a)) return s.dropLastCharacters ((int) std::strlen (a)) + b;
    return s;
}
static double numberIn (String s, bool& any)
{
    s = s.trim().toLowerCase(); if (s.startsWith ("1/")) s = s.substring (2); const bool left = s.startsWith ("l") && s.containsAnyOf ("0123456789"); while (s.isNotEmpty() && ! juce::String ("0123456789.-+").containsChar (s[0])) s = s.substring (1); if (s.startsWith ("+")) s = s.substring (1);
    any = s.containsAnyOf ("0123456789"); double v = s.getDoubleValue(); const auto unit = s.fromFirstOccurrenceOf (s.initialSectionContainingOnly ("0123456789.-"), false, false).trim();
    if (unit.startsWith ("k")) v *= 1000; if (unit == "s" || unit.startsWith ("sec")) v *= 1000; return left ? -v : v; // times are compared in ms
}
bool Knob::find (const std::function<String (float)>& text, const String& typed, float now, float& out)
{
    const auto want = typed.trim(); if (want.isEmpty()) return false; bool any = false; const double x0 = numberIn (want, any);
    if (! any) { for (int i = 0; i <= 240; ++i) if (text ((float) i / 240).startsWithIgnoreCase (want)) { int k = i; while (k < 240 && text ((float) (k + 1) / 240) == text ((float) i / 240)) ++k; out = (float) (i + k) / 480; return true; } return false; }
    double x = x0; const auto unit = want.trimCharactersAtStart ("+-0123456789./lLrRcC "); if (unit.isEmpty()) { const auto cur = text (now).toLowerCase(); if (cur.endsWith (" s")) x *= 1000; else if ((cur.endsWith (" k") || cur.endsWith (" khz")) && x < 25) x *= 1000; } // a bare number means the unit on show
    double best = 1.0e30; for (int i = 0; i <= 4000; ++i) { bool ok = false; const double d = std::abs (numberIn (text ((float) i / 4000), ok) - x); if (ok && (d < best - 1.0e-9 || (d < best + 1.0e-9 && std::abs ((float) i / 4000 - now) < std::abs (out - now)))) { best = d; out = (float) i / 4000; } }
    return best < 1.0e29;
}
Rectangle<int> Knob::valueBox() const { auto r = getLocalBounds(); return getHeight() >= 36 ? r.removeFromTop (22).removeFromRight (std::max (valueW, 130)) : r.removeFromRight (valueW); }
Rectangle<int> Knob::track() const { auto r = getLocalBounds(); if (getHeight() >= 36) return r.withTrimmedTop (24).withHeight (steps > 1 ? 16 : 13); return r.withTrimmedLeft (nameW).withTrimmedRight (valueW + 4).withSizeKeepingCentre (r.getWidth() - nameW - valueW - 4, 13); }
void Knob::paint (juce::Graphics& g)
{
    if (dial) // only in the cable view
    {
        auto r = getLocalBounds(); g.setFont (sans (12)); g.setColour (col::dim); g.drawText (name, r.removeFromTop (16), juce::Justification::centred); g.setColour (automated ? col::curve : col::text); g.drawText (text ? text (value) : String (value, 2), r.removeFromBottom (16), juce::Justification::centred);
        const float d = (float) std::min (r.getWidth(), r.getHeight()) - 6, a0 = 3.93f, a1 = 8.64f; const auto c = r.toFloat().getCentre(); juce::Path back, arc; back.addCentredArc (c.x, c.y, d / 2, d / 2, 0, a0, a1, true); arc.addCentredArc (c.x, c.y, d / 2, d / 2, 0, a0, a0 + (a1 - a0) * value, true);
        g.setColour (col::line); g.strokePath (back, juce::PathStrokeType (4)); g.setColour (automated ? col::curve : colour); g.strokePath (arc, juce::PathStrokeType (4)); return;
    }
    const bool tall = getHeight() >= 36; const auto v = valueBox(), t = track(); const auto lit = ! isEnabled() ? col::line : automated ? col::curve : colour;
    g.setFont (sans (13)); g.setColour (isEnabled() ? col::text.withAlpha (0.85f) : col::dim); g.drawFittedText (name, tall ? getLocalBounds().removeFromTop (22).withTrimmedRight (v.getWidth()) : getLocalBounds().withWidth (nameW - 6), juce::Justification::centredLeft, 1, 0.75f);
    g.setColour (col::bg); g.fillRect (v.reduced (0, 1)); g.setColour (automated ? col::curve : isEnabled() ? juce::Colours::white : col::dim); g.setFont (sans (tall ? 16 : 13.5f, true)); g.drawFittedText (clear (text ? text (value) : String (value, 2)), v.reduced (6, 0), juce::Justification::centredRight, 1, 0.7f);
    g.setColour (col::bg); g.fillRect (t); const float x = (float) t.getX(), w = (float) t.getWidth(), at = x + w * value, zero = x + w * reset; g.setColour (lit.withAlpha (0.55f)); if (centred) g.fillRect (std::min (at, zero), (float) t.getY(), std::abs (at - zero), (float) t.getHeight()); else g.fillRect (x, (float) t.getY(), at - x, (float) t.getHeight());
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect ((int) zero, t.getY(), 1, 3); g.setColour (isEnabled() ? juce::Colours::white : col::dim); g.fillRect (juce::jlimit (x, x + w - 3, at - 1.5f), (float) t.getY(), 3.0f, (float) t.getHeight());
    if (steps > 1 && text) // the choices, each where you would drag to get it. When they do not all fit, those round the one you are on
    {
        const int n = steps, on = juce::jlimit (0, n - 1, (int) (value * (float) n)); const float cell = w / (float) n; const auto f = sans (11), fb = sans (11.5f, true); auto word = [&] (int i) { return clear (text (((float) i + 0.5f) / (float) n)); }; auto wide = [&] (int i) { return juce::GlyphArrangement::getStringWidth (i == on ? fb : f, word (i)) + 8; };
        g.setColour (col::bg); g.fillRect (t); g.setColour (lit.withAlpha (0.8f)); const auto here = juce::Rectangle<float> (x + cell * (float) on, (float) t.getY(), cell, (float) t.getHeight()); g.fillRect (here);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); for (int i = 1; i < n; ++i) g.fillRect (x + cell * (float) i, (float) t.getY(), 1.0f, (float) t.getHeight());
        auto put = [&] (int i, float l, float r) { g.setFont (i == on ? fb : f); g.setColour (juce::Colours::white.withAlpha (! isEnabled() ? 0.35f : i == on ? 1.0f : 0.72f)); g.drawText (word (i), juce::Rectangle<float> (l, (float) t.getY(), r - l, (float) t.getHeight()), juce::Justification::centred, false); };
        const float mid = x + cell * ((float) on + 0.5f), ww = wide (on); float left = juce::jlimit (x, x + w - ww, mid - ww / 2), right = left + ww; put (on, left, right); // the current one always has room
        for (int i = on; --i >= 0;) { const float c = x + cell * ((float) i + 0.5f), q = wide (i); const float r = std::min (left, std::max (c + q / 2, x + q)); if (c + q / 2 > left + 3 && c - q / 2 < x) break; if (r - q < x - 0.5f || r > left) break; if (c + q / 2 <= left + 0.5f) { put (i, std::max (x, c - q / 2), std::max (x, c - q / 2) + q); left = std::max (x, c - q / 2); } else if (cell >= q * 0.6f) { put (i, left - q, left); left -= q; } }
        for (int i = on; ++i < n;) { const float c = x + cell * ((float) i + 0.5f), q = wide (i); const float l = std::min (c - q / 2, x + w - q); if (l >= right - 0.5f) { put (i, l, l + q); right = l + q; } else if (cell >= q * 0.6f && right + q <= x + w) { put (i, right, right + q); right += q; } }
        return;
    }
    if (tall) { g.setFont (sans (11)); g.setColour (juce::Colours::white.withAlpha (isEnabled() ? 0.75f : 0.35f)); g.drawText (" " + clear (text (0)), t.withTrimmedLeft (3), juce::Justification::centredLeft); g.drawText (clear (text (1)) + " ", t.withTrimmedRight (3), juce::Justification::centredRight); }
}
void Knob::change (float v) { value = juce::jlimit (0.0f, 1.0f, v); repaint(); if (onChange) onChange (value); }
void Knob::type()
{
    box = std::make_unique<juce::TextEditor>(); addAndMakeVisible (*box); box->setBounds (valueBox()); box->setFont (sans (14)); box->setJustification (juce::Justification::centredRight); box->setText (clear (text ? text (value) : String (value, 2)), false); box->selectAll(); box->grabKeyboardFocus();
    auto close = [this] { juce::MessageManager::callAsync ([s = SafePointer<Knob> (this)] { if (s) { s->box.reset(); s->repaint(); if (auto* e = s->findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); } }); };
    box->onEscapeKey = close; box->onFocusLost = close; box->onReturnKey = [this, close] { float v = value; if (text && find (text, box->getText(), value, v)) { if (onTouch) onTouch (true); change (v); if (onTouch) onTouch (false); } close(); };
}
void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || e.mods.isAltDown()) { if (onMenu) onMenu(); return; } // it only opens the menu: nothing changes until something in it is chosen
    if (! dial && valueBox().contains (e.getPosition())) return;
    held = true; if (onTouch) onTouch (true); if (! dial && track().expanded (4, 6).contains (e.getPosition()) && ! e.mods.isShiftDown()) change ((float) (e.x - track().getX()) / (float) track().getWidth()); from = value;
}
void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! held) return; const float d = dial ? -(float) e.getDistanceFromDragStartY() / 180.0f : (float) e.getDistanceFromDragStartX() / (float) std::max (60, track().getWidth());
    change (from + d * (e.mods.isShiftDown() ? 0.12f : 1.0f));
}
void Knob::mouseUp (const juce::MouseEvent& e) { if (held) { held = false; if (onTouch) onTouch (false); } else if (! dial && ! e.mods.isPopupMenu() && valueBox().contains (e.getPosition()) && ! box && e.getNumberOfClicks() < 2) type(); }
void Knob::mouseDoubleClick (const juce::MouseEvent& e) { if (e.mods.isPopupMenu() || (! dial && valueBox().contains (e.getPosition()))) return; from = reset; change (reset); }
void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (held) return; if (! dial && ! track().expanded (2, 6).contains (e.getPosition()) && ! valueBox().contains (e.getPosition())) { Component::mouseWheelMove (e, w); return; } // scroll the panel, not the setting
    if (onTouch) onTouch (true); change (value + (steps > 1 ? 1.0f / (float) steps : wheel) * (w.deltaY > 0 ? 1.0f : -1.0f)); if (onTouch) onTouch (false);
}

// ---------------------------------------------------------------- pattern grid
PatternView::PatternView (Processor& pr) : p (pr), mono (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::plain))
{
    cw = std::ceil (juce::GlyphArrangement::getStringWidth (mono, "0"));
    addAndMakeVisible (bar); bar.addListener (this); bar.setAutoHide (false);
    setOpaque (true); setMouseClickGrabsKeyboardFocus (false);
}
// Goes along the grid from left to right, stopping at a track or at a group's own lane, which follows its last track. Returns where the grid ends.
int PatternView::walk (int track, int group, Lay& out) const
{
    int x = gutter - scrollX; const auto& s = p.song(); const auto& o = s.layout;
    for (size_t i = 0; i < o.size(); ++i)
    {
        const auto& tr = s.tracks[(size_t) o[i]]; const auto* g = s.groupOf (o[i]);
        Lay l { x, (int) ((tr.stride() * tr.cols + tr.fxWide()) * cw) + 8, 74, p.ui.curve[(size_t) o[i]] >= 0 ? 70 : 0, 0, false }; if (everyCode || tr.codeColumn || tr.code.any() || ! p.pattern().tracks[(size_t) o[i]].code.empty()) l.code = 50; l.w = l.trig + l.audio + l.code + l.curve + 6;
        if (g && g->folded) { l.folded = true; l.trig = l.audio = l.code = l.curve = l.w = 0; } // only the group's lane is left
        if (o[i] == track) { out = l; return x; } x += l.w;
        if (g && (i + 1 == o.size() || s.tracks[(size_t) o[i + 1]].group != tr.group)) { Lay q { x, 124, 0, p.ui.groupCurve[(size_t) tr.group] >= 0 ? 70 : 0, 0, g->folded }; q.w = q.trig + q.curve + 6; if (tr.group == group) { out = q; return x; } x += q.w; }
    }
    return x;
}
PatternView::Lay PatternView::lay (int t) const { Lay l { 0, 0, 0, 0, 0, true }; walk (t, -1, l); return l; }
PatternView::Lay PatternView::groupLay (int g) const { Lay l { 0, 0, 0, 0, 0, true }; walk (-1, g, l); return l; }
int PatternView::totalWidth() const { Lay l; return walk (-1, -1, l) + scrollX + 96 + rightW(); } // room for the add button
// The track that holds the automation of the group's effects: any of them can, and the first does unless another already has it.
int PatternView::carrier (int g) const { int first = -1; const int par = p.ui.groupCurve[(size_t) g]; for (int t : p.song().layout) if (p.song().tracks[(size_t) t].group == g) { if (first < 0) first = t; if (par >= 0 && ! p.pattern().tracks[(size_t) t].curves[par].empty()) return t; } return first; }
void PatternView::freeze()
{
    bool any = false; for (auto& g : p.song().groups) any |= g.used; headH = headRows + (any ? bandH : 0);
    // The pattern stands still and the playing step moves through it. A long pattern scrolls only when it has to.
    const int len = p.pattern().lines, room = std::max (4, (getHeight() - headH - 14) / rowH), at = std::min (p.engine.playing && p.ui.follow ? (int) p.engine.masterLine : p.ui.line, len - 1), edge = std::min (3, room / 4);
    if (len <= room) top = 0; else { if (at < top + edge || at > top + room - 1 - edge) top = p.engine.playing && p.ui.follow ? at - edge : at < top + edge ? at - edge : at - (room - 1 - edge); top = juce::jlimit (0, len - room, top); }
    for (int t : p.song().layout) { heads[(size_t) t] = p.engine.trackLine[(size_t) t]; twins[(size_t) t] = p.engine.twinLine[(size_t) t]; }
}
// Painting the whole grid is the most work the window has. While a song plays only the playheads and the meters move, and while it stands still nothing does.
void PatternView::tick()
{
    const auto ms = juce::Time::getMillisecondCounter(); const auto& e = p.engine; const auto& s = p.song(); const auto h = heads, w = twins; ticked = true; freeze(); ++beat;
    std::vector<juce::int64> now { (juce::int64) (juce::pointer_sized_int) &s, (juce::int64) (juce::pointer_sized_int) &p.pattern(), top, headH, scrollX, getWidth(), getHeight(), p.ui.track, p.ui.line, p.ui.sub, p.ui.master, p.ui.inst, anchorLine, anchorTrack, e.playing, e.recording, e.songMode, e.seqPos.load(), p.hushed, (int) p.code.state };
    for (int t : s.layout) { const auto k = (size_t) t; juce::int64 bits = e.armed[k] + 2 * e.monitor[k]; for (int c : p.code.cells[k]) bits = bits * 7 + c; now.push_back (bits); now.push_back (p.ui.curve[k]); }
    const auto mouse = getMouseXYRelative(); const bool hand = juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown() || (mouse != mouseWas && getLocalBounds().contains (mouse)); mouseWas = mouse; if (hand) busyAt = ms; // something may be dragged or lit up
    const bool grows = e.playing && (e.recording || p.rec.state != Processor::recIdle);
    if (now != seen || ms - busyAt < 200 || ms - wholeAt > (e.playing ? 500u : 1000u) || (grows && beat % 2 == 0)) { seen = std::move (now); wholeAt = ms; repaint(); return; }
    if (beat % 2 == 0) { bool loud = e.playing; for (int t : s.layout) loud |= e.level[(size_t) t].load() > 1.0e-4f; loud |= e.masterLevel.load() > 1.0e-4f; if (loud) { repaint (0, 0, getWidth(), headH); repaint (gridRight(), headH, rightW(), getHeight() - headH); } }
    if (! e.playing) return;
    for (int t : s.layout)
    {
        const auto l = lay (t); if (l.w == 0 || l.x > gridRight() || l.x + l.w < gutter) continue; const auto k = (size_t) t;
        if (std::floor (h[k]) != std::floor (heads[k])) for (double at : { h[k], heads[k] }) { const int y = yOf (std::floor (at)); repaint (l.x, y, l.trig, rowH); if (l.code > 0) repaint (l.x + l.trig + l.audio, y, l.code, rowH); }
        for (double at : { w[k], twins[k] }) if (l.audio > 0) repaint (l.x + l.trig, yOf (at) - 1, l.audio, 3);
    }
    for (int i = 0; i < kGroups; ++i) if (s.groups[(size_t) i].used) if (const auto l = groupLay (i); l.w > 0) repaint (l.x, headH, l.w, getHeight() - headH);
}
int PatternView::yOf (double line) const { return headH + (int) std::floor ((line - top) * rowH); }
double PatternView::lineAt (int y) const { return top + (double) (y - headH) / rowH; }
void PatternView::resized()
{
    const int w = gridRight() - gutter; scrollX = juce::jlimit (0, std::max (0, totalWidth() - gutter - rightW() - w), scrollX); bar.setBounds (gutter, getHeight() - barH, w, barH); bar.setRangeLimits (0, std::max (totalWidth() - gutter - rightW(), w)); bar.setCurrentRange (scrollX, w, juce::dontSendNotification);
}
void PatternView::showCursor()
{
    const auto l = lay (p.ui.track); int s = scrollX;
    if (l.x < gutter) s += l.x - gutter;
    else if (l.x + l.w > gridRight()) s += std::min (l.x - gutter, l.x + l.w - gridRight());
    scrollX = std::max (0, s); resized(); repaint();
}
void PatternView::text (juce::Graphics& g, const String& s, int x, int y, Colour c)
{
    if (! g.clipRegionIntersects ({ x - 2, y - 2, (int) ((float) s.length() * cw) + 8, rowH + 4 })) return;
    auto it = glyphs.find (s);
    if (it == glyphs.end())
    {
        juce::GlyphArrangement a; a.addLineOfText (mono, s, 0, 0);
        it = glyphs.emplace (s, std::move (a)).first;
    }
    g.setColour (c); it->second.draw (g, juce::AffineTransform::translation ((float) x, (float) y + 13.0f));
}

void PatternView::paint (juce::Graphics& g)
{
    if (! ticked) freeze(); const bool rowsOnly = ! g.clipRegionIntersects ({ 0, 0, getWidth(), headH }) && ! g.clipRegionIntersects ({ gridRight(), 0, rightW(), getHeight() }); std::vector<Hit> kept; if (rowsOnly) kept = hits; // a playhead moved: the headers stay as they are
    g.fillAll (col::bg); hits.clear();
    const auto& pat = p.pattern(); const int lpb = p.song().lpb;
    const int first = std::max (0, (int) std::floor (lineAt (headH)) - 1), last = std::min (pat.lines - 1, (int) lineAt (getHeight()) + 1);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (0, headH, getWidth(), getHeight() - headH - barH);
        for (int l = first; l <= last; ++l)
        {
            const int y = yOf (l);
            if (l % (lpb * 4) == 0) { g.setColour (col::bar); g.fillRect (0, y, getWidth(), rowH); }
            else if (l % lpb == 0) { g.setColour (col::beat); g.fillRect (0, y, getWidth(), rowH); }
            text (g, String (l).paddedLeft ('0', 3), 7, y, l % lpb == 0 ? col::number : col::dim.withAlpha (0.8f));
        }
        g.reduceClipRegion (gutter, headH, gridRight() - gutter, getHeight() - headH - barH);
        const auto sel = selection();
        for (int t : p.song().layout)
        {
            const auto l = lay (t); const int pos = p.song().posOf (t);
            if (l.x > getWidth() || l.x + l.w < gutter || l.w == 0) continue;
            if (anchorLine >= 0 && pos >= sel.getX() && pos < sel.getRight()) { g.setColour (col::inst.withAlpha (0.2f)); g.fillRect (l.x, yOf (sel.getY()), l.trig, sel.getHeight() * rowH); }
            if (p.engine.playing) // each lane has its own playhead, because each has its own clock
            {
                g.setColour (col::now); g.fillRect (l.x, yOf (std::floor (heads[(size_t) t])), l.trig, rowH);
            }
            if (t == p.ui.track && ! p.ui.master) { g.setColour (col::cursor.withAlpha (p.engine.playing ? 0.45f : 0.8f)); g.fillRect (l.x, yOf (p.ui.line), l.trig, rowH); }
            triggers (g, t, l); audio (g, t, l); if (l.code > 0) codeSteps (g, t, l); if (l.curve > 0) curves (g, t, p.ui.curve[(size_t) t], { l.x + l.trig + l.audio + l.code, 0, l.curve - 4, 0 }, aCurve, t);
            g.setColour (Colour (0xff000000)); g.fillRect (l.x + l.w - 6, headH, 5, getHeight());
        }
        for (int i = 0; i < kGroups; ++i) if (p.song().groups[(size_t) i].used) if (const auto l = groupLay (i); l.w > 0 && l.x < getWidth() && l.x + l.w > gutter)
        {
            g.setColour (col::bg); g.fillRect (l.x, headH, l.w - 6, getHeight()); g.setColour (groupColour (p.song().groups[(size_t) i].colour).withAlpha (0.12f)); g.fillRect (l.x, headH, l.w - 6, getHeight());
            if (l.curve > 0) if (const int t = carrier (i); t >= 0) curves (g, t, p.ui.groupCurve[(size_t) i], { l.x + l.trig, 0, l.curve - 4, 0 }, gAuto, i);
            g.setColour (Colour (0xff000000)); g.fillRect (l.x + l.w - 6, headH, 5, getHeight());
        }
    }
    if (rowsOnly && ! kept.empty()) { hits = std::move (kept); g.reduceClipRegion (gutter, 0, gridRight() - gutter, getHeight() - barH); std::vector<Hit> same = hits; for (int i = 0; i < kGroups; ++i) if (p.song().groups[(size_t) i].used) if (const auto l = groupLay (i); l.w > 0 && l.x < getWidth() && l.x + l.w > gutter) groupLane (g, i, l); hits = std::move (same); return; }
    g.setColour (col::panel); g.fillRect (0, 0, getWidth(), headH);
    g.saveState(); g.reduceClipRegion (gutter, 0, gridRight() - gutter, headH);
    for (int t : p.song().layout) if (const auto l = lay (t); ! l.folded && l.x < getWidth() && l.x + l.w > gutter) header (g, t, l);
    bands (g);
    if ((int) p.song().layout.size() < kTracks)
    {
        Lay none_; Rectangle<int> b (walk (-1, -1, none_) + 6, headH - headRows + 5, 78, 24); g.setColour (col::raised); g.fillRoundedRectangle (b.toFloat(), 1.5f); g.setColour (col::text); g.setFont (sans (13)); g.drawText ("+ Track", b, juce::Justification::centred); hits.push_back ({ b, 0, aAdd }); if (const auto v = picked(); v.size() > 1) { b.translate (0, 28); g.setColour (col::cursor); g.fillRoundedRectangle (b.toFloat(), 1.5f); g.setColour (juce::Colours::white); g.drawText ("Group " + String (v.size()), b, juce::Justification::centred); hits.push_back ({ b, 0, aGroup }); }
    }
    g.restoreState(); g.saveState(); g.reduceClipRegion (gutter, 0, gridRight() - gutter, getHeight() - barH);
    for (int i = 0; i < kGroups; ++i) if (p.song().groups[(size_t) i].used) if (const auto l = groupLay (i); l.w > 0 && l.x < getWidth() && l.x + l.w > gutter) groupLane (g, i, l);
    g.restoreState(); for (auto& h : hits) h.r = h.r.getIntersection ({ gutter, 0, gridRight() - gutter, getHeight() });
    master (g);
}

// A coloured strip over each group: its name and fold. The rest is in the group's own lane.
void PatternView::bands (juce::Graphics& g)
{
    const auto& s = p.song();
    for (int i = 0; i < kGroups; ++i)
    {
        const auto& grp = s.groups[(size_t) i]; if (! grp.used) continue; const auto own = groupLay (i); int a = own.x; const int b = own.x + own.w - 5;
        for (int t : s.layout) if (s.tracks[(size_t) t].group == i) if (const auto l = lay (t); l.w > 0) a = std::min (a, l.x);
        Rectangle<int> r (a, 0, b - a, bandH - 1); g.setColour (groupColour (grp.colour)); g.fillRect (r); r.reduce (3, 2); auto q = r.removeFromLeft (18);
        g.setColour (col::bg.withAlpha (0.35f)); g.fillRoundedRectangle (q.reduced (1, 0).toFloat(), 1.5f); g.setColour (juce::Colours::white); g.setFont (sans (11)); g.drawText (grp.folded ? "+" : "-", q, juce::Justification::centred); hits.push_back ({ q, i, gFold });
        g.setColour (col::bg); g.setFont (sans (13, true)); g.drawText (" " + grp.name, r, juce::Justification::centredLeft); hits.push_back ({ r, i, gMenu });
    }
}
static void chipTo (juce::Graphics&, Rectangle<int>, const String&, bool on, Colour);
// The group's own lane: its volume on top, then its effects in the order the sound runs, and automation for one of them beside that.
void PatternView::groupLane (juce::Graphics& g, int i, Lay l)
{
    const auto& grp = p.song().groups[(size_t) i]; const auto tint = groupColour (grp.colour); const int t = carrier (i); const bool chosen = t >= 0 && ! p.ui.master && p.song().tracks[(size_t) p.ui.track].group == i && p.ui.groupOpen;
    auto r = Rectangle<int> (l.x, headH - headRows, l.w - 5, headRows - 1); g.setColour (chosen ? Colour (0xff545454) : col::bar); g.fillRect (r); g.setColour (tint.withAlpha (0.25f)); g.fillRect (r);
    const float lv = juce::jlimit (0.0f, 1.0f, p.engine.groupLevel[(size_t) i].load()); auto m = r.removeFromBottom (4); g.setColour (col::bg); g.fillRect (m); g.setColour (lv >= 1.0f ? col::rec : col::audio); g.fillRect (m.withWidth ((int) ((float) m.getWidth() * std::sqrt (lv)))); r.reduce (3, 2);
    auto chip = [&] (Rectangle<int> b, const String& s, int act, bool on, Colour c) { chipTo (g, b, s, on, c); hits.push_back ({ b, i, act }); };
    auto row = r.removeFromTop (20); chip (row.removeFromRight (22), "S", gSolo, grp.solo, col::play); chip (row.removeFromRight (22), "M", gMute, grp.mute, col::rec); g.setFont (sans (14, true)); g.setColour (grp.mute ? col::dim : juce::Colours::white); g.drawText (grp.name, row.reduced (3, 0), juce::Justification::centredLeft); hits.push_back ({ row, i, gMenu });
    row = r.removeFromTop (18); g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.9f)); g.drawText (Knob::clear (paramText (pVolume, grp.level)), row.removeFromRight (54), juce::Justification::centredRight); auto lev = row.reduced (3, 6); g.setColour (col::bg); g.fillRect (lev); g.setColour (tint.withAlpha (0.6f)); g.fillRect (lev.withWidth ((int) (grp.level * (float) lev.getWidth())));
    g.setColour (juce::Colours::white); g.fillRect (lev.getX() + (int) (grp.level * (float) (lev.getWidth() - 3)), lev.getY() - 2, 3, lev.getHeight() + 4); hits.push_back ({ lev.expanded (3, 5), i, gLevel });
    row = r.removeFromTop (20).withWidth (l.trig - 10); chip (row.removeFromLeft (row.getWidth() / 2), "effects", gFx, false, col::fx); chip (row, "automate", gAuto, p.ui.groupCurve[(size_t) i] >= 0, col::curve);
    int y = headH + 4; const int x = l.x + 4, w = l.trig - 8;
    for (int k = 0; k < (int) grp.fx.size() && k < 64 && y + 20 < getHeight() - barH; ++k, y += 21)
    {
        const auto& f = grp.fx[(size_t) k]; Rectangle<int> b (x, y, w, 19); g.setColour (col::raised); g.fillRect (b); auto dot = b.removeFromLeft (19); g.setColour (f.on ? col::fx : col::bg); g.fillEllipse (dot.reduced (5).toFloat()); hits.push_back ({ dot, i, gDot + k });
        g.setColour (f.on ? col::text : col::dim); g.setFont (sans (13)); g.drawFittedText (fxSpec (f.type).name, b.reduced (2, 0), juce::Justification::centredLeft, 1, 0.8f); hits.push_back ({ b, i, gSlot + k });
    }
    if (y + 20 < getHeight() - barH) { Rectangle<int> b (x, y, w, 19); g.setColour (col::raised.withAlpha (0.5f)); g.fillRect (b); g.setColour (col::text); g.setFont (sans (13)); g.drawText ("+ Effect", b, juce::Justification::centred); hits.push_back ({ b, i, gAdd }); y += 26; }
    if (slotDrag >= 0 && slotMoved && dragGroup == i && slotTo >= 0) { g.setColour (juce::Colours::white); g.fillRect (x, headH + 3 + slotTo * 21, w, 3); }
    if (grp.folded && y + 18 < getHeight()) { int n = 0; for (int q : p.song().layout) n += p.song().tracks[(size_t) q].group == i; g.setColour (col::dim); g.setFont (sans (12)); g.drawText (String (n) + (n == 1 ? " track folded" : " tracks folded"), x, y, w, 16, juce::Justification::centred); }
}
void PatternView::groupCurveMenu (int g)
{
    PopupMenu m; m.addSectionHeader (p.song().groups[(size_t) g].name + ": automate"); const int t = carrier (g), now = p.ui.groupCurve[(size_t) g]; if (t < 0) return; if (p.song().groups[(size_t) g].fx.empty()) m.addItem ("Add an effect to the group first", false, false, [] {});
    auto item = [&] (PopupMenu& to, int key, const String& name) { bool any = false; for (int q : p.song().layout) any |= p.song().tracks[(size_t) q].group == g && ! p.pattern().tracks[(size_t) q].curves[key].empty(); to.addItem (name + (any ? "  *" : ""), true, now == key, [this, g, key] { p.ui.groupCurve[(size_t) g] = key; const int c = carrier (g); if (p.pattern().tracks[(size_t) c].curves[key].empty()) p.editTrack (c, [&] (PatternTrack& x, int) { x.curves[key] = { { 0, p.getParam (c, key) } }; }); resized(); repaint(); }); };
    for (auto& x : p.song().groups[(size_t) g].fx)
    {
        PopupMenu sub; const auto& sp = fxSpec (x.type);
        if (x.type == fxEq10) { for (int b = 0; b < kEqBands; ++b) { PopupMenu band; for (int k : { eqGain + b, eqFreq + b, eqWidth + b }) item (band, fxKey (x.id, k), String (sp.knobs[(size_t) k].name).fromFirstOccurrenceOf (String (b + 1) + " ", false, false)); sub.addSubMenu ("Band " + String (b + 1), band); } item (sub, fxKey (x.id, eqOut), "Output"); }
        else if (x.plugin) for (size_t k = 0; k < x.plugin->knobs.size(); ++k) item (sub, fxKey (x.id, plugSlot ((int) k)), x.plugin->knobs[k].name);
        else for (size_t k = 0; k < sp.knobs.size(); ++k) item (sub, fxKey (x.id, (int) k), sp.knobs[k].name);
        item (sub, fxKey (x.id, kMix), sp.mixName); m.addSubMenu (x.plugin ? x.plugin->name : String (sp.name), sub);
    }
    if (now >= 0) { m.addSeparator(); m.addItem ("Clear this curve", [this, t, now] { p.editTrack (t, [&] (PatternTrack& x, int) { x.curves.erase (now); }); }); m.addItem ("Hide automation", [this, g] { p.ui.groupCurve[(size_t) g] = -1; resized(); repaint(); }); }
    m.showMenuAsync (PopupMenu::Options());
}
void PatternView::groupMenu (int g)
{
    const auto& s = p.song(); const auto& grp = s.groups[(size_t) g]; PopupMenu m, who, tint; m.addSectionHeader (grp.name + "   " + paramText (pVolume, grp.level));
    for (int t : s.layout) { const bool in = s.tracks[(size_t) t].group == g; who.addItem (s.tracks[(size_t) t].name, true, in, [this, t, g, in] { p.setGroup (t, in ? -1 : g); }); }
    m.addSubMenu ("Tracks in it", who);
    m.addItem ("Effects", [this, g] { for (int t : p.song().layout) if (p.song().tracks[(size_t) t].group == g) { p.selectTrack (t); break; } if (onGroupFx) onGroupFx(); });
    m.addItem ("Rename...", [this, g] { ask ("Group name", {}, p.song().groups[(size_t) g].name, [this, g] (String n) { p.edit ([&] (Song& x) { x.groups[(size_t) g].name = n; }); }); });
    for (int c = 0; c < 8; ++c) { PopupMenu::Item it ("Colour " + String (c + 1)); it.setColour (groupColour (c)); it.setTicked (grp.colour == c); it.setAction ([this, g, c] { p.edit ([=] (Song& x) { x.groups[(size_t) g].colour = c; }); }); tint.addItem (it); } m.addSubMenu ("Colour", tint);
    m.addItem ("Automate its volume, or move it with an LFO...", [this, g] { automationMenu (p.ui.track, kGroupVolKey + g); });
    m.addItem ("Level back to 0 dB", [this, g] { p.edit ([=] (Song& x) { x.groups[(size_t) g].level = 0.8f; }); });
    m.addSeparator(); m.addItem ("Ungroup", [this, g] { p.edit ([=] (Song& x) { for (auto& t : x.tracks) if (t.group == g) t.group = -1; x.tidyGroups(); }); });
    m.showMenuAsync (PopupMenu::Options());
}
// The tracks picked in the headers, or just the one you are on.
std::vector<int> PatternView::picked() const { std::vector<int> v; for (int t : p.song().layout) if (std::find (p.ui.tracks.begin(), p.ui.tracks.end(), t) != p.ui.tracks.end()) v.push_back (t); if (v.size() < 2) v = { p.ui.track }; return v; }
void PatternView::group (bool in) { p.setGroups (picked(), in ? -2 : -1); resized(); repaint(); }
void PatternView::tracksMenu()
{
    const auto v = picked(); const auto& s = p.song(); PopupMenu m, to; const String n (v.size()); bool any = false, room = false; for (int t : v) any |= s.tracks[(size_t) t].group >= 0; for (auto& g : s.groups) room |= ! g.used;
    m.addSectionHeader (n + " tracks"); m.addItem ("Group them   (Ctrl+G)", room, false, [this] { group (true); }); for (int k = 0; k < kGroups; ++k) if (s.groups[(size_t) k].used) to.addItem (s.groups[(size_t) k].name, [this, v, k] { p.setGroups (v, k); resized(); }); m.addSubMenu ("Add to group", to, to.getNumItems() > 0);
    m.addItem ("Take out of their groups   (Ctrl+Shift+G)", any, false, [this] { group (false); }); m.addSeparator();
    auto all = [this, v] (bool Track::* f) { bool on = true; for (int t : v) on &= p.song().tracks[(size_t) t].*f; return [this, v, f, on] { p.edit ([&] (Song& x) { for (int t : v) x.tracks[(size_t) t].*f = ! on; }); }; };
    m.addItem ("Mute or unmute", all (&Track::mute)); m.addItem ("Solo or unsolo", all (&Track::solo)); m.addSeparator();
    m.addItem ("Delete " + n + " tracks", v.size() < s.layout.size(), false, [this, v] { for (int t : v) p.removeTrack (t); p.ui.tracks.clear(); resized(); }); m.showMenuAsync (PopupMenu::Options());
}
void PatternView::trackMenu (int t)
{
    if (picked().size() > 1 && std::find (p.ui.tracks.begin(), p.ui.tracks.end(), t) != p.ui.tracks.end()) return tracksMenu();
    const auto& s = p.song(); const int at = s.posOf (t), g = s.tracks[(size_t) t].group; const bool room = (int) s.layout.size() < kTracks; PopupMenu m, grp; m.addSectionHeader (s.tracks[(size_t) t].name);
    int free = -1; for (int k = kGroups; --k >= 0;) if (! s.groups[(size_t) k].used) free = k;
    const auto sel = selection();
    if (sel.getWidth() > 1) grp.addItem ("New group from the " + String (sel.getWidth()) + " selected tracks", free >= 0, false, [this, sel, free] { const auto lay2 = p.song().layout; for (int k = sel.getX(); k < sel.getRight(); ++k) p.setGroup (lay2[(size_t) k], free); anchorLine = -1; });
    grp.addItem ("New group", free >= 0, false, [this, t, free] { p.setGroup (t, free); });
    for (int k = 0; k < kGroups; ++k) if (s.groups[(size_t) k].used) grp.addItem (s.groups[(size_t) k].name, true, g == k, [this, t, k, g] { p.setGroup (t, g == k ? -1 : k); });
    { const auto& x = s.tracks[(size_t) t]; const bool has = x.code.any() || ! p.pattern().tracks[(size_t) t].code.empty(); PopupMenu c; c.addItem ("On this track", ! everyCode && ! has, everyCode || has || x.codeColumn, [this, t] { p.edit ([t] (Song& q) { auto& w = q.tracks[(size_t) t].codeColumn; w = ! w; }); resized(); repaint(); }); c.addItem ("On every track", true, everyCode, [this] { everyCode = ! everyCode; settings().setValue ("codeColumns", everyCode); resized(); repaint(); }); m.addSubMenu ("Code column", c); }
    m.addItem ("Add track to the right", room, false, [this, at] { p.addTrack (at + 1); showCursor(); }); m.addItem ("Duplicate", room, false, [this, t] { p.duplicateTrack (t); showCursor(); });
    m.addItem ("Move left", at > 0, false, [this, t] { p.moveTrack (t, -1); showCursor(); }); m.addItem ("Move right", at + 1 < (int) s.layout.size(), false, [this, t] { p.moveTrack (t, 1); showCursor(); });
    m.addSubMenu (g >= 0 ? "Group: " + s.groups[(size_t) g].name : String ("Group"), grp); if (g >= 0) m.addItem ("Take out of " + s.groups[(size_t) g].name, [this, t] { p.setGroup (t, -1); resized(); }); m.addItem ("Rename...", [this, t] { ask ("Track name", {}, p.song().tracks[(size_t) t].name, [this, t] (String n) { p.edit ([&] (Song& x) { x.tracks[(size_t) t].name = n; }); }); });
    if (p.inHost() && at < Engine::kDirect) m.addItem ("Only on " + Processor::hostName() + " output " + String (at * 2 + 3) + "/" + String (at * 2 + 4) + ", not in the mix", true, s.tracks[(size_t) t].direct, [this, t] { p.edit ([t] (Song& q) { auto& w = q.tracks[(size_t) t].direct; w = ! w; }); });
    m.addSeparator(); m.addItem ("Delete track", s.layout.size() > 1, false, [this, t] { p.removeTrack (t); resized(); });
    m.showMenuAsync (PopupMenu::Options());
}

String PatternView::sendText (int t) const
{
    const auto& tr = p.song().tracks[(size_t) t]; if (tr.overflow == ovStay) return "stay"; if (tr.overflow == ovWrap) return "wrap";
    return tr.sendTo == 0 ? String ("> next") : "> " + String (tr.sendTo) + (tr.sendToEnd ? " end" : "");
}
static void chipTo (juce::Graphics& g, Rectangle<int> b, const String& s, bool on, Colour c)
{
    b = b.reduced (1); g.setColour (on ? c : col::raised); g.fillRect (b); g.setColour (on ? col::bg : col::text.withAlpha (0.85f)); g.setFont (sans (12)); g.drawFittedText (s, b.reduced (2, 0), juce::Justification::centred, 1, 0.7f);
}
void PatternView::columns (int t, int by, bool allEmpty)
{
    const auto& s = p.song(); const int now = s.tracks[(size_t) t].cols; auto done = [this] { resized(); repaint(); }; if (by > 0) { if (now < kCols) { p.edit ([t] (Song& g) { ++g.tracks[(size_t) t].cols; }); done(); } return; } if (now < 2) return;
    const auto notes = notesIn (s.patterns, t); bool first = true, any = false; for (int c = now; --c >= 0 && p.song().tracks[(size_t) t].cols > 1;) if (notes[(size_t) c] == 0) { p.removeColumn (t, c, std::exchange (first, false)); any = true; if (! allEmpty) break; } if (any || allEmpty) return done();
    juce::StringArray where; for (size_t k = 0; k < s.patterns.size(); ++k) { ColumnCount n {}; countNotes (*s.patterns[k], t, n); if (n[(size_t) now - 1] > 0) where.add (String (k + 1)); } const int n = notes[(size_t) now - 1]; // every column holds notes: ask first
    PopupMenu m; m.addSectionHeader ("Every column has notes. The last one is used in pattern " + where.joinIntoString (", ", 0, 12)); m.addItem ("Delete it with its " + String (n) + (n == 1 ? " note" : " notes"), [this, t, now, done] { p.removeColumn (t, now - 1, true); done(); }); m.addItem ("Keep it", [] {}); m.showMenuAsync (PopupMenu::Options());
}
void PatternView::header (juce::Graphics& g, int t, Lay l)
{
    const auto& tr = p.song().tracks[(size_t) t]; auto& e = p.engine; const auto ti = (size_t) t; const bool many = picked().size() > 1, sel = many ? std::find (p.ui.tracks.begin(), p.ui.tracks.end(), t) != p.ui.tracks.end() : t == p.ui.track && ! p.ui.master;
    auto r = Rectangle<int> (l.x, headH - headRows, l.w - 5, headRows - 1); g.setColour (sel ? (many ? col::cursor : Colour (0xff545454)) : col::bar); g.fillRect (r);
    const float lv = juce::jlimit (0.0f, 1.0f, e.level[ti].load()); auto m = r.removeFromBottom (4); g.setColour (col::bg); g.fillRect (m); g.setColour (lv >= 1.0f ? col::rec : col::audio); g.fillRect (m.withWidth ((int) ((float) m.getWidth() * std::sqrt (lv))));
    r.reduce (3, 2); auto chip = [&] (Rectangle<int> b, const String& s, int act, bool on, Colour c) { chipTo (g, b, s, on, c); hits.push_back ({ b, t, act }); };
    auto row = r.removeFromTop (20); chip (row.removeFromRight (24), "...", aMenu, false, col::play); chip (row.removeFromRight (22), "S", aSolo, tr.solo, col::play); chip (row.removeFromRight (22), "M", aMute, tr.mute, col::rec); row.removeFromRight (3); chip (row.removeFromRight (19), "+", aMore, false, col::play); if (tr.cols > 1) chip (row.removeFromRight (19), String::charToString (0x2212), aLess, false, col::play);
    g.setFont (sans (14, true)); g.setColour (p.song().silent (t) ? col::dim : juce::Colours::white); g.drawText (String (p.song().posOf (t) + 1) + "  " + tr.name, row.reduced (3, 0), juce::Justification::centredLeft); hits.push_back ({ row, t, aName });
    row = r.removeFromTop (18); const double bpm = e.playing ? e.trackBpm[ti].load() : p.song().bpm * tr.ratio (p.song().bpm) * tempoScale (tr.params[pTempo]);
    auto left = row.removeFromLeft (row.getWidth() * 9 / 20); g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.8f)); g.drawText ((tr.ownBpm ? String ("own") : "x " + String (tr.num) + (tr.den > 1 ? "/" + String (tr.den) : String())) + (tr.sync ? "" : " free") + "   " + String (bpm, 1) + " bpm", left.reduced (3, 0), juce::Justification::centredLeft); hits.push_back ({ left, t, aClock });
    chip (row.removeFromLeft (row.getWidth() * 11 / 20), tr.twinShifts() ? String ("twin shifts") : tr.twinOwn && (tr.twinNum != tr.twinDen || ! tr.twinStay) ? "twin " + String (tr.twinNum) + ":" + String (tr.twinDen) : String ("twin fixed"), aShift, tr.twinShifts(), col::audio); chip (row, sendText (t), aSendTo, false, col::audio);
    row = r.removeFromTop (20); const int w = row.getWidth() / 4; int n = 0; for (auto& c : tr.fx) n += (int) c.size();
    chip (row.removeFromLeft (w), ! e.armed[ti] ? "> notes" : tr.recordCode ? "> code" : tr.recordOwnOutput ? "> twin" : tr.recordNotes ? "> in+notes" : "> input", aArm, e.armed[ti], col::rec); chip (row.removeFromLeft (w), "hear in", aMonitor, e.monitor[ti], col::play); chip (row.removeFromLeft (w), n > 0 ? "fx " + String (n) : String ("fx"), aFx, false, col::fx);
    bool lit = false, bad = false; for (int c : p.code.cells[ti]) { lit |= c == CodeBridge::playing; bad |= c == CodeBridge::broken || c == CodeBridge::waiting; } if (tr.code.any() && ! lit && ! bad) { g.setColour (col::code); g.fillRect (row.getX() + 1, row.getBottom() - 2, row.getWidth() - 2, 2); } chip (row, "clips", aCode, lit || bad, bad ? col::rec : col::code);
    // What is heard of the track: its notes, its audio and its code, muted in the whole song or only in this pattern.
    r.removeFromTop (1); row = r.removeFromTop (20); const int w4 = row.getWidth() * 7 / 27, now = p.patternIndex(); static const char* const lanes[] = { "notes", "twinlane", "clips" }; const Colour hue[] = { col::inst, col::audio, col::code };
    for (int k = 0; k < 3; ++k) { const bool song = tr.*Song::laneSwitch (k), here = ! (p.pattern().tracks[ti].*Song::laneMute (k)); auto b = row.removeFromLeft (w4); if (song && here) { chip (b, lanes[k], aTrig + k, false, hue[k]); g.setColour (hue[k]); g.fillRect (b.reduced (1).removeFromBottom (2)); } else chip (b, String (k == 1 ? "twin" : lanes[k]) + (song ? " off here" : " off"), aTrig + k, true, song ? col::rec.withMultipliedBrightness (0.75f) : col::rec); } juce::ignoreUnused (now);
    chip (row, perPattern() ? "in pattern" : "in song", aScope, perPattern(), col::play);
}
void PatternView::muteLane (int t, int k)
{
    const auto& s = p.song(); const auto ti = (size_t) t; const bool song = s.tracks[ti].*Song::laneSwitch (k), here = ! (p.pattern().tracks[ti].*Song::laneMute (k)); auto say = [this] (const String& m) { p.earSays = m; p.earSaid = juce::Time::getMillisecondCounter(); }; static const char* const names[] = { "Notes", "Twinlane", "Code" }; const String who = String (names[k]) + " of " + s.tracks[ti].name;
    if (k == Song::code) if (const int to = p.codeGoesTo (t); to != t) say ("This code comes out of " + (to == kMaster ? String ("the master") : s.tracks[(size_t) to].name) + ", so mute it there");
    if (perPattern() && song) { p.editTrack (t, [&] (PatternTrack& x, int) { x.*Song::laneMute (k) = here; }); if (k != Song::code || p.codeGoesTo (t) == t) say (who + (here ? " muted in pattern " : " back in pattern ") + String (p.patternIndex() + 1)); }
    else if (song && ! here) { p.editTrack (t, [&] (PatternTrack& x, int) { x.*Song::laneMute (k) = false; }); say (who + " back in pattern " + String (p.patternIndex() + 1)); } // the one thing that kept it quiet
    else { p.edit ([&] (Song& x) { x.tracks[ti].*Song::laneSwitch (k) = ! song; }); say (who + (song ? " muted in the whole song" : " back, except in patterns where it is muted")); }
}
// Everything ends up here: always in view at the right.
// The send tracks, to the right of the master: what the Send effect of any channel feeds. They have effects and a level, and no steps.
void PatternView::sends (juce::Graphics& g)
{
    int x = gridRight() + masterW; const auto& s = p.song(); for (int c = 0; c < kReturns; ++c) if (s.hasBack (c))
    {
        const auto& b = s.returns[(size_t) c]; Rectangle<int> all (x + 3, 0, sendW - 3, getHeight()); g.setColour (juce::Colours::black); g.fillRect (x, 0, 3, getHeight()); g.setColour (col::bg); g.fillRect (all); auto r = all.withHeight (headH - 1).withTop (headH - headRows); g.setColour (col::bar); g.fillRect (r); r.reduce (3, 2);
        auto chip = [&] (Rectangle<int> q, const String& w, int act, bool on, Colour k) { chipTo (g, q, w, on, k); hits.push_back ({ q, c, act }); }; auto row = r.removeFromTop (20); g.setFont (sans (13, true)); g.setColour (b.mute ? col::dim : juce::Colours::white); g.drawFittedText (s.backName (c), row, juce::Justification::centredLeft, 1, 0.7f); hits.push_back ({ row, c, sName });
        float v = b.level; if (sendDrag != c) p.shown (kReturnVolKey + c, v); row = r.removeFromTop (18); g.setFont (sans (12)); g.setColour (col::text.withAlpha (0.8f)); g.drawFittedText (Knob::clear (paramText (pVolume, v)), row, juce::Justification::centredLeft, 1, 0.7f); hits.push_back ({ row, c, sName }); row = r.removeFromTop (20); chip (row.removeFromRight (20), "M", sMute, b.mute, col::rec); chip (row, b.fx.empty() ? String ("fx") : "fx " + String (b.fx.size()), sFx, false, col::fx);
        auto f = all.withTop (headH + 8).withTrimmedBottom (20).reduced (8, 0); auto meter = f.removeFromLeft (14); const float lv = p.engine.backLevel[(size_t) c], db = juce::Decibels::gainToDecibels (lv, -60.0f); const int top = meter.getY() + (int) (juce::jlimit (0.0f, 1.0f, -db / 60.0f) * (float) meter.getHeight()); g.setColour (Colour (0xff0c0c0c)); g.fillRect (meter); g.setColour (lv >= 1 ? col::rec : col::audio); g.fillRect (meter.withTop (top));
        auto& at = sendFader[(size_t) c]; at = f.removeFromRight (24); const auto k = at.reduced (0, 8); g.setColour (Colour (0xff0c0c0c)); g.fillRect (k.getCentreX() - 2, k.getY(), 4, k.getHeight()); const int zero = k.getBottom() - (int) (0.8f * (float) k.getHeight()), y = k.getBottom() - (int) (v * (float) k.getHeight()); g.setColour (col::dim); g.fillRect (k.getX(), zero, k.getWidth(), 1); g.setColour (Colour (0xffd8dade)); g.fillRoundedRectangle ((float) k.getX(), (float) y - 6, (float) k.getWidth(), 12, 2); g.setColour (col::bg); g.fillRect (k.getX(), y, k.getWidth(), 1); hits.push_back ({ at.expanded (3, 6), c, sLevel }); x += sendW;
    }
    if (s.backs() < kReturns) { const Rectangle<int> b (x + 2, 0, getWidth() - x - 2, getHeight()); g.setColour (juce::Colours::black); g.fillRect (x, 0, 2, getHeight()); g.setColour (col::bar); g.fillRect (b); g.setColour (col::text); g.setFont (sans (13)); { juce::Graphics::ScopedSaveState ss (g); const auto at = b.withHeight (std::min (b.getHeight(), 210)); g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, (float) at.getCentreX(), (float) at.getCentreY())); g.drawText ("+ Send track", at.withSizeKeepingCentre (120, 18), juce::Justification::centred); } hits.push_back ({ b, 0, sAdd }); }
}
void PatternView::master (juce::Graphics& g)
{
    sends (g);
    const auto& m = p.song().master; Rectangle<int> all (gridRight() + 3, 0, masterW - 3, getHeight()); g.setColour (juce::Colours::black); g.fillRect (gridRight(), 0, 3, getHeight()); g.setColour (col::bg); g.fillRect (all); auto r = all.withHeight (headH - 1).withTop (headH - headRows); g.setColour (p.ui.master ? Colour (0xff545454) : col::bar); g.fillRect (r); r.reduce (3, 2);
    auto chip = [&] (Rectangle<int> b, const String& s, int act, bool on, Colour c) { chipTo (g, b, s, on, c); hits.push_back ({ b, kMaster, act }); };
    auto row = r.removeFromTop (20); chip (row.removeFromRight (22), "M", mMute, m.mute, col::rec); g.setFont (sans (14, true)); g.setColour (m.mute ? col::dim : juce::Colours::white); g.drawText ("Master", row.reduced (3, 0), juce::Justification::centredLeft); hits.push_back ({ row, kMaster, mName });
    row = r.removeFromTop (18); g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.8f)); g.drawText (Knob::clear (paramText (pVolume, m.level)), row.reduced (3, 0), juce::Justification::centredLeft); hits.push_back ({ row, kMaster, mName });
    row = r.removeFromTop (20); chip (row.removeFromLeft (row.getWidth() / 2), m.fx.empty() ? String ("fx") : "fx " + String (m.fx.size()), mFx, false, col::fx); bool lit = false, bad = false; for (int c : p.code.cells[kMaster]) { lit |= c == CodeBridge::playing; bad |= c == CodeBridge::broken || c == CodeBridge::waiting; } chip (row, "clips", mCode, lit || bad, bad ? col::rec : col::code);
    {
        auto q = all.withTop (headH + 2).withHeight (42).reduced (3, 0); const char* const n[] = { "Grid", "Clips", "Both" }; g.setFont (sans (12)); g.setColour (col::dim); g.drawText ("Space and Play stop", q.removeFromTop (17), juce::Justification::centredLeft);
        const int w = q.getWidth() / 3; q = q.withHeight (23); for (int k = 0; k < 3; ++k) chip (k < 2 ? q.removeFromLeft (w) : q, n[k], mSpaceGrid + k, k == Processor::stopMode(), col::play); const bool quiet = p.terminalOff || p.hushed; chip (all.withTop (headH + 44).withHeight (23).reduced (3, 0), p.terminalOff ? "Terminal off" : "Terminal on", mTerminal, ! quiet && p.code.state == CodeBridge::ready, col::code); chip (all.withTop (headH + 70).withHeight (23).reduced (3, 0), "Mixer", mMixer, false, col::play);
    }
    auto b = all.withTop (headH + 102).withTrimmedBottom (20).reduced (6, 0); fader = b.removeFromRight (24); hits.push_back ({ fader.expanded (3, 6), kMaster, mLevel }); auto scale = b.removeFromLeft (28); auto yFor = [&] (float db) { return b.getY() + (int) (juce::jlimit (0.0f, 1.0f, -db / 60.0f) * (float) b.getHeight()); };
    g.setFont (sans (11)); for (int db : { 0, -6, -12, -18, -24, -36, -48, -60 }) { g.setColour (col::dim); g.drawText (String (db), scale.withY (yFor ((float) db) - 7).withHeight (14).withTrimmedRight (4), juce::Justification::centredRight); g.setColour (col::line); g.fillRect (b.getX(), yFor ((float) db), b.getWidth(), 1); }
    for (int c = 0; c < 2; ++c) { const float v = p.engine.masterPeak[(size_t) c], db = juce::Decibels::gainToDecibels (v, -60.0f); const int x = b.getX() + 4 + c * (b.getWidth() / 2), w = b.getWidth() / 2 - 8, y = yFor (db); g.setColour (v >= 1 ? col::rec : db > -6 ? col::code : col::audio); g.fillRect (x, y, w, b.getBottom() - y); g.setColour (v >= 1 ? col::rec : col::text); g.drawText (v < 0.001f ? String ("-") : String (juce::Decibels::gainToDecibels (v), 1), x - 6, b.getBottom() + 2, w + 12, 14, juce::Justification::centred); }
    { float shownMaster = m.level; if (! faderDrag) p.shown (kMasterVolKey, shownMaster); const auto f = fader.reduced (0, 8); g.setColour (Colour (0xff0c0c0c)); g.fillRect (f.getCentreX() - 2, f.getY(), 4, f.getHeight()); const int zero = f.getBottom() - (int) (0.8f * (float) f.getHeight()), y = f.getBottom() - (int) (shownMaster * (float) f.getHeight()); g.setColour (col::dim); g.fillRect (f.getX(), zero, f.getWidth(), 1); g.setColour (col::inst); g.fillRect (f.getCentreX() - 2, y, 4, f.getBottom() - y); g.setColour (faderDrag ? juce::Colours::white : Colour (0xffd8d8d8)); g.fillRect (f.getX() + 1, y - 6, f.getWidth() - 2, 12); g.setColour (Colour (0xff202020)); g.fillRect (f.getX() + 3, y, f.getWidth() - 6, 1); }
}
static String clipLabel (const String& text, int k); static String clipLabel (const CodeCells& x, int k) { return x.part (k) != nullptr ? "Clip " + String (k + 1) + ":  " + x.name (k) : clipLabel (x.text[(size_t) k], k); }
static String clipLabel (const String& text, int k) { for (auto& l : juce::StringArray::fromLines (text)) if (const auto x = l.trim().trimCharactersAtStart ("/ "); x.isNotEmpty()) return "Clip " + String (k + 1) + ":  " + x.substring (0, 40); return "Clip " + String (k + 1) + ":  empty"; }
String PatternView::getTooltip()
{
    const auto at = getMouseXYRelative();
    if (int t = 0; at.y >= headH && zoneAt (at, t) == codeLane) { const auto* c = p.pattern().tracks[(size_t) t].codeAt ((int) std::floor (lineAt (at.y))); if (c == nullptr) return "Click to start a clip here"; return (c->clip < 0 ? String ("Stops the clip") : clipLabel (p.song().codeOf (t), c->clip)) + ".  Click again for the next clip, right-click for the list"; }
    for (auto& h : hits) if (h.r.contains (at)) switch (h.action)
    {
        case aMore: return "Add a note column, for chords (" + String (p.song().tracks[(size_t) h.track].cols) + " now)"; case aLess: return "Remove an empty note column, or the last one. Columns close by themselves when their last note goes. The light over a column says that it has notes here; dotted: only in other patterns"; case aMenu: return "Add, duplicate, move, group or delete this track"; case aAdd: return "Add a track";
        case gMenu: return "Group menu: tracks, effects, name and colour"; case gFold: return "Fold the group to one column, or open it"; case gLevel: return "Group level: drag left or right"; case mLevel: return "Master volume: drag up or down. Shift for fine steps, double-click for 0 dB"; case gMute: return "Mute the group"; case gSolo: return "Solo the group";
        case aShift: return "On: the audio in the twinlane shifts with the track's tempo. Off: it plays at the speed it was recorded at, whatever the track does. Right-click for more"; case aSendTo: return "What this twinlane does with audio past the end of the pattern: stay, wrap round, or go on to another block";
        case sAdd: return "Another send track: put a reverb or delay on it, and any channel can send to it with the Send effect"; case sName: case sFx: return "The effects of this send track. Channels feed it with the Send effect. Right-click to rename or remove it"; case sLevel: return "How loud this send track comes back. Right-click to automate"; case sMute: return "Mutes this send track";
        case mTerminal: return "Silences what the SuperCollider terminal plays, apart from the clips. It runs on unheard and comes back in its place"; case mSpaceGrid: return "Space and the Play button start and stop the grid, with the clips that follow it. Code from a terminal goes on"; case mSpaceCode: return "While the grid plays, Space and the Play button silence the code and the grid goes on. It keeps running unheard, so once more brings it back in its place"; case mSpaceBoth: return "Space and the Play button stop the grid and all code, the terminal's too. Once more brings all of it back, on the same bar";
        case aClock: return "This channel's tempo, as a multiple of the master"; case aFx: case mFx: return "Effects"; case aCode: case mCode: return "SuperCollider code on this channel"; case mMixer: return "A fader for every track, group and return, side by side  (Tab + M)"; case mName: return "The master channel: everything goes through it";
        case aArm: return "Where recording on this track goes. Notes: into the note lane. Twin: the track's own sound, as audio in the twinlane. Input: your audio input, into the twinlane"; case aSource: return "Arm records: In is your audio input, Self is this track's own notes"; case aMonitor: return "Hear your input through this track";
        case aTrig: return "Mutes this track's notes. Its audio and code play on"; case aAudio: return "Mutes the audio in this track's twinlane"; case aCodeOn: return "Mutes this track's code. It runs on unheard, so it comes back in time"; case aScope: return "Where a mute counts. In song: everywhere. In pattern: only in the pattern you are on, and it is kept with that pattern"; default: return {};
    }
    int t = 0; if (at.y >= headH && zoneAt (at, t) == codeLane) { const auto* c = p.pattern().tracks[(size_t) t].codeAt ((int) std::floor (lineAt (at.y))); const auto& x = p.song().codeOf (t); return c && c->clip < 0 ? String ("Stops this track's clip here") : c ? "Starts clip " + String (c->clip + 1) + " here: " + x.name (c->clip) + ". It plays until the next step" : String ("This column starts and stops the track's code clips, line by line. Click a step to choose, or type 1 to 4 to start a clip and 0 to stop. ") + "Click a filled one to pick it: drag it or use the up and down keys to move it, click again to change it, Delete or right-click to clear it. Shift-click repeats the last choice"; }
    return {};
}
void PatternView::sendMenu (int t)
{
    PopupMenu m, starts, ends; const auto& tr = p.song().tracks[(size_t) t]; auto put = [this, t] (int over, int to, bool end) { return [this, t, over, to, end] { p.edit ([=] (Song& s) { auto& x = s.tracks[(size_t) t]; x.overflow = over; x.sendTo = to; x.sendToEnd = end; }); }; };
    m.addSectionHeader ("Audio past the end of the pattern"); m.addItem ("Stay: cut it off", true, tr.overflow == ovStay, put (ovStay, tr.sendTo, tr.sendToEnd)); m.addItem ("Wrap: back to the start of this pattern", true, tr.overflow == ovWrap, put (ovWrap, tr.sendTo, tr.sendToEnd));
    const bool s = tr.overflow == ovSend; m.addItem ("Send to the next block in the song", true, s && tr.sendTo == 0, put (ovSend, 0, false));
    for (int k = 1; k <= (int) p.song().patterns.size(); ++k) { starts.addItem ("Pattern " + String (k), true, s && tr.sendTo == k && ! tr.sendToEnd, put (ovSend, k, false)); ends.addItem ("Pattern " + String (k), true, s && tr.sendTo == k && tr.sendToEnd, put (ovSend, k, true)); }
    m.addSubMenu ("Send to the start of", starts); m.addSubMenu ("Send to finish at the end of", ends); m.showMenuAsync (PopupMenu::Options());
}

static int fxAt (int sub) { return sub < 3 ? sub : sub + 1; } static int fxFrom (int ch) { return ch < 3 ? ch : std::max (3, ch - 1); } // the cursor's places in the command columns, and where they stand
void PatternView::triggers (juce::Graphics& g, int t, Lay l)
{
    const auto& pat = p.pattern(); const auto& pt = pat.tracks[(size_t) t]; const auto& tr = p.song().tracks[(size_t) t];
    const int first = std::max (0, (int) std::floor (lineAt (headH)) - 1), last = std::min (pat.lines - 1, (int) lineAt (getHeight()) + 1), x0 = l.x + 5, c1 = (int) cw;
    const float shown = p.song().plays (t, Song::notes, p.patternIndex()) ? 1.0f : 0.35f, a = shown; const bool drums = settings().getBoolValue ("drumNames", true); const auto& kits = p.song().instruments; auto named = [&] (const Cell& e) { if (drums && e.note >= 0 && e.inst >= 0 && e.inst < (int) kits.size() && kits[(size_t) e.inst]) if (const auto n = drumShort (*kits[(size_t) e.inst], e.note); n.isNotEmpty()) return n; return noteName (e.note); };
    auto dash = [&] (int x, int y, int chars) { g.setColour (Colour (0xff555555)); for (int i = 0; i < chars; ++i) g.fillRect (x + i * c1 + 2, y + rowH / 2, c1 - 4, 1); };
    for (int n = first; n <= last; ++n)
    {
        const int y = yOf (n), wideC = tr.stride(); const bool compact = tr.compact();
        for (int c = 0; c < tr.cols; ++c)
        {
            const bool echo = pt.source (n, c) != n; const auto& e = pt.played (n, c); const int x = x0 + c * wideC * c1; const float a = echo ? shown * 0.4f : shown; if (pt.loop[(size_t) c] > 0 && n > 0 && n % pt.loop[(size_t) c] == 0) { g.setColour (col::play.withAlpha (n == pt.loop[(size_t) c] ? 0.9f : 0.35f)); g.fillRect (x, y, (wideC - 1) * c1, 1); }
            if (compact) // the note and how loud; a star if anything else is set
            {
                if (e.note != kEmpty) text (g, named (e), x, y, col::note.withAlpha (a)); else dash (x, y, 3);
                if (e.vol >= 0) text (g, hex2 (e.vol), x + 4 * c1, y, col::vol.withAlpha (a)); else dash (x + 4 * c1, y, 2);
                if (e.delay > 0 || ! e.step.plain()) text (g, "*", x + 6 * c1, y, col::text.withAlpha (a));
                if (e.note >= 0) { g.setColour (col::blue.withAlpha (0.55f * a)); g.fillRect (x, y + rowH - 3, (int) ((float) (6 * c1) * (float) (e.vol < 0 ? 127 : e.vol) / 127.0f), 2); }
                continue;
            }
            if (e.note != kEmpty) text (g, named (e), x, y, col::note.withAlpha (a)); else dash (x, y, 3);
            if (e.inst >= 0) text (g, hex2 (e.inst), x + 4 * c1, y, col::inst.withAlpha (a)); else dash (x + 4 * c1, y, 2);
            if (e.vol >= 0) text (g, hex2 (e.vol), x + 7 * c1, y, col::vol.withAlpha (a)); else dash (x + 7 * c1, y, 2);
            if (e.delay > 0) text (g, hex2 (e.delay), x + 10 * c1, y, col::delay.withAlpha (a)); else dash (x + 10 * c1, y, 2);
            const auto& st = e.step; // chance, speed, and * for anything else set on this step
            if (st.speed > 0) text (g, "x" + String (st.speed, st.speed >= 10 ? 0 : 1), x + 13 * c1, y, col::number.withAlpha (a)); else if (st.prob < 1) text (g, String (juce::roundToInt (st.prob * 100)) + "%", x + 13 * c1, y, col::fx.withAlpha (a)); else if (st.shaped()) text (g, "*", x + 13 * c1, y, col::text.withAlpha (a));
            if (e.note >= 0) { g.setColour (col::blue.withAlpha (0.55f * a)); g.fillRect (x, y + rowH - 3, (int) ((float) ((stride - 1) * c1) * (float) (e.vol < 0 ? 127 : e.vol) / 127.0f), 2); }
        }
        const auto& f = pt.fx[(size_t) n]; const int x = x0 + tr.cols * wideC * c1;
        if (f.cmd) text (g, String::charToString ((juce::juce_wchar) f.cmd) + hex2 (f.val), x, y, col::fx.withAlpha (a)); else dash (x, y, 3);
        if (tr.twoFx || f.cmd2) { const int x2 = x + 4 * c1; if (f.cmd2) text (g, String::charToString ((juce::juce_wchar) f.cmd2) + hex2 (f.val2), x2, y, col::fx.withAlpha (a)); else dash (x2, y, 3); }
    }
    if (tr.cols > 1) // a light over each column: lit when it has notes here, dotted when only other patterns have some, dark when it is empty
    {
        ColumnCount here {}; countNotes (pat, t, here); const auto& all = p.hadNotes[(size_t) t]; for (int c = 0; c < tr.cols; ++c) { const Rectangle<int> b (x0 + c * tr.stride() * c1, headH, (tr.stride() - 1) * c1, 2); g.setColour (col::bg); g.fillRect (b.expanded (1, 0)); g.setColour (here[(size_t) c] > 0 ? col::code : all[(size_t) c] > 0 ? col::code.withAlpha (0.55f) : col::line); if (here[(size_t) c] == 0 && all[(size_t) c] > 0) for (int k = 0; k < b.getWidth(); k += 6) g.fillRect (b.withX (b.getX() + k).withWidth (3)); else g.fillRect (b); }
    }
    if (t == p.ui.track)
    {
        static const int full[] = { 0, 4, 5, 7, 8, 10, 11 }, few[] = { 0, 0, 0, 4, 5, 5, 5 }; const int* at = tr.compact() ? few : full; const int wideC = tr.stride();
        const int c = p.ui.sub / 7, s = p.ui.sub % 7;
        const int ch = c < tr.cols ? c * wideC + at[s] : tr.cols * wideC + fxAt (p.ui.sub - tr.cols * 7);
        Rectangle<int> r (x0 + ch * c1 - 1, yOf (p.ui.line), (c < tr.cols && at[s] == 0 ? 3 : 1) * c1 + 2, rowH);
        if (! p.ui.master) { g.setColour (p.engine.recording ? juce::Colours::white : col::dim); g.drawRect (r, 1); }
    }
}

bool PatternView::codeCursor() const { return codeTrack >= 0 && codeTrack == p.ui.track && p.song().has (codeTrack) && codeAt >= 0 && codeAt < p.pattern().lines; } // it may be on an empty step
bool PatternView::codePicked() const { return codeTrack >= 0 && codeTrack == p.ui.track && p.song().has (codeTrack) && codeAt < p.pattern().lines && p.pattern().tracks[(size_t) codeTrack].codeAt (codeAt) != nullptr; }
// Moves the picked step. It never lands on another one, so nothing is lost by moving.
bool PatternView::moveCode (int to, bool undoable)
{
    const auto& lane = p.pattern().tracks[(size_t) codeTrack]; const auto* c = lane.codeAt (codeAt); if (c == nullptr || to == codeAt || to < 0 || to >= p.pattern().lines || lane.codeAt (to) != nullptr) return false;
    const int from = codeAt, clip = c->clip; p.editTrack (codeTrack, [=] (PatternTrack& x, int) { x.clearCode (from); x.setCode (to, clip); }, undoable); codeAt = p.ui.line = to; repaint(); return true;
}
void PatternView::codeSteps (juce::Graphics& g, int t, Lay l)
{
    const auto& pat = p.pattern(); const auto& pt = pat.tracks[(size_t) t]; const auto& texts = p.song().codeOf (t).text; const Rectangle<int> r (l.x + l.trig + l.audio, yOf (0), l.code - 4, pat.lines * rowH); g.setColour (Colour (0xff101010)); g.fillRect (r);
    if (p.engine.playing) { g.setColour (col::now); g.fillRect (r.withY (yOf (std::floor (heads[(size_t) t]))).withHeight (rowH)); }
    const int first = std::max (0, (int) std::floor (lineAt (headH)) - 1), last = std::min (pat.lines - 1, (int) lineAt (getHeight()) + 1); const CodeStep* on = nullptr; for (auto& c : pt.code) if (c.line < first && (on == nullptr || c.line > on->line)) on = &c;
    for (int n = first; n <= last; ++n)
    {
        const auto cell = r.withY (yOf (n)).withHeight (rowH); const auto* c = pt.codeAt (n); if (c) on = c;
        if (on && on->clip >= 0 && ! c) { g.setColour (langColour (p.song().codeOf (t).lang[(size_t) on->clip]).brighter (0.2f).withAlpha (0.8f)); g.fillRect (cell.getX() + 5, cell.getY(), 3, rowH); } // it is still running here
        if (! c) { g.setColour (Colour (0xff555555)); g.fillRect (cell.getX() + 16, cell.getY() + rowH / 2, 16, 1); if (n == codeAt && codeCursor() && t == codeTrack) { g.setColour (juce::Colours::white.withAlpha (0.7f)); g.drawRect (cell.reduced (1, 0), 1); } continue; }
        const bool lost = c->clip >= 0 && ! texts[(size_t) c->clip].containsNonWhitespaceChars(), bad = lost || (c->clip >= 0 && (p.code.cells[(size_t) t][(size_t) c->clip] == CodeBridge::broken || ! p.allowed (texts[(size_t) c->clip])));
        g.setColour (c->clip < 0 ? col::raised : bad ? col::rec : langColour (p.song().codeOf (t).lang[(size_t) c->clip])); g.fillRect (cell.reduced (2, 1)); g.setColour (c->clip < 0 ? col::text : juce::Colours::white); /* in the colour of its kind: notes, sound or a language */ g.setFont (sans (13, true)); g.drawText (c->clip < 0 ? String ("stop") : "clip " + String (c->clip + 1), cell, juce::Justification::centred); if (t == codeTrack && n == codeAt && codePicked()) { g.setColour (juce::Colours::white); g.drawRect (cell.reduced (1, 0), 2); }
    }
}
// The clips of a channel that have something in them, by number. A click on an empty step takes the last one used; each click after that goes on to the next.
std::vector<int> PatternView::writtenClips (int t) const { std::vector<int> v; const auto& x = p.song().codeOf (t); for (int k : x.blocks()) if (! isFxRow (k) && x.text[(size_t) k].containsNonWhitespaceChars()) v.push_back (k); std::sort (v.begin(), v.end()); return v; }
void PatternView::nextClip (int t, int line)
{
    const auto v = writtenClips (t); const auto* c = p.pattern().tracks[(size_t) t].codeAt (line); if (v.empty() || (c != nullptr && v.size() == 1 && c->clip == v[0])) return codeStepMenu (t, line);
    int to = v[0]; if (c == nullptr) { if (std::find (v.begin(), v.end(), lastClip) != v.end()) to = lastClip; } else for (int k : v) if (k > c->clip) { to = k; break; }
    lastClip = to; p.editTrack (t, [&] (PatternTrack& x, int) { x.setCode (line, to); }); codeTrack = t; codeAt = line; repaint();
}
void PatternView::codeStepMenu (int t, int line)
{
    PopupMenu m; const auto& texts = p.song().codeOf (t).text; const auto* c = p.pattern().tracks[(size_t) t].codeAt (line); m.addSectionHeader (p.song().tracks[(size_t) t].name + ", step " + String (line)); auto put = [this, t, line] (int clip) { return [this, t, line, clip] { lastClip = clip; p.editTrack (t, [&] (PatternTrack& x, int) { x.setCode (line, clip); }); codeTrack = t; codeAt = line; if (auto* ed = getParentComponent()) ed->grabKeyboardFocus(); repaint(); }; };
    for (int k : p.song().codeOf (t).blocks()) if (! isFxRow (k)) m.addItem ("Start " + clipLabel (p.song().codeOf (t), k).replaceSection (0, 1, "c"), texts[(size_t) k].containsNonWhitespaceChars(), c && c->clip == k, put (k)); m.addItem ("Stop the clip", true, c && c->clip < 0, put (-1)); if (! p.song().codeOf (t).any()) { m.addSeparator(); m.addItem ("Write a clip for this track first...", [this, t] { if (onCode) onCode (t); }); }
    m.addSeparator(); m.addItem ("Clear this step", c != nullptr, false, [this, t, line] { p.editTrack (t, [&] (PatternTrack& x, int) { x.clearCode (line); }); repaint(); }); m.addItem ("Clear the clip lane in this pattern", ! p.pattern().tracks[(size_t) t].code.empty(), false, [this, t] { p.editTrack (t, [] (PatternTrack& x, int) { x.code.clear(); }); repaint(); }); m.addItem ("Edit this channel's clips", [this, t] { if (onCode) onCode (t); }); m.showMenuAsync (PopupMenu::Options());
}

void PatternView::audio (juce::Graphics& g, int t, Lay l)
{
    const auto& tr = p.song().tracks[(size_t) t]; const auto& pat = p.pattern();
    Rectangle<int> r (l.x + l.trig, yOf (0), l.audio - 4, pat.lines * rowH);
    g.setColour (Colour (0xff101010)); g.fillRect (r.getX(), std::max (r.getY(), headH), r.getWidth(), std::min (r.getBottom(), getHeight()) - std::max (r.getY(), headH));
    const int cx = r.getCentreX(), half = r.getWidth() / 2 - 3, y0 = std::max (headH, r.getY()), y1 = std::min (getHeight(), r.getBottom());
    // Draws a stretch of a clip: this pattern's lines from..to show line + shift of the clip.
    auto draw = [&] (const Clip& c, double shift, double from, double to, Colour colour, float body, float wave, bool edge)
    {
        const int a = std::max (headH, yOf (from)), b = std::min (getHeight(), yOf (to)); if (b <= a || ! c.sample) return;
        g.setColour (colour.withAlpha (body)); g.fillRect (r.getX() + 1, a, r.getWidth() - 2, b - a); g.setColour (colour.withAlpha (wave));
        for (int y = a; y < b; ++y)
        {
            const double ln = lineAt (y) + shift; const auto pk = c.sample->range (c.frameAt (ln), c.frameAt (ln + 1.0 / rowH));
            const int lo = (int) (juce::jlimit (-1.0f, 0.0f, pk.first * c.gain) * (float) half), hi = (int) (juce::jlimit (0.0f, 1.0f, pk.second * c.gain) * (float) half);
            g.fillRect (cx + lo, y, hi - lo + 1, 1);
        }
        if (edge && yOf (from) >= headH) g.fillRect (r.getX() + 1, a, r.getWidth() - 2, 1);
    };
    const float dimmed = p.song().plays (t, Song::twin, p.patternIndex()) ? 1.0f : 0.4f;
    // Audio arriving from elsewhere, in blue, so it is clear it is not placed here.
    for (auto& x : arrivals (p.song(), t, p.patternIndex())) draw (*x.clip, x.shift, x.from, x.to, col::inst, 0.12f * dimmed, 0.75f * dimmed, true);
    if (tr.overflow == ovSend && tr.sendTo == 0)
    {
        const auto& o = p.song().order; const int here = p.patternIndex(); int at = p.engine.songMode ? p.engine.seqPos.load() : (int) (std::find (o.begin(), o.end(), here) - o.begin());
        double back = 0; if (at < (int) o.size()) while (--at >= 0 && back < 4096) { const auto& q = *p.song().patterns[(size_t) o[(size_t) at]]; back += q.lines; for (auto& c : q.tracks[(size_t) t].clips) if (c.endLine() > back) draw (c, back, 0, std::min ((double) pat.lines, c.endLine() - back), col::inst, 0.12f * dimmed, 0.75f * dimmed, true); }
    }
    drawClips (g, t, l);
    g.setColour (col::dim); if (r.getBottom() > headH) g.fillRect (r.getX(), r.getBottom(), r.getWidth(), 1);
    // Take in progress
    for (auto& s : p.engine.takes)
        if (auto* k = s.load(); k != nullptr && k->state == Take::writing && k->track == t && k->pattern == p.patternIndex())
        {
            const int n = k->count.load (std::memory_order_acquire);
            g.setColour (col::rec);
            const int a = std::max (y0, yOf (k->startLine)), b = std::min (y1, yOf (k->startLine + n / k->samplesPerLine));
            for (int y = a; y < b; ++y)
            {
                const int f = (int) ((lineAt (y) - k->startLine) * k->samplesPerLine), len = std::min ((int) (k->samplesPerLine / rowH), n - f);
                if (f < 0 || len <= 0) continue;
                const float m = k->audio.getMagnitude (0, f, len); const int w = (int) (std::min (1.0f, m) * (float) half);
                g.fillRect (cx - w, y, 2 * w + 1, 1);
            }
        }
    if (p.engine.playing) { g.setColour (col::play); g.fillRect (r.getX(), yOf (twins[(size_t) t]), r.getWidth(), 1); }
}

void PatternView::curves (juce::Graphics& g, int t, int par, Rectangle<int> r, int act, int who)
{
    const auto& pat = p.pattern(); const auto& c = pat.tracks[(size_t) t].curves[par]; const auto key = p.keyInfo (t, par); r = r.withY (yOf (0)).withHeight (pat.lines * rowH);
    const int y0 = std::max (headH, r.getY()), y1 = std::min (getHeight(), r.getBottom());
    g.setColour (Colour (0xff121823)); g.fillRect (r.getX(), y0, r.getWidth(), y1 - y0);
    g.setColour (col::curve.withAlpha (0.18f)); g.fillRect (r.getX() + (int) (key.reset * (float) (r.getWidth() - 1)), y0, 1, y1 - y0);
    if (! c.empty())
    {
        juce::Path path; auto xOf = [&] (float v) { return (float) r.getX() + 2 + v * (float) (r.getWidth() - 4); };
        for (int y = y0; y <= y1; y += 2) { const float x = xOf (evalCurve (c, lineAt (y))); if (y == y0) path.startNewSubPath (x, (float) y); else path.lineTo (x, (float) y); }
        g.setColour (col::curve); g.strokePath (path, juce::PathStrokeType (2.0f));
        if (c.size() < 80) for (auto& q : c) { const int y = yOf (q.line); if (y >= y0 && y <= y1) g.fillEllipse (xOf (q.v) - 3, (float) y - 3, 6, 6); }
    }
    Rectangle<int> tag (r.getX(), headH + 1, r.getWidth(), 16);
    g.setColour (col::curve); g.fillRect (tag); g.setColour (col::bg); g.setFont (sans (12, true)); g.drawFittedText (key.name, tag.reduced (2, 0), juce::Justification::centred, 1, 0.6f);
    if (act == gAuto && p.engine.playing) { g.setColour (col::audio); g.fillRect (r.getX(), yOf (heads[(size_t) t]), r.getWidth(), 1); }
    hits.push_back ({ tag, who, act });
}

PatternView::Zone PatternView::zoneAt (juce::Point<int> q, int& track) const
{
    if (q.x < gutter || q.x >= gridRight()) return none;
    for (int t : p.song().layout)
    {
        const auto l = lay (t); if (l.folded) continue;
        if (q.x < l.x || q.x >= l.x + l.w) continue;
        track = t;
        return q.x < l.x + l.trig ? trigger : q.x < l.x + l.trig + l.audio ? audioLane : q.x < l.x + l.trig + l.audio + l.code ? codeLane : curveLane;
    }
    return none;
}
int PatternView::clipAt (int t, double line) const
{
    const auto& c = p.pattern().tracks[(size_t) t].clips;
    for (int i = (int) c.size(); --i >= 0;) if (line >= c[(size_t) i].startLine && line < c[(size_t) i].endLine()) return i;
    return -1;
}

void PatternView::press (const Hit& h, bool right)
{
    if (h.action == aGroup) { group (true); return; }
    if (h.action == aLess || h.action == aMore) return columns (h.track, h.action == aMore ? 1 : -1, right);
    if (h.action == aAdd) { p.addTrack ((int) p.song().layout.size()); showCursor(); return; }
    if (h.action == mLevel && right) { automationMenu (p.ui.track, kMasterVolKey); return; } if (h.action == mLevel && juce::ModifierKeys::currentModifiers.isAltDown()) { automationMenu (p.ui.track, kMasterVolKey); return; }
    if (h.action == mLevel) { if (p.linkLfo >= 0) { p.touch (p.ui.track, kMasterVolKey, true); p.touch (p.ui.track, kMasterVolKey, false); return; } faderDrag = true; groupFrom = p.song().master.level; p.touch (dragOn = p.ui.track, kMasterVolKey, true); repaint(); return; }
    if (h.action == mMixer) { if (onMixer) onMixer(); return; }
    if (h.action >= sName && h.action <= sAdd)
    {
        const int c = h.track; if (h.action == sAdd) { p.addSendTrack(); resized(); repaint(); return; } if (h.action == sLevel) { if (right || juce::ModifierKeys::currentModifiers.isAltDown()) { automationMenu (p.ui.track, kReturnVolKey + c); return; } sendDrag = c; groupFrom = p.song().returns[(size_t) c].level; p.touch (dragOn = p.ui.track, kReturnVolKey + c, true); if (p.linkLfo >= 0) { sendDrag = -1; } repaint(); return; }
        if (right) return p.sendTrackMenu (c, onSendFx); if (h.action == sMute) p.edit ([c] (Song& s) { s.returns[(size_t) c].mute = ! s.returns[(size_t) c].mute; }); else if (onSendFx) onSendFx (kPaths + c); repaint(); return;
    }
    if (h.action == mTerminal) { p.setTerminalOff (! p.terminalOff); repaint(); return; }
    if (h.action >= mSpaceGrid && h.action <= mSpaceBoth) { Processor::setStopMode (h.action - mSpaceGrid); repaint(); return; }
    if (h.action >= mName && h.action <= mCode)
    {
        p.selectMaster(); if (h.action == mMute) p.edit ([] (Song& s) { s.master.mute = ! s.master.mute; }); if (h.action == mFx && onFx) onFx(); if (h.action == mCode && onCode) onCode (kMaster); repaint(); return;
    }
    if (h.action >= gMenu)
    {
        const auto g = (size_t) h.track;
        auto open = [&] { for (int t : p.song().layout) if (p.song().tracks[(size_t) t].group == h.track) { p.selectTrack (t); break; } p.ui.groupOpen = true; if (onGroupFx) onGroupFx(); };
        if (h.action == gAuto) return groupCurveMenu (h.track);
        if (h.action == gMenu || right) return groupMenu (h.track);
        if (h.action >= gSlot) { slotDrag = h.action - gSlot; dragGroup = h.track; slotTo = -1; slotMoved = false; return; } // opens when let go, unless it is dragged
        if (h.action == gFx) return open(); if (h.action == gAdd) { open(); if (onGroupAdd) onGroupAdd(); return; }
        if (h.action >= gDot) { const auto k = (size_t) (h.action - gDot); p.edit ([&] (Song& s) { auto& c = s.groups[g].fx; if (k < c.size()) c[k].on = ! c[k].on; }); repaint(); return; }
        if (h.action == gLevel && right) { automationMenu (p.ui.track, kGroupVolKey + h.track); return; } if (h.action == gLevel) { groupDrag = h.track; groupFrom = p.song().groups[g].level; p.touch (dragOn = p.ui.track, kGroupVolKey + groupDrag, true); if (juce::ModifierKeys::currentModifiers.isAltDown()) { p.touch (dragOn, kGroupVolKey + groupDrag, false); automationMenu (p.ui.track, kGroupVolKey + std::exchange (groupDrag, -1)); } return; }
        p.edit ([&] (Song& s) { auto& x = s.groups[g]; if (h.action == gFold) x.folded = ! x.folded; else if (h.action == gMute) x.mute = ! x.mute; else x.solo = ! x.solo; });
        if (h.action == gFold) resized(); repaint(); return;
    }
    const int t = h.track; const auto ti = (size_t) t; auto& e = p.engine;
    auto flip = [&] (bool Track::* m) { p.edit ([&] (Song& s) { s.tracks[ti].*m = ! (s.tracks[ti].*m); }); };
    auto& v = p.ui.tracks; const bool in = std::find (v.begin(), v.end(), t) != v.end();
    if (mods.isCommandDown() && ! right) { if (v.empty() && t != p.ui.track) v.push_back (p.ui.track); if (in) std::erase (v, t); else v.push_back (t); if (! in) p.selectTrack (t); repaint(); return; }
    if (mods.isShiftDown() && ! right) { const auto& o = p.song().layout; const int a = p.song().posOf (p.ui.track), b = p.song().posOf (t); v.assign (o.begin() + std::min (a, b), o.begin() + std::max (a, b) + 1); repaint(); return; }
    if (! in || (! right && h.action == aName)) v.clear();
    p.selectTrack (t);
    switch (h.action)
    {
        case aMute: flip (&Track::mute); break;
        case aSolo: flip (&Track::solo); break;
        case aFx: if (onFx) onFx(); break;
        case aCode: if (onCode) onCode (t); break;
        case aArm: // notes, then this track's own sound, then the input, then the input and the notes in it
        {
            if (p.codeRecording (t)) { p.recordCode (t, -1); break; } const bool armed = e.armed[ti], own = p.song().tracks[ti].recordOwnOutput; if (armed && ! own) { if (p.song().tracks[ti].recordNotes) p.setArmed (t, false); else p.recordGuitar (t, true); break; }
            p.edit ([t, armed] (Song& s) { auto& x = s.tracks[(size_t) t]; x.recordOwnOutput = ! armed; x.recordNotes = false; }); p.setArmed (t, true); break;
        }
        case aMonitor: e.monitor[ti] = ! e.monitor[ti]; break;
        case aTrig: case aAudio: case aCodeOn: muteLane (t, h.action - aTrig); break; case aScope: settings().setValue ("mutePattern", ! perPattern()); break;
        case aSendTo: sendMenu (t); break; case aShift: if (right) timeMenu (t); else p.edit ([&] (Song& s) { auto& x = s.tracks[(size_t) t]; x.shiftTwin (! x.twinShifts()); }); break;
        case aClock: clockMenu (t); break;
        case aCurve: curveMenu (t); break;
        case aMenu: trackMenu (t); break;
        case aName: if (right) trackMenu (t); break;
        default: break;
    }
    repaint();
}

void PatternView::mouseDown (const juce::MouseEvent& e)
{
    if (auto* ed = getParentComponent()) ed->grabKeyboardFocus(); // so Space and note keys work straight after a click
    dragClip = -1; dragZone = none; held.clear(); shown.clear(); groupDrag = dragGroup = slotDrag = -1;
    for (auto& h : std::vector<Hit> (hits.rbegin(), hits.rend())) if (h.r.contains (e.getPosition())) { mods = e.mods; press (h, e.mods.isPopupMenu()); return; }
    if (e.x >= gutter && e.x < gridRight() && e.y >= headH) for (int i = 0; i < kGroups; ++i) if (p.song().groups[(size_t) i].used) if (const auto l = groupLay (i); l.curve > 0 && e.x >= l.x + l.trig && e.x < l.x + l.w - 6)
    { if (e.mods.isPopupMenu()) return groupCurveMenu (i); dragGroup = i; dragTrack = carrier (i); dragZone = curveLane; p.pushUndo(); lastDraw = -1; drawCurve (e); repaint(); return; }
    int t = 0; const auto z = zoneAt (e.getPosition(), t);
    if (z == none || e.y < headH) return;
    const double at = lineAt (e.y); const int line = juce::jlimit (0, p.pattern().lines - 1, (int) std::floor (at));
    if (! e.mods.isShiftDown()) anchorLine = -1; p.ui.tracks.clear();
    p.selectTrack (t);
    codeWas = z == codeLane && codePicked() && codeTrack == t && codeAt == line; codeTrack = codeAt = -1; codeMoved = false;
    if (z == codeLane)
    {
        p.ui.line = line; const bool have = p.pattern().tracks[(size_t) t].codeAt (line) != nullptr; if (e.mods.isPopupMenu()) { codeTrack = t; codeAt = line; codeStepMenu (t, line); } else if (e.mods.isShiftDown()) p.editTrack (t, [&] (PatternTrack& x, int) { x.setCode (line, lastClip); }); else if (! have) nextClip (t, line);
        if (! e.mods.isPopupMenu() && (have || e.mods.isShiftDown())) { codeTrack = t; codeAt = line; dragZone = codeLane; } repaint(); return;
    }
    twinFocus = z == audioLane; if (! twinFocus) clipsOn.clear();
    if (e.mods.isPopupMenu()) { if (z == trigger) triggerMenu (t); else if (z == audioLane) clipMenu (t, at); else curveMenu (t); return; }
    dragZone = z; dragTrack = t;
    if (z == trigger)
    {
        static const int at2[stride] = { 0, 0, 0, 0, 1, 2, 2, 3, 4, 4, 5, 6, 6, 0, 0, 0, 0, 0 };
        const int ch = std::max (0, (int) ((e.x - lay (t).x - 5) / cw)), cols = p.song().tracks[(size_t) t].cols, wideC = p.song().tracks[(size_t) t].stride(); static const int few[] = { 0, 0, 0, 0, 3, 4, 4, 4 };
        p.ui.sub = ch < cols * wideC ? (ch / wideC) * 7 + (wideC == stride ? at2[ch % stride] : few[ch % 8]) : cols * 7 + std::min (p.song().tracks[(size_t) t].fxSubs() - 1, fxFrom (ch - cols * wideC));
        if (e.mods.isShiftDown() && anchorLine < 0) { anchorLine = p.ui.line; anchorTrack = p.song().posOf (t); }
        p.ui.line = line;
        for (int back = 0, n = p.pattern().lines; back < n; ++back) // keys then play what this lane plays
            if (const int k = p.pattern().tracks[(size_t) t].cell ((line - back + n) % n, 0).inst; k >= 0) { p.selectInstrument (k); break; }
    }
    else if (z == audioLane)
    {
        p.ui.line = line; dragClip = clipDown (e, t, at) ? 0 : -1;
    }
    else { p.pushUndo(); lastDraw = -1; drawCurve (e); }
    repaint();
}
void PatternView::drawCurve (const juce::MouseEvent& e)
{
    const auto l = dragGroup >= 0 ? groupLay (dragGroup) : lay (dragTrack); const int par = dragGroup >= 0 ? p.ui.groupCurve[(size_t) dragGroup] : p.ui.curve[(size_t) dragTrack];
    const float v = juce::jlimit (0.0f, 1.0f, (float) (e.x - l.x - l.trig - l.audio - l.code - 2) / (float) (l.curve - 8));
    double at = juce::jlimit (0.0, (double) p.pattern().lines, lineAt (e.y));
    if (! e.mods.isShiftDown()) at = std::round (at * 2) / 2; // half-line steps; hold Shift for free drawing
    p.editTrack (dragTrack, [&] (PatternTrack& t, int)
    {
        auto& c = t.curves[par];
        if (lastDraw >= 0 && std::abs (at - lastDraw) > 1.0e-3)
        {
            const double a = std::min (at, lastDraw), b = std::max (at, lastDraw);
            std::erase_if (c, [&] (const Point& q) { return q.line > a + 1.0e-6 && q.line < b - 1.0e-6; });
        }
        writeCurve (c, at - 1.0e-6, at, v);
    }, false);
    lastDraw = at;
}
void PatternView::mouseDrag (const juce::MouseEvent& e)
{
    if (sendDrag >= 0) { p.setParam (dragOn, kReturnVolKey + sendDrag, juce::jlimit (0.0f, 1.0f, groupFrom - (float) e.getDistanceFromDragStartY() / ((float) std::max (40, sendFader[(size_t) sendDrag].getHeight() - 16) * (e.mods.isShiftDown() ? 5.0f : 1.0f)))); repaint(); return; }
    if (faderDrag) { const float v = juce::jlimit (0.0f, 1.0f, groupFrom - (float) e.getDistanceFromDragStartY() / ((float) std::max (40, fader.getHeight() - 16) * (e.mods.isShiftDown() ? 5.0f : 1.0f))); p.setParam (dragOn, kMasterVolKey, v); repaint(); return; }
    if (slotDrag >= 0) { if (e.getDistanceFromDragStart() > 5) slotMoved = true; if (slotMoved) { slotTo = fxRowAt (e.y, (int) p.song().groups[(size_t) dragGroup].fx.size()); repaint(); } return; }
    if (groupDrag >= 0) { const float v = juce::jlimit (0.0f, 1.0f, groupFrom + (float) e.getDistanceFromDragStartX() / (e.mods.isShiftDown() ? 600.0f : 120.0f)); p.setParam (dragOn, kGroupVolKey + groupDrag, v); return; }
    if (dragZone == codeLane) { if (! codePicked() || std::abs (e.getDistanceFromDragStartY()) < 5) return; const int to = juce::jlimit (0, p.pattern().lines - 1, (int) std::floor (lineAt (e.y))); if (to != codeAt && moveCode (to, ! codeMoved)) codeMoved = true; return; }
    if (dragZone == trigger && e.getDistanceFromDragStart() > 5)
    {
        int t = dragTrack; zoneAt ({ e.x, headH + 1 }, t);
        if (anchorLine < 0) { anchorLine = juce::jlimit (0, p.pattern().lines - 1, (int) std::floor (lineAt (e.getMouseDownY()))); anchorTrack = p.song().posOf (dragTrack); }
        const int want = juce::jlimit (0, p.pattern().lines - 1, (int) std::floor (lineAt (e.y)));
        p.ui.line = want;
        p.ui.track = t; repaint();
    }
    else if (dragZone == audioLane && dragClip >= 0)
    {
        clipDrag (e); repaint();
    }
    else if (dragZone == curveLane) drawCurve (e);
}
void PatternView::mouseUp (const juce::MouseEvent&)
{
    if (const int c = std::exchange (sendDrag, -1); c >= 0) { p.touch (dragOn, kReturnVolKey + c, false); repaint(); return; }
    if (std::exchange (faderDrag, false)) { p.touch (dragOn, kMasterVolKey, false); repaint(); return; }
    if (dragZone == codeLane) { dragZone = none; if (codeWas && ! codeMoved && codePicked()) nextClip (codeTrack, codeAt); return; }
    if (slotDrag >= 0)
    {
        const int from = std::exchange (slotDrag, -1), to = std::exchange (slotTo, -1), g = dragGroup; const auto& fx = p.song().groups[(size_t) g].fx; if (from >= (int) fx.size()) return;
        if (! slotMoved) { for (int t : p.song().layout) if (p.song().tracks[(size_t) t].group == g) { p.selectTrack (t); break; } p.ui.groupOpen = true; if (onGroupFx) onGroupFx(); }
        else if (to >= 0 && to != from && to != from + 1) p.edit ([&] (Song& s) { auto& v = s.groups[(size_t) g].fx; const auto x = v[(size_t) from]; v.erase (v.begin() + from); v.insert (v.begin() + (to > from ? to - 1 : to), x); });
        repaint(); return;
    }
    if (dragZone == audioLane && std::exchange (dragClip, -1) >= 0) clipUp();
    dragZone = none;
}
void PatternView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (fader.expanded (3, 6).contains (e.getPosition())) { p.edit ([] (Song& s) { s.master.level = 0.8f; }); return; }
    for (auto& h : hits) if (h.action == aName && h.r.contains (e.getPosition()))
        return ask ("Track name", {}, p.song().tracks[(size_t) h.track].name, [this, t = h.track] (String s) { p.edit ([&] (Song& g) { g.tracks[(size_t) t].name = s; }); });
}
void PatternView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaX) > std::abs (w.deltaY) || e.mods.isShiftDown())
    {
        const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY;
        scrollX = juce::jlimit (0, std::max (0, totalWidth() - getWidth()), scrollX - (int) (d * 300)); resized();
    }
    else
    {
        wheelAcc -= w.deltaY * 8; const int d = (int) wheelAcc; wheelAcc -= (float) d;
        p.ui.line = juce::jlimit (0, p.pattern().lines - 1, p.ui.line + d);
    }
    repaint();
}

void PatternView::clockMenu (int t)
{
    PopupMenu m, slow, fast; const auto& tr = p.song().tracks[(size_t) t];
    m.addSectionHeader ("Clock for " + tr.name);
    auto ratio = [&] (PopupMenu& to, int n, int d) { to.addItem (String (n) + ":" + String (d) + "   " + String (p.song().bpm * n / d, 1) + " BPM", true, ! tr.ownBpm && tr.num == n && tr.den == d, [this, t, n, d] { p.edit ([&] (Song& s) { auto& x = s.tracks[(size_t) t]; x.ownBpm = false; x.num = n; x.den = d; }); }); };
    ratio (m, 1, 1); ratio (m, 1, 2); ratio (m, 2, 1);
    for (auto [n, d] : std::initializer_list<std::pair<int, int>> { { 1, 4 }, { 1, 3 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 7, 8 } }) ratio (slow, n, d);
    for (auto [n, d] : std::initializer_list<std::pair<int, int>> { { 9, 8 }, { 7, 6 }, { 6, 5 }, { 5, 4 }, { 4, 3 }, { 3, 2 }, { 7, 4 }, { 3, 1 }, { 4, 1 } }) ratio (fast, n, d);
    m.addSubMenu ("Slower ratios", slow); m.addSubMenu ("Faster ratios", fast);
    m.addItem ("Other ratio...", [this, t] { const auto& x = p.song().tracks[(size_t) t]; ask ("Tempo ratio to the master", "For example 7:5", String (x.num) + ":" + String (x.den), [this, t] (String s)
        { const int n = s.upToFirstOccurrenceOf (":", false, false).getIntValue(), d = s.fromFirstOccurrenceOf (":", false, false).getIntValue();
          if (n > 0 && d > 0) p.edit ([&] (Song& g) { auto& y = g.tracks[(size_t) t]; y.ownBpm = false; y.num = std::min (64, n); y.den = std::min (64, d); }); }); });
    m.addSeparator();
    m.addItem ("Own BPM...", true, tr.ownBpm, [this, t] { const auto& x = p.song().tracks[(size_t) t]; ask ("Own BPM", "This lane ignores the master tempo.", String (x.ownBpm ? x.bpm : p.song().bpm * x.ratio (p.song().bpm), 2), [this, t] (String s)
        { if (const double b = s.getDoubleValue(); b >= 5 && b <= 999) p.edit ([&] (Song& g) { auto& y = g.tracks[(size_t) t]; y.ownBpm = true; y.bpm = b; }); }); });
    m.addItem ("Sync: restart with the master pattern", true, tr.sync, [this, t] { p.edit ([&] (Song& s) { s.tracks[(size_t) t].sync = ! s.tracks[(size_t) t].sync; }); });
    m.addSeparator();
    m.addItem ("Automate tempo", [this, t] { p.ui.curve[(size_t) t] = pTempo; resized(); repaint(); });
    m.showMenuAsync (PopupMenu::Options());
}

void PatternView::automationMenu (int t, int par)
{
    PopupMenu m; const auto& c = p.pattern().tracks[(size_t) t].curves[par];
    m.addSectionHeader ((isBusKey (par) ? String() : p.song().tracks[(size_t) t].name + ": ") + p.keyInfo (t, par).name);
    { // knobs of effects and sounds that all channels share can be automated from any of them
        const bool shared = par >= kParams; auto of = [shared, t, par] (int k) { return shared || k == t ? par : -1; }; int here = 0, all = 0; for (int q = 0; q < (int) p.song().patterns.size(); ++q) for (int k : p.song().layout) if (of (k) >= 0) { const auto& v = p.song().patterns[(size_t) q]->tracks[(size_t) k].curves[par]; if (! v.empty()) { ++all; here += q == p.patternIndex(); } }
        auto wipe = [this, t, par] (bool every) { p.deleteAutomation (t, par, every); repaint(); };
        m.addItem ("Delete automation in this pattern", here > 0, false, [wipe] { wipe (false); }); m.addItem ("Delete automation in every pattern", all > here, false, [wipe] { wipe (true); }); m.addSeparator();
    }
    m.addItem ("Automate: show lane", [this, t, par]
    {
        p.ui.curve[(size_t) t] = par;
        if (p.pattern().tracks[(size_t) t].curves[par].empty()) p.editTrack (t, [&] (PatternTrack& x, int) { x.curves[par] = { { 0, p.getParam (t, par) } }; });
        resized(); repaint();
    });
    m.addItem (p.engine.recording ? "Live recording is on: play and move the knob" : "Turn on live recording", ! p.engine.recording, false, [this, t, par] { p.ui.curve[(size_t) t] = par; p.setRecording (true); resized(); });
    m.addSeparator();
    if (par != pTempo)
    {
        PopupMenu l; const auto& all = p.song().lfos; for (int k = 0; k < (int) all.size(); ++k) { bool has = false; for (auto& x : all[(size_t) k].to) has |= x.key == par && (par >= kParams || x.track == t); l.addItem (all[(size_t) k].name + "  " + all[(size_t) k].shape.name, true, has, [this, k, t, par, has] { if (has) p.edit ([=] (Song& s) { std::erase_if (s.lfos[(size_t) k].to, [=] (auto& x) { return x.key == par && (par >= kParams || x.track == t); }); }); else p.addLfoTarget (k, t, par); p.lfoSel = k; if (onLfo) onLfo(); }); }
        if (! all.empty()) l.addSeparator(); l.addItem ("New LFO", all.size() < (size_t) kLfos, false, [this, t, par] { p.addLfoTarget (p.newLfo(), t, par); if (onLfo) onLfo(); }); m.addSubMenu ("LFO", l); m.addSeparator();
    }
    const bool shared = par >= kParams; const CcMap* has = nullptr; for (auto& x : p.song().ccMap) if (x.param == par && (shared || x.track == t || x.track == -1)) has = &x; const String now = has ? "  (" + has->name() + ")" : String(); // shared: it is the same whichever track is selected
    m.addItem ((shared ? "MIDI learn: turn a knob, fader or wheel" : "MIDI learn for this track") + now, [this, t, par] { p.learnTrack = t; p.learnParam = par; }); if (! shared) m.addItem ("MIDI learn for the selected track", [this, par] { p.learnTrack = -1; p.learnParam = par; });
    if (has) { PopupMenu q; mappingMenu (p, *has, q); m.addSubMenu ("How the controller is read", q); m.addItem ("Forget MIDI control", [this, t, par, shared] { p.edit ([&] (Song& s) { std::erase_if (s.ccMap, [&] (auto& x) { return x.param == par && (shared || x.track == t || x.track == -1); }); }); }); } m.addItem ("MIDI mappings...", [this] { openWindow (p, mappingWindow); });
    m.showMenuAsync (PopupMenu::Options());
}
void PatternView::curveMenu (int t)
{
    PopupMenu m; m.addSectionHeader ("Automation lane");
    auto item = [&] (PopupMenu& to, int key, const String& name) { to.addItem (name + String (p.pattern().tracks[(size_t) t].curves[key].empty() ? "" : "  *"), true, p.ui.curve[(size_t) t] == key, [this, t, key] { p.ui.curve[(size_t) t] = key; resized(); repaint(); }); };
    for (int i = 0; i < kParams; ++i) item (m, i, paramName (i));
    item (m, kMasterVolKey, "Master volume");
    { PopupMenu ls; for (int n = 0; n < (int) p.song().lfos.size(); ++n) { PopupMenu q; item (q, lfoKey (n, lfoOn), "On or off"); item (q, lfoKey (n, lfoSpeed), "Speed"); item (q, lfoKey (n, lfoAmount), "Amount"); ls.addSubMenu ("LFO " + String (n + 1) + "  " + p.song().lfos[(size_t) n].name, q); } m.addSubMenu ("LFOs", ls, ls.getNumItems() > 0); }
    for (int c = 0; c < kPaths + kReturns; ++c)
        for (auto& x : p.song().chain (t, c))
        {
            PopupMenu sub; const auto& sp = fxSpec (x.type);
            if (x.type == fxEq10) { for (int b = 0; b < kEqBands; ++b) { PopupMenu band; for (int k : { eqGain + b, eqFreq + b, eqWidth + b }) item (band, fxKey (x.id, k), String (sp.knobs[(size_t) k].name).fromFirstOccurrenceOf (String (b + 1) + " ", false, false)); sub.addSubMenu ("Band " + String (b + 1), band); } item (sub, fxKey (x.id, eqOut), "Output"); }
            else if (x.plugin) for (size_t k = 0; k < x.plugin->knobs.size(); ++k) item (sub, fxKey (x.id, plugSlot ((int) k)), x.plugin->knobs[k].name);
        else for (size_t k = 0; k < sp.knobs.size(); ++k) item (sub, fxKey (x.id, (int) k), sp.knobs[k].name);
            item (sub, fxKey (x.id, kMix), sp.mixName); m.addSubMenu (chainName (c) + ": " + (x.plugin ? x.plugin->name : String (sp.name)), sub);
        }
    if (const auto& is = p.song().instruments; p.ui.inst < (int) is.size() && is[(size_t) p.ui.inst] && is[(size_t) p.ui.inst]->plugin) { PopupMenu sub; const auto& ks = is[(size_t) p.ui.inst]->plugin->knobs; for (size_t k = 0; k < ks.size(); ++k) item (sub, synKey (p.ui.inst, (int) k / 6, (int) k % 6), ks[k].name); m.addSubMenu (is[(size_t) p.ui.inst]->name, sub); }
    if (const auto& is = p.song().instruments; p.ui.inst < (int) is.size() && is[(size_t) p.ui.inst] && is[(size_t) p.ui.inst]->lib) { PopupMenu sub; const auto& ps = synthLibrary()[(size_t) is[(size_t) p.ui.inst]->lib->index].params; for (size_t k = 0; k < ps.size(); ++k) item (sub, synKey (p.ui.inst, (int) k / 6, (int) k % 6), ps[k].label); m.addSubMenu (is[(size_t) p.ui.inst]->name, sub); }
    if (const auto& is = p.song().instruments; p.ui.inst < (int) is.size() && is[(size_t) p.ui.inst] && is[(size_t) p.ui.inst]->synth)
        for (auto& x : is[(size_t) p.ui.inst]->synth->modules)
        {
            PopupMenu sub; const auto& sp = modSpec (x.type); for (size_t k = 0; k < sp.knobs.size(); ++k) item (sub, synKey (p.ui.inst, x.id, (int) k), sp.knobs[k].name);
            m.addSubMenu (is[(size_t) p.ui.inst]->name + ": " + sp.name, sub);
        }
    m.addSeparator();
    const int par = p.ui.curve[(size_t) t];
    m.addItem ("Clear this curve", [this, t, par] { p.editTrack (t, [&] (PatternTrack& x, int) { x.curves.erase (par); }); });
    m.addItem ("Make steps", [this, t, par] { p.editTrack (t, [&] (PatternTrack& x, int lines) // hold each beat's value, then jump
        { auto& c = x.curves[par]; if (c.empty()) return; Curve o; const int b = p.song().lpb; for (int l = 0; l < lines; l += b) { const float v = evalCurve (c, l); o.push_back ({ (double) l, v }); o.push_back ({ l + b - 0.001, v }); } c = o; }); });
    m.addItem ("Hide lane", [this, t] { p.ui.curve[(size_t) t] = -1; resized(); repaint(); });
    m.showMenuAsync (PopupMenu::Options());
}

void PatternView::triggerMenu (int t)
{
    PopupMenu m, cols; m.addSectionHeader (p.song().tracks[(size_t) t].name + ": triggers");
    m.addItem ("Type pattern as text...", [this, t] { typePattern (t); });
    m.addItem ("Render this pattern...", [this, t] { p.selectTrack (t); carry::renderMenu (p, *this); });
    m.addItem ("Bounce triggers to the twinlane", [this, t] { p.bounce (t); });
    const auto& is = p.song().instruments; const bool sl = p.ui.inst < (int) is.size() && is[(size_t) p.ui.inst] && ! is[(size_t) p.ui.inst]->slices.empty();
    m.addItem ("Lay the current instrument's slices across the pattern", sl, false, [this, t]
    {
        const auto n = (int) p.song().instruments[(size_t) p.ui.inst]->slices.size();
        p.editTrack (t, [&] (PatternTrack& x, int lines) { for (int l = 0; l < lines; ++l) x.cell (l, 0) = {}; for (int i = 0; i < n; ++i) { const double at = (double) i * lines / n; x.cell ((int) at, 0) = { kSliceBase + i, p.ui.inst, -1, (int) ((at - std::floor (at)) * 256) }; } });
    });
    for (int c = 1; c <= kCols; ++c) cols.addItem (String (c), true, p.song().tracks[(size_t) t].cols == c, [this, t, c] { p.edit ([&] (Song& s) { s.tracks[(size_t) t].cols = c; }); p.ui.sub = 0; resized(); });
    cols.addSeparator(); cols.addItem ("Only as many as are used", [this, t] { columns (t, -1, true); });
    cols.addItem ("Second command column", true, p.song().tracks[(size_t) t].twoFx, [this, t] { p.edit ([&] (Song& s) { auto& w = s.tracks[(size_t) t].twoFx; w = ! w; }); p.ui.sub = 0; resized(); });
    cols.addItem ("Show every setting in each column", p.song().tracks[(size_t) t].cols > 1, p.song().tracks[(size_t) t].wide, [this, t] { p.edit ([&] (Song& s) { auto& w = s.tracks[(size_t) t].wide; w = ! w; }); p.ui.sub = 0; resized(); });
    m.addSubMenu ("Note columns", cols); m.addItem ("Piano roll", [this, t] { p.selectTrack (t); openWindow (p, rollWindow); });
    {
        const auto& pt = p.pattern().tracks[(size_t) t]; const int c = juce::jlimit (0, p.song().tracks[(size_t) t].cols - 1, p.ui.sub / 7), now = pt.loop[(size_t) c], line = p.ui.line, all = p.pattern().lines; PopupMenu round; auto set = [this, t] (int from, int to, int n) { return [this, t, from, to, n] { p.editTrack (t, [&] (PatternTrack& x, int) { for (int k = from; k < to; ++k) x.loop[(size_t) k] = n; }); }; };
        round.addSectionHeader ("Column " + String (c + 1) + (now > 0 ? " goes round every " + String (now) + " steps" : " goes with the pattern")); round.addItem ("With the pattern", now > 0, now == 0, set (c, c + 1, 0)); if (line > 0) round.addItem ("Down to the cursor: " + String (line) + " steps", set (c, c + 1, line)); for (int n : { 3, 5, 6, 7, 9, 10, 11, 12, 13, 14, 15, 16, 18, 20, 21, 24, 28 }) if (n < all) round.addItem (String (n) + " steps", true, now == n, set (c, c + 1, n)); round.addSeparator(); if (now > 0) round.addItem ("The same for every column here", set (0, kCols, now)); if (pt.loops()) round.addItem ("All columns with the pattern again", set (0, kCols, 0)); m.addSubMenu ("Loop this column by itself", round);
        const bool on = settings().getBoolValue ("drumNames", true); m.addItem ("Drums by name", true, on, [this, on] { settings().setValue ("drumNames", ! on); repaint(); });
    }
    m.addSeparator();
    m.addItem ("Copy block", anchorLine >= 0, false, [this] { copySelection(); }); m.addItem ("Paste", ! clipCells.empty(), false, [this] { paste(); });
    m.addItem ("Clear triggers", [this, t] { p.editTrack (t, [] (PatternTrack& x, int) { std::fill (x.cells.begin(), x.cells.end(), Cell()); std::fill (x.fx.begin(), x.fx.end(), Fx()); }); });
    m.showMenuAsync (PopupMenu::Options());
}

// The text way in: x hit, X accent, o ghost, r roll, . or - rest, 0-9 slice. Repeats to fill the pattern.
void PatternView::typePattern (int t)
{
    String now; const auto& pt = p.pattern().tracks[(size_t) t];
    for (int l = 0; l < std::min (32, p.pattern().lines); ++l)
    {
        const auto& c = pt.cell (l, 0);
        now << (c.note < 0 ? "." : pt.fx[(size_t) l].get ('R') > 0 ? "r" : c.vol >= 0 && c.vol < 60 ? "o" : c.vol > 110 ? "X" : "x");
    }
    ask ("Type a pattern", "x hit   X accent   o ghost   r roll   0-9 slice   . rest\nOne character per line. It repeats to fill the pattern and plays the current instrument.", now, [this, t] (String s)
    {
        s = s.removeCharacters (" |"); if (s.isEmpty()) return;
        p.editTrack (t, [&] (PatternTrack& x, int lines)
        {
            const auto& is = p.song().instruments; const int root = p.ui.inst < (int) is.size() && is[(size_t) p.ui.inst] ? is[(size_t) p.ui.inst]->root : 60;
            for (int l = 0; l < lines; ++l)
            {
                const auto ch = s[l % s.length()]; auto& c = x.cell (l, 0); c = {}; x.fx[(size_t) l] = {};
                if (ch == 'x') c = { root, p.ui.inst, 100, 0 }; else if (ch == 'X') c = { root, p.ui.inst, 127, 0 }; else if (ch == 'o') c = { root, p.ui.inst, 45, 0 };
                else if (ch == 'r') { c = { root, p.ui.inst, 90, 0 }; x.fx[(size_t) l] = { 'R', 4 }; }
                else if (ch >= '0' && ch <= '9') c = { kSliceBase + (int) (ch - '0'), p.ui.inst, 100, 0 };
            }
        });
    });
}

void PatternView::filesDropped (const juce::StringArray& fs, int x, int y)
{
    int t = p.ui.track; const auto z = zoneAt ({ x, y }, t); double at = juce::jlimit (0.0, p.pattern().lines - 1.0, std::floor (lineAt (y)));
    { juce::StringArray m; for (auto& f : fs) if (isMidiFile (f)) m.add (f); if (! m.isEmpty()) return dropMidi (p, m, t); }
    for (auto& f : fs)
        if (isFont (f)) { if (p.openFont) p.openFont (juce::File (f), -1); }
        else if (auto s = loadAudioFile (juce::File (f)))
        {
            if (z != audioLane) { p.addInstrument (makeInstrument (s)); continue; }
            Clip c; c.sample = s; c.length = s->length(); c.startLine = c.origin = at;
            c.samplesPerLine = samplesPerLine (p.song(), s->rate) / p.song().tracks[(size_t) t].twinRatio (p.song().bpm);
            p.editTrack (t, [&] (PatternTrack& k, int) { k.overlay (c); }); at = std::ceil (c.endLine());
        }
}

Rectangle<int> PatternView::selection() const
{
    if (anchorLine < 0) return { here(), p.ui.line, 1, 1 };
    const int a = std::min (anchorLine, p.ui.line), b = std::max (anchorLine, p.ui.line), last = (int) p.song().layout.size() - 1, c = std::min ({ anchorTrack, here(), last }), d = std::min (last, std::max (anchorTrack, here()));
    return { c, a, d - c + 1, b - a + 1 };
}
void PatternView::copySelection()
{
    const auto s = selection(); clipCells.clear(); clipFx.clear();
    for (int t = s.getX(); t < s.getRight(); ++t)
    {
        const auto& pt = p.pattern().tracks[(size_t) p.song().layout[(size_t) t]];
        clipCells.emplace_back (pt.cells.begin() + s.getY() * kCols, pt.cells.begin() + s.getBottom() * kCols); clipFx.emplace_back (pt.fx.begin() + s.getY(), pt.fx.begin() + s.getBottom());
    }
}
void PatternView::paste()
{
    p.editPattern ([&] (Pattern& q)
    {
        for (size_t t = 0; t < clipCells.size() && (int) t + here() < (int) p.song().layout.size(); ++t)
            for (int l = 0; l < (int) clipFx[t].size() && l + p.ui.line < q.lines; ++l)
            {
                auto& pt = q.tracks[(size_t) p.song().layout[t + (size_t) here()]]; pt.fx[(size_t) (l + p.ui.line)] = clipFx[t][(size_t) l];
                for (int c = 0; c < kCols; ++c) pt.cell (l + p.ui.line, c) = clipCells[t][(size_t) (l * kCols + c)];
            }
    });
}
void PatternView::clearSelection()
{
    const auto s = selection();
    p.editPattern ([&] (Pattern& q) { for (int t = s.getX(); t < s.getRight(); ++t) for (int l = s.getY(); l < s.getBottom(); ++l) { q.tracks[(size_t) p.song().layout[(size_t) t]].fx[(size_t) l] = {}; for (int c = 0; c < kCols; ++c) q.tracks[(size_t) p.song().layout[(size_t) t]].cell (l, c) = {}; } });
}

void PatternView::typeChar (juce::juce_wchar ch)
{
    const int cols = p.song().tracks[(size_t) p.ui.track].cols, c = p.ui.sub / 7, s = p.ui.sub % 7, line = p.ui.line;
    const int hex = juce::CharacterFunctions::getHexDigitValue (ch);
    auto digit = [&] (int v, bool high) { v = std::max (0, v); return high ? (hex << 4) | (v & 15) : (v & 0xf0) | hex; };
    if (c >= cols)
    {
        const int f = p.ui.sub - cols * 7; const auto up = juce::CharacterFunctions::toUpperCase (ch);
        if (f % 3 == 0 ? ! String (kFxLetters).containsChar (up) : hex < 0) return;
        p.editTrack (p.ui.track, [&] (PatternTrack& t, int) { auto& x = t.fx[(size_t) line]; auto& cmd = f < 3 ? x.cmd : x.cmd2; auto& val = f < 3 ? x.val : x.val2; if (f % 3 == 0) cmd = (char) up; else { val = digit (val, f % 3 == 1); if (! cmd) cmd = 'R'; } });
        if (f % 3 == 0) { ++p.ui.sub; return; }
    }
    else
    {
        if (s == 0 || hex < 0) return;
        p.editTrack (p.ui.track, [&] (PatternTrack& t, int)
        {
            auto& e = t.cell (line, c);
            if (s <= 2) e.inst = std::min (kMaxInst - 1, digit (e.inst, s == 1)); else if (s <= 4) e.vol = std::min (127, digit (e.vol, s == 3)); else e.delay = digit (e.delay, s == 5);
        });
    }
    p.ui.line = (line + p.ui.step) % p.pattern().lines;
}

bool PatternView::key (const juce::KeyPress& k)
{
    using K = juce::KeyPress; const auto mods = k.getModifiers(); const int raw = k.getKeyCode(), code = raw >= 97 && raw <= 122 ? raw - 32 : raw, lines = p.pattern().lines;
    const int cols = p.song().tracks[(size_t) p.ui.track].cols, subs = cols * 7 + p.song().tracks[(size_t) p.ui.track].fxSubs();
    auto move = [&] (int d) { if (mods.isShiftDown()) { if (anchorLine < 0) { anchorLine = p.ui.line; anchorTrack = here(); } p.ui.line = juce::jlimit (0, lines - 1, p.ui.line + d); } else { anchorLine = -1; p.ui.line = std::abs (d) == 1 ? (p.ui.line + d + lines) % lines : juce::jlimit (0, lines - 1, p.ui.line + d); } repaint(); return true; };
    auto track = [&] (int d) { const auto& o = p.song().layout; int k = here(); for (size_t i = 0; i < o.size(); ++i) { k = (k + d + (int) o.size()) % (int) o.size(); if (! lay (o[(size_t) k]).folded) break; } p.selectTrack (o[(size_t) k]); p.ui.sub = std::min (p.ui.sub, p.song().tracks[(size_t) p.ui.track].cols * 7 + p.song().tracks[(size_t) p.ui.track].fxSubs() - 1); showCursor(); return true; };
    if (codeCursor() && ! mods.isAnyModifierKeyDown()) // typing in the code column: 1 to 9 start an instrument block, 0 stops it
    {
        const int d = code >= '0' && code <= '9' ? code - '0' : code >= K::numberPad0 && code <= K::numberPad9 ? code - K::numberPad0 : -1; auto go = [&] (int by) { codeAt = (codeAt + by + lines) % lines; p.ui.line = codeAt; repaint(); };
        if (d >= 0) { p.editTrack (codeTrack, [&] (PatternTrack& x, int) { x.setCode (codeAt, d - 1); }); if (d > 0) lastClip = d - 1; go (p.ui.step); return true; }
        if (! codePicked()) { if (code == K::downKey || code == K::upKey) { go (code == K::downKey ? 1 : -1); return true; } if (code == K::deleteKey || code == K::backspaceKey) { go (p.ui.step); return true; } if (code == K::returnKey) { codeStepMenu (codeTrack, codeAt); return true; } if (code != K::escapeKey) codeTrack = codeAt = -1; }
    }
    if (codePicked() && ! mods.isCommandDown())
    {
        if (code == K::downKey || code == K::upKey) { const int by = (mods.isShiftDown() ? p.song().lpb : 1) * (code == K::downKey ? 1 : -1); for (int to = codeAt + by; to >= 0 && to < lines; to += by > 0 ? 1 : -1) if (moveCode (to, true)) break; return true; } // past any step in the way
        if (code == K::deleteKey || code == K::backspaceKey) { const int at = codeAt; p.editTrack (codeTrack, [at] (PatternTrack& x, int) { x.clearCode (at); }); dropCode(); return true; } if (code == K::returnKey) { codeStepMenu (codeTrack, codeAt); return true; } dropCode();
    }
    if (clipKey (code, mods)) return true;
    if (code == K::downKey) return move (1);
    if (code == K::upKey) return move (-1);
    if (code == K::pageDownKey) return move (16);
    if (code == K::pageUpKey) return move (-16);
    if (code == K::homeKey) return move (-9999);
    if (code == K::endKey) return move (9999);
    auto hidden = [&] { const auto& x = p.song().tracks[(size_t) p.ui.track]; return p.ui.sub >= 0 && p.ui.sub < cols * 7 && x.compact() && Track::settle (p.ui.sub % 7) != p.ui.sub % 7; }; // settings a compact column leaves out
    if (code == K::rightKey) { if (mods.isShiftDown()) { if (anchorLine < 0) { anchorLine = p.ui.line; anchorTrack = here(); } return track (1); } do ++p.ui.sub; while (hidden()); if (p.ui.sub >= subs) { p.ui.sub = 0; track (1); } repaint(); return true; }
    if (code == K::leftKey) { if (mods.isShiftDown()) { if (anchorLine < 0) { anchorLine = p.ui.line; anchorTrack = here(); } return track (-1); } do --p.ui.sub; while (hidden()); if (p.ui.sub < 0) { track (-1); p.ui.sub = p.song().tracks[(size_t) p.ui.track].cols * 7 + p.song().tracks[(size_t) p.ui.track].fxSubs() - 1; } repaint(); return true; }
    if (code == K::tabKey) return track (mods.isShiftDown() ? -1 : 1);
    if (mods.isCommandDown())
    {
        if (code == 'C') { copySelection(); return true; }
        if (code == 'X') { copySelection(); clearSelection(); return true; }
        if (code == 'V') { paste(); return true; }
        if (code == 'A') { anchorLine = 0; anchorTrack = here(); p.ui.line = lines - 1; repaint(); return true; }
        return false;
    }
    if (p.ui.sub / 7 >= cols || p.ui.sub % 7 == 0 || ! p.engine.recording) switch (k.getTextCharacter())
    {
        // as in the SuperCollider tracker: , . velocity   ; ' chance   - = advance   / rec
        case ',': case '.': case ';': case '\'':
        {
            const auto ch = k.getTextCharacter(); const int c = std::min (p.ui.sub / 7, cols - 1); if (p.pattern().tracks[(size_t) p.ui.track].cell (p.ui.line, c).note < 0) return true;
            p.editTrack (p.ui.track, [&] (PatternTrack& t, int) { auto& e = t.cell (p.ui.line, c); if (ch == ',' || ch == '.') e.vol = juce::jlimit (1, 127, (e.vol < 0 ? 100 : e.vol) + (ch == '.' ? 8 : -8)); else e.step.prob = juce::jlimit (0.0f, 1.0f, e.step.prob + (ch == '\'' ? 0.1f : -0.1f)); }); return true;
        }
        case '-': p.ui.step = std::max (0, p.ui.step - 1); return true; case '=': p.ui.step = std::min (16, p.ui.step + 1); return true;
        case '/': p.setRecording (! p.engine.recording); return true;
        default: break;
    }
    if (! p.engine.recording) return false; // editing needs Rec on, like Renoise's edit mode
    if (code == K::deleteKey || (code == K::backspaceKey && ! mods.isShiftDown()))
    {
        if (anchorLine >= 0) { clearSelection(); return true; }
        const int c = p.ui.sub / 7, s = p.ui.sub % 7;
        p.editTrack (p.ui.track, [&] (PatternTrack& t, int) { if (c >= cols) { auto& x = t.fx[(size_t) p.ui.line]; if (p.ui.sub - cols * 7 < 3) { x.cmd = 0; x.val = 0; } else { x.cmd2 = 0; x.val2 = 0; } } else { auto& e = t.cell (p.ui.line, c); if (s == 0) e = {}; else if (s <= 2) e.inst = -1; else if (s <= 4) e.vol = -1; else e.delay = 0; } });
        p.ui.line = (p.ui.line + p.ui.step) % lines; return true;
    }
    if (code == K::insertKey || code == K::backspaceKey)
    {
        const bool ins = code == K::insertKey; int l = p.ui.line; if (! ins) { if (l == 0) return true; --l; }
        p.editTrack (p.ui.track, [&] (PatternTrack& t, int n)
        {
            if (ins) { t.cells.insert (t.cells.begin() + l * kCols, kCols, Cell()); t.fx.insert (t.fx.begin() + l, Fx()); }
            else { t.cells.erase (t.cells.begin() + l * kCols, t.cells.begin() + (l + 1) * kCols); t.fx.erase (t.fx.begin() + l); }
            t.cells.resize ((size_t) (n * kCols)); t.fx.resize ((size_t) n);
        });
        p.ui.line = ins ? l + (l + 1 < lines) : l; return true;
    }
    const auto ch = k.getTextCharacter();
    const bool noteCol = p.ui.sub / 7 < cols && p.ui.sub % 7 == 0;
    if (noteCol) { if (ch == 'a' || ch == 'A') { p.noteOff(); return true; } return false; }
    if (ch > 32 && ch < 127) { typeChar (ch); return true; }
    return false;
}

// ---------------------------------------------------------------- sampler
SamplerView::SamplerView (Processor& pr, std::function<void (int)> automate) : p (pr), synth (pr, automate), library (pr, automate), plugin (pr, automate), pads (pr), keys (pr), recorder (pr, pads), files (pr, [this] (SamplePtr q) { pads.put (pads.sel, q); }, true)
{
    onAutomate = automate;
    for (auto* b : { &fromB, &toB, &waitB, &inB }) addAndMakeVisible (b);
    fromB.onClick = [this] { auto& s = p.engine.captureSource; s = s == Engine::fromInput ? Engine::fromOutput : Engine::fromInput; refresh(); }; toB.onClick = [this] { p.rec.to = p.rec.to == Processor::toLane ? Processor::toInstrument : Processor::toLane; refresh(); };
    waitB.onClick = [this] { p.rec.wait = ! p.rec.wait; refresh(); }; inB.onClick = [this] { p.inputMode = (p.inputMode + 1) % 3; settings().setValue ("inputMode", p.inputMode.load()); refresh(); };
    fromB.setTooltip ("Record your audio input, or what Twinlane itself is playing"); toB.setTooltip ("Where the recording goes: an empty instrument slot, or the selected track's twinlane"); waitB.setTooltip ("Start by itself at the first sound"); inB.setTooltip ("Which input socket to use. Pick 1 or 2 for a mono source such as a guitar");
    addChildComponent (synth); addChildComponent (pads); addChildComponent (library); addChildComponent (plugin); addChildComponent (files); addChildComponent (backB); pads.onFiles = [this] { resized(); refresh(); }; keys.onTonal = [this] { pads.switchKeys(); keys.refresh(); }; backB.onClick = [this] { if (const auto* i = inst(); i && i->fromRack >= 0) p.selectInstrument (i->fromRack); }; for (auto* b : { &recB, &newB }) addAndMakeVisible (b);
    recB.setTooltip ("Record a sound to a pad, a slot or the track"); newB.setTooltip ("A synth, a drum rack or a piano, in this slot or the first empty one");
    addAndMakeVisible (slotBar); slotBar.setAutoHide (false); slotBar.addListener (this); slotBar.setSingleStepSize (1);
    addChildComponent (recorder); recorder.onClose = [this] { recOpen = false; resized(); refresh(); };
    recB.onClick = [this] { if (p.rec.state != Processor::recIdle) { p.toggleSampleRecord(); return; } recOpen = ! recOpen; if (recOpen) recorder.opened(); resized(); refresh(); };
    addChildComponent (keys); keys.onSize = [this] { if (! sizing) { sizing = true; resized(); sizing = false; } }; for (auto* b : { &swapB, &hearB }) addAndMakeVisible (b); swapB.setTooltip ("Puts something else in this slot: a sample, a synth, a drum rack, a VST or a copy of another instrument. The notes stay and play the new one. You can also drop a file on the name in the list"); swapB.onClick = [this] { newMenu (true); }; hearB.setTooltip ("On: an instrument plays a note when you click it. Off: a click only selects it"); hearB.setToggleState (hears(), juce::dontSendNotification); hearB.onClick = [this] { const bool on = ! hears(); settings().setValue ("hearClick", on); hearB.setToggleState (on, juce::dontSendNotification); };
    newB.onClick = [this] { newMenu(); }; addAndMakeVisible (boardsB); boardsB.setTooltip ("Choose what your MPD, MPK or other controllers play"); boardsB.onClick = [this] { controllersMenu (p, boardsB); };
    for (auto* b : { &loadB, &sliceB, &loopB, &revB, &oneB }) addAndMakeVisible (b); addChildComponent (waveB); waveB.setTooltip ("Edit this sample: trim, cut, fade, loop and more"); waveB.onClick = [this] { editSample (p); }; addChildComponent (lfoB); lfoB.setTooltip ("Move the start, the end or the loop with an LFO. Alt+click a marker for its automation"); lfoB.onClick = [this] { lfoPointsMenu (p, p.ui.inst, -1, &lfoB); };
    addAndMakeVisible (root); addAndMakeVisible (diskB); diskB.setTooltip ("On: the sound stays in its file and is read while it plays, so it can be hours long and the song stays small. Slices, the wave editor and LFOs on its start and end need it in memory"); diskB.onClick = [this] { switchDisk(); }; addChildComponent (fontB); fontB.onClick = [this] { const auto* i = inst(); if (! i || ! i->font) return; if (i->font->missing) findFont(); else openFont (juce::File (i->font->file), p.ui.inst); };
    loadB.onClick = [this] { load(); }; sliceB.onClick = [this] { sliceMenu(); };
    loopB.onClick = [this] { p.editInstrument (p.ui.inst, [] (Instrument& i) { i.loop = (i.loop + 1) % 3; }); };
    revB.onClick = [this] { p.editInstrument (p.ui.inst, [] (Instrument& i) { i.reverse = ! i.reverse; }); };
    oneB.onClick = [this] { p.editInstrument (p.ui.inst, [] (Instrument& i) { i.oneShot = ! i.oneShot; }); };
    oneB.setTooltip ("On: plays to the end after you let go of the key. A looped sample always stops when you let go"); sliceB.setTooltip ("Slice 1 is on C, the next one a semitone higher, and so on: on the keys, a MIDI keyboard in any octave, and the pads from pad 1 up");
    addChildComponent (sense); sense.name = "Sensitivity"; sense.colour = col::fx; sense.reset = 0.5f; sense.set (0.5f); sense.text = [] (float v) { return String (juce::roundToInt (v * 100)) + "%"; }; sense.onTouch = [this] (bool down) { if (down) p.pushUndo(); }; sense.onChange = [this] (float v) { setSense (v); };
    sense.setTooltip ("Finds the hits again as you drag: to the right it takes in ghost notes and soft hats, to the left only the loud ones. Slices you moved or added by hand are replaced");
    addChildComponent (toGridB); toGridB.setTooltip ("Writes the slices into this track as notes, each one at its own moment, so the break plays as it was and you can move its hits around"); toGridB.onClick = [this] { slicesMenu(); };
    root.onChange = [this] (double v) { p.editInstrument (p.ui.inst, [v] (Instrument& i) { i.root = (int) v; }); };
    struct D { const char* n; float Instrument::* m; float lo, hi, reset; bool curve; const char* unit; };
    static const D d[] = { { "Gain", &Instrument::gain, 0, 2, 0.8f, false, "" }, { "Fine", &Instrument::fine, -100, 100, 0, false, " ct" }, { "Attack", &Instrument::attack, 0, 4, 0, true, " s" },
                           { "Decay", &Instrument::decay, 0, 4, 0.2f, true, " s" }, { "Sustain", &Instrument::sustain, 0, 1, 1, false, "" }, { "Release", &Instrument::release, 0, 4, 0.05f, true, " s" } };
    for (size_t i = 0; i < 6; ++i)
    {
        auto& k = knobs[i]; const auto& x = d[i]; addAndMakeVisible (k); k.name = x.n; k.colour = col::inst;
        auto toV = [&x] (float n) { return x.lo + (x.hi - x.lo) * (x.curve ? n * n * n : n); };
        auto toN = [&x] (float v) { const float n = (v - x.lo) / (x.hi - x.lo); return x.curve ? std::cbrt (n) : n; };
        k.reset = toN (x.reset); k.text = [toV, &x] (float n) { return String (toV (n), x.hi > 10 ? 0 : 2) + x.unit; };
        k.onTouch = [this] (bool down) { if (down) p.pushUndo(); };
        k.onChange = [this, toV, &x] (float n) { p.editInstrument (p.ui.inst, [&] (Instrument& in) { in.*x.m = toV (n); }, false); };
        k.getProperties().set ("i", (int) i);
    }
}
// What each MIDI controller plays: the instrument chosen in the list, or always the same one.
void controllersMenu (Processor& p, juce::Component& at)
{
    PopupMenu m; auto* q = &p; const auto& s = p.song(); auto real = [&s] (int k) { return k >= 0 && k < (int) s.instruments.size() && s.instruments[(size_t) k] != nullptr; }; auto called = [&] (int k) { return real (k) ? String (k).paddedLeft ('0', 2) + "  " + s.instruments[(size_t) k]->name : String ("an empty slot"); };
    if (p.inHost()) { const auto host = Processor::hostName(); m.addSectionHeader ("Twinlane is inside " + host); m.addItem ("Use the notes " + host + " sends to this track", true, ! p.controllersDirect(), [q = &p] { q->useControllers (false); }); m.addItem ("Open my controllers directly, as the Twinlane program does", true, p.controllersDirect(), [q = &p] { q->useControllers (true); if (! q->busyMidi.isEmpty()) tell ("In use", q->busyMidi.joinIntoString (", ") + " is in use by " + Processor::hostName() + ". Switch it off in its MIDI settings, then choose this again."); }); m.addSeparator(); if (! p.controllersDirect()) return m.showMenuAsync (PopupMenu::Options().withTargetComponent (at)); }
    auto names = p.keyboards(); const int there = names.size(); for (auto& b : s.boards) names.addIfNotAlreadyThere (b.name); if (names.isEmpty()) m.addItem ("No MIDI controllers found. Plug one in and it appears here", false, false, [] {}); else m.addSectionHeader ("Which instrument does each one play?");
    auto choices = [&] (juce::StringArray who, const Board* b, bool all) // for one of them, or for all at once
    {
        PopupMenu c; auto set = [q, who] (int t, int k) { return [q, who, t, k] { for (auto& n : who) q->claimKeyboard (n, t, k); }; }; c.addItem ("The one I click in the list", true, ! all && b == nullptr, set (-1, -1)); c.addSeparator();
        for (int k = 0; k < (int) s.instruments.size(); ++k) if (real (k)) { const auto& in = *s.instruments[(size_t) k]; int t = b && b->inst == k ? b->track : in.rack && s.has (in.rack->home) ? in.rack->home : p.ui.track; if (! s.has (t)) t = p.ui.track; c.addItem ("Always " + called (k), true, b && b->inst == k, set (t, k)); }
        if (b != nullptr) { PopupMenu on; for (int x : s.layout) on.addItem (s.tracks[(size_t) x].name, true, b->track == x, set (x, b->inst)); c.addSeparator(); c.addSubMenu ("Through track: " + s.tracks[(size_t) b->track].name, on); } return c;
    };
    for (int i = 0; i < names.size(); ++i) { const auto n = names[i]; const auto* b = s.boardOf (n); m.addSubMenu (n + (i >= there ? "  (not plugged in)" : "") + "    plays    " + (b == nullptr ? String ("the one I click") : "always " + (b->inst < 0 ? String ("the one I click") : called (b->inst))), choices ({ n }, b, false)); }
    if (there > 1) { juce::StringArray all; for (int i = 0; i < there; ++i) all.add (names[i]); m.addSeparator(); m.addSubMenu (there == 2 ? "Both at once" : "All of them at once", choices (all, nullptr, true)); }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (at));
}
static InstPtr soundIn (const juce::File& f) // too long for memory: it stays on the disk
{
    if (auto s = loadAudioFile (f)) return makeInstrument (s); auto i = std::make_shared<Instrument>(); i->name = f.getFileNameWithoutExtension(); String wrong; return toDisk (*i, f, wrong) ? i : nullptr;
}
void SamplerView::replaceFile()
{
    const int slot = p.ui.inst; chooser = std::make_unique<juce::FileChooser> ("Replace with a sample", juce::File(), audioWildcard() + ";" + kFonts);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, slot] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f == juce::File()) return; if (isFont (f.getFullPathName())) return openFont (f, slot); if (auto i = soundIn (f)) p.replaceInstrument (slot, i); else tell ("Could not load", f.getFileName()); });
}
// An instrument in an empty slot, or in place of the one that is selected.
void SamplerView::newMenu (bool replace)
{
    if (finder) { finder.reset(); return; } const int slot = replace ? p.ui.inst : p.emptySlot (p.ui.inst); if (slot < 0) return tell ("No empty slot", "Remove an instrument first."); juce::Component& from = replace ? swapB : newB;
    auto menu = [this, slot, replace, at = juce::Component::SafePointer<juce::Component> (&from)] { everyInstrument (slot, replace).showMenuAsync (PopupMenu::Options().withTargetComponent (at)); };
    auto f = std::make_unique<InstFinder> (*this, (replace ? "Instead of slot " : "New, in slot ") + String (slot).paddedLeft ('0', 2), everyInstrument (slot, replace), menu, [this] { finder.reset(); if (auto* e = findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); }, [this] { audition (60); });
    const auto& have = p.song().instruments; for (int k = 0; k < (int) have.size(); ++k) if (have[(size_t) k]) f->add ({ String (k).paddedLeft ('0', 2) + "  " + have[(size_t) k]->name, "Go to one in this song", {}, [this, k] { p.selectInstrument (k); }, col::text, false, true });
    f->soundsFrom (juce::File (settings().getValue ("browserFolder")), [this, slot, replace] (juce::File x) { if (isFont (x.getFullPathName())) { juce::MessageManager::callAsync ([me = juce::Component::SafePointer<SamplerView> (this), x, slot] { juce::MessageManager::callAsync ([me, x, slot] { if (me) me->openFont (x, slot); }); }); return; } /* after this list has closed */ if (auto s = loadAudioFile (x)) { if (replace) p.replaceInstrument (slot, makeInstrument (s)); else loadInto (slot, s); } else tell ("Could not load", x.getFileName()); }); showFinder (std::move (f));
}
void SamplerView::showFinder (std::unique_ptr<InstFinder> f) { auto* q = f.get(); finder = std::move (f); addAndMakeVisible (*finder); resized(); q->begin(); }
// SoundFonts and SFZ files. With more than one preset, the same list as New: click to hear one, Enter to keep it.
void SamplerView::openFont (const juce::File& f, int slot)
{
    if (slot < 0) slot = p.emptySlot (p.ui.inst); if (slot < 0) return tell ("No empty slot", "Remove an instrument first."); String wrong; const auto all = fontPresets (f, wrong); if (all.empty()) return tell ("Could not load " + f.getFileName(), wrong + ".");
    if (all.size() == 1) return placeFont (f, all[0].bank, all[0].program, slot);
    std::map<int, PopupMenu> banks; for (auto& x : all) banks[x.bank].addItem ((x.bank < 0 ? String() : String (x.program).paddedLeft ('0', 3) + "  ") + x.name.replace ("   ", " "), [this, f, x, slot] { placeFont (f, x.bank, x.program, slot); });
    PopupMenu m; for (auto& [bank, list] : banks) m.addSubMenu (bank < 0 ? String ("Ways of playing") : "Bank " + String (bank) + (bank == 128 ? ", drums" : ""), list);
    auto view = std::make_unique<InstFinder> (*this, f.getFileNameWithoutExtension() + ", slot " + String (slot).paddedLeft ('0', 2), m, [this, m]() mutable { m.showMenuAsync (PopupMenu::Options().withTargetComponent (this)); }, [this] { finder.reset(); if (auto* e = findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); }, [this] { audition (inst() && inst()->font && inst()->font->bank == 128 ? 38 : 60); });
    view->remembers = false; view->hint = "Find a preset"; showFinder (std::move (view));
}
void SamplerView::placeFont (const juce::File& f, int bank, int program, int slot, bool now, String called)
{
    const auto& v = p.song().instruments; const bool was = slot < (int) v.size() && v[(size_t) slot];
    auto done = [this, slot, was, f, called] (InstPtr i, const String& wrong)
    {
        if (! i) return tell ("Could not load " + f.getFileName(), wrong + "."); if (called.isNotEmpty()) { auto n = std::make_shared<Instrument> (*i); n->name = called; i = n; } const auto& have = p.song().instruments; const bool full = slot < (int) have.size() && have[(size_t) slot]; int to = slot; if (full && ! was) { to = p.emptySlot (-1); if (to < 0) return tell ("No empty slot", "Remove an instrument first."); } // something else came there meanwhile
        if (full && was && have[(size_t) slot]->font) { p.editInstrument (slot, [&] (Instrument& x) { x.zones = i->zones; x.font = i->font; x.name = i->name; }); p.selectInstrument (slot); } else p.replaceInstrument (to, i); // another preset keeps the knobs and the channel
    };
    if (now || ! f.hasFileExtension ("sfz")) { juce::MouseCursor::showWaitCursor(); String wrong; const auto i = loadFont (f, bank, program, wrong); juce::MouseCursor::hideWaitCursor(); return done (i, wrong); }
    p.earSays = "Loading " + f.getFileName() + "..."; p.earSaid = juce::Time::getMillisecondCounter(); p.sendChangeMessage(); // an SFZ may have hundreds of files
    juce::Thread::launch ([f, bank, program, done, me = juce::Component::SafePointer<SamplerView> (this)] { String wrong; const auto i = loadFont (f, bank, program, wrong); juce::MessageManager::callAsync ([i, wrong, done, me, f] { if (! me) return; done (i, wrong); if (i) { me->p.earSays = f.getFileName() + " is loaded: " + i->font->says; me->p.earSaid = juce::Time::getMillisecondCounter(); me->p.sendChangeMessage(); } }); });
}
void SamplerView::fontFile (int slot)
{
    chooser = std::make_unique<juce::FileChooser> ("Open a SoundFont or an SFZ file", juce::File (settings().getValue ("fontFolder")), kFonts);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, slot] (const juce::FileChooser& c) { const auto f = c.getResult(); if (! f.existsAsFile()) return; settings().setValue ("fontFolder", f.getParentDirectory().getFullPathName()); openFont (f, slot); });
}
void SamplerView::switchDisk()
{
    const auto* i = inst(); if (! i) return tell ("From disk", "Load a sound into this slot first."); auto n = *i; String wrong; if (! n.font && ! n.slices.empty()) return tell ("From disk", "This sample is sliced, and slices need it in memory. Take the slices away first."); if (! n.font && ! n.sample) return;
    juce::MouseCursor::showWaitCursor(); const bool ok = n.font ? toMemory (n, wrong) : toDisk (n, {}, wrong); juce::MouseCursor::hideWaitCursor(); if (! ok) return tell (n.font ? "Could not take it into memory" : "Could not play it from disk", wrong + "."); p.editInstrument (p.ui.inst, [&] (Instrument& x) { x.sample = n.sample; x.zones = n.zones; x.font = n.font; });
}
void SamplerView::findFont() // others that are gone and lie in the same folder are found with it
{
    const auto* i = inst(); if (! i || ! i->font) return; const auto from = i->font->file; chooser = std::make_unique<juce::FileChooser> ("Where is " + fileNameOf (from) + "?", juce::File (settings().getValue ("fontFolder")), i->font->onDisk() ? "*.wav;*.aif;*.aiff;*.flac;*.ogg" : kFonts);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, from] (const juce::FileChooser& c)
    {
        const auto f = c.getResult(); if (! f.existsAsFile()) return; settings().setValue ("fontFolder", f.getParentDirectory().getFullPathName()); int left = 0; p.edit ([&] (Song& s) { left = mendFonts (s, f.getParentDirectory(), from, f); });
        if (const auto* now = inst(); now && now->font && now->zones && now->zones->empty()) tell ("Could not load " + f.getFileName(), now->font->says + "."); else if (left > 0) tell ("Found", "Still missing: " + missingFonts (p.song()).joinIntoString (", ") + ".");
    });
}
PopupMenu SamplerView::everyInstrument (int slot, bool replace)
{
    PopupMenu m;
    if (replace)
    {
        m.addSectionHeader (inst() ? "Instead of " + inst()->name : String ("In this slot")); m.addItem ("A sample...", [this] { replaceFile(); }); PopupMenu mine; const auto& all = p.song().instruments; for (int k = 0; k < (int) all.size(); ++k) if (k != slot && all[(size_t) k]) mine.addItem (String (k).paddedLeft ('0', 2) + "  " + all[(size_t) k]->name, [this, k, slot] { if (const auto& now = p.song().instruments; k < (int) now.size() && now[(size_t) k]) p.replaceInstrument (slot, std::make_shared<Instrument> (*now[(size_t) k])); });
        m.addSubMenu ("A copy of another in this song", mine, mine.getNumItems() > 0); m.addSeparator();
    }
    auto place = [this, slot, replace] (InstPtr i) { if (replace) return p.replaceInstrument (slot, i); p.edit ([&] (Song& s) { if (slot >= (int) s.instruments.size()) s.instruments.resize ((size_t) slot + 1); s.instruments[(size_t) slot] = i; }); p.selectInstrument (slot); };
    auto drums = [this, slot, place] (bool kit) { auto i = std::make_shared<Instrument> (*makeRack (kit)); auto r = std::make_shared<Rack> (*i->rack); r->home = p.ui.track; i->rack = r; place (i); };
    for (auto& l : patchLanguages()) m.addSubMenu (l.name + " instrument" + (l.key == "sc" ? ", as code" : ""), patchMenu (l, true, [this, slot] (juce::PluginDescription d) { p.addPlugin (d, slot); }));
    if (p.plugins.vst) m.addSubMenu ("VST instrument", p.plugins.menu (true, [this, slot] (juce::PluginDescription d) { p.addPlugin (d, slot); }));
    m.addSubMenu ("SuperCollider synth library", LibraryView::menu (p, [place] (int k) { place (makeLibrary (k)); }));
    m.addSubMenu ("Modular synth", synth.presetList (slot)); m.addItem ("Drum rack with the starter kit", [drums] { drums (true); }); m.addItem ("Drum rack, empty", [drums] { drums (false); }); m.addItem ("Piano", [place] { place (makePiano()); }); m.addItem ("SoundFont or SFZ file...", [this, slot] { fontFile (slot); });
    for (auto& a : AddOns::all()) if (a.kind != AddOn::quark && AddOns::has (a))
    {
        const auto sounds = AddOns::soundsOf (a); if (a.kind == AddOn::font) { for (auto& s : sounds) m.addItem (s.name + "...", [this, f = s.file, slot] { juce::MessageManager::callAsync ([me = juce::Component::SafePointer<SamplerView> (this), f, slot] { juce::MessageManager::callAsync ([me, f, slot] { if (me) me->openFont (f, slot); }); }); }); continue; }
        PopupMenu all; String group; PopupMenu part; auto close = [&] { if (part.getNumItems() > 0) all.addSubMenu (group, part); part.clear(); };
        for (auto& s : sounds) { if (s.group != group) { close(); group = s.group; } part.addItem (s.name, [this, f = s.file, called = s.name, slot] { String wrong; const auto ways = fontPresets (f, wrong); if (ways.empty()) return tell ("Could not load " + f.getFileName(), wrong + "."); placeFont (f, ways[0].bank, ways[0].program, slot, true, called); }); } close(); m.addSubMenu (a.name, all);
    }
    m.addItem ("More instruments, free to download...", [this] { openWindow (p, addOnWindow); }); return m;
}
void SamplerView::loadBeside (SamplePtr s, bool replace)
{
    const auto* i = inst(); if (i && i->rack) { int k = pads.sel; if (! replace && i->rack->pads[(size_t) k].sounds()) { k = 0; while (k < kPads && i->rack->pads[(size_t) k].sounds()) ++k; if (k == kPads) return tell ("Every pad is taken", "Turn on Replace to put it in place of the selected pad."); pads.sel = k; } pads.put (k, s); return pads.showSelected(); }
    if (replace && i) return p.replaceInstrument (p.ui.inst, makeInstrument (s)); const int k = p.emptySlot (p.ui.inst); if (k < 0) return tell ("No empty slot", "Remove an instrument first, or turn on Replace."); loadInto (k, s);
}
void SamplerView::tick()
{
    if (std::exchange (p.rec.silent, false)) tell ("That recording is silent", "Nothing came in. Check the input under Options > Audio/MIDI Settings, and try the Input button beside Record: 1+2, 1 or 2.");
    const auto st = p.rec.state; recB.setToggleState (st != Processor::recIdle, juce::dontSendNotification);
    recB.setButtonText (st == Processor::recIdle ? "Record" : st == Processor::recWaiting ? "Waiting" : "Stop " + String (p.recordedSeconds(), 1));
    if (synth.isVisible()) synth.refresh(); if (pads.isVisible()) pads.tick(); if (library.isVisible()) library.refresh(); if (plugin.isVisible()) plugin.refresh(); if (recorder.isVisible()) { if (p.rec.state == Processor::recIdle && inst() && inst()->rack) { const int was = pads.sel; pads.tick(); if (pads.sel != was) recorder.refresh(); } recorder.tick(); } // hitting a pad picks it
    if (st != Processor::recIdle) repaint (area);
    if (waveB.isVisible()) { std::array<double, 4> now; for (int k = 0; k < 4; ++k) now[(size_t) k] = p.pointNow (pointKey (p.ui.inst, k)); if (now != at4) { at4 = now; repaint (wave); } }
    if (const auto* i = inst(); i && ! i->slices.empty() && p.ui.inst < kMaxInst) // slices light up as they play
    {
        bool any = false; const bool same = litFor == p.ui.inst; litFor = p.ui.inst; for (size_t k = 0; k < 128; ++k) { const auto now = p.engine.sliceLit[(size_t) p.ui.inst * 128 + k].load (std::memory_order_relaxed); const float was = glow[k]; if (! same) glow[k] = 0; else if (now != litWas[k]) glow[k] = 1; else glow[k] = was > 0.05f ? was * 0.8f : 0; litWas[k] = now; any |= was != glow[k]; } if (any) repaint (wave);
    }
}
const std::vector<Hit>& SamplerView::hitsOf (const SamplePtr& s) { if (s != hitsFor) { hitsFor = s; hits = findHits (*s); } return hits; }
void SamplerView::setSense (float v) { const auto* i = inst(); if (! i || ! i->sample) return; const auto now = pickHits (hitsOf (i->sample), v); if (now != i->slices) p.editInstrument (p.ui.inst, [&] (Instrument& x) { x.slices = now; }, false); }
void SamplerView::slicesMenu()
{
    const auto* i = inst(); if (! i || ! i->sample || i->slices.empty()) return; const int t = p.ui.track, k = p.ui.inst, lines = p.pattern().lines; const auto& s = p.song(); const double own = i->sample->length() / i->sample->rate * s.bpm / 60 * s.lpb * s.tracks[(size_t) t].ratio (s.bpm); PopupMenu m; m.addSectionHeader ("Onto " + s.tracks[(size_t) t].name + ", this pattern");
    auto put = [this, t, k] (double steps) { return [this, t, k, steps] { const auto in = p.song().instruments[(size_t) k]; if (in) p.edit ([&] (Song& g) { auto q = std::make_shared<Pattern> (*g.patterns[(size_t) p.patternIndex()]); layHits (q->tracks[(size_t) t], q->lines, 0, k, *in, steps); g.patterns[(size_t) p.patternIndex()] = q; auto& tr = g.tracks[(size_t) t]; tr.triggers = true; tr.cols = std::max (tr.cols, columnsUsed (g.patterns, t)); }); }; };
    int best = 16; for (int n : { 4, 8, 16, 32, 64, 128 }) if (std::abs (std::log (n / own)) < std::abs (std::log (best / own))) best = n;
    m.addItem ("At its own speed (" + String (own, 1) + " steps)", put (own)); m.addSeparator(); for (int n : { 4, 8, 16, 32, 64, 128 }) if (n <= std::max (lines, best)) m.addItem ("Fitted to " + String (n) + " steps" + (n == best ? "  (nearest to its own speed)" : ""), put (n)); m.showMenuAsync (PopupMenu::Options().withTargetComponent (toGridB));
}
void SamplerView::loadInto (int slot, SamplePtr s)
{
    p.edit ([&] (Song& g) { if (slot >= (int) g.instruments.size()) g.instruments.resize ((size_t) slot + 1); g.instruments[(size_t) slot] = makeInstrument (s); });
    p.selectInstrument (slot);
}
const Instrument* SamplerView::inst() const { const auto& v = p.song().instruments; return p.ui.inst < (int) v.size() ? v[(size_t) p.ui.inst].get() : nullptr; }
void SamplerView::refresh()
{
    const auto* i = inst(); const bool isSynth = i != nullptr && i->synth, isRack = i != nullptr && i->rack, isLib = i != nullptr && i->lib, isPlug = i != nullptr && i->plugin, own = isSynth || isRack || isLib || isPlug, isDisk = i != nullptr && i->font && i->font->onDisk() && ! i->font->missing, isPiano = i != nullptr && i->zones && ! isDisk, on = i != nullptr && ! own, recording = recOpen || (p.rec.state != Processor::recIdle && p.rec.goTo != Processor::toPanel);
    if (p.ui.inst != shownSlot) { shownSlot = p.ui.inst; const int room = std::max (1, list.getHeight() / 20); if (shownSlot < top) showSlots (shownSlot); else if (shownSlot >= top + room) showSlots (shownSlot - room + 1); }
    { const bool was = keys.isVisible(); keys.hidden = recording; keys.refresh(); if (was != keys.isVisible()) resized(); } recorder.setVisible (recOpen); if (recOpen) recorder.refresh(); for (auto* b : { &fromB, &toB, &waitB, &inB }) b->setVisible (false);
    fromB.setButtonText (p.engine.captureSource == Engine::fromInput ? "From input" : "From Twinlane"); toB.setButtonText (p.rec.to == Processor::toLane ? "To twinlane" : "To slot"); waitB.setToggleState (p.rec.wait, juce::dontSendNotification); inB.setButtonText (p.inputMode == 0 ? "In 1+2" : "In " + String (p.inputMode.load()));
    boardsB.setVisible (! (i != nullptr && i->fromRack >= 0)); { int n = 0; for (auto& b : p.song().boards) n += b.inst == p.ui.inst; boardsB.setToggleState (n > 0, juce::dontSendNotification); } synth.setVisible (isSynth && ! recording); pads.setVisible (isRack && ! recording); library.setVisible (isLib && ! recording); plugin.setVisible (isPlug && ! recording); if (isRack) pads.refresh(); { const bool sliced = on && ! isPiano && i->sample != nullptr && ! i->slices.empty() && ! recording; if (sliced != sense.isVisible()) { sense.setVisible (sliced); toGridB.setVisible (sliced); resized(); } if (sliced) { sense.name = String ((int) i->slices.size()) + " slices, sensitivity"; sense.repaint(); } } files.setVisible (isRack && ! recording && pads.filesOpen); backB.setVisible (i != nullptr && i->fromRack >= 0 && i->fromRack < (int) p.song().instruments.size() && p.song().instruments[(size_t) i->fromRack] && p.song().instruments[(size_t) i->fromRack]->rack); for (auto* c : std::initializer_list<juce::Component*> { &sliceB, &loopB, &revB, &oneB, &root, &diskB }) c->setVisible (! own && ! isPiano && ! recording); for (auto& k : knobs) k.setVisible (on && ! recording);
    { const bool font = isPiano && i->font && ! recording; if (font) { knobs[3].setVisible (false); knobs[4].setVisible (false); fontB.setButtonText (i->font->missing ? "Find the file..." : i->font->bank < 0 ? "Load it again, or another way of playing" : "Another preset..."); } if (font != fontB.isVisible()) { fontB.setVisible (font); resized(); } } // each of its zones has a decay and a sustain of its own
    tick();
    for (auto* b : { &sliceB, &loopB, &revB, &oneB }) b->setEnabled (on); sliceB.setEnabled (on && ! isDisk); diskB.setToggleState (isDisk, juce::dontSendNotification); waveB.setVisible (on && ! isPiano && i->sample != nullptr && ! recording); lfoB.setVisible (waveB.isVisible()); { bool any = false; for (int k = 0; k < (int) p.song().lfos.size(); ++k) for (int w = 0; w < 4; ++w) for (auto& x : p.song().lfos[(size_t) k].to) any |= x.key == pointKey (p.ui.inst, w); lfoB.setToggleState (on && any, juce::dontSendNotification); }
    if (on)
    {
        loopB.setButtonText (i->loop == loopOff ? "Loop off" : i->loop == loopForward ? "Loop" : "Ping-pong"); loopB.setToggleState (i->loop != loopOff, juce::dontSendNotification);
        revB.setToggleState (i->reverse, juce::dontSendNotification); oneB.setToggleState (i->oneShot, juce::dontSendNotification); root.set (i->root);
        const float v[] = { i->gain / 2, (i->fine + 100) / 200, std::cbrt (i->attack / 4), std::cbrt (i->decay / 4), i->sustain, std::cbrt (i->release / 4) };
        for (size_t k = 0; k < 6; ++k) if (! knobs[k].held) knobs[k].set (v[k]);
    }
    repaint();
}
void SamplerView::resized()
{
    if (finder) { finder->setBounds (getLocalBounds()); finder->toFront (false); }
    auto r = getLocalBounds().reduced (8, 6); list = r.removeFromTop (juce::jlimit (pads.filesOpen && pads.isVisible() ? 60 : 104, 204, pads.filesOpen && pads.isVisible() ? 60 : r.getHeight() / 5) / 20 * 20); slotBar.setBounds (list.removeFromRight (12)); slotBar.setRangeLimits (0, kMaxInst); showSlots (top); r.removeFromTop (6);
    auto a = r.removeFromTop (25); loadB.setBounds (a.removeFromLeft (54)); a.removeFromLeft (3); newB.setBounds (a.removeFromLeft (44)); a.removeFromLeft (3); swapB.setBounds (a.removeFromLeft (62)); a.removeFromLeft (3); { const bool narrow = a.getWidth() < 224; auto q = a; if (narrow) { r.removeFromTop (4); q = r.removeFromTop (25); } else q.removeFromRight (83); hearB.setBounds (q.removeFromLeft (44)); q.removeFromLeft (3); boardsB.setBounds (q.removeFromLeft (std::min (110, q.getWidth()))); backB.setBounds (boardsB.getBounds()); } r.removeFromTop (4);
    recB.setBounds (a.removeFromRight (80)); if (keys.isVisible()) { const int h = keys.wants(); keys.setBounds (r.removeFromTop (h)); } r.removeFromTop (6); area = r; recorder.setBounds (r); synth.setBounds (r); { auto q = r; if (pads.filesOpen) files.setBounds (q.removeFromBottom (juce::jlimit (170, 420, q.getHeight() - 372))); pads.setBounds (q); } library.setBounds (r); plugin.setBounds (library.getBounds()); wave = r.removeFromTop (juce::jlimit (90, 220, r.getHeight() / 3)); waveB.setBounds (wave.withTrimmedTop (wave.getHeight() - 24).removeFromRight (46).withTrimmedRight (4).withTrimmedBottom (3)); lfoB.setBounds (waveB.getBounds().withX (waveB.getX() - 162).withWidth (158)); r.removeFromTop (6);
    auto c = r.removeFromTop (26); fontB.setBounds (c); const int w5 = (c.getWidth() - 15) / 6; for (juce::Component* x : { (juce::Component*) &sliceB, (juce::Component*) &loopB, (juce::Component*) &revB, (juce::Component*) &oneB, (juce::Component*) &diskB, (juce::Component*) &root }) { x->setBounds (c.removeFromLeft (w5)); c.removeFromLeft (3); }
    if (sense.isVisible()) { r.removeFromTop (6); auto q = r.removeFromTop (kRow).withTrimmedBottom (2); toGridB.setBounds (q.removeFromRight (104)); q.removeFromRight (4); sense.setBounds (q); }
    r.removeFromTop (6); for (size_t k = 0; k < knobs.size(); ++k) if (! fontB.isVisible() || (k != 3 && k != 4)) knobs[k].setBounds (r.removeFromTop (kRow).withTrimmedBottom (2));
}
void SamplerView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); const bool recording = p.rec.state != Processor::recIdle && ! recOpen; g.setColour (col::bg); g.fillRect (list); g.fillRect (recording ? area : wave);
    const auto& v = p.song().instruments;
    g.setFont (sans (13));
    for (int row = 0; row * 20 < list.getHeight(); ++row)
    {
        const int i = row + top; if (i >= kMaxInst) break;
        auto r = Rectangle<int> (list.getX(), list.getY() + row * 20, list.getWidth(), 20).getIntersection (list);
        const bool sel = i == p.ui.inst; if (sel) { g.setColour (col::inst); g.fillRect (r); }
        const auto* in = i < (int) v.size() ? v[(size_t) i].get() : nullptr;
        g.setColour (sel ? col::bg : in ? col::text : col::dim.withAlpha (0.6f)); g.drawText (hex2 (i) + "  " + (in ? in->name : String ("empty")), r.reduced (6, 0).withTrimmedRight (kChanW), juce::Justification::centredLeft);
        if (in) // the channel it plays on: a number, or a dash for wherever its notes are
        {
            const auto b = chanBox (i); const auto& s = p.song(); const int key = routeKey (i); bool moved = false; const bool any = s.has (in->out); for (auto& l : s.lfos) for (auto& x : l.to) moved |= x.key == key; for (auto& q : s.patterns) for (auto& t : q->tracks) moved |= t.curves.count (key) > 0;
            g.setColour (sel ? col::bg.withAlpha (0.25f) : col::bg.brighter (0.12f)); g.fillRect (b); g.setColour (p.linkLfo >= 0 || moved ? col::fx : sel ? col::bg : col::dim.withAlpha (0.5f)); g.drawRect (b); g.setColour (sel ? col::bg : any || moved ? col::text : col::dim);
            g.drawText (String (moved ? "~" : "") + (any ? String (s.posOf (in->out) + 1) : moved ? String() : String ("-")), b, juce::Justification::centred);
        }
        if (i == dropAt) { g.setColour (col::text); if (dropOnto) g.drawRect (r, 2); else g.fillRect (r.getX(), dropAt > carried ? r.getBottom() - 2 : r.getY(), r.getWidth(), 2); }
    }
    const auto* i = inst();
    if (recording) // the sound coming in, newest at the right
    {
        const auto& l = p.rec.l; const auto& r = p.rec.r; const size_t from = p.rec.state == Processor::recRunning ? std::min (p.rec.from, l.size()) : l.size() - std::min (l.size(), (size_t) (p.rate() * 2)), n = l.size() - from;
        const float mid = (float) area.getCentreY(), h = (float) area.getHeight() * 0.45f; g.setColour (p.rec.state == Processor::recRunning ? col::rec : col::dim);
        for (int x = 0; x < area.getWidth() && n > 0; ++x)
        {
            const size_t a = from + n * (size_t) x / (size_t) area.getWidth(), b = std::max (a + 1, from + n * (size_t) (x + 1) / (size_t) area.getWidth()), hop = std::max ((size_t) 1, (b - a) / 48); float m = 0;
            for (size_t k = a; k < b && k < l.size(); k += hop) m = std::max ({ m, std::abs (l[k]), std::abs (r[k]) });
            g.fillRect ((float) (area.getX() + x), mid - std::min (1.0f, m) * h, 1.0f, std::max (1.0f, 2 * std::min (1.0f, m) * h));
        }
        g.setColour (col::text); g.setFont (sans (13)); g.drawText (p.rec.state == Processor::recWaiting ? "Waiting for sound" : "Recording", area.reduced (10, 6), juce::Justification::topLeft); return;
    }
    if (i && (i->synth || i->rack || i->lib || i->plugin)) return;
    if (i && i->font)
    {
        const auto& x = *i->font; auto a = wave.reduced (14, 12); g.setColour (col::text); g.setFont (sans (16, true)); g.drawText (x.preset.isNotEmpty() ? x.preset : i->name, a.removeFromTop (22), juce::Justification::centredLeft); const bool bad = i->zones->empty(); g.setColour (bad ? col::rec : col::dim); g.setFont (sans (13));
        g.drawFittedText (fileNameOf (x.file) + (x.bank >= 0 ? ", bank " + String (x.bank) + ", preset " + String (x.program) : String()) + "\n" + (x.missing ? x.says + ", so this is silent: " + x.file : x.says) + (x.onDisk() && ! bad ? "\nRead from disk while it plays" : String()) + (bad ? String() : "\nThe song keeps where the file is, not its sounds"), a, juce::Justification::topLeft, 5); return;
    }
    if (i && i->zones) { g.setColour (col::text); g.setFont (sans (16, true)); auto a = wave.reduced (14, 12); g.drawText ("Piano", a.removeFromTop (22), juce::Justification::centredLeft); g.setColour (col::dim); g.setFont (sans (13)); g.drawFittedText ("Yamaha C5 grand. Plays from any keyboard on the selected track; play softer for a darker tone, and the sustain pedal works. Samples: Salamander Grand by Alexander Holm, CC BY 3.0.", a, juce::Justification::topLeft, 5); return; }
    if (! i || ! i->sample) { g.setColour (col::dim); g.setFont (sans (14)); g.drawText ("Empty slot. Load or drop a sample, record one, or add a synth", wave, juce::Justification::centred); return; }
    const double n = i->sample->length(); const float mid = (float) wave.getCentreY(), h = (float) wave.getHeight() * 0.46f;
    auto xOf = [&] (double f) { return wave.getX() + (int) (f * wave.getWidth()); };
    if (i->loop != loopOff && i->slices.empty()) { g.setColour (col::vol.withAlpha (0.14f)); g.fillRect (xOf (i->loopStart), wave.getY(), xOf (i->loopEnd) - xOf (i->loopStart), wave.getHeight()); }
    g.setColour (col::inst);
    for (int x = 0; x < wave.getWidth(); ++x) { const auto r = i->sample->range (x * n / wave.getWidth(), (x + 1) * n / wave.getWidth()); g.fillRect ((float) (wave.getX() + x), mid - r.second * h, 1.0f, std::max (1.0f, (r.second - r.first) * h)); }
    g.setFont (sans (11));
    if (! i->slices.empty())
        for (size_t s = 0; s < i->slices.size(); ++s) { const int x = xOf (i->slices[s] / n); const int to = s + 1 < i->slices.size() ? xOf (i->slices[s + 1] / n) : wave.getRight(); if (s < 128 && glow[s] > 0) { g.setColour (col::fx.withAlpha (0.45f * glow[s])); g.fillRect (x, wave.getY(), to - x, wave.getHeight()); }
            g.setColour (col::fx); g.fillRect (x, wave.getY(), 1, wave.getHeight()); if (to - x >= 22) { g.setColour (col::text); g.drawText (juce::MidiMessage::getMidiNoteName (kSliceBase + (int) s, true, true, 4), x + 3, wave.getY() + 2, to - x - 3, 12, juce::Justification::centredLeft); } }
    else
    {
        g.setColour (Colour (0xaa000000)); g.fillRect (wave.getX(), wave.getY(), xOf (i->start) - wave.getX(), wave.getHeight()); g.fillRect (xOf (i->end), wave.getY(), wave.getRight() - xOf (i->end), wave.getHeight());
        g.setColour (col::play); g.fillRect (xOf (i->start), wave.getY(), 2, wave.getHeight()); g.fillRect (xOf (i->end) - 2, wave.getY(), 2, wave.getHeight());
        if (i->loop != loopOff) { g.setColour (col::vol); g.fillRect (xOf (i->loopStart), wave.getY(), 2, wave.getHeight()); g.fillRect (xOf (i->loopEnd) - 2, wave.getY(), 2, wave.getHeight()); }
        for (int k = 0; k < (i->loop != loopOff ? 4 : 2); ++k) if (at4[(size_t) k] >= 0) { const float x = (float) xOf (at4[(size_t) k]); g.setColour (juce::Colours::white); g.fillRect (x - 1, (float) wave.getY(), 2.0f, (float) wave.getHeight()); juce::Path tri; const float y = k < 2 ? (float) wave.getY() : (float) wave.getBottom(), d = k < 2 ? 7.0f : -7.0f; tri.addTriangle (x - 5, y, x + 5, y, x, y + d); g.fillPath (tri); } // where an LFO or automation has it now
    }
}
void lfoPointsMenu (Processor& p, int inst, int pad, juce::Component* at)
{
    PopupMenu m; const auto& all = p.song().instruments; if (inst < 0 || inst >= (int) all.size() || ! all[(size_t) inst]) return; const auto& x = *all[(size_t) inst]; m.addSectionHeader ("Move with an LFO"); const auto& ls = p.song().lfos;
    auto item = [&] (const char* name, int what)
    {
        PopupMenu q; bool any = false; for (int k = 0; k < (int) ls.size(); ++k) { const bool on = p.pointsMoved (k, inst, pad, what); any |= on; q.addItem (ls[(size_t) k].name + "  " + ls[(size_t) k].shape.name, true, on, [&p, k, inst, pad, what] { p.movePoints (k, inst, pad, what); p.lfoSel = k; }); }
        if (! ls.empty()) q.addSeparator(); q.addItem ("New LFO", ls.size() < (size_t) kLfos, false, [&p, inst, pad, what] { const int k = p.newLfo ("Sine"); p.movePoints (k, inst, pad, what); if (p.openLfo) p.openLfo(); }); m.addSubMenu (name, q, true, nullptr, any);
    };
    if (pad < 0 && ! x.slices.empty()) m.addItem ("With slices on, each slice has a start and end of its own", false, false, [] {});
    else { item ("Start", Processor::pntStart); item ("End", Processor::pntEnd); item ("Start and end together", Processor::pntBoth); if (pad < 0) { m.addSeparator(); item ("Loop start", Processor::pntLoopStart); item ("Loop end", Processor::pntLoopEnd); item ("The whole loop", Processor::pntLoop); } }
    m.addSeparator(); m.addItem ("Show the LFOs", [&p] { if (p.openLfo) p.openLfo(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (at));
}
void SamplerView::audition (int note)
{
    auto off = [this] { if (sounding >= 0) p.keys.addMessageToQueue (juce::MidiMessage::noteOff (1, sounding).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001)); sounding = -1; };
    off(); if (note < 0 || p.engine.recording) return;
    sounding = note; p.keys.addMessageToQueue (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001));
}
void SamplerView::mouseDown (const juce::MouseEvent& e)
{
    if (auto* ed = getParentComponent()) ed->grabKeyboardFocus();
    drag = -1;
    if (list.contains (e.getPosition()))
    {
        if (const int k = rowAt (e.y); chanBox (k).contains (e.getPosition()) && k < (int) p.song().instruments.size() && p.song().instruments[(size_t) k])
        {
            held = -1; if (p.linkLfo >= 0) { p.addLfoTarget (std::exchange (p.linkLfo, -1), p.ui.track, routeKey (k)); p.sendChangeMessage(); return; } if (e.mods.isAltDown()) { if (onAutomate) onAutomate (routeKey (k)); return; }
            if (e.mods.isPopupMenu()) channelMenu (k); else editChannel (k); return;
        }
        before = p.ui.inst; p.selectInstrument (top + (e.y - list.getY()) / 20); held = e.mods.isPopupMenu() || ! inst() ? -1 : p.ui.inst;
        if (e.mods.isPopupMenu())
        {
            PopupMenu m; const int i = p.ui.inst; const bool on = inst() != nullptr;
            m.addItem ("Load sample...", [this] { load(); }); m.addItem (on ? "Replace with..." : "Put something here...", [this] { newMenu (true); }); m.addItem ("Hear instruments when you click them", true, hears(), [this] { hearB.triggerClick(); });
            m.addItem ("Rename...", on, false, [this, i] { ask ("Instrument name", {}, inst()->name, [this, i] (String s) { p.editInstrument (i, [&] (Instrument& x) { x.name = s; }); }); });
            m.addItem ("Duplicate", on, false, [this] { p.addInstrument (std::make_shared<Instrument> (*inst())); });
            { auto pads = carry::padMenu (p, i); m.addSubMenu ("Put it on a drum pad", pads, on && pads.getNumItems() > 0); }
            m.addItem ("The channel it plays on...", on, false, [this, i] { channelMenu (i); });
            m.addItem ("Move up  (Alt+Shift+Up)", i > 0, false, [this, i] { p.moveInstrument (i, i - 1); }); m.addItem ("Move down  (Alt+Shift+Down)", i < kMaxInst - 1, false, [this, i] { p.moveInstrument (i, i + 1); });
            m.addItem ("Remove", on, false, [this, i] { p.removeInstrument (i); });
            m.showMenuAsync (PopupMenu::Options());
        }
        else if (auto* i = inst(); i != nullptr && hears()) audition (i->rack ? i->rack->notes[(size_t) pads.sel] : i->slices.empty() ? i->root : kSliceBase);
        return;
    }
    const auto* i = inst(); if (! i || ! i->sample || p.rec.state != Processor::recIdle || ! wave.contains (e.getPosition())) return;
    const double at = (double) (e.x - wave.getX()) / wave.getWidth();
    if (e.mods.isPopupMenu()) return waveMenu (at);
    const double grab = 7.0 / wave.getWidth();
    if (! i->slices.empty())
    {
        const double n = i->sample->length(); int hit = 0;
        for (size_t s = 0; s < i->slices.size(); ++s) { const double x = i->slices[s] / n; if (s > 0 && std::abs (x - at) < grab) { drag = 10 + (int) s; p.pushUndo(); return; } if (x <= at) hit = (int) s; }
        return audition (kSliceBase + hit);
    }
    const double m[] = { i->start, i->end, i->loopStart, i->loopEnd };
    for (int k = 0; k < (i->loop != loopOff ? 4 : 2); ++k) if (std::abs (m[k] - at) < grab) drag = k; // loop marks win when stacked
    const bool alt = e.mods.isAltDown(); if (drag >= 0 && (alt || p.linkLfo >= 0)) { const int key = pointKey (p.ui.inst, std::exchange (drag, -1)); if (alt) { if (onAutomate) onAutomate (key); } else { p.addLfoTarget (std::exchange (p.linkLfo, -1), p.ui.track, key); p.sendChangeMessage(); } return; } // as on any other control
    if (drag >= 0) p.touch (p.ui.track, pointKey (p.ui.inst, drag), true); else if (hears()) audition (i->root);
}
// On the middle of a rack's name: onto one of its pads. Near its edges, and on any other name: a new place in the list.
bool SamplerView::ontoRack (const SourceDetails& d) const
{
    const int from = carry::slotOf (d.description), k = rowAt (d.localPosition.y), y = (d.localPosition.y - list.getY()) % 20; const auto& all = p.song().instruments; if (from < 0) return true;
    return k != from && k < (int) all.size() && all[(size_t) k] && all[(size_t) k]->rack && from < (int) all.size() && all[(size_t) from] && ! all[(size_t) from]->rack && y >= 6 && y < 14;
}
juce::Rectangle<int> SamplerView::chanBox (int slot) const { return Rectangle<int> (list.getRight() - kChanW + 2, list.getY() + (slot - top) * 20 + 2, kChanW - 6, 16).getIntersection (list); }
void SamplerView::editChannel (int slot)
{
    const auto& all = p.song().instruments; if (slot < 0 || slot >= (int) all.size() || ! all[(size_t) slot]) return; const auto& in = *all[(size_t) slot]; typing = std::make_unique<juce::TextEditor>(); auto* t = typing.get(); t->setInputRestrictions (2, "0123456789"); t->setFont (sans (13)); t->setIndents (4, 0); t->setBorder ({}); t->setJustification (juce::Justification::centred); t->setColour (juce::TextEditor::backgroundColourId, col::bg);
    t->setText (p.song().has (in.out) ? String (p.song().posOf (in.out) + 1) : String(), false); t->setTooltip ("The channel this instrument plays on. Empty: the one its notes are on, and for your keyboard the one you are on."); addAndMakeVisible (*t); t->setBounds (chanBox (slot)); t->selectAll(); t->grabKeyboardFocus();
    auto done = [this, slot] (bool keep)
    {
        if (! typing) return; const int n = typing->getText().getIntValue(); std::shared_ptr<juce::TextEditor> old (typing.release()); removeChildComponent (old.get()); juce::MessageManager::callAsync ([old] {}); // it is still in the middle of telling us
        if (keep) { if (n > (int) p.song().layout.size()) tell ("No channel " + String (n), "This song has " + String ((int) p.song().layout.size()) + " channels."); else p.setInstrumentChannel (slot, n - 1); } if (auto* ed = getParentComponent()) ed->grabKeyboardFocus(); repaint();
    };
    t->onReturnKey = [done] { done (true); }; t->onFocusLost = [done] { done (true); }; t->onEscapeKey = [done] { done (false); };
}
void SamplerView::channelMenu (int slot)
{
    const auto& s = p.song(); if (slot < 0 || slot >= (int) s.instruments.size() || ! s.instruments[(size_t) slot]) return; const int now = s.instruments[(size_t) slot]->out, key = routeKey (slot); PopupMenu m; m.addSectionHeader (s.instruments[(size_t) slot]->name + " plays on"); m.addItem ("The channel its notes are on", true, ! s.has (now), [this, slot] { p.setInstrumentChannel (slot, -1); });
    for (int k = 0; k < (int) s.layout.size(); ++k) m.addItem (String (k + 1) + "  " + s.tracks[(size_t) s.layout[(size_t) k]].name, true, now == s.layout[(size_t) k], [this, slot, k] { p.setInstrumentChannel (slot, k); });
    PopupMenu q; bool any = false;
    for (int k = 0; k < (int) s.lfos.size(); ++k) { bool on = false; for (auto& x : s.lfos[(size_t) k].to) on |= x.key == key; any |= on; q.addItem (s.lfos[(size_t) k].name + "  " + s.lfos[(size_t) k].shape.name, true, on, [this, k, on, key] { if (on) p.edit ([&] (Song& z) { std::erase_if (z.lfos[(size_t) k].to, [&] (auto& x) { return x.key == key; }); }); else p.addLfoTarget (k, p.ui.track, key); p.lfoSel = k; p.sendChangeMessage(); }); }
    if (! s.lfos.empty()) q.addSeparator(); q.addItem ("New LFO", s.lfos.size() < (size_t) kLfos, false, [this, key] { const int k = p.newLfo ("Sine"); p.addLfoTarget (k, p.ui.track, key); if (p.openLfo) p.openLfo(); }); m.addSeparator(); m.addSubMenu ("Move it with an LFO", q, true, nullptr, any); m.addItem ("Automate it...", [this, key] { if (onAutomate) onAutomate (key); }); m.showMenuAsync (PopupMenu::Options());
}
void SamplerView::itemDropped (const SourceDetails& d)
{
    const auto at = d.localPosition; if (! carry::isOurs (d.description)) return filesDropped (juce::StringArray (d.description.toString()), at.x, at.y);
    const bool onto = ontoRack (d); const int from = carry::slotOf (d.description); dropAt = -1; repaint(); if (list.contains (at) && from >= 0 && ! onto) { const auto& all = p.song().instruments; int last = (int) all.size() - 1; while (last > 0 && ! all[(size_t) last]) --last; p.moveInstrument (from, std::min (last, rowAt (at.y))); return; } // a new place in the list
    carry::toSlot (p, d.description, list.contains (at) ? juce::jlimit (0, kMaxInst - 1, top + (at.y - list.getY()) / 20) : -1);
}
void SamplerView::itemDragMove (const SourceDetails& d) // over the name of a rack: it opens, so that a pad can be reached
{
    const bool in = carry::isOurs (d.description) && list.contains (d.localPosition); const int was = dropAt; dropAt = -1; if (! in) { if (was >= 0) repaint(); return; } const int k = rowAt (d.localPosition.y); const auto& all = p.song().instruments;
    carried = carry::slotOf (d.description); dropOnto = ontoRack (d); if (k != carried) dropAt = k; repaint();
    if (const auto now = juce::Time::getMillisecondCounter(); now - scrolled > 140) { const int y = d.localPosition.y - list.getY(); if (y < 4 && top > 0) { scrolled = now; showSlots (top - 1); } else if (y > list.getHeight() - 4) { scrolled = now; showSlots (top + 1); } } // at the edge the list moves on
    if (dropOnto && k != p.ui.inst && k < (int) all.size() && all[(size_t) k] && all[(size_t) k]->rack) p.selectInstrument (k);
}
void SamplerView::mouseDrag (const juce::MouseEvent& e)
{
    if (held >= 0)
    {
        if (e.getDistanceFromDragStart() < 8) return; const int k = std::exchange (held, -1); const auto& all = p.song().instruments; if (k >= (int) all.size() || ! all[(size_t) k]) return; if (sounding >= 0) audition (-1);
        carry::start (*this, carry::instrument (k), String (k).paddedLeft ('0', 2) + "  " + all[(size_t) k]->name); if (before >= 0 && before != k && before < (int) all.size() && all[(size_t) before] && all[(size_t) before]->rack) p.selectInstrument (before); return; // the rack that was open stays open, to drop it on
    }
    if (drag < 0) return;
    const double at = juce::jlimit (0.0, 1.0, (double) (e.x - wave.getX()) / wave.getWidth());
    if (drag < 10) { p.setParam (p.ui.track, pointKey (p.ui.inst, drag), (float) at); repaint (wave); return; }
    p.editInstrument (p.ui.inst, [&] (Instrument& i)
    {
        if (drag >= 10) { const auto s = (size_t) drag - 10; if (s >= i.slices.size()) return; const int n = i.sample->length(), hi = s + 1 < i.slices.size() ? i.slices[s + 1] : n; i.slices[s] = juce::jlimit (i.slices[s - 1] + 64, std::max (i.slices[s - 1] + 64, hi - 64), (int) (at * n)); }
    }, false);
}
void SamplerView::mouseUp (const juce::MouseEvent&) { held = -1; if (drag >= 0 && drag < 10) p.touch (p.ui.track, pointKey (p.ui.inst, drag), false); drag = -1; if (sounding >= 0) audition (-1); }
void SamplerView::showSlots (int from) { const int room = std::max (1, list.getHeight() / 20); top = juce::jlimit (0, std::max (0, kMaxInst - room), from); slotBar.setCurrentRange (top, room, juce::dontSendNotification); repaint(); }
void SamplerView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (list.contains (e.getPosition())) showSlots (top + (w.deltaY > 0 ? -2 : 2)); }
void SamplerView::filesDropped (const juce::StringArray& given, int x, int y)
{
    juce::StringArray fs; for (auto& f : given) if (isFont (f)) openFont (juce::File (f), given.size() == 1 && list.contains (x, y) ? juce::jlimit (0, kMaxInst - 1, top + (y - list.getY()) / 20) : -1); else fs.add (f); if (fs.isEmpty()) return;
    { juce::StringArray m; for (auto& f : fs) if (isMidiFile (f)) m.add (f); if (! m.isEmpty()) return dropMidi (p, m, p.ui.track); }
    if (fs.size() == 1) // onto a slot, or onto the waveform to replace what is there
        if (const int slot = list.contains (x, y) ? top + (y - list.getY()) / 20 : wave.contains (x, y) && ! (inst() && (inst()->synth || inst()->lib || inst()->plugin || inst()->rack)) ? p.ui.inst : -1; slot >= 0 && slot < kMaxInst)
        {
            if (auto i = soundIn (juce::File (fs[0]))) p.replaceInstrument (slot, i); else tell ("Could not load", juce::File (fs[0]).getFileName());
            return;
        }
    for (auto& f : fs) if (auto s = loadAudioFile (juce::File (f))) p.addInstrument (makeInstrument (s));
}
void SamplerView::load()
{
    chooser = std::make_unique<juce::FileChooser> ("Load samples", juce::File(), audioWildcard() + ";" + kFonts);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this] (const juce::FileChooser& c)
    {
        bool first = true;
        for (auto& f : c.getResults())
        {
            if (isFont (f.getFullPathName())) { openFont (f, -1); continue; } auto s = loadAudioFile (f); if (! s) { if (const auto i = soundIn (f); i && p.emptySlot (p.ui.inst) >= 0) p.replaceInstrument (p.emptySlot (p.ui.inst), i); else tell ("Could not load", f.getFileName()); continue; }
            if (std::exchange (first, false)) loadBeside (s); // each in an empty slot; Replace beside it is for the selected one
            else p.addInstrument (makeInstrument (s));
        }
    });
}
void SamplerView::sliceMenu()
{
    if (! inst() || ! inst()->sample) return;
    PopupMenu m; m.addSectionHeader ("Slice");
    m.addItem ("At the hits (transients)", [this] { p.editInstrument (p.ui.inst, [this] (Instrument& i) { i.slices = pickHits (hitsOf (i.sample), sense.value); }); });
    for (int n : { 4, 8, 16, 32, 64 }) m.addItem (String (n) + " equal slices", [this, n] { p.editInstrument (p.ui.inst, [n] (Instrument& i) { i.slices.clear(); for (int s = 0; s < n; ++s) i.slices.push_back ((int) ((juce::int64) i.sample->length() * s / n)); }); });
    { PopupMenu to; const int from = p.ui.inst; to.addItem ("A new drum rack", [this, from]
        {
            const int slot = p.emptySlot (-1); if (slot < 0) return tell ("No empty slot", "Remove an instrument first."); auto i = std::make_shared<Instrument> (*makeRack (false)); auto r = std::make_shared<Rack> (*i->rack); r->home = p.ui.track; const auto& src = *p.song().instruments[(size_t) from]; wave::slicesToPads (src, *r); i->rack = r; i->name = src.name + " rack";
            p.edit ([&] (Song& s) { if (slot >= (int) s.instruments.size()) s.instruments.resize ((size_t) slot + 1); s.instruments[(size_t) slot] = i; }); p.selectInstrument (slot);
        });
      const auto& all = p.song().instruments; for (int k = 0; k < (int) all.size(); ++k) if (all[(size_t) k] && all[(size_t) k]->rack) to.addItem ("Replace the sounds on " + hex2 (k) + "  " + all[(size_t) k]->name, [this, from, k] { const auto src = p.song().instruments[(size_t) from]; p.editInstrument (k, [&] (Instrument& i) { auto r = std::make_shared<Rack> (*i.rack); wave::slicesToPads (*src, *r); i.rack = r; }); p.selectInstrument (k); });
      m.addSeparator(); m.addSubMenu ("Slices to drum rack", to, ! inst()->slices.empty()); m.addSeparator(); }
    m.addItem ("Remove slices", ! inst()->slices.empty(), false, [this] { p.editInstrument (p.ui.inst, [] (Instrument& i) { i.slices.clear(); }); });
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (sliceB));
}
void SamplerView::waveMenu (double at)
{
    PopupMenu m; const int k = p.ui.inst; m.addItem ("Open the sample editor", [this] { editSample (p); }); m.addSeparator();
    auto process = [this, k] (std::function<void (juce::AudioBuffer<float>&)> f) { return [this, k, f] { p.editInstrument (k, [&] (Instrument& i) { auto d = std::make_shared<SampleData> (*i.sample); f (d->audio); d->buildPeaks(); i.sample = d; }); }; };
    m.addItem ("Add slice here", (int) inst()->slices.size() < kMaxSlices, false, [this, k, at] { p.editInstrument (k, [at] (Instrument& i) { if (i.slices.empty()) i.slices.push_back (0); i.slices.push_back ((int) (at * i.sample->length())); std::sort (i.slices.begin(), i.slices.end()); }); });
    m.addItem ("Remove nearest slice", inst()->slices.size() > 1, false, [this, k, at] { p.editInstrument (k, [at] (Instrument& i) { const double x = at * i.sample->length(); auto b = std::min_element (i.slices.begin() + 1, i.slices.end(), [x] (int a, int c) { return std::abs (a - x) < std::abs (c - x); }); i.slices.erase (b); }); });
    m.addSeparator();
    m.addItem ("Normalise", process ([] (juce::AudioBuffer<float>& b) { const float x = b.getMagnitude (0, b.getNumSamples()); if (x > 0) b.applyGain (1.0f / x); }));
    m.addItem ("Reverse audio", process ([] (juce::AudioBuffer<float>& b) { b.reverse (0, b.getNumSamples()); }));
    m.addItem ("Crop to start and end marks", inst()->slices.empty(), false, [this, k] { p.editInstrument (k, [] (Instrument& i)
    {
        const int a = (int) (i.start * i.sample->length()), n = std::max (64, (int) (i.end * i.sample->length()) - a); if (a + n > i.sample->length()) return;
        auto d = std::make_shared<SampleData>(); d->name = i.sample->name; d->rate = i.sample->rate; d->audio.setSize (i.sample->audio.getNumChannels(), n);
        for (int c = 0; c < d->audio.getNumChannels(); ++c) d->audio.copyFrom (c, 0, i.sample->audio, c, a, n);
        const double w = i.end - i.start; i.loopStart = juce::jlimit (0.0, 1.0, (i.loopStart - i.start) / w); i.loopEnd = juce::jlimit (i.loopStart + 0.0005, 1.0005, (i.loopEnd - i.start) / w);
        d->buildPeaks(); i.sample = d; i.start = 0; i.end = 1;
    }); });
    m.showMenuAsync (PopupMenu::Options());
}

// ---------------------------------------------------------------- main window
// ---------------------------------------------------------------- selected channel
ChannelView::ChannelView (Processor& pr, PatternView& v) : p (pr), view (v)
{
    addAndMakeVisible (port); port.setViewedComponent (&inner, false); port.setScrollBarThickness (9); auto add = [this] (juce::Component& c) { inner.addAndMakeVisible (c); };
    static const char* help[] = { "Track volume", "Left and right", "Track filter: low-pass cutoff", "Track filter: resonance", "Shifts every note on the track, in semitones", "Where in the sample each note starts: 0% is the beginning, 50% is half way in. Samples only, not synths. Automate it to chop through a break",
        "Speed of this track's own clock", "Stereo width: 0% is mono, 100% leaves it alone, 200% is extra wide", "Front to back: 0% in front of you, 100% behind. True 5.1 in hosts that offer six channels and in WAV export; on two speakers it is simulated", "How loud this channel's SuperCollider code is. At zero, an FX cell has no effect", "Clean guitar on the left, synth on the right, both at full in the middle. Alt+click to automate it" };
    for (int i = 0; i < kParams; ++i)
    {
        auto& k = knobs[(size_t) i]; add (k); k.name = i == pCode ? "Code level" : i == pGuitar ? "Clean / synth" : paramName (i); k.reset = paramDefault (i); k.centred = i == pPan || i == pPitch || i == pTempo || i == pWidth; k.text = [i] (float x) { return paramText (i, x); }; k.setTooltip (help[i]);
        k.onTouch = [this, i] (bool d) { p.touch (p.ui.track, i, d); if (! d) view.resized(); }; k.onChange = [this, i] (float x) { p.setParam (p.ui.track, i, x); }; k.onMenu = [this, i] { view.automationMenu (p.ui.track, i); };
    }
    for (auto* k : { &level, &codeLevel }) { add (*k); k->reset = 0.8f; k->text = [] (float x) { return paramText (pVolume, x); }; k->onTouch = [this] (bool d) { if (d) p.pushUndo(); }; }
    level.name = "Master volume"; level.onMenu = [this] { view.automationMenu (p.ui.track, kMasterVolKey); }; level.onTouch = [this] (bool d) { p.touch (p.ui.track, kMasterVolKey, d); }; level.onChange = [this] (float x) { p.setParam (p.ui.track, kMasterVolKey, x); }; codeLevel.name = "Code level"; codeLevel.onChange = [this] (float x) { p.edit ([=] (Song& s) { s.master.codeLevel = x; }, false); };
    add (name); name.setFont (sans (15)); name.setJustification (juce::Justification::centredLeft); name.setSelectAllWhenFocused (true); auto rename = [this] { if (! p.ui.master && name.getText().trim() != p.song().tracks[(size_t) p.ui.track].name) p.edit ([this, n = name.getText().trim()] (Song& s) { s.tracks[(size_t) p.ui.track].name = n; }); }; name.onFocusLost = rename; name.onReturnKey = [this, rename] { rename(); if (auto* e = findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); };
    for (auto* b : { &toNotes, &keyb, &twinTime, &twinShift, &clock, &sync, &mute, &solo, &arm, &src, &both, &mon, &trig, &twin, &stay, &wrap, &send, &to, &gs, &gsBypass, &gsNotes, &gsPatch, &gsOpen, &gsLive, &gsPlays }) add (*b);
    gsLive.setTooltip ("Your guitar works as a keyboard: each note that you pick plays an instrument right away. Off, nothing listens and it takes no CPU"); gsLive.onClick = [this] { p.edit ([this] (Song& s) { auto& b = s.tracks[(size_t) p.ui.track].synth.live; b = ! b; }); refresh(); }; gsPlays.setTooltip ("What your guitar plays: any instrument, a sampler, drum rack, piano, synth or VST"); gsPlays.onClick = [this] { playsMenu(); }; gsOpen.setTooltip ("The guitar synth step by step: what it hears, its sounds, and a short lesson"); gsOpen.onClick = [this] { openWindow (p, guitarWindow); };
    add (sense); sense.name = "Sensitivity"; sense.reset = 0.5f; sense.text = [] (float v) { return String (juce::roundToInt (v * 100)) + "%"; }; sense.setTooltip ("How softly you can pick and still start a note. Lower it when hum or a loose string sets off notes"); sense.onTouch = [this] (bool d) { if (d) p.pushUndo(); }; sense.onChange = [this] (float v) { p.edit ([this, v] (Song& s) { s.tracks[(size_t) p.ui.track].synth.sense = v; }, false); };
    gs.setTooltip ("Your guitar plays a synth: the input that you hear on this track, and the guitar in its twinlane"); gs.onClick = [this] { synthOn (! p.song().tracks[(size_t) p.ui.track].synth.on); };
    gsBypass.setTooltip ("On: only your clean guitar, right away, with every setting kept"); gsBypass.onClick = [this] { p.edit ([this] (Song& s) { auto& b = s.tracks[(size_t) p.ui.track].synth.bypass; b = ! b; }); };
    gsNotes.setTooltip ("Guitar: the recorded guitar plays the synth, and its notes in the grid are only written down. Notes: the notes in the grid play it, so you can change them"); gsNotes.onClick = [this] { p.edit ([this] (Song& s) { auto& b = s.tracks[(size_t) p.ui.track].synth.byNotes; b = ! b; }); };
    gsPatch.setTooltip ("Which synth the guitar plays, and new ones"); gsPatch.onClick = [this] { synthMenu(); };
    auto flip = [this] (bool Track::* m) { return [this, m] { p.edit ([=, t = (size_t) p.ui.track] (Song& s) { s.tracks[t].*m = ! (s.tracks[t].*m); }); }; };
    clock.onClick = [this] { view.clockMenu (p.ui.track); }; twinTime.onClick = [this] { view.timeMenu (p.ui.track); }; twinShift.onClick = [this] { p.edit ([this] (Song& s) { auto& x = s.tracks[(size_t) p.ui.track]; x.shiftTwin (! x.twinShifts()); }); }; twinShift.setTooltip ("On: the audio in the twinlane shifts with the track's tempo. Off: it plays at the speed it was recorded at, whatever the track does"); twinTime.setTooltip ("Whether the audio in the twinlane follows the tempo or stays the same, and at what fraction of the tempo it runs"); sync.onClick = flip (&Track::sync); solo.onClick = flip (&Track::solo); trig.onClick = flip (&Track::triggers); twin.onClick = flip (&Track::audio); toNotes.onClick = [this] { if (p.codeRecording (p.ui.track)) p.recordCode (p.ui.track, -1); p.setArmed (p.ui.track, false); }; auto rec = [this] (bool own) { return [this, own] { const int t = p.ui.track; if (p.codeRecording (t)) p.recordCode (t, -1); if (p.song().tracks[(size_t) t].recordOwnOutput != own) p.edit ([=] (Song& s) { s.tracks[(size_t) t].recordOwnOutput = own; }); p.setArmed (t, true); }; }; arm.onClick = rec (true); src.onClick = [this, input = rec (false)] { const int t = p.ui.track; if (p.song().tracks[(size_t) t].recordNotes) p.edit ([t] (Song& s) { s.tracks[(size_t) t].recordNotes = false; }); input(); }; both.onClick = [this] { const int t = p.ui.track; if (p.codeRecording (t)) p.recordCode (t, -1); p.recordGuitar (t, true); };
    both.setTooltip ("While recording, your guitar goes into the twinlane, and the notes you play are written in the note lane when the take ends. Needs the plug-in Mercy Suite");
    toNotes.setTooltip ("While recording, what you play is written as notes in the note lane"); keyb.setTooltip ("Which MIDI keyboard or pads play this track. Give a device to a track and it plays there whatever is selected"); keyb.onClick = [this] { keyboardMenu(); };
    mute.onClick = [this] { p.edit ([this] (Song& s) { auto& m = p.ui.master ? s.master.mute : s.tracks[(size_t) p.ui.track].mute; m = ! m; }); }; mon.onClick = [this] { auto& m = p.engine.monitor[(size_t) p.ui.track]; m = ! m; refresh(); };
    auto over = [this] (int o) { return [this, o] { p.edit ([=, t = (size_t) p.ui.track] (Song& s) { s.tracks[t].overflow = o; }); }; }; stay.onClick = over (ovStay); wrap.onClick = over (ovWrap); send.onClick = over (ovSend); to.onClick = [this] { view.sendMenu (p.ui.track); };
    clock.setTooltip ("This track's tempo, as a multiple of the master or its own BPM"); sync.setTooltip ("On: this track restarts with the master pattern. Off: it runs free"); arm.setTooltip ("While recording, the sound of this track goes into its twinlane as audio: what you play, its notes and its code"); src.setTooltip ("While recording, your audio input goes into this track's twinlane"); mon.setTooltip ("Hear your input through this track");
    trig.setTooltip ("Play the note lane"); twin.setTooltip ("Play the twinlane: the audio beside the notes"); stay.setTooltip ("Audio past the end of the pattern is cut off"); wrap.setTooltip ("Audio past the end of the pattern comes back round at its start"); send.setTooltip ("Audio past the end of the pattern plays on in another block"); to.setTooltip ("Which block it goes to");
}
void ChannelView::refresh()
{
    const bool m = p.ui.master; const auto& t = p.song().tracks[(size_t) p.ui.track]; auto on = [] (Btn& b, bool v) { b.setToggleState (v, juce::dontSendNotification); };
    for (auto& k : knobs) k.setVisible (! m); for (auto* b : { &toNotes, &keyb, &twinTime, &twinShift, &clock, &sync, &solo, &arm, &src, &both, &mon, &trig, &twin, &stay, &wrap, &send, &to, &gs, &gsLive }) b->setVisible (! m); { const auto& y = t.synth; const bool open = ! m && y.on; for (auto* c : std::initializer_list<juce::Component*> { &gsBypass, &gsNotes, &gsPatch, &gsOpen, &sense, &knobs[pGuitar] }) c->setVisible (open); on (gs, y.on); on (gsBypass, y.bypass); on (gsNotes, y.byNotes); gsNotes.setButtonText (y.byNotes ? "Replay: notes" : "Replay: guitar"); const auto& is = p.song().instruments; const bool there = y.inst >= 0 && y.inst < (int) is.size() && is[(size_t) y.inst] && is[(size_t) y.inst]->synth; gsPatch.setButtonText (there ? "Patch: " + String (y.inst).paddedLeft ('0', 2) + " " + is[(size_t) y.inst]->name : String ("Choose a patch...")); sense.setVisible (! m && (y.on || y.live)); gsPlays.setVisible (! m && y.live); on (gsLive, y.live); { const int k = y.plays >= 0 ? y.plays : p.ui.inst; const bool is2 = k >= 0 && k < (int) is.size() && is[(size_t) k]; gsPlays.setButtonText (String (y.plays < 0 ? "Plays the selected: " : "Plays: ") + (is2 ? String (k).paddedLeft ('0', 2) + " " + is[(size_t) k]->name : String ("empty slot"))); } if (! sense.held) sense.set (y.sense); } level.setVisible (m); codeLevel.setVisible (m);
    name.setEnabled (! m); if (! name.hasKeyboardFocus (true)) name.setText (m ? String ("Master") : t.name, false); on (mute, m ? p.song().master.mute : t.mute);
    clock.setButtonText (t.ownBpm ? "Own tempo: " + String (t.bpm, 2) + " bpm" : "Tempo: master x " + String (t.num) + (t.den > 1 ? "/" + String (t.den) : String()) + " = " + String (p.song().bpm * t.ratio (p.song().bpm), 1) + " bpm");
    twinTime.setButtonText (String ("Twinlane: ") + (t.twinStay ? "stays the same" : "follows the tempo") + (t.twinOwn ? ", " + String (t.twinNum) + ":" + String (t.twinDen) : ", with the notes") + (t.twinStay && ! t.twinOwn ? "" : t.stretch == stTape ? ", like tape" : t.stretch == stDrums ? ", drums" : ""));
    on (sync, t.sync); on (twinShift, t.twinShifts()); on (solo, t.solo); { const bool a = p.engine.armed[(size_t) p.ui.track]; on (toNotes, ! a); on (arm, a && t.recordOwnOutput && ! t.recordCode); on (src, a && ! t.recordOwnOutput && ! t.recordCode && ! t.recordNotes); on (both, a && t.recordsNotes()); } { juce::StringArray by; for (auto& b : p.song().boards) if (b.track == p.ui.track) by.add (b.name + (p.keyboardThere (b.name) ? "" : " (not connected)")); keyb.setButtonText (by.isEmpty() ? String ("Played by: any keyboard") : "Played by: " + by.joinIntoString (", ")); on (keyb, ! by.isEmpty()); } on (mon, p.engine.monitor[(size_t) p.ui.track]); on (trig, t.triggers); on (twin, t.audio);
    on (stay, t.overflow == ovStay); on (wrap, t.overflow == ovWrap); on (send, t.overflow == ovSend); to.setButtonText (t.sendTo == 0 ? String ("to next") : "to " + String (t.sendTo) + (t.sendToEnd ? " end" : " start")); to.setEnabled (t.overflow == ovSend);
    tick(); resized(); repaint();
}
void ChannelView::tick()
{
    if (p.ui.master) { const auto& m = p.song().master; if (! level.held) { float x = m.level; const bool moved = p.shown (kMasterVolKey, x); level.set (x, moved); } if (! codeLevel.held) codeLevel.set (m.codeLevel); return; }
    const auto t = (size_t) p.ui.track; const auto& cs = p.pattern().tracks[t].curves; const bool pl = p.engine.playing; { const float h = p.song().tracks[t].synth.live ? p.engine.played[t].load() : 0.0f; const String s = h > 0 ? "Guitar plays notes:  " + noteName (juce::roundToInt (h)) : String ("Guitar plays notes"); if (s != gsLive.getButtonText()) gsLive.setButtonText (s); } if (p.song().tracks[t].synth.on) { const float h = p.engine.heard[t]; const int note = juce::roundToInt (h), ct = juce::roundToInt ((h - (float) note) * 100); const String s = h <= 0 ? String ("Guitar synth") : "Guitar synth:  " + noteName (note) + (ct == 0 ? String() : (ct > 0 ? "  +" : "  ") + String (ct)); if (s != gs.getButtonText()) gs.setButtonText (s); } else if (gs.getButtonText() != "Guitar synth") gs.setButtonText ("Guitar synth");
    for (size_t i = 0; i < kParams; ++i) if (! knobs[i].held) { float x = pl && ! cs[i].empty() ? p.engine.live[t][i].load() : p.song().tracks[t].params[i]; const bool moved = p.lfoAt ((int) t, (int) i, x); knobs[i].set (x, moved || ! cs[i].empty()); }
}
void ChannelView::resized()
{
    port.setBounds (getLocalBounds().reduced (8, 6)); auto r = Rectangle<int> (0, 0, port.getWidth() - 10, 4000); auto row = [&] (int h) { auto q = r.removeFromTop (h); r.removeFromTop (4); return q; };
    auto split = [] (Rectangle<int> q, std::initializer_list<Btn*> bs) { const int w = (q.getWidth() - 3 * ((int) bs.size() - 1)) / (int) bs.size(); for (auto* b : bs) { b->setBounds (q.removeFromLeft (w)); q.removeFromLeft (3); } };
    auto top = row (27); if (p.ui.master) { mute.setBounds (top.removeFromRight (60)); top.removeFromRight (3); name.setBounds (top); r.removeFromTop (6); level.setBounds (row (kRow)); codeLevel.setBounds (row (kRow)); }
    else
    {
        solo.setBounds (top.removeFromRight (50)); top.removeFromRight (3); mute.setBounds (top.removeFromRight (50)); top.removeFromRight (3); name.setBounds (top);
        auto c = row (26); sync.setBounds (c.removeFromRight (136)); c.removeFromRight (3); clock.setBounds (c); split (row (26), { &trig, &twin, &mon }); { auto q = row (26); twinShift.setBounds (q.removeFromRight (136)); q.removeFromRight (3); twinTime.setBounds (q); } split (row (26), { &toNotes, &arm, &src, &both }); keyb.setBounds (row (26)); split (row (26), { &stay, &wrap, &send, &to }); gsLive.setBounds (row (26)); const auto& y = p.song().tracks[(size_t) p.ui.track].synth; if (y.live) gsPlays.setBounds (row (26)); gs.setBounds (row (26)); if (y.on) { gsOpen.setBounds (row (28)); split (row (26), { &gsBypass, &gsNotes }); gsPatch.setBounds (row (26)); knobs[pGuitar].setBounds (r.removeFromTop (kRow)); } if (y.on || y.live) sense.setBounds (r.removeFromTop (kRow)); r.removeFromTop (6);
        for (int i = 0; i < kParams; ++i) if (i != pGuitar) knobs[(size_t) i].setBounds (r.removeFromTop (kRow));
    }
    inner.setSize (port.getWidth() - 10, r.getY() + 4);
}
void ChannelView::synthOn (bool on) { switchGuitar (p, p.ui.track, on); if (on && ! settings().getBoolValue ("guitarShown", false)) { settings().setValue ("guitarShown", true); openWindow (p, guitarWindow); } refresh(); } // the first time it shows how it works
void ChannelView::playsMenu()
{
    PopupMenu m; const int t = p.ui.track, now = p.song().tracks[(size_t) t].synth.plays; auto take = [this, t] (int i) { p.edit ([=] (Song& s) { s.tracks[(size_t) t].synth.plays = i; }); refresh(); };
    m.addItem ("The instrument that is selected", true, now < 0, [take] { take (-1); }); m.addSeparator(); const auto& is = p.song().instruments; for (int i = 0; i < (int) is.size(); ++i) if (is[(size_t) i]) m.addItem (String (i).paddedLeft ('0', 2) + "  " + is[(size_t) i]->name, true, now == i, [take, i] { take (i); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (gsPlays));
}
void ChannelView::synthMenu()
{
    PopupMenu m, fresh; const int t = p.ui.track; const auto& is = p.song().instruments; const int now = p.song().tracks[(size_t) t].synth.inst; auto take = [this, t] (int i) { if (i < 0) return; p.edit ([=] (Song& s) { s.tracks[(size_t) t].synth.inst = i; }, false); p.selectInstrument (i); };
    static const char* what[] = { "locks on to your guitar (PLL)", "one and two octaves below it (PLL)", "with a fifth and an octave (PLL)", "dirty and low, and it slides from note to note (PLL)", "takes its notes from your guitar", "takes its notes from your guitar", "a square fuzz with octaves above and far below (PLL)", "octaves with a vibrato over a steady low one (PLL)" };
    m.addSectionHeader ("New patch"); for (int k = 14; k < synthPresetNames().size(); ++k) m.addItem (synthPresetNames()[k] + "   " + what[k - 14], [this, take, k] { take (p.addInstrument (makeSynth (k))); }); for (int k : { 1, 3, 4, 5, 6, 7 }) fresh.addItem (synthPresetNames()[k], [this, take, k] { take (p.addInstrument (makeSynth (k))); }); m.addSubMenu ("Other synths, played by the notes", fresh);
    bool any = false; for (int i = 0; i < (int) is.size(); ++i) if (is[(size_t) i] && is[(size_t) i]->synth) { if (! any) m.addSectionHeader ("In this song"); any = true; m.addItem (String (i).paddedLeft ('0', 2) + "  " + is[(size_t) i]->name, true, i == now, [take, i] { take (i); }); }
    m.addSeparator(); m.addItem ("Edit the patch", now >= 0, false, [this, now] { p.selectInstrument (now); if (p.openSound) p.openSound(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (gsPatch));
}
void ChannelView::keyboardMenu()
{
    controllersMenu (p, keyb);
}
void ChannelView::paint (juce::Graphics& g) { g.fillAll (col::panel); }

// ---------------------------------------------------------------- the step under the cursor
Cell* StepView::cell (PatternTrack& t) const { return &t.cell (std::min (p.ui.line, p.pattern().lines - 1), std::min (p.ui.sub / 7, p.song().tracks[(size_t) p.ui.track].cols - 1)); }
const Cell& StepView::now() const { return *cell (const_cast<PatternTrack&> (p.pattern().tracks[(size_t) p.ui.track])); }
enum { sVel, sProb, sLen, sCut, sDec, sPan, sBend, sSpeed, sDelay };
static float lenOf (float v) { return v < 0.02f ? 0.0f : std::round (0.25f * std::pow (64.0f, (v - 0.02f) / 0.98f) * 4) / 4; } // 0.25 to 16 steps
static float lenTo (float l) { return l <= 0 ? 0.0f : 0.02f + 0.98f * std::log (l / 0.25f) / std::log (64.0f); }
StepView::StepView (Processor& pr) : p (pr)
{
    struct D { const char* n; float reset; std::function<String (float)> text; const char* help; };
    const D d[] = { { "Velocity", 100 / 127.0f, [] (float v) { return String (std::max (1, juce::roundToInt (v * 127))); }, "How hard this note is played, 1 to 127.  Keys: , and ." }, { "Chance", 1, [] (float v) { return String (juce::roundToInt (v * 100)) + "%"; }, "How often this note plays.  Keys: ; and '" },
        { "Length", 0, [] (float v) { const float l = lenOf (v); return l <= 0 ? String ("to next") : String (l, 2) + (l == 1 ? " step" : " steps"); }, "How long it is held. To next: until the next note or OFF" }, { "Cutoff", 1, [] (float v) { return v >= 0.999f ? String ("open") : paramText (pCutoff, v); }, "A low-pass on this note alone" },
        { "Decay", 1, [] (float v) { return v >= 0.999f ? String ("natural") : decaySeconds (v) < 1 ? String (juce::roundToInt (decaySeconds (v) * 1000)) + " ms" : String (decaySeconds (v), 2) + " s"; }, "How fast this note dies away" }, { "Pan", 0.5f, [] (float v) { return paramText (pPan, v); }, "Where this note sits, left to right" },
        { "Bend", 0.5f, [] (float v) { const float b = std::round ((v - 0.5f) * 240) / 10; return (b > 0 ? "+" : "") + String (b, 1) + " st"; }, "Tunes this note up or down" }, { "Speed", 0, [] (float v) { return v < 0.012f ? String ("no change") : "x" + String (std::round (v * 80) / 20, 2); }, "From this step on, the track runs at this many times its tempo, until its pattern restarts" },
        { "Late by", 0, [] (float v) { return String (juce::roundToInt (v * 255)) + "/256"; }, "Pushes this note late, in parts of a step" } };
    for (int i = 0; i < 9; ++i)
    {
        auto& k = knobs[(size_t) i]; addAndMakeVisible (k); k.name = d[i].n; k.reset = d[i].reset; k.text = d[i].text; k.setTooltip (d[i].help); k.colour = col::blue; k.nameW = 62; k.valueW = 104; k.centred = i == sPan || i == sBend; k.wheel = i == sVel ? 1 / 127.0f : i == sSpeed ? 1 / 80.0f : i == sProb ? 0.05f : i == sBend ? 1 / 24.0f : 0.01f;
        k.onTouch = [this] (bool on) { if (on) p.pushUndo(); }; k.onChange = [this, i] (float v) { apply (i, v); };
    }
}
void StepView::apply (int i, float v)
{
    p.editTrack (p.ui.track, [&] (PatternTrack& t, int)
    {
        auto& c = *cell (t); auto& s = c.step;
        switch (i) { case sVel: c.vol = std::max (1, juce::roundToInt (v * 127)); break; case sProb: s.prob = std::round (v * 100) / 100; break; case sLen: s.len = lenOf (v); break; case sCut: s.cut = v >= 0.999f ? 1 : v; break; case sDec: s.dec = v >= 0.999f ? 1 : v; break;
                     case sPan: s.pan = std::round ((v - 0.5f) * 200) / 100; break; case sBend: s.bend = std::round ((v - 0.5f) * 240) / 10; break; case sSpeed: s.speed = v < 0.012f ? 0 : std::round (v * 80) / 20; break; default: c.delay = juce::roundToInt (v * 255); }
    }, false);
}
void StepView::refresh()
{
    const auto& c = now(); const auto& s = c.step; const bool note = c.note >= 0 && ! p.ui.master;
    const float v[] = { (c.vol < 0 ? 127 : c.vol) / 127.0f, s.prob, lenTo (s.len), s.cut, s.dec, s.pan / 2 + 0.5f, s.bend / 24 + 0.5f, s.speed / 4, c.delay / 255.0f };
    for (size_t i = 0; i < 9; ++i) { knobs[i].setEnabled ((note || (i == sSpeed && ! p.ui.master)) && ! p.ui.master); if (! knobs[i].held) knobs[i].set (v[i]); }
    const std::array<juce::int64, 7> k { (juce::int64) (juce::pointer_sized_int) &p.song(), (juce::int64) (juce::pointer_sized_int) &c, p.ui.track, p.ui.line, p.ui.sub, p.ui.master, p.patternIndex() }; if (k != seen) { seen = k; repaint(); }
}
void StepView::resized() { auto r = getLocalBounds().reduced (8, 4).withTrimmedLeft (92); const int w = r.getWidth() / 3; for (int i = 0; i < 9; ++i) knobs[(size_t) i].setBounds (r.getX() + (i % 3) * w, r.getY() + (i / 3) * kRowSmall, w - 14, kRowSmall - 2); }
void StepView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); auto r = getLocalBounds().reduced (10, 4).removeFromLeft (84); const auto& c = now(); g.setFont (sans (12)); g.setColour (col::dim); g.drawText ("Step " + String (p.ui.line), r.removeFromTop (18), juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 22, juce::Font::bold))); g.setColour (c.note == kEmpty ? col::dim : juce::Colours::white); g.drawText (p.ui.master ? String ("---") : noteName (c.note), r.removeFromTop (28), juce::Justification::centredLeft);
    g.setFont (sans (12)); g.setColour (col::dim); const auto& is = p.song().instruments; g.drawFittedText (c.inst >= 0 && c.inst < (int) is.size() && is[(size_t) c.inst] ? is[(size_t) c.inst]->name : c.note == kEmpty ? String ("no note") : String(), r.removeFromTop (18), juce::Justification::centredLeft, 1, 0.7f);
}

// ---------------------------------------------------------------- main window
Editor::Editor (Processor& pr) : AudioProcessorEditor (pr), p (pr), view (pr), sampler (pr, [this] (int key) { view.automationMenu (p.ui.track, key); }), rack (pr, [this] (int key) { view.automationMenu (p.ui.track, key); }),
      browser (pr, [this] (SamplePtr s) { sampler.loadBeside (s, BrowserView::replaces()); showTab (tSound); }), lfo (pr), channel (pr, view), steps (pr), lanes (pr, view), clips (pr, view), mixer (pr), code (pr), song (pr, false)
{
    setLookAndFeel (&look); juce::LookAndFeel::setDefaultLookAndFeel (&look);
    for (auto* c : std::initializer_list<juce::Component*> { &file, &windows, &startB, &playB, &allOff, &recB, &mode, &follow, &quant, &chordB, &click, &undoB, &commandsB, &addPat, &dupPat, &delPat, &song, &allPat, &bpm, &lpb, &pat, &lines, &oct, &step, &chain, &view, &sampler, &rack, &browser, &channel, &steps, &offB, &codeB, &videoB }) addAndMakeVisible (c);
    addAndMakeVisible (lanes); addChildComponent (clips); addChildComponent (code); addChildComponent (lfo); view.onLfo = [this] { showCode (false); showTab (tLfo); }; p.openSound = [me = juce::Component::SafePointer<Editor> (this)] { if (me) { me->showCode (false); me->showTab (tSound); } }; p.openFont = [me = juce::Component::SafePointer<Editor> (this)] (juce::File f, int slot) { if (me) { me->showCode (false); me->showTab (tSound); me->sampler.openFont (f, slot); } }; p.openLfo = [me = juce::Component::SafePointer<Editor> (this)] { if (me && me->view.onLfo) { me->view.onLfo(); me->toFront (true); } }; for (int i = 0; i < 5; ++i) { addAndMakeVisible (tabs[(size_t) i]); tabs[(size_t) i].onClick = [this, i] { showTab (i); }; }
    file.onClick = [this] { fileMenu(); }; windows.onClick = [this] { windowMenu(); }; windows.setTooltip ("Scope, spectrum, spectrogram, levels, and a full SuperCollider terminal");
    playB.onClick = [this] { playPause (false); }; allOff.setColour (juce::TextButton::buttonColourId, col::rec.withMultipliedBrightness (0.62f)); allOff.setTooltip ("Stops everything that sounds: the song, clips, code in every language, loopers, previews, stuck notes and echoes. F12 does the same in every window. Right-click to give it a pad or key"); allOff.onClick = [this] { p.silence(); };
    allOff.onMenu = [this] { PopupMenu m; const int k = p.engine.silenceKey; m.addItem (p.silenceLearn ? "Now hit the pad or key" : "Learn a pad, key or pedal", [this] { p.silenceLearn = true; p.engine.pedalHeard = -1; p.engine.pedalLearn = true; p.earSays = "Hit the pad, key or pedal that stops all sound"; p.earSaid = juce::Time::getMillisecondCounter(); }); m.addItem (k < 0 ? String ("Forget it") : "Forget " + (k >= 128 ? "note " + noteName (k - 128) : "control " + String (k)), k >= 0, false, [this] { p.engine.silenceKey = -1; settings().removeValue ("silenceKey"); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (allOff)); }; startB.onClick = [this] { p.toStart(); }; startB.setTooltip ("Goes to the first step: of the song when Song is on, otherwise of this pattern. If it is playing, it plays on from there. Ctrl+Home");
    recB.onClick = [this] { p.setRecording (! p.engine.recording); };
    mode.onClick = [this] { auto& e = p.engine; if (! e.songMode) { const auto& o = p.song().order; const auto it = std::find (o.begin(), o.end(), e.editPattern.load()); if (it != o.end()) e.seqPos = (int) (it - o.begin()); } else e.editPattern = p.patternIndex(); e.songMode = ! e.songMode; refresh(); };
    follow.onClick = [this] { p.ui.follow = ! p.ui.follow; refresh(); }; chordB.onClick = [this] { p.ui.chord = ! p.ui.chord; refresh(); }; chordB.setTooltip ("For putting notes in while stopped. On: keys or pads held together go on the same line, side by side, and the cursor moves on when you let go. Off: every note goes on a line of its own. While playing, notes at the same moment always go side by side"); quant.onClick = [this] { p.engine.quantise = ! p.engine.quantise; refresh(); };
    click.onClick = [this] { p.engine.metronome = ! p.engine.metronome; refresh(); }; undoB.onClick = [this] { if (film) p.video().undo(); else p.undo(); }; commandsB.setTooltip ("A guide to the sample commands: retrigger, offset, reverse, cut, chance, and arps"); commandsB.onClick = [this] { openWindow (p, commandWindow); }; offB.onClick = [this] { p.noteOff(); refresh(); };
    codeB.onClick = [this] { showCode (! coding); }; codeB.setTooltip ("Clips of code, notes and sound for every channel, and scenes that start a row of them"); videoB.onClick = [this] { videoPressed(); }; videoB.setTooltip ("Pictures for this song: videos, text, phone cameras, and a video synth that any channel can move. It is saved with the song"); code.onClose = [this] { showCode (false); }; helpFromPatch() = [me = SafePointer<Editor> (this)] (const String& w, int l) { if (me) showHelp (me->p, w, l); }; guitarToTrack() = [me = SafePointer<Editor> (this)] (bool press) { if (! me || me->p.ui.master) return false; auto& m = me->p.engine.monitor[(size_t) me->p.ui.track]; if (press) { m = ! m; me->p.sendChangeMessage(); } return m.load(); }; view.onCode = [this] (int c) { showCode (true); code.open (c); }; view.onFx = [this] { p.ui.groupOpen = false; if (! p.ui.master) rack.showTrack(); showTab (tEffects); };
    offB.setTooltip ("Write OFF at the cursor: it ends the note above. The A key does the same in a note column while Rec is on");
    p.inputMode = juce::jlimit (0, 2, settings().getIntValue ("inputMode", 0)); panelW = settings().getIntValue ("panelW", 420); tab = juce::jlimit (0, 3, settings().getIntValue ("tab", tSound));
    recB.setTooltip ("Edit and record: typing notes, live notes, knob moves and armed twinlanes (Esc or /)"); quant.setTooltip ("On: live notes snap to steps. Off: timing is kept in the delay column");
    mode.setTooltip ("Loop this pattern, or play the whole song");
    addPat.onClick = [this] { p.edit ([&] (Song& s) { s.patterns.push_back (std::make_shared<Pattern> (p.pattern().lines)); s.order.push_back ((int) s.patterns.size() - 1); }); p.engine.editPattern = (int) p.song().patterns.size() - 1; const int at = (int) p.song().order.size() - 1; if (p.engine.songMode && ! p.engine.playing) p.engine.seqPos = at; p.ui.picked = { at }; p.ui.pickFrom = at; refresh(); };
    dupPat.onClick = [this] { SongBar::duplicate (p, true); }; delPat.onClick = [this] { SongBar::erase (p); }; allPat.onClick = [this] { juce::CallOutBox::launchAsynchronously (std::make_unique<SongPanel> (p), allPat.getBounds(), this); };
    addPat.setTooltip ("A new empty pattern at the end of the song"); dupPat.setTooltip ("Copies the selected blocks, right after them (Ctrl+D)"); delPat.setTooltip ("Removes the selected blocks. Undo brings them back"); allPat.setTooltip ("The whole song at once");
    bpm.onChange = [this] (double v) { p.edit ([v] (Song& s) { s.bpm = v; }, false); }; lpb.onChange = [this] (double v) { p.edit ([v] (Song& s) { s.lpb = (int) v; }, false); };
    pat.onChange = [this] (double v) { const int k = juce::jlimit (1, (int) p.song().patterns.size(), (int) v) - 1; p.engine.editPattern = k; const auto& o = p.song().order; if (const auto it = std::find (o.begin(), o.end(), k); it != o.end() && ! p.engine.playing) p.engine.seqPos = (int) (it - o.begin()); p.ui.line = std::min (p.ui.line, p.pattern().lines - 1); refresh(); };
    lines.onChange = [this] (double v) { p.editPattern ([v] (Pattern& q) { q.resize ((int) v); }); p.ui.line = std::min (p.ui.line, (int) v - 1); };
    oct.onChange = [this] (double v) { p.ui.octave = (int) v; }; step.onChange = [this] (double v) { p.ui.step = (int) v; }; step.setTooltip ("How many steps the cursor moves on after you place a note with Rec / edit on, typed or played. 0: it stays where it is. Keys: - and =");
    chain.setFont (sans (14)); chain.setJustification (juce::Justification::centredLeft); chain.setTooltip ("The song as text: pattern numbers in order. 1x4 2 1 plays pattern 1 four times, then 2, then 1"); chain.setSelectAllWhenFocused (true);
    chain.onReturnKey = [this] { if (setChain (chain.getText())) grabKeyboardFocus(); }; chain.onEscapeKey = [this] { chain.setText (chainText(), false); grabKeyboardFocus(); }; chain.onFocusLost = [this] { if (! setChain (chain.getText())) chain.setText (chainText(), false); };
    view.onGroupAdd = [this] { rack.addMenu(); };
    addChildComponent (mixer); view.onMixer = [this] { showMixer (true); }; mixer.onAutomate = [this] (int k) { view.automationMenu (p.ui.track, k); };
    lfo.onAutomate = [this] (int key) { view.automationMenu (p.ui.track, key); };
    sampler.onPadFx() = [this] (int c) { p.ui.master = false; rack.showChain (c); showTab (tEffects); };
    mixer.onEffects = [this] (int c)
    {
        p.ui.master = c == kMasterChain; if (c >= kGroupChain && c < kMasterChain) for (int t : p.song().layout) if (p.song().tracks[(size_t) t].group == c - kGroupChain) { p.selectTrack (t); break; }
        rack.showChain (c); tab = tEffects; resized(); refresh();
    };
    view.onSendFx = mixer.onEffects; mixer.onClose = [this] { showMixer (false); };
    view.onGroupFx = [this] { p.ui.master = false; rack.showGroup(); showTab (tEffects); };
    p.addChangeListener (this); p.selectTrack (p.ui.track); p.selectInstrument (p.ui.inst);
    setWantsKeyboardFocus (true); setResizable (true, true); setResizeLimits (1100, 640, 3840, 2160);
    { auto area = juce::Rectangle<int> (1400, 900); if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = d->userArea; setSize (std::min (1440, area.getWidth() - 40), std::min (900, area.getHeight() - 70)); }
    addAndMakeVisible (songClock); songClock.onWidth = [this] { resized(); };
    refresh(); startTimerHz (Processor::audioOnly() ? 15 : 30); if (std::exchange (p.crashed, false)) juce::MessageManager::callAsync ([] { tell ("Twinlane closed unexpectedly last time", "Your song was kept. Open it with File > Open recovered song."); });
    juce::MessageManager::callAsync ([s = SafePointer<Editor> (this)] { if (s) { s->p.configureStandalone(); if (auto* w = s->findParentComponentOfClass<juce::DocumentWindow>(); w && s->p.wrapperType == juce::AudioProcessor::wrapperType_Standalone) if (const juce::File f (s->p.songFile); s->p.songFile.isNotEmpty() && f.existsAsFile()) s->current = f; s->titleButtons(); s->nameWindow(); if (s->isShowing()) s->grabKeyboardFocus(); } });
}
Editor::~Editor() { eyes::closeAll(); eyes::closeSettings(); film.reset(); for (juce::Component* b : { (juce::Component*) &nameB, eyesB.get() }) if (b) if (auto* w = b->getParentComponent()) w->removeChildComponent (b); eyesB.reset(); code.store(); closeWindows (p); releaseKeys (true); p.removeChangeListener (this); juce::LookAndFeel::setDefaultLookAndFeel (nullptr); setLookAndFeel (nullptr); }

void Editor::showTab (int t) { tab = t; settings().setValue ("tab", t); if (coding) showCode (false); if (film) showVideo (false); resized(); refresh(); }
void Editor::showMixer (bool on) { if (coding) showCode (false); if (film) showVideo (false); mixing = on; resized(); refresh(); grabKeyboardFocus(); }
void Editor::videoPressed()
{
    if (! Processor::audioOnly()) { showVideo (! film); return; } PopupMenu m; m.addSectionHeader ("Audio only is on, so video is off"); m.addItem ("Turn video on", [this] { setAudioOnly (false); showVideo (true); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (videoB));
}
void Editor::setAudioOnly (bool b) // for a computer that has enough to do with the sound: no video, no pictures of the sound, and the window is drawn half as often
{
    if (b) { showVideo (false); eyes::closeAll(); eyes::setNegative (false); } p.setAudioOnly (b); if (eyesB) eyesB->setEnabled (! b); startTimerHz (b ? 15 : 30); nameWindow(); refresh();
}
void Editor::showVideo (bool on)
{
    if (on == (film != nullptr) || (on && Processor::audioOnly())) return; auto* peer = getPeer(); if (on) { showCode (false); releaseKeys (true); if (peer) drawnBy = peer->getCurrentRenderingEngine(); film = p.video().view(); addAndMakeVisible (*film); film->grabKeyboardFocus(); }
    else { film.reset(); if (peer && drawnBy >= 0 && peer->getCurrentRenderingEngine() != drawnBy) peer->setCurrentRenderingEngine (drawnBy); grabKeyboardFocus(); } resized(); refresh(); // the video editor has its window drawn another way (see plainDrawing in Video/Source/Ui.h)
}
void Editor::showCode (bool on) { if (on == coding) return; if (on && film) showVideo (false); coding = on; if (on) code.open (p.ui.master ? kMaster : p.ui.track); else { code.store(); grabKeyboardFocus(); } resized(); refresh(); }
String Editor::chainText() const { String t; const auto& o = p.song().order; for (size_t i = 0; i < o.size();) { size_t k = i; while (k < o.size() && o[k] == o[i]) ++k; t << (i ? " " : "") << (o[i] + 1); if (k - i > 1) t << "x" << (int) (k - i); i = k; } return t; }
bool Editor::setChain (const String& t)
{
    std::vector<int> o; for (auto& w : juce::StringArray::fromTokens (t.toLowerCase(), " ,", "")) { if (w.isEmpty()) continue; const int k = w.getIntValue(), n = w.containsChar ('x') ? w.fromFirstOccurrenceOf ("x", false, false).getIntValue() : 1; if (k < 1 || k > (int) p.song().patterns.size() || n < 1 || (int) o.size() + n > 999) return false; o.insert (o.end(), (size_t) n, k - 1); }
    if (o.empty()) return false; if (o != p.song().order) { p.edit ([&] (Song& s) { s.order = o; }); p.engine.seqPos = std::min (p.engine.seqPos.load(), (int) o.size() - 1); } return true;
}
void Editor::resized()
{
    auto r = getLocalBounds(); auto a = r.removeFromTop (40).reduced (8, 6), b = r.removeFromTop (34 + SongBar::topH).reduced (8, 0).withTrimmedBottom (6); const int songTop = b.getY(); b.removeFromTop (SongBar::topH);
    auto put = [] (Rectangle<int>& q, juce::Component& c, int w) { c.setBounds (q.removeFromLeft (w)); q.removeFromLeft (4); };
    put (a, file, 44); put (a, windows, 72); a.removeFromLeft (8); put (a, startB, 62); put (a, playB, 58); put (a, allOff, 60); put (a, mode, 66); put (a, recB, 80); put (a, step, 86); a.removeFromLeft (8); put (a, bpm, 92); put (a, lpb, 102); put (a, quant, 74); put (a, chordB, 52); put (a, follow, 58); put (a, click, 48); put (a, undoB, 50); a.removeFromLeft (8); put (a, commandsB, 84); meter = a.removeFromRight (std::min (150, std::max (0, a.getWidth() - 130))); logo = a; placeScope();
    put (b, pat, 88); put (b, lines, 82); put (b, addPat, 74); put (b, dupPat, 82); put (b, delPat, 66); b.removeFromLeft (8); codeB.setBounds (b.removeFromRight (56)); b.removeFromRight (4); videoB.setBounds (b.removeFromRight (56)); b.removeFromRight (8); offB.setBounds (b.removeFromRight (92)); b.removeFromRight (4); oct.setBounds (b.removeFromRight (84)); b.removeFromRight (8);
    b.removeFromLeft (38); chain.setBounds (b.removeFromLeft (std::max (90, b.getWidth() / 5))); b.removeFromLeft (6); allPat.setBounds (b.removeFromRight (34)); b.removeFromRight (4); song.setBounds (b.withTop (songTop));
    status = r.removeFromBottom (20); { const int w = songClock.wide(); songClock.setBounds (status.reduced (10, 0).withTrimmedRight (14 + 128 + 12).removeFromRight (w)); } code.setVisible (coding); for (auto* c : std::initializer_list<juce::Component*> { &view, &steps, &lanes }) c->setVisible (! away() && ! mixing); mixer.setVisible (! away() && mixing); for (auto& t : tabs) t.setVisible (! away()); if (away()) clips.setVisible (false);
    channel.setVisible (! away() && tab == tChannel); sampler.setVisible (! away() && tab == tSound); rack.setVisible (! away() && tab == tEffects); browser.setVisible (! away() && tab == tFiles); lfo.setVisible (! away() && tab == tLfo);
    if (film) { film->setBounds (r); panel = {}; return; }
    if (coding) { code.setBounds (r); panel = {}; return; }
    panelW = juce::jlimit (330, std::max (330, getWidth() / 2), panelW); panel = r.removeFromRight (panelW); auto q = panel.withTrimmedLeft (5); auto t = q.removeFromTop (31).reduced (8, 0).withTrimmedTop (5); const int w = (t.getWidth() - 12) / 5; for (auto& x : tabs) { x.setBounds (t.removeFromLeft (w)); t.removeFromLeft (3); }
    for (auto* c : std::initializer_list<juce::Component*> { &channel, &sampler, &rack, &browser, &lfo }) c->setBounds (q);
    mixer.setBounds (r); steps.setBounds (r.removeFromBottom (3 * kRowSmall + 8)); clips.setBounds (steps.getBounds()); lanes.setBounds (r.removeFromBottom (30)); view.setBounds (r.withTrimmedBottom (2));
}
void Editor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg); g.setColour (col::panel); g.fillRect (0, 0, getWidth(), 74 + SongBar::topH); g.fillRect (panel.withTrimmedLeft (5)); g.fillRect (status); g.setColour (sizing ? col::play : juce::Colours::black); g.fillRect (panel.withWidth (3));
    g.setFont (sans (13)); g.setColour (col::dim); g.drawText ("loop", song.getX() - 90, song.getY(), 82, SongBar::loopH - 3, juce::Justification::centredRight); g.drawText ("repeats", song.getX() - 90, song.getY() + SongBar::loopH, 82, SongBar::timesH - 3, juce::Justification::centredRight); g.drawText ("song", chain.getX() - 38, chain.getY(), 34, chain.getHeight(), juce::Justification::centredRight);
    if (! logoScope) // the name: twin, two lanes, lane
    {
        auto f = sans (19, true); g.setFont (f); const int a = juce::roundToInt (juce::GlyphArrangement::getStringWidth (f, "twin")), b = juce::roundToInt (juce::GlyphArrangement::getStringWidth (f, "lane")), y = logo.getY(), h = logo.getHeight(), x = logo.getCentreX() - (a + b + 20) / 2; // three stripes: the notes, the code and the audio
        if (logo.getWidth() > a + b + 24) { g.setColour (col::text); g.drawText ("twin", x, y, a + 4, h, juce::Justification::centredLeft); g.setColour (col::inst); g.fillRect (x + a + 5, y + 5, 2, h - 10); g.setColour (col::rec); g.fillRect (x + a + 9, y + 5, 2, h - 10); g.setColour (col::audio); g.fillRect (x + a + 13, y + 5, 2, h - 10); g.setColour (col::text); g.drawText ("lane", x + a + 19, y, b + 4, h, juce::Justification::centredLeft); }
    }
    if (p.noAudio()) { g.setColour (col::rec); g.fillRoundedRectangle (meter.toFloat().reduced (2, 4), 3); g.setColour (col::text); g.setFont (sans (12, true)); g.drawFittedText ("No audio device", meter.reduced (6, 4), juce::Justification::centred, 2, 0.8f); }
    else if (meter.getWidth() > 60 && g.clipRegionIntersects (meter))
    {
        auto m = meter.reduced (4, 4); auto bar = [&] (Rectangle<int> b, float v, Colour c) { g.setColour (col::bg); g.fillRect (b); g.setColour (v >= 1 ? col::rec : c); g.fillRect (b.withWidth ((int) ((float) b.getWidth() * std::sqrt (std::min (1.0f, v))))); };
        auto a = m.removeFromTop (m.getHeight() / 2).reduced (0, 1), b = m.reduced (0, 1); g.setFont (sans (11)); g.setColour (col::dim); g.drawText ("Out", a.removeFromLeft (24), juce::Justification::centredLeft); g.drawText ("In", b.removeFromLeft (24), juce::Justification::centredLeft);
        bar (a.reduced (0, 2), p.engine.masterLevel, col::audio); bar (b.reduced (0, 2), p.engine.inputLevel, col::play);
    }
    if (! g.clipRegionIntersects (status)) return;
    String s; if (p.linkLfo >= 0) s = "Now click the control that LFO " + String (p.linkLfo + 1) + " should move    Esc stops"; else if (p.learnTrack != -2) s = "Move a knob or fader now, or turn a wheel both ways for a second    Esc stops"; else if (p.launchLearn) s = p.earSays; else if (coding) s = "Ctrl+Enter runs the cell    Ctrl+. stops all code    Esc leaves the editor"; else if (film) s = "Space  play     Del  delete     S  split     Ctrl+D  duplicate     Ctrl+Z  undo     F1  help with video     Ctrl+S  save the song and its video"; else s << (p.ui.master ? String ("Master") : "Track " + String (p.song().posOf (p.ui.track) + 1) + ", step " + String (p.ui.line)) << "     , .  velocity     ; '  chance     - =  advance     [ ]  octave     /  rec     Space  play     Alt+click a setting to automate it";
    if (const int n = p.listening()) s = "Listening for the notes in your guitar" + (n > 1 ? "    " + String (n) + " takes to go" : String ("...")); else if (p.earSays.isNotEmpty() && juce::Time::getMillisecondCounter() - p.earSaid < 8000) s = p.earSays;
    auto foot = status.reduced (10, 0).withTrimmedRight (14); auto cpu = foot.removeFromRight (128); foot.removeFromRight (songClock.getWidth() + 22);
    { // the CPU meter: past 100% the sound breaks up
        const float use = (float) p.load.getLoadAsPercentage() / 100, v = std::max (use, cpuShown + (use - cpuShown) * 0.08f); cpuShown = v; const auto c = v > 0.85f ? col::rec : v > 0.6f ? col::play : col::audio; const int drops = p.load.getXRunCount(); if (drops != dropsSeen) { dropsSeen = drops; dropsAt = juce::Time::getMillisecondCounter(); }
        g.setFont (sans (12)); g.setColour (v > 0.6f ? c : col::text); g.drawText (dropsAt != 0 && juce::Time::getMillisecondCounter() - dropsAt < 1500 ? String ("CPU too busy") : "CPU " + String (juce::roundToInt (v * 100)) + "%", cpu.removeFromLeft (74), juce::Justification::centredLeft); auto b = cpu.withSizeKeepingCentre (cpu.getWidth(), 8); g.setColour (col::bg); g.fillRect (b); g.setColour (c); g.fillRect (b.withWidth ((int) ((float) b.getWidth() * std::min (1.0f, v))));
    }
    g.setFont (sans (12)); g.setColour (p.learnTrack != -2 || p.launchLearn || p.linkLfo >= 0 ? col::curve : p.earSays.isNotEmpty() && s == p.earSays ? col::text : col::dim); g.drawText (s, foot, juce::Justification::centredLeft);
    if (const auto midi = p.midiText(); midi.isNotEmpty() && p.unallowed() == 0) { g.setColour (p.busyMidi.isEmpty() ? (p.midiLit ? col::code : col::text) : col::rec); g.drawFittedText ("MIDI  " + midi, foot, juce::Justification::centredRight, 1, 0.8f); }
    if (const int n = p.unallowed()) { g.setColour (col::rec); g.drawText (String (n) + " code cell" + (n == 1 ? "" : "s") + " in this file waiting for you to press Run", foot, juce::Justification::centredRight); }
}
void Editor::refresh()
{
    auto& e = p.engine; auto on = [] (Btn& b, bool v) { b.setToggleState (v, juce::dontSendNotification); };
    on (recB, e.recording); on (follow, p.ui.follow); on (quant, e.quantise); on (chordB, p.ui.chord); on (click, e.metronome); on (mode, e.songMode); mode.setButtonText (e.songMode ? "Song" : "Pattern"); on (codeB, coding); on (videoB, film != nullptr); { const auto n = SongBar::blocks (p); dupPat.setButtonText (n > 1 ? "Duplicate " + String (n) : String ("Duplicate")); delPat.setButtonText (n > 1 ? "Delete " + String (n) : String ("Delete")); }
    bpm.set (p.song().bpm); lpb.set (p.song().lpb); pat.hi = (double) p.song().patterns.size(); pat.set (p.patternIndex() + 1); lines.set (p.pattern().lines); oct.set (p.ui.octave); step.set (p.ui.step); if (! chain.hasKeyboardFocus (true)) chain.setText (chainText(), false);
    for (int i = 0; i < 5; ++i) on (tabs[(size_t) i], tab == i);
    for (auto& c : p.ui.groupCurve) if (c >= 0 && ! p.keyInfo (0, c).exists) { c = -1; view.resized(); }
    bool gone = false; for (int t : p.song().layout) if (auto& c = p.ui.curve[(size_t) t]; c >= 0 && ! p.keyInfo (t, c).exists) { c = -1; gone = true; } // its effect was removed
    if (gone || p.song().layout.size() != shownTracks) { shownTracks = p.song().layout.size(); view.resized(); } view.fit();
    if (film) { repaint(); return; } if (! coding && ! mixing) lanes.refresh(); if (coding) code.refresh(); else { if (tab == tChannel) channel.refresh(); if (tab == tSound) sampler.refresh(); browser.refresh(); if (tab == tEffects) rack.refresh(); if (tab == tLfo) lfo.refresh(); { const bool c = clips.wanted() && ! p.ui.master; clips.setVisible (c); if (c) clips.refresh(); else steps.refresh(); } view.repaint(); if (mixing) mixer.repaint(); } repaint();
}
void Editor::timerCallback()
{
    releaseKeys (false); // also catches a key let go while another window was in front
    const bool pl = p.engine.playing; playB.setToggleState (pl, juce::dontSendNotification); playB.setButtonText (! pl ? (p.engine.waiting && p.engine.codeBusy ? "Waits" : "Play") : Processor::stopMode() != Processor::stopCodeOnly ? "Stop" : p.hushed ? "Code on" : "Code off");
    if (pl) { lines.set (p.pattern().lines); pat.set (p.patternIndex() + 1); }
    { const std::array<juce::int64, 5> k { (juce::int64) (juce::pointer_sized_int) &p.song(), p.engine.seqPos.load(), pl, p.patternIndex(), p.engine.songMode }; if (k != songSeen || tickCount % 8 == 0 || song.isMouseOver (true)) { songSeen = k; song.refresh(); } }
    if (onStage()) { auto* f = juce::Component::getCurrentlyFocusedComponent(); if (f && film->isParentOf (f) && ! dynamic_cast<juce::TextEditor*> (f) && ! juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) grabKeyboardFocus(); } // here the keys are notes, wherever you clicked
    if (auto* peer = getPeer(); peer != nullptr && peer->isMinimised()) return; // nobody sees it
    const bool second = (++tickCount & 1) == 0; if (film) {} else if (coding) { if (second) code.tick(); } else { if (tab == tChannel) channel.tick(); else if (tab == tEffects) rack.refresh(); else if (tab == tLfo) lfo.tick(); else if (tab == tSound) sampler.tick(); if (p.rec.state != Processor::recIdle) sampler.tick(); { const bool c = clips.wanted() && ! p.ui.master; clips.setVisible (c); if (c) clips.refresh(); else steps.refresh(); } view.tick(); }
    const bool moves = pl || p.engine.masterLevel.load() > 1.0e-4f || p.engine.inputLevel.load() > 1.0e-4f; if (tickCount % (moves ? 2 : 10) == 0) repaint (meter); if (tickCount % (pl ? 5 : 10) == 0 || p.earSays != saidLast) { saidLast = p.earSays; repaint (status); }
}
void Editor::mouseMove (const juce::MouseEvent& e) { setMouseCursor (! away() && std::abs (e.x - panel.getX() - 2) < 5 && e.y > 74 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
void Editor::mouseDrag (const juce::MouseEvent& e) { if (sizing) { panelW = getWidth() - e.x + 2; resized(); repaint(); } }
void Editor::mouseUp (const juce::MouseEvent&) { if (std::exchange (sizing, false)) { settings().setValue ("panelW", panelW); repaint(); } }
void Editor::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus(); if (meter.contains (e.getPosition()) && p.noAudio()) { p.audioSettings(); return; } if (! away() && std::abs (e.x - panel.getX() - 2) < 5 && e.y > 74) { sizing = true; return; }
}
void Editor::windowMenu()
{
    PopupMenu m; const auto& n = windowNames(); for (int i = 0; i < n.size(); ++i) { if (i == patternWindow || i == looperWindow || i == rollWindow || i == addOnWindow || i == mappingWindow) continue; if (i == inputWindow) m.addItem (n[mappingWindow], true, windowIsOpen (p, mappingWindow), [this] { openWindow (p, mappingWindow); }); if (i == updateWindow) m.addItem (n[addOnWindow], true, windowIsOpen (p, addOnWindow), [this] { openWindow (p, addOnWindow); }); if (i == updateWindow) m.addItem (n[looperWindow], true, windowIsOpen (p, looperWindow), [this] { openWindow (p, looperWindow); }); if (i == 4 || i == 6 || i == updateWindow) m.addSeparator(); m.addItem (n[i], true, windowIsOpen (p, i), [this, i] { openWindow (p, i); }); if (i == 4) m.addItem (n[rollWindow], true, windowIsOpen (p, rollWindow), [this] { openWindow (p, rollWindow); }); if (i == 4) m.addItem (n[patternWindow], true, windowIsOpen (p, patternWindow), [this] { openWindow (p, patternWindow); }); }
    { PopupMenu b; const bool on = p.bridge != nullptr; b.addItem ("Let Blender connect", true, on, [this] { p.letBlender (p.bridge == nullptr); if (p.bridge && ! p.bridge->listening()) tell ("Blender cannot connect", "Another Twinlane on this computer already waits for Blender. Switch it off there first."); });
      if (on) b.addItem (! p.bridge->listening() ? "Another Twinlane has the connection" : p.bridge->friends() > 0 ? "Blender is connected" : "Waiting: press Connect in Blender", false, false, nullptr); b.addSeparator();
      b.addItem ("Save the add-on for Blender...", [this] { chooser = std::make_unique<juce::FileChooser> ("Save the add-on for Blender", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("twinlane_blender.py"), "*.py"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) { if (Bridge::saveAddOn (f)) tell ("The add-on is saved", "In Blender: Edit > Preferences > Add-ons, the arrow at the top right, Install from Disk, and choose " + f.getFileName() + ". Then press N in the 3D view and open the Twinlane tab."); else tell ("Could not save it", f.getFullPathName()); } }); });
      m.addSeparator(); m.addSubMenu (on ? "Blender  (on)" : "Blender", b); }
    { PopupMenu b; const bool on = p.osc != nullptr; b.addItem ("Send and take OSC", true, on, [this] { p.letOsc (p.osc == nullptr); }); b.addItem ("Send to " + Processor::oscTo() + "...", [this] { ask ("Where to send", "The address and port of the other program. On this computer it is 127.0.0.1. For several programs, put a comma between them and give each its own port: 127.0.0.1:49318, 127.0.0.1:49320", Processor::oscTo(), [this] (String t) { juce::StringArray all; for (auto one : juce::StringArray::fromTokens (t, ",; ", {})) { if (one.isEmpty()) continue; if (! one.containsChar (':')) one = "127.0.0.1:" + one; const int port = one.fromLastOccurrenceOf (":", false, false).getIntValue(); if (port <= 0 || port > 65535) return tell ("That is not a port", one); all.add (one); } if (all.isEmpty()) return; t = all.joinIntoString (", "); settings().setValue ("oscTo", t); if (p.osc) p.letOsc (true); }); });
      if (on) b.addItem (! p.osc->sending() ? String ("It cannot send to all of them") : p.osc->listening() ? "Takes messages on port " + String (OscBridge::kTake) : String ("It sends, but another program has port ") + String (OscBridge::kTake), false, false, nullptr); b.addSeparator();
      b.addItem ("Save the sketch for Processing...", [this] { chooser = std::make_unique<juce::FileChooser> ("Save the sketch for Processing", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Twinlane.pde"), "*.pde"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) { if (OscBridge::saveSketch (f)) tell ("The sketch is saved", "Open it in Processing, which puts it in a folder of its own, and get the oscP5 library: Sketch > Import Library > Manage Libraries."); else tell ("Could not save it", f.getFullPathName()); } }); });
      b.addItem ("Save the script for Godot...", [this] { chooser = std::make_unique<juce::FileChooser> ("Save the script for Godot, into your project", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("twinlane.gd"), "*.gd"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [] (const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) { if (OscBridge::saveScript (f)) tell ("The script is saved", "In Godot: Project > Project Settings > Globals > Autoload, choose it and name it Twinlane. The first lines of the file show how to use it."); else tell ("Could not save it", f.getFullPathName()); } }); });
      m.addSubMenu (on ? "Godot, Processing and OSC  (on)" : "Godot, Processing and OSC", b); }
    m.addSeparator(); m.addItem ("Closed eye: a black screen", true, eyes::on (eyes::shut), [this] { eyes::toggle (eyes::shut, p, *this); }); m.addItem ("Open eye: see the sound", ! Processor::audioOnly(), eyes::on (eyes::open), [this] { eyes::toggle (eyes::open, p, *this); }); m.addItem ("Negative screen", juce::SystemStats::getOperatingSystemType() & juce::SystemStats::Windows, eyes::negative(), [] { eyes::setNegative (! eyes::negative()); }); m.addItem ("Eyes: opacity, locks and layers...", [this] { eyes::showSettings (p); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (windows));
}

int Editor::noteForKey (int code) const
{
    static const String lo ("ZSXDCVGBHNJM"), hi ("Q2W3ER5T6Y7UI9O0P");
    const auto c = juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) code);
    int n = lo.indexOfChar (c); if (n < 0) { n = hi.indexOfChar (c); if (n >= 0) n += 12; }
    return n < 0 ? -1 : std::min (127, n + 12 * (p.ui.octave + 1));
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    using K = juce::KeyPress; const int raw = k.getKeyCode(), code = raw >= 97 && raw <= 122 ? raw - 32 : raw; const auto m = k.getModifiers();
    if (code == K::escapeKey && (p.launchLearn || p.silenceLearn || p.learnTrack != -2)) { p.launchLearn.reset(); p.silenceLearn = false; p.learnTrack = -2; p.engine.pedalLearn = false; p.earSays = {}; refresh(); return true; }
    if (m.isAltDown() && ! film && (code == K::upKey || code == K::downKey)) { const int to = juce::jlimit (0, kMaxInst - 1, p.ui.inst + (code == K::upKey ? -1 : 1)); if (m.isShiftDown()) p.moveInstrument (p.ui.inst, to); else p.selectInstrument (to); return true; } // the instrument above or below, or with Shift: this one moves there
    if (tabDown || m.isAltDown()) if (const int d = code >= '0' && code <= '9' ? code - '0' : code >= K::numberPad0 && code <= K::numberPad9 ? code - K::numberPad0 : -1; d >= 0) { tabUsed = true; goTo (d); return true; }
    if ((tabDown || m.isAltDown()) && code == 'M') { tabUsed = true; showMixer (away() || ! mixing); return true; }
    if ((tabDown || m.isAltDown()) && code == 'V') { tabUsed = true; videoPressed(); return true; }
    if ((tabDown || m.isAltDown()) && code == 'P') { tabUsed = true; openWindow (p, patternWindow); return true; }
    if (code == K::F12Key) { if (p.inHost()) p.silence(); return true; }
    if (code == K::F1Key) { openWindow (p, keysWindow); return true; }
    if (code == K::tabKey && ! m.isCommandDown()) { if (! tabDown) { tabDown = true; tabUsed = false; tabBack = m.isShiftDown(); nameTabs(); } return true; } // held with a number: a view. Tapped: the next track, once it is let go
    if (code == K::spaceKey) { playPause (m.isShiftDown()); return true; }
    if (code == K::homeKey && m.isCommandDown()) { p.toStart(); return true; }
    if (film) { if (m.isCommandDown() && code == 'S') { saveFile(); return true; } if (m.isCommandDown() && code == 'O') { openFile(); return true; } if (code == K::escapeKey) { showVideo (false); return true; } if (m.isCommandDown() && (code == 'Z' || code == 'Y')) { code == 'Y' || m.isShiftDown() ? p.video().redo() : p.video().undo(); return true; } if (onStage() && ! m.isCommandDown() && ! m.isAltDown()) { if (code == ']' || code == '[') { oct.push (p.ui.octave + (code == ']' ? 1 : -1)); return true; } return noteKey (code); } return false; }
    if (code == K::escapeKey && p.linkLfo >= 0) { p.linkLfo = -1; repaint(); return true; }
    if (code == K::escapeKey && view.dropCode()) return true;
    if (code == K::escapeKey && view.key (k)) { refresh(); return true; }
    if (code == K::escapeKey) { p.setRecording (! p.engine.recording); return true; }
    if (m.isCommandDown())
    {
        if (code == 'Z') { m.isShiftDown() ? p.redo() : p.undo(); return true; } if (code == 'Y') { p.redo(); return true; }
        if (! coding && (code == K::leftKey || code == K::rightKey)) { SongBar::step (p, code == K::leftKey ? -1 : 1, m.isShiftDown()); return true; } if (! coding && code == 'G') { view.group (! m.isShiftDown()); return true; } if (! coding && code == 'D' && ! view.chosenClips().empty()) { view.doubleClips(); return true; } if (! coding && code == 'D') { SongBar::duplicate (p, true); return true; }
        if (code == 'S') { saveFile(); return true; } if (code == 'O') { openFile(); return true; }
    }
    if (coding) return false;
    if (view.key (k)) { refresh(); return true; }
    if (code == K::numberPadMultiply || code == ']') { oct.push (p.ui.octave + 1); return true; } if (code == K::numberPadDivide || code == '[') { oct.push (p.ui.octave - 1); return true; }
    if (m.isCommandDown() || m.isAltDown()) return false;
    return noteKey (code);
}
bool Editor::noteKey (int code)
{
    const int n = noteForKey (code); if (n < 0) return false;
    if (held.count (code) == 0) // ignore key repeat
    {
        if (const auto why = p.whySilent (n); why.isNotEmpty()) { p.earSays = why; p.earSaid = juce::Time::getMillisecondCounter(); } else if (p.earSays.contains ("silent") || p.earSays.startsWith ("No sound")) p.earSays = {};
        held[code] = n; p.keys.addMessageToQueue (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001));
    }
    return true;
}
bool Editor::keyStateChanged (bool)
{
    releaseKeys (false); if (tabDown && ! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::tabKey)) { tabDown = false; nameTabs(); if (! tabUsed && ! away()) { view.key (juce::KeyPress (juce::KeyPress::tabKey, tabBack ? juce::ModifierKeys::shiftModifier : juce::ModifierKeys::noModifiers, 0)); refresh(); } } return false;
}
void Editor::nameTabs() { static const char* const n[] = { "Channel", "Sound", "Effects", "Files", "LFO" }; for (int i = 0; i < 5; ++i) tabs[(size_t) i].setButtonText ((tabDown ? String (i + 1) + "  " : String()) + n[i]); codeB.setButtonText (tabDown ? "6  Clips" : "Clips"); videoB.setButtonText (tabDown ? "V  Video" : "Video"); }
void Editor::playPause (bool fromCursor) { p.spaceBar (fromCursor ? p.ui.line : film ? p.video().startLine() : 0); } // with the video in view: from where its timeline was clicked
void Editor::goTo (int d)
{
    if (d >= 1 && d <= 5) showTab (d - 1); else if (d == 6) showCode (! coding); else openWindow (p, d == 7 ? 4 : d == 8 ? sampleWindow : d == 9 ? scoreWindow : helpWindow); // 7: the terminal
}
void Editor::releaseKeys (bool all)
{
    for (auto it = held.begin(); it != held.end();)
        if (all || ! juce::KeyPress::isKeyCurrentlyDown (it->first)) { p.keys.addMessageToQueue (juce::MidiMessage::noteOff (1, it->second).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001)); it = held.erase (it); } else ++it;
}

// The open song in the title bar. It can be hidden, to listen without its name in mind.
int Editor::shows() { return juce::jlimit (0, 3, settings().getIntValue ("topShows", settings().getBoolValue ("nameInTitle", true) ? showName : showLogo)); }
void Editor::setShows (int k) { settings().setValue ("topShows", k); nameWindow(); }
void Editor::titleButtons() // beside Options in the title bar of the standalone
{
    auto* w = findParentComponentOfClass<juce::DocumentWindow>(); if (w == nullptr || p.wrapperType != juce::AudioProcessor::wrapperType_Standalone || nameB.getParentComponent() != nullptr) return; const int h = std::max (16, w->getTitleBarHeight() - 8); int x = 72; for (auto* c : w->juce::Component::getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == "Options") x = b->getRight() + 4;
    w->juce::Component::addAndMakeVisible (nameB); nameB.setBounds (x, 6, 52, h); eyesB = std::make_unique<EyeBar> (p, *this); w->juce::Component::addAndMakeVisible (*eyesB); eyesB->setBounds (x + 56, 6, EyeBar::kWide, h); eyesB->setEnabled (! Processor::audioOnly());
    nameB.setTooltip ("Each click changes what the top shows: the song's name, a scope in place of the logo and no name, both, or only the logo"); nameB.onClick = [this] { setShows ((shows() + 1) % 4); };
}
void Editor::nameWindow()
{
    const int now = shows(); static const char* const n[] = { "Name", "Scope", "Both", "Logo" }; nameB.setButtonText (n[now]); nameB.setToggleState (now != showLogo, juce::dontSendNotification);
    if ((now == showScope || now == showBoth) && ! Processor::audioOnly()) { if (! logoScope) { logoScope = makeLogoScope (p); addAndMakeVisible (*logoScope); } placeScope(); } else logoScope.reset(); repaint (logo);
    if (p.wrapperType != juce::AudioProcessor::wrapperType_Standalone) return; auto* w = findParentComponentOfClass<juce::DocumentWindow>(); if (w == nullptr) return; const String name = "TWN-LN " + juce::StringArray::fromTokens (JucePlugin_VersionString, ".", "")[1].paddedLeft ('0', 2);
    w->setName (! showsName() ? name : name + "  -  " + (current != juce::File() ? current.getFileNameWithoutExtension() : String ("not saved yet")));
}
void Editor::setCurrent (const juce::File& f) { current = f; p.songFile = f.getFullPathName(); nameWindow(); }

void Editor::fileMenu()
{
    PopupMenu m; m.addItem ("New", [this] { p.ui.curve.fill (-1); p.replaceSong (starterSong (false)); setCurrent (juce::File()); }); const auto play = [this] (std::shared_ptr<Song> d) { if (! d) return; for (int t : d->layout) for (auto& x : d->tracks[(size_t) t].code.text) if (x.isNotEmpty()) p.allow (x); // code that comes with Twinlane
        p.replaceSong (d); p.engine.songMode = d->order.size() > 1; p.ui.curve.fill (-1); view.resized(); setCurrent (juce::File()); refresh(); };
    PopupMenu demos; for (int k = 0; k < demoNames().size(); ++k) demos.addItem (demoNames()[k], [play, k] { play (demoSong (k)); }); m.addSubMenu ("Load a demo", demos);
    m.addSeparator(); m.addItem ("Open...", [this] { openFile(); }); if (const auto f = p.recovery().getSiblingFile ("recovered.twinlane"); f.existsAsFile()) m.addItem ("Open recovered song  (" + f.getLastModificationTime().toString (true, true, false) + ")", [this, f] { juce::FileInputStream in (f); if (auto s = in.openedOk() ? loadSong (in) : nullptr) { p.replaceSong (s); setCurrent (juce::File()); } else tell ("Could not open", "The recovered song is damaged."); }); m.addItem ("Save as...", [this] { saveFile (true); }); m.addItem ("This song opens with its picture, and the keys play notes there", true, p.song().stage, [this] { p.edit ([] (Song& s) { s.stage = ! s.stage; }); }); { PopupMenu top; static const char* const n[] = { "The song's name, and the logo", "A scope in place of the logo, and no name", "The scope and the name", "Only the logo" }; for (int k = 0; k < 4; ++k) top.addItem (n[k], true, shows() == k, [this, k] { setShows (k); }); m.addSubMenu ("At the top, show", top); } m.addSeparator();
    m.addItem ("Import MIDI onto this channel...", [this] { chooser = std::make_unique<juce::FileChooser> ("Import MIDI", juce::File(), "*.mid;*.midi"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this] (const juce::FileChooser& c) { juce::StringArray f; for (auto& x : c.getResults()) f.add (x.getFullPathName()); if (! f.isEmpty()) dropMidi (p, f, p.ui.track); }); }); m.addItem ("Sheet music...", [this] { openWindow (p, scoreWindow); }); { PopupMenu q; q.addItem ("One file for each track", [this] { exportTo (true); }); q.addItem ("Everything in one file", [this] { exportTo (true, midiTogether); }); q.addItem ("Only the selected tracks, a file each", [this] { exportTo (true, midiPerTrack, true); }); m.addSubMenu ("Export MIDI", q); } m.addItem ("Export WAV mix and tracks...", [this] { showExport (p); }); m.addSeparator();
    m.addItem ("Redo", [this] { p.redo(); }); m.addItem ("Stop all sound  (F12)", [this] { p.silence(); }); m.addItem ("Audio only: video off, runs lighter", true, Processor::audioOnly(), [this] { setAudioOnly (! Processor::audioOnly()); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (file));
}
void Editor::opened (const juce::File& f)
{
    setCurrent (f); if (const auto& s = p.song(); s.stage && ! s.layout.empty()) { p.selectTrack (s.layout[0]); showVideo (true); grabKeyboardFocus(); } askForCode();
}
void Editor::askForCode() // once for the whole song, instead of Run on every cell
{
    const int n = p.unallowed(); if (n == 0) return;
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::NoIcon).withTitle ("This song has code in it").withMessage (String (n) + (n == 1 ? " piece" : " pieces") + " of code in this song " + (n == 1 ? "has" : "have") + " never run on this computer. Code can do anything a program can, so allow it only if you trust where the song came from.").withButton ("Allow").withButton ("Not now").withAssociatedComponent (this), [s = SafePointer<Editor> (this), m = p.songsOpened] (int b) { if (! s) return; if (b == 1 && s->p.songsOpened == m) s->p.allowAll(); s->grabKeyboardFocus(); });
}
void Editor::openFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Open project", juce::File(), "*.twinlane");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c)
    {
        const auto f = c.getResult(); if (! f.existsAsFile()) return; juce::FileInputStream in (f); auto s = in.openedOk() ? loadSong (in) : nullptr;
        if (s) { mendFonts (*s, f.getParentDirectory()); p.replaceSong (s); opened (f); if (const auto gone = missingFonts (*s); ! gone.isEmpty()) tell (gone.size() == 1 ? "A SoundFont could not be loaded" : "Some SoundFonts could not be loaded", gone.joinIntoString ("\n") + "\n\nWhat they play is silent. Select the instrument and click Find the file, or put the file beside the song and open it again."); } else tell ("Could not open", f.getFileName() + " is not a Twinlane project.");
    });
}
void Editor::saveFile (bool as)
{
    auto write = [this] (juce::File f)
    {
        f = f.withFileExtension ("twinlane"); juce::TemporaryFile tmp (f); bool ok = false; // a failed save never damages the old file
        if (auto os = tmp.getFile().createOutputStream()) { saveSong (p.songToSave(), *os); os->flush(); ok = os->getStatus().wasOk(); }
        if (ok && tmp.overwriteTargetFileWithTemporary()) setCurrent (f); else tell ("Not saved", "Could not write " + f.getFullPathName());
    };
    if (current != juce::File() && ! as) return write (current);
    chooser = std::make_unique<juce::FileChooser> ("Save project", current, "*.twinlane");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [write] (const juce::FileChooser& c) { if (c.getResult() != juce::File()) write (c.getResult()); });
}
void Editor::exportTo (bool midi, int how, bool picked)
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a folder", juce::File(), "");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this, midi, how, picked] (const juce::FileChooser& c)
    {
        std::vector<int> only; if (picked) { only = p.ui.tracks; if (only.empty()) only = { p.ui.track }; }
        const auto dir = c.getResult(); if (! dir.isDirectory()) return; auto s = std::make_shared<Song> (p.song()); const double rate = p.rate();
        bool coded = p.song().master.code.running(); for (int t : p.song().layout) coded |= p.song().tracks[(size_t) t].code.running(); const juce::String more = coded ? "\n\nSuperCollider code plays live, so it is not in these files. Record it into a twinlane first: press rec on its track with Record: this track, then Rec and Play." : "";
        juce::Thread::launch ([=] { const int n = midi ? exportMidi (*s, dir, how, only) : exportStems (*s, dir, rate); juce::MessageManager::callAsync ([=] { tell ("Export finished", String (n) + " files written to " + dir.getFullPathName() + more); }); });
    });
}

void Processor::sendTrackMenu (int c, std::function<void (int)> effects)
{
    PopupMenu m; m.addSectionHeader (model.backName (c)); m.addItem ("Effects", [effects, c] { if (effects) effects (kPaths + c); }); m.addItem ("Rename...", [this, c] { ask ("Send track name", {}, model.backName (c), [this, c] (String w) { edit ([&] (Song& s) { s.returns[(size_t) c].name = w.trim(); s.returns[(size_t) c].shown = true; }); }); });
    m.addSeparator(); m.addItem ("Remove", [this, c] { removeSendTrack (c); }); m.showMenuAsync (PopupMenu::Options());
}

// All that was drawn or played in for one knob. Knobs that the channels share can be automated from any of them.
void Processor::deleteAutomation (int t, int par, bool every)
{
    edit ([&] (Song& s) { for (int q = 0; q < (int) s.patterns.size(); ++q) if (every || q == patternIndex())
    {
        std::shared_ptr<Pattern> n; for (int k : s.layout) if ((par >= kParams || k == t) && s.patterns[(size_t) q]->tracks[(size_t) k].curves.count (par)) { if (! n) n = std::make_shared<Pattern> (*s.patterns[(size_t) q]); n->tracks[(size_t) k].curves.erase (par); }
        if (n) s.patterns[(size_t) q] = n;
    } });
}
