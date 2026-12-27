#include "Editor.h"
using namespace tl; using juce::String; using juce::PopupMenu;
String lengthText (double steps, int lpb); // LfoView.cpp

// Under the instrument list: what held keys do.
KeysView::KeysView (Processor& q) : p (q)
{
    const char* const n[] = { "Normal", "Repeat", "Arp" }; const char* const tip[] = { "A key plays once, for as long as you hold it", "A key you hold plays again and again. On a drum rack that is a note repeat for the pads", "Keys you hold are played one after another" };
    for (int i = 0; i < 3; ++i) { modes[(size_t) i].setButtonText (n[i]); modes[(size_t) i].setTooltip (tip[i]); addAndMakeVisible (modes[(size_t) i]); modes[(size_t) i].onClick = [this, i] { if (i == 0 && tonalOn() && onTonal) return onTonal(); change ([i] (KeyPlay& k) { k.mode = i; }); if (onSize) onSize(); }; }
    addChildComponent (tonal); tonal.setTooltip ("The pads of your controller become a keyboard: each plays the chosen pad's sound a semitone higher than the one before. Click a pad below to change the sound"); tonal.onClick = [this] { if (onTonal) onTonal(); };
    for (auto* b : { &rate, &latch, &order, &chord, &octaves, &grid }) addAndMakeVisible (b); addAndMakeVisible (speed); addAndMakeVisible (length);
    rate.setTooltip ("How far apart the notes are"); rate.onClick = [this]
    {
        const auto* k = keys(); if (k == nullptr) return; PopupMenu m; const int b = p.song().lpb;
        for (double s : { b / 16.0, b / 12.0, b / 8.0, b / 6.0, b / 4.0, b / 3.0, b * 0.375, b * 0.5, b * 2 / 3.0, b * 0.75, b * 1.0, b * 2.0, b * 4.0 }) m.addItem (lengthText (s, b), true, ! k->free && std::abs (k->steps - s) < 0.001, [this, s] { change ([s] (KeyPlay& x) { x.steps = s; x.free = false; }); });
        m.addItem ("Another number of steps...", [this] { ask ("From one note to the next", "How many steps? 1.5 or 3 work too", String (keys() ? keys()->steps : 1), [this] (String t) { if (const double s = t.getDoubleValue(); s >= 0.0625 && s <= 256) change ([s] (KeyPlay& x) { x.steps = s; x.free = false; }); }); });
        m.addSeparator(); m.addItem ("Not in time: a speed of its own", true, k->free, [this] { change ([] (KeyPlay& x) { x.free = ! x.free; }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (rate));
    };
    latch.setTooltip ("Goes on after you let go, until you play something new. Click again to stop it"); latch.onClick = [this] { change ([] (KeyPlay& x) { x.latch = ! x.latch; }); };
    order.setTooltip ("Which note comes next"); order.onClick = [this] { menu (order, { "Up", "Down", "Up and down", "As played", "Random", "All together" }, keys() ? keys()->order : 0, [] (KeyPlay& k, int i) { k.order = i; }); };
    chord.setTooltip ("Adds notes above each key, so one key or one note in the grid is enough"); chord.onClick = [this] { juce::StringArray n; for (auto& c : arpChords()) n.add (c.name); menu (chord, n, keys() ? keys()->chord : 0, [] (KeyPlay& k, int i) { k.chord = i; }); };
    octaves.setTooltip ("How far up it climbs before it starts over"); octaves.onClick = [this] { menu (octaves, { "1 octave", "2 octaves", "3 octaves", "4 octaves" }, keys() ? keys()->octaves - 1 : 0, [] (KeyPlay& k, int i) { k.octaves = i + 1; }); };
    grid.setTooltip ("Notes in the grid that play this instrument go through the arp as well. A note runs until the next one, its OFF or its Length"); grid.onClick = [this] { change ([] (KeyPlay& x) { x.grid = ! x.grid; }); };
    auto knob = [&] (Knob& k, const char* name, float reset, std::function<String (float)> text, std::function<void (KeyPlay&, float)> set) { k.name = name; k.reset = reset; k.text = std::move (text); k.nameW = 50; k.valueW = 86; k.onTouch = [this] (bool d) { if (d) p.pushUndo(); }; k.onChange = [this, set] (float v) { change ([&] (KeyPlay& x) { set (x, v); }, false); }; };
    knob (speed, "Speed", 0.69f, [] (float v) { const float h = hzOf (v); return String (h, h < 10 ? 1 : 0) + " a second"; }, [] (KeyPlay& k, float v) { k.hz = hzOf (v); }); knob (length, "Length", 0.6f, [] (float v) { return v > 0.995f ? String ("full") : String (juce::roundToInt (std::max (0.05f, v) * 100)) + "%"; }, [] (KeyPlay& k, float v) { k.gate = v > 0.995f ? 1.0f : std::max (0.05f, v); });
    length.setTooltip ("How much of the time until the next note it sounds. At full, a one-shot sample is left to finish");
}
bool KeysView::tonalOn() const { return p.engine.keysInst >= 0 && p.engine.keysRack == p.ui.inst; } int KeysView::which() const { return tonalOn() ? p.engine.keysInst.load() : p.ui.inst; } // with Keys on, the sound the pads play
const KeyPlay* KeysView::keys() const { const auto& v = p.song().instruments; const int i = which(); return i < (int) v.size() && v[(size_t) i] ? &v[(size_t) i]->keys : nullptr; }
void KeysView::change (const std::function<void (KeyPlay&)>& f, bool undoable) { p.editInstrument (which(), [&] (Instrument& i) { f (i.keys); }, undoable); refresh(); }
void KeysView::menu (Btn& at, const juce::StringArray& names, int now, std::function<void (KeyPlay&, int)> set) { PopupMenu m; for (int i = 0; i < names.size(); ++i) m.addItem (names[i], true, i == now, [this, i, set] { change ([&] (KeyPlay& k) { set (k, i); }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (at)); }
int KeysView::wants() const { const auto* k = keys(); return k == nullptr ? 0 : k->mode == keysNormal ? 24 : k->mode == keysRepeat ? 24 + 27 + kRowSmall + 3 : 24 + 54 + kRowSmall + 3; }
void KeysView::refresh()
{
    const auto* k = keys(); setVisible (k != nullptr && ! hidden); if (k == nullptr) return; const bool on = k->mode != keysNormal, arp = k->mode == keysArp, isRack = p.song().instruments[(size_t) p.ui.inst] && p.song().instruments[(size_t) p.ui.inst]->rack != nullptr, rack = isRack && ! tonalOn(); auto lit = [] (Btn& b, bool v) { b.setToggleState (v, juce::dontSendNotification); };
    for (int i = 0; i < 3; ++i) lit (modes[(size_t) i], k->mode == i && (i > 0 || ! tonalOn())); modes[0].setButtonText (isRack ? "Drums" : "Normal"); tonal.setVisible (isRack); lit (tonal, tonalOn()); rate.setVisible (on); latch.setVisible (on); length.setVisible (on); speed.setVisible (on && k->free); for (auto* b : { &order, &chord, &octaves, &grid }) b->setVisible (arp); chord.setEnabled (! rack); octaves.setEnabled (! rack);
    rate.setButtonText (k->free ? String ("Free speed") : lengthText (k->steps, p.song().lpb)); lit (latch, k->latch); lit (grid, k->grid); const char* const o[] = { "Up", "Down", "Up and down", "As played", "Random", "All together" }; order.setButtonText (o[k->order]); chord.setButtonText (k->chord == 0 ? String ("Held keys only") : String (arpChords()[(size_t) k->chord].name)); octaves.setButtonText (String (k->octaves) + (k->octaves == 1 ? " octave" : " octaves"));
    if (! speed.held) speed.set (std::log (k->hz) / std::log (20.0f)); if (! length.held) length.set (k->gate); if (wants() != getHeight() && onSize) onSize(); resized();
}
void KeysView::resized()
{
    auto r = getLocalBounds(); auto row = [&] (std::initializer_list<juce::Component*> cs) { auto a = r.removeFromTop (24); r.removeFromTop (3); const int n = (int) cs.size(), w = (a.getWidth() - 3 * (n - 1)) / n; for (auto* c : cs) { c->setBounds (a.removeFromLeft (w)); a.removeFromLeft (3); } };
    if (tonal.isVisible()) row ({ &modes[0], &tonal, &modes[1], &modes[2] }); else row ({ &modes[0], &modes[1], &modes[2] }); if (order.isVisible()) { row ({ &order, &chord, &octaves }); row ({ &rate, &latch, &grid }); } else row ({ &rate, &latch }); auto a = r.removeFromTop (kRowSmall); if (speed.isVisible()) { speed.setBounds (a.removeFromLeft (a.getWidth() / 2 - 3)); a.removeFromLeft (6); } length.setBounds (a);
}
