#include "Editor.h"
using namespace tl; using juce::String; using juce::PopupMenu;

// Puts any of a plug-in's parameters on a knob in Twinlane, where it can be automated.
void addPluginKnobItems (PopupMenu& m, Processor& p, int id, const PluginRef& r)
{
    auto* q = &p; const auto names = p.plugins.params (id); const int last = p.plugins.lastTouched (id); auto put = [q, id] (int n) { const PluginRef* now = nullptr; if (const auto* x = q->song().slot (id); x && x->plugin) now = x->plugin.get(); else for (auto& i : q->song().instruments) if (i && i->plugin && i->plugId == id) now = i->plugin.get(); if (now == nullptr) return; float v = 0; if (const auto made = q->plugins.assign (id, *now, n, v)) q->changePlugin (id, [&] (PluginRef& y, std::array<float, kPlugKnobs>& vs) { y.knobs = made->knobs; vs[made->knobs.size() - 1] = v; }); };
    const bool room = (int) r.knobs.size() < kPlugKnobs; m.addItem (last >= 0 && last < names.size() ? "Put what I just moved on a knob:  " + names[last] : String ("Move something in its window, then come back here to put it on a knob"), last >= 0 && room, false, [put, last] { put (last); });
    PopupMenu all, some; int n = 0, from = 0; String first; juce::StringArray have; for (auto& k : r.knobs) have.add (k.name); for (int i = 0; i < names.size() && i < 3000; ++i) { if (names[i].isEmpty() || names[i].startsWithIgnoreCase ("MIDI CC")) continue; if (n == 0) { first = names[i]; from = i; } some.addItem (names[i], ! have.contains (names[i]), have.contains (names[i]), [put, i] { put (i); }); if (++n == 30) { all.addSubMenu (first + "  ...", some); some = {}; n = 0; } } if (n > 0) all.addSubMenu (first + "  ...", some); juce::ignoreUnused (from);
    m.addSubMenu ("Put a parameter on a knob", all, room && names.size() > 0); PopupMenu off; for (size_t k = 0; k < r.knobs.size(); ++k) off.addItem (r.knobs[k].name, [q, id, key = r.knobs[k].id] { q->changePlugin (id, [&] (PluginRef& y, std::array<float, kPlugKnobs>& vs) { for (size_t i = 0; i < y.knobs.size(); ++i) if (y.knobs[i].id == key) { y.knobs.erase (y.knobs.begin() + (long) i); for (size_t j = i; j + 1 < vs.size(); ++j) vs[j] = vs[j + 1]; return; } }); }); m.addSubMenu ("Take a knob away", off, ! r.knobs.empty());
}

PluginView::PluginView (Processor& q, std::function<void (int)> a) : p (q), automate (std::move (a))
{
    for (juce::Component* c : { (juce::Component*) &openB, (juce::Component*) &knobB, (juce::Component*) &level, (juce::Component*) &port }) addAndMakeVisible (c); port.setViewedComponent (&inner, false); port.setScrollBarsShown (true, false); port.setScrollBarThickness (9);
    openB.onClick = [this] { if (const auto* i = inst()) { if (p.plugins.problem (i->plugId).isNotEmpty()) { p.plugins.retry (i->plugId); p.edit ([] (Song&) {}, false); } else p.plugins.open (i->plugId, i->name); } }; knobB.onClick = [this] { if (const auto* i = inst()) { PopupMenu m; addPluginKnobItems (m, p, i->plugId, *i->plugin); m.showMenuAsync (PopupMenu::Options().withTargetComponent (knobB)); } };
    level.name = "Level"; level.nameW = 60; level.valueW = 70; level.colour = col::inst; level.reset = 0.4f; level.text = [] (float v) { return v < 0.001f ? String ("silent") : String (juce::Decibels::gainToDecibels (v * 2 / 0.8f), 1) + " dB"; }; level.onTouch = [this] (bool d) { if (d) p.pushUndo(); }; level.onChange = [this] (float v) { p.editInstrument (p.ui.inst, [v] (Instrument& i) { i.gain = v * 2; }, false); };
}
const Instrument* PluginView::inst() const { const auto& v = p.song().instruments; return p.ui.inst < (int) v.size() && v[(size_t) p.ui.inst] && v[(size_t) p.ui.inst]->plugin ? v[(size_t) p.ui.inst].get() : nullptr; }
void PluginView::refresh()
{
    const auto* i = inst(); if (i == nullptr) return; const auto& ks = i->plugin->knobs; String now; now << i->plugId << "/" << p.ui.inst << ":"; for (auto& k : ks) now << k.id << ",";
    if (now != built)
    {
        built = now; knobs.clear(); for (size_t k = 0; k < ks.size(); ++k) { auto n = std::make_unique<Knob>(); const int key = synKey (p.ui.inst, (int) k / 6, (int) k % 6); n->name = ks[k].name; n->colour = col::inst; n->reset = i->plugV[k]; n->text = [this, key] (float v) { return p.keyText (key, v); }; n->onTouch = [this, key] (bool d) { p.touch (p.ui.track, key, d); }; n->onChange = [this, key] (float v) { p.setParam (p.ui.track, key, v); }; n->onMenu = [this, key] { automate (key); }; inner.addAndMakeVisible (*n); knobs.push_back (std::move (n)); } layout(); repaint();
    }
    const auto& pt = p.pattern().tracks[(size_t) p.ui.track]; const double line = p.engine.trackLine[(size_t) p.ui.track]; for (size_t k = 0; k < knobs.size(); ++k) { const auto& c = pt.curves[synKey (p.ui.inst, (int) k / 6, (int) k % 6)]; if (! knobs[k]->held) { float x = p.engine.playing && ! c.empty() ? evalCurve (c, line) : i->plugV[k]; const bool moved = p.lfoAt (-1, synKey (p.ui.inst, (int) k / 6, (int) k % 6), x); knobs[k]->set (x, moved || ! c.empty()); } }
    const auto bad = p.plugins.problem (i->plugId); openB.setButtonText (! p.plugins.enabled ? "Plays in the Twinlane program only" : bad.isEmpty() ? "Open its window" : bad + ". Try again"); openB.setEnabled (p.plugins.enabled); if (! level.held) level.set (i->gain / 2);
}
void PluginView::layout() { const int w = port.getWidth() - 10; int y = 0; for (auto& k : knobs) { k->setBounds (0, y, w, kRow - 2); y += kRow; } inner.setSize (std::max (1, w), std::max (1, y)); }
void PluginView::resized() { auto r = getLocalBounds(); auto a = r.removeFromTop (28); knobB.setBounds (a.removeFromRight (84)); a.removeFromRight (4); openB.setBounds (a); r.removeFromTop (24); level.setBounds (r.removeFromTop (kRowSmall)); r.removeFromTop (6); port.setBounds (r); layout(); }
void PluginView::paint (juce::Graphics& g) { g.fillAll (col::panel); if (const auto* i = inst()) { g.setFont (sans (13)); g.setColour (col::dim.brighter (0.3f)); g.drawText (i->plugin->name + (i->plugin->maker.isNotEmpty() ? "  by " + i->plugin->maker : String()), getLocalBounds().withTrimmedTop (28).removeFromTop (22).reduced (2, 0), juce::Justification::centredLeft); } }
