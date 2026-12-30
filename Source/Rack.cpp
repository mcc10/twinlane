#include "Editor.h"
#include "NoteFx.h"
using namespace tl; using juce::String; using juce::PopupMenu;

constexpr int graphH = 300, titleH = 28; // the 10-band EQ's curve and faders
static juce::Colour colourOf (int type) { return isNoteFx (type) ? col::play : type == fxSend || type == fxReturn ? col::inst : type == fxCab || type == fxAmp ? col::vol : type == fxDelay || type == fxReverb || (type >= fxAmp && fxSpec (type).send) ? col::audio : col::fx; }

RackView::RackView (Processor& pr, std::function<void (int)> a) : p (pr), automate (std::move (a))
{
    for (int c = 0; c < kPaths + kReturns; ++c)
    {
        auto* b = tabs.add (new Btn (c == 0 ? String ("Sound") : chainName (c), c < kPaths ? col::fx : col::inst)); addAndMakeVisible (b);
        b->onClick = [this, c] { p.ui.master = false; sel = c; refresh(); resized(); p.sendChangeMessage(); };
        b->setTooltip (c == 0 ? "Effects on the sound of this track. Effects on its notes (MIDI) are under Notes" : c < kPaths ? "A parallel chain inside this track. A Send feeds it; it joins back at a Return, or at the end" : "Shared by every track. Any Send can feed it");
    }
    addAndMakeVisible (notesTab); notesTab.setTooltip ("What happens to this track's notes before its instrument plays them: transpose, scales, chords, arps, echoes. For the grid and for the keys"); notesTab.onClick = [this] { p.ui.master = false; sel = kNoteChain; refresh(); resized(); p.sendChangeMessage(); };
    addChildComponent (write); write.setTooltip ("Puts what these effects play into this pattern as plain notes, and turns them off. Undo brings everything back"); write.onClick = [this] { writeNotes(); };
    auto* gb = tabs.add (new Btn ("Group", col::play)); addChildComponent (gb); gb->onClick = [this] { p.ui.master = false; showGroup(); refresh(); resized(); }; gb->setTooltip ("Effects on this track's whole group, after its tracks are mixed");
    auto* mb = tabs.add (new Btn ("Master", col::play)); addAndMakeVisible (mb); mb->onClick = [this] { p.selectMaster(); }; mb->setTooltip ("Effects on everything, after all tracks and returns");
    addAndMakeVisible (bypass); bypass.setTooltip ("Switches the whole chain off and on, to compare. Effects you had bypassed yourself stay that way");
    bypass.onClick = [this] // remembers which were on
    {
        const int t = p.ui.track, c = sel; const auto ch = chain(); bool any = false; for (auto& x : ch) any |= x.on; auto& was = resting[c < kPaths ? c + 100 * (t + 1) : c];
        if (any) { was.clear(); for (auto& x : ch) if (x.on) was.insert (x.id); } const auto wake = was; bool known = false; for (auto& x : ch) known |= wake.count (x.id) > 0;
        p.edit ([&] (Song& s) { for (auto& x : s.chain (t, c)) x.on = any ? false : ! known || wake.count (x.id) > 0; });
    };
    addAndMakeVisible (add); add.onClick = [this] { addMenu(); };
    addChildComponent (mute); mute.onClick = [this] { p.edit ([this] (Song& s) { auto& m = busMute (s); m = ! m; }); };
    addChildComponent (level); level.name = "Level"; level.reset = 0.8f; level.colour = col::inst; level.text = [] (float v) { return paramText (pVolume, v); };
    level.onTouch = [this] (bool d) { p.touch (p.ui.track, busKey(), d); }; level.onChange = [this] (float v) { p.setParam (p.ui.track, busKey(), v); }; level.onMenu = [this] { automate (busKey()); };
    addAndMakeVisible (port); port.setViewedComponent (&strip, false); port.setScrollBarsShown (true, false); port.setScrollBarThickness (9);
}
float& RackView::busLevel (Song& s) const { return isPad() ? s.master.level : sel == kMasterChain ? s.master.level : sel >= kGroupChain ? s.groups[(size_t) (sel - kGroupChain)].level : s.returns[(size_t) (sel - kPaths)].level; }
bool& RackView::busMute (Song& s) const { return isPad() ? s.master.mute : sel == kMasterChain ? s.master.mute : sel >= kGroupChain ? s.groups[(size_t) (sel - kGroupChain)].mute : s.returns[(size_t) (sel - kPaths)].mute; }
void RackView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setColour (col::bg); g.fillRect (port.getBounds());
    { // whose effects these are
        const auto& s = p.song(); const int t = p.ui.track, grp = s.tracks[(size_t) t].group; auto tint = grp >= 0 ? PatternView::groupColour (s.groups[(size_t) grp].colour) : col::play; String name = String (s.posOf (t) + 1) + "  " + s.tracks[(size_t) t].name, what = isNotes() ? String ("its notes") : sel == 0 ? "main chain" : chainName (sel);
        if (isPad()) { const int slot = (sel - kPadChain) / 64, k = (sel - kPadChain) % 64; const auto& is = s.instruments; const auto* i = slot < (int) is.size() ? is[(size_t) slot].get() : nullptr; name = chainName (sel) + (i && i->rack && i->rack->pads[(size_t) k].name.isNotEmpty() ? "  " + i->rack->pads[(size_t) k].name : String()); what = "this pad only"; tint = col::inst; } else if (sel == kMasterChain) { name = "Master"; what = "everything"; tint = col::play; } else if (sel >= kGroupChain) { name = grp >= 0 ? s.groups[(size_t) grp].name : String ("Group"); what = "the whole group"; } else if (sel >= kPaths) { name = chainName (sel); what = "shared by every track"; tint = col::inst; }
        const auto ch = chain(); int on = 0; for (auto& x : ch) on += x.on; what << (ch.empty() ? String (",  empty") : ",  " + String (on) + " of " + String (ch.size()) + " on"); g.setColour (tint.withAlpha (0.22f)); g.fillRect (who); g.setColour (tint); g.fillRect (who.withWidth (5)); auto r = who.withTrimmedLeft (14).withTrimmedRight (10); g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.75f)); g.drawText (what, r, juce::Justification::centredRight); g.setFont (sans (17, true)); g.setColour (col::text); g.drawText (name, r.withTrimmedRight (juce::GlyphArrangement::getStringWidthInt (sans (13), what) + 10), juce::Justification::centredLeft);
    }
    if (chain().empty())
    {
        g.setColour (col::dim); g.setFont (sans (14));
        g.drawFittedText (isPad() ? String ("Effects for this pad alone. After them its sound goes to its Out. Press Add effect.") : sel == kMasterChain ? String ("Effects here work on everything. Press Add effect.") : isNotes() ? "Nothing changes this track's notes yet. Add a chord, an arp, a scale, a transpose or an echo here: it works on the grid and on the keys you play, from top to bottom." : sel == 0 ? "No effects on this track yet. Press Add effect." : sel >= kGroupChain ? "Effects here work on the whole group. Press Add effect." : sel < kPaths ? "Add effects here, then put a Send to " + chainName (sel) + " in the Main chain." : "Add effects here, then put a Send to " + chainName (sel) + " on any track.", port.getBounds().reduced (20), juce::Justification::centred, 4);
    }
    if (dropAt >= 0)
    {
        const int y = cards.empty() ? 0 : dropAt < (int) cards.size() ? cards[(size_t) dropAt]->getY() - 4 : cards.back()->getBottom();
        g.setColour (col::play); g.fillRect (port.getX(), port.getY() + y - port.getViewPositionY(), port.getWidth(), 3);
    }
}
void RackView::resized()
{
    auto r = getLocalBounds().reduced (8, 4); who = r.removeFromTop (30); r.removeFromTop (5); auto a = r.removeFromTop (24), b = r.removeFromTop (27).withTrimmedTop (3);
    const int w = (a.getWidth() - 15) / 6; notesTab.setBounds (a.removeFromLeft (w)); a.removeFromLeft (3); for (int c : { 0, 1, 2, (int) kGroupChain, (int) kGroupChain + 1 }) { tabs[c]->setBounds (a.removeFromLeft (w)); a.removeFromLeft (3); }
    const int w2 = (b.getWidth() - 9) / 4; for (int c = kPaths; c < kGroupChain; ++c) { tabs[c]->setBounds (b.removeFromLeft (w2)); b.removeFromLeft (3); }
    r.removeFromTop (6); auto top = r.removeFromTop (hasLevel() ? kRow : 26); add.setBounds (top.removeFromLeft (96).withHeight (26)); top.removeFromLeft (4); bypass.setBounds (top.removeFromLeft (84).withHeight (26)); write.setVisible (isNotes()); if (isNotes()) { top.removeFromLeft (4); write.setBounds (top.removeFromLeft (150).withHeight (26)); } if (hasLevel()) { top.removeFromLeft (8); mute.setBounds (top.removeFromRight (54).withHeight (26)); top.removeFromRight (8); level.setBounds (top); }
    r.removeFromTop (6); port.setBounds (r); if (finder != nullptr) { finder->setBounds (r.withTop (add.getY())); finder->toFront (false); }
    int y = 0; const int cw = r.getWidth() - 10; for (auto& c : cards) { const int h = c->height(); c->setBounds (0, y, cw, h); y += h + 6; }
    strip.setSize (cw, std::max (y, 1));
}
constexpr int stepsH = 74;
int RackView::Card::height() const { if (steps) return titleH + 10 + stepsH + (int) knobs.size() * kRow + 6; if (graph) return titleH + 6 + graphH + 30 + 3 * kRow + 8; return titleH + 6 + (int) knobs.size() * kRow + (target.isVisible() ? 26 : 0) + 4; }
void RackView::mouseDown (const juce::MouseEvent& e) // the name at the top: go to another track
{
    if (! who.contains (e.getPosition())) return; juce::PopupMenu m; const auto& s = p.song(); for (int t : s.layout) { int n = 0; for (int c = 0; c < kPaths; ++c) n += (int) s.chain (t, c).size(); m.addItem (String (s.posOf (t) + 1) + "  " + s.tracks[(size_t) t].name + (n > 0 ? "   (" + String (n) + ")" : String()), true, sel < kPaths && t == p.ui.track, [this, t] { p.ui.master = false; p.ui.track = t; p.engine.midiTrack = t; sel = 0; p.sendChangeMessage(); refresh(); resized(); repaint(); }); }
    m.addSeparator(); m.addItem ("Master", true, sel == kMasterChain, [this] { p.selectMaster(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (who)));
}
void RackView::refresh()
{
    repaint (who);
    const int grp = p.song().tracks[(size_t) p.ui.track].group; if (p.ui.master) sel = kMasterChain; else if (isPad()) { const int slot = (sel - kPadChain) / 64; const auto& is = p.song().instruments; if (slot >= (int) is.size() || ! is[(size_t) slot] || ! is[(size_t) slot]->rack) sel = 0; } else if (sel >= kGroupChain) { sel = grp < 0 || sel == kMasterChain ? 0 : kGroupChain + grp; } tabs[kGroupChain]->setVisible (grp >= 0);
    if (finder != nullptr && findFor != p.ui.track * 10000 + sel) finder.reset(); // it lists what suits one chain, so it goes when another is opened
    String now; now << p.ui.track << "/" << sel << ":"; for (auto& x : chain()) { now << x.id << "." << x.type << " "; if (x.plugin) for (auto& k : x.plugin->knobs) now << k.id << ","; }
    if (sel >= kPaths) now = now.fromFirstOccurrenceOf ("/", false, false); // returns are the same from every track
    for (int c = 0; c < tabs.size(); ++c) { if (c == kGroupChain && grp < 0) continue; const int real = c == kGroupChain ? kGroupChain + grp : c == kGroupChain + 1 ? (int) kMasterChain : c; tabs[c]->setToggleState (real == sel, juce::dontSendNotification); const auto n = p.song().chain (p.ui.track, real).size(); tabs[c]->setButtonText ((c == kGroupChain ? p.song().groups[(size_t) grp].name : real == 0 ? String ("Sound") : chainName (real)) + (n > 0 ? " *" : "")); }
    { const auto n = p.song().chain (p.ui.track, kNoteChain).size(); notesTab.setToggleState (isNotes(), juce::dontSendNotification); notesTab.setButtonText (n > 0 ? "Notes *" : "Notes"); write.setEnabled (isNotes() && notesChanged (p.song().tracks[(size_t) p.ui.track])); write.setVisible (isNotes()); }
    mute.setVisible (hasLevel()); level.setVisible (hasLevel());
    if (hasLevel()) { auto& s = const_cast<Song&> (p.song()); mute.setToggleState (busMute (s), juce::dontSendNotification); if (! level.held) { float x = busLevel (s); const bool moved = p.shown (busKey(), x); level.set (x, moved); } }
    if (now != built)
    {
        built = now; cards.clear();
        for (auto& x : chain()) { cards.push_back (std::make_unique<Card> (*this, x.id)); strip.addAndMakeVisible (*cards.back()); }
        repaint();
    }
    for (auto& c : cards) { if (const auto* q = p.song().slot (c->id); q && (hasEar (q->type) || q->type == fxLimit || q->type == fxMax)) { const float now2 = p.engine.playing || c->shown < 0.99f ? p.engine.turnedDown (c->id) : 1.0f; if (std::abs (now2 - c->shown) > 0.003f) { c->shown = now2; c->repaint (0, 0, c->getWidth(), titleH); } } c->update(); const auto* s = p.song().slot (c->id); const float a = s && ! s->on ? 0.4f : 1.0f; for (auto& k : c->knobs) k->setAlpha (a); if (c->graph) c->graph->setAlpha (a); }
    { bool any = false; for (auto& x : chain()) any |= x.on; const bool have = ! chain().empty(); bypass.setEnabled (have); bypass.setToggleState (have && ! any, juce::dontSendNotification); bypass.setButtonText (have && ! any ? "All bypassed" : "Bypass all"); }
    const int want = cards.empty() ? 0 : cards.back()->getBottom(); if (now != laid || want != strip.getHeight() - 6) { laid = now; resized(); }
}

RackView::Card::Card (RackView& r, int slot) : rack (r), id (slot)
{
    const auto* s = r.p.song().slot (id); const auto& sp = fxSpec (s->type);
    auto make = [&] (int k, const String& name)
    {
        auto n = std::make_unique<Knob>(); const int key = fxKey (id, k); auto& p = rack.p;
        n->name = name; n->colour = k == kMix ? col::play : colourOf (s->type); n->reset = makeFx (s->type, 0).v[(size_t) k]; n->text = [&p, key] (float v) { return p.keyText (key, v); };
        n->onTouch = [&p, key] (bool d) { p.touch (p.ui.track, key, d); }; n->onChange = [&p, key] (float v) { p.setParam (p.ui.track, key, v); }; n->onMenu = [this, key] { rack.automate (key); };
        n->centred = std::abs (n->reset - 0.5f) < 0.001f && n->text (0.5f).startsWithChar ('0');
        if (k != kMix && s->type != fxPlugin && k < (int) fxSpec (s->type).knobs.size()) n->steps = fxSpec (s->type).knobs[(size_t) k].steps; if (k != kMix && s->type == fxPlugin && s->plugin) if (auto* q = r.p.plugins.patch (s->id)) { const int at = k < 7 ? k : k - 1; if (at < (int) s->plugin->knobs.size()) for (int z = 0; z < q->knobCount(); ++z) if (q->knob (z).id == s->plugin->knobs[(size_t) at].id && q->knob (z).choices.size() > 1) n->steps = q->knob (z).steps; } n->getProperties().set ("k", k); addAndMakeVisible (*n); knobs.push_back (std::move (n));
    };
    if (s->type == fxEq10)
    {
        graph = std::make_unique<Graph> (*this); addAndMakeVisible (*graph); addAndMakeVisible (shape); shape.onClick = [this] { graph->bandMenu (false); };
        for (int k = eqGain; k < eqWidth + kEqBands; ++k) make (k, k < eqFreq ? String ("Gain") : k < eqWidth ? String ("Frequency") : "Width, band " + String (k - eqWidth + 1)); make (eqOut, "Output");
    }
    else if (s->plugin) for (size_t k = 0; k < s->plugin->knobs.size(); ++k) make (plugSlot ((int) k), s->plugin->knobs[k].name);
    else for (size_t k = 0; k < sp.knobs.size(); ++k) make ((int) k, sp.knobs[k].name);
    make (kMix, sp.mixName); if (s->type == nfArp) { steps = std::make_unique<Steps> (*this); steps->setTooltip ("The rhythm. Drag a bar for how loud that step is, click its foot for a rest, right-click for ready-made ones"); addAndMakeVisible (*steps); }
    if (s->type == fxLooper) { addAndMakeVisible (target); addAndMakeVisible (shape); target.setTooltip ("All the loopers of the song, with big buttons and their waves"); target.onClick = [this] { openWindow (rack.p, looperWindow); }; shape.setTooltip (String (loop::actName (loop::play)) + ". " + loop::actAbout (loop::play)); shape.onStateChange = [this] { const bool down = shape.isDown(); if (down == pressed) return; pressed = down; for (auto& l : rack.p.engine.loopers()) if (l.slot == id) l.dev->tell (down ? loop::play : loop::playUp); }; }
    if (s->type == fxSend || s->type == fxReturn || s->type == fxCab || s->type == fxPlugin || hasEar (s->type)) { addAndMakeVisible (target); target.onClick = [this] { if (hasEar (rack.p.song().slot (id)->type)) { rack.earMenu (id); return; } if (const auto* x = rack.p.song().slot (id); x && x->plugin) { if (rack.p.plugins.problem (id).isNotEmpty()) { rack.p.plugins.retry (id); rack.p.edit ([] (Song&) {}, false); } else rack.p.plugins.open (id, x->plugin->name); return; } if (rack.p.song().slot (id)->type == fxCab) rack.loadCab (id); else rack.targetMenu (id); }; }
}
static bool earThere (const Song&, int ear); static String earName (const Song&, int ear); // see earMenu
void RackView::Card::update()
{
    auto& p = rack.p; const auto* s = p.song().slot (id); if (s == nullptr) return;
    const auto t = (size_t) p.ui.track; const auto& pat = p.pattern();
    for (auto& k : knobs)
    {
        if (k->held) continue;
        const int i = k->getProperties()["k"], key = fxKey (id, i); float v = s->v[(size_t) i]; bool on = false;
        for (size_t q = 0; q < kTracks; ++q) // a return's automation can live on any lane
            if (rack.sel >= kPaths || q == t)
                if (const auto& c = pat.tracks[q].curves[key]; ! c.empty()) { on = true; if (p.engine.playing) v = evalCurve (c, p.engine.trackLine[q]); }
        if (p.lfoAt (-1, key, v)) on = true; k->set (v, on);
    }
    if (steps) { std::array<float, 16> now {}; for (int k = 0; k < kArpSteps; ++k) { now[(size_t) k] = s->v[(size_t) (kArpStep0 + k)]; if (const auto& c = pat.tracks[t].curves[fxKey (id, kArpStep0 + k)]; ! c.empty() && p.engine.playing) now[(size_t) k] = evalCurve (c, p.engine.trackLine[t]); } const int count = stepOf (s->v[6], kArpSteps) + 1; if (steps->hold < 0 && (now != steps->v || count != steps->count)) { steps->v = now; steps->count = count; steps->repaint(); } }
    if (graph)
    {
        auto& gv = graph->v; const auto was = gv; gv = s->v; for (auto& k : knobs) gv[(size_t) (int) k->getProperties()["k"]] = k->value; if (gv != was) graph->repaint();
shape.setButtonText ("Type: " + String (eqKindName (eqKind (graph->v.data(), band)))); shape.setTooltip ("The kind of filter on the selected band. Right-click a band and drag to change its width");
        repaint (0, 28 + graphH - 4, getWidth(), 34);
    }
    else if (isNoteFx (s->type)) {}
    else if (s->type == fxLooper) { target.setButtonText ("Looper window"); target.setColour (Btn::buttonColourId, juce::Colour (0xff585858)); for (auto& l : p.engine.loopers()) if (l.slot == id) { const int st = l.dev->state; shape.setButtonText (loop::pressName (st)); shape.setColour (Btn::buttonColourId, loopColour (st)); shape.setColour (Btn::textColourOffId, st == loop::empty || st == loop::stopped ? col::text : col::bg); } }
    else if (s->plugin) { const auto bad = p.plugins.problem (id); target.setButtonText (bad.isEmpty() ? "Open its window" : bad + ". Try again"); target.setColour (Btn::textColourOffId, bad.isEmpty() ? col::text : col::rec); }
    else if (hasEar (s->type)) { const bool there = earThere (p.song(), s->ear), aloud = p.engine.listenTo == id; target.setButtonText ((aloud ? "Hearing only: " : "Listens to: ") + earName (p.song(), s->ear)); target.setColour (Btn::buttonColourId, juce::Colour (0xff585858)); target.setColour (Btn::textColourOffId, aloud || ! there ? col::rec : s->ear >= 0 ? col::play : col::text); target.setTooltip ("Side-chain: another channel, a group or one drum pad can push this sound down. A channel counts from before its volume, so one turned all the way down still works"); }
    else if (s->type == fxCab) target.setButtonText (s->ir ? s->ir->name : "Load file...");
    else if (s->type == fxSend) target.setButtonText ("to " + (s->target >= kPaths && s->target < kPaths + kReturns ? rack.p.song().backName (s->target - kPaths) + (rack.p.song().hasBack (s->target - kPaths) ? "" : " (not there)") : chainName (s->target)));
    else
    {
        bool fed = false; for (auto& x : rack.chain()) { if (x.id == id) break; fed |= x.type == fxSend && x.target == s->target; }
        target.setButtonText ("from " + chainName (s->target)); target.setTooltip (fed ? "" : "Nothing is sent to this path yet. Put a Send before this Return.");
        target.setColour (Btn::textColourOffId, fed ? col::text : col::rec);
    }
    repaint (0, 0, getWidth(), 24);
}
void RackView::Card::paint (juce::Graphics& g)
{
    const auto* s = rack.p.song().slot (id); if (s == nullptr) return;
    g.setColour (dragging ? col::raised.brighter (0.15f) : col::raised); g.fillRoundedRectangle (getLocalBounds().toFloat(), 1.5f);
    const auto c = colourOf (s->type); g.setColour (s->on ? c : col::line); g.fillRoundedRectangle (getLocalBounds().removeFromTop (titleH).toFloat(), 1.5f); const auto ink = s->on ? col::bg : col::text;
    g.setColour (ink.withAlpha (0.7f)); for (int q = 0; q < 6; ++q) g.fillRect (7 + (q % 2) * 5, 7 + (q / 2) * 5, 3, 3); // the grip
    const auto sw = switchBox(); g.setFont (sans (14, true)); g.setColour (ink); g.drawFittedText (s->plugin ? s->plugin->name : String (fxSpec (s->type).name), 23, 0, sw.getX() - 27, titleH, juce::Justification::centredLeft, 1, 0.8f);
    if (s->plugin) for (auto& l : patchLanguages()) if (s->plugin->maker == l.name) { g.setFont (sans (12)); g.setColour (ink.withAlpha (0.75f)); g.drawText (l.name, 23, 0, sw.getX() - 31, titleH, juce::Justification::centredRight); g.setColour (ink); } // a Portal: its language
    if (shown < 0.995f && s->on) { const float cutDb = -juce::Decibels::gainToDecibels (shown); g.setFont (sans (12)); g.drawText ("-" + String (cutDb, 1) + " dB", 23, 0, sw.getX() - 31, titleH, juce::Justification::centredRight); g.fillRect (23.0f, titleH - 3.0f, (float) (sw.getX() - 31) * std::min (1.0f, cutDb / 18), 3.0f); } // how much it is turning down
    g.setColour (s->on ? col::bg : col::raised); g.fillRoundedRectangle (sw.toFloat(), 2); g.setFont (sans (12, true)); g.setColour (s->on ? c : col::text); g.drawText (s->on ? "On" : "Bypassed", sw, juce::Justification::centred);
    if (graph) { g.setFont (sans (14, true)); g.setColour (juce::Colours::white); const auto& v = graph->v; const double hz = eqHz (v[(size_t) (eqFreq + band)]); const int kind = eqKind (v.data(), band); String t = "Band " + String (band + 1) + "    " + (hz >= 1000 ? String (hz / 1000, 2) + " kHz" : String (juce::roundToInt (hz)) + " Hz"); if (kind <= eqHighShelf) { const float db = (v[(size_t) (eqGain + band)] - 0.5f) * 36; t << "    " << (db > 0.04f ? "+" : "") << String (std::abs (db) < 0.05f ? 0.0f : db, 1) << " dB"; } g.drawText (t, 8, titleH + 4 + graphH, getWidth() - 130, 30, juce::Justification::centredLeft); }
    g.setColour (ink); const float x = (float) getWidth() - 14, my = titleH / 2.0f; g.drawLine (x - 4, my - 4, x + 4, my + 4, 2); g.drawLine (x - 4, my + 4, x + 4, my - 4, 2);
    const auto ch = rack.chain(); for (int up = 0; up < 2; ++up) // arrows that move it one place
    {
        const float cx = (float) getWidth() - (up ? 68.0f : 42.0f); const bool can = up ? ch.front().id != id : ch.back().id != id; juce::Path a; if (up) a.addTriangle (cx - 8, my + 5, cx + 8, my + 5, cx, my - 6); else a.addTriangle (cx - 8, my - 5, cx + 8, my - 5, cx, my + 6); g.setColour (ink.withAlpha (can ? 1.0f : 0.25f)); g.fillPath (a);
    }
}
void RackView::Card::resized()
{
    auto r = getLocalBounds().withTrimmedTop (titleH + 4).reduced (8, 0); if (target.isVisible()) { auto a = r.removeFromTop (22); if (! graph && shape.isVisible()) { shape.setBounds (a.removeFromLeft (a.getWidth() / 2 - 2)); a.removeFromLeft (4); } target.setBounds (a); r.removeFromTop (4); }
    if (graph)
    {
        graph->setBounds (r.removeFromTop (graphH)); auto t = r.removeFromTop (30); shape.setVisible (true); shape.setBounds (t.removeFromRight (124).reduced (0, 3)); shape.setColour (Btn::buttonColourId, juce::Colour (0xff585858));
        const int at[] = { eqWidth + band, eqOut, kMix }; std::sort (knobs.begin(), knobs.end(), [&] (auto& a, auto& b) { auto rank = [&] (auto& k) { const int q = k->getProperties()["k"]; return q == at[0] ? 0 : q == at[1] ? 1 : q == at[2] ? 2 : 3 + q; }; return rank (a) < rank (b); });
        for (auto& k : knobs) { const int i = k->getProperties()["k"]; const bool mine = i == eqOut || i == kMix || i == eqWidth + band; k->setVisible (mine); if (mine) k->setBounds (r.removeFromTop (kRow).withTrimmedBottom (2)); }
        return;
    }
    if (steps) { steps->setBounds (r.removeFromTop (stepsH)); r.removeFromTop (4); }
    for (auto& k : knobs) k->setBounds (r.removeFromTop (kRow).withTrimmedBottom (2));
}
void RackView::Card::Steps::paint (juce::Graphics& g)
{
    g.setColour (col::bg); g.fillAll(); const auto* s = card.rack.p.song().slot (card.id); const bool on = s && s->on; const float w = (float) getWidth() / (float) count, h = (float) getHeight() - 14;
    for (int k = 0; k < count; ++k)
    {
        const float x = (float) k * w, y = h * v[(size_t) k]; g.setColour (juce::Colour (k % 4 == 0 ? 0xff363636 : 0xff2b2b2b)); g.fillRect (x + 1, 0.0f, w - 2, h); g.setColour (col::play.withAlpha (on ? 0.9f : 0.35f)); if (v[(size_t) k] > 0.02f) g.fillRect (x + 1, h - y, w - 2, y); else { g.setColour (col::dim); g.fillRect (x + w / 2 - 4, h - 6, 8.0f, 2.0f); }
        g.setColour (col::text.withAlpha (0.8f)); g.setFont (sans (11)); g.drawText (String (k + 1), juce::Rectangle<float> (x, h, w, 14), juce::Justification::centred);
    }
}
void RackView::Card::Steps::set (const juce::MouseEvent& e, bool first)
{
    const float h = (float) getHeight() - 14; const int k = at (e.x); float x = juce::jlimit (0.0f, 1.0f, 1 - (float) e.y / h); if (x < 0.1f) x = 0; if (x > 0.95f) x = 1; if (first) want = v[(size_t) k] <= 0.02f && x == 0 ? 1.0f : x; if (e.getDistanceFromDragStart() > 4) want = x;
    if (v[(size_t) k] != want) { v[(size_t) k] = want; auto& p = card.rack.p; const int id = card.id; p.edit ([=, w = want] (Song& s) { if (auto* q = s.slot (id)) q->v[(size_t) (kArpStep0 + k)] = w; }, false); repaint(); }
}
void RackView::Card::Steps::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        PopupMenu m; auto* p = &card.rack.p; const int id = card.id; auto item = [&] (const String& name, const char* text) { m.addItem (name, [p, id, t = String (text)] { p->edit ([&] (Song& s) { if (auto* q = s.slot (id)) { q->v[6] = ((float) t.length() - 0.5f) / kArpSteps; for (int k = 0; k < t.length(); ++k) q->v[(size_t) (kArpStep0 + k)] = t[k] == 'X' ? 1.0f : t[k] == 'x' ? 0.6f : 0.0f; } }); }); };
        m.addSectionHeader ("Rhythms"); item ("Every step", "XXXXXXXXXXXXXXXX"); item ("Loud on the beat", "XxxxXxxxXxxxXxxx"); item ("Off the beat", "..X...X...X...X."); item ("Gallop", "X.xxX.xxX.xxX.xx"); item ("Three, three, two", "X..X..X."); item ("Three, three, three, three, four", "X..X..X..X..X..."); item ("Five in eight", "X.XX.XX."); item ("Five in sixteen", "X..X..X...X..X.."); item ("Seven in sixteen", "X.X.X.XX.X.X.XX."); item ("Sevens", "XxxXxXx"); item ("Fives", "XxXxx"); item ("Rolling", "XxxXxxXxxXxxXxXx"); m.showMenuAsync (PopupMenu::Options()); return;
    }
    hold = at (e.x); card.rack.p.edit ([] (Song&) {}); set (e, true); // one undo for the whole gesture
}
void RackView::Card::Steps::mouseUp (const juce::MouseEvent&) { hold = -1; }
void RackView::writeNotes()
{
    const int t = p.ui.track; int lost = 0; const auto made = tl::writeNotes (p.song(), t, p.patternIndex(), lost); const int at = p.patternIndex();
    p.edit ([&] (Song& s) { s.patterns[(size_t) at] = std::make_shared<Pattern> (made); for (auto& x : s.chain (t, kNoteChain)) x.on = false; auto& tr = s.tracks[(size_t) t]; tr.cols = std::max (tr.cols, columnsUsed (s.patterns, t)); });
    if (lost > 0) tell ("Some notes did not fit", "A step holds at most " + String (kCols) + " notes on a track, so " + String (lost) + " were left out. Undo brings everything back.");
}
void RackView::Card::pickBand (int b) { if (b != band) { band = b; resized(); repaint(); } }

// The curve with a handle on every band, and a fader for each underneath.
constexpr int eqFaders = 104;
juce::Rectangle<int> RackView::Card::Graph::plot() const { return getLocalBounds().withTrimmedBottom (eqFaders + 18).withTrimmedLeft (26); }
juce::Rectangle<int> RackView::Card::Graph::fader (int b) const { auto r = getLocalBounds().removeFromBottom (eqFaders); const int w = r.getWidth() / kEqBands; return { r.getX() + b * w, r.getY(), w, r.getHeight() }; }
juce::Point<float> RackView::Card::Graph::handle (int b) const { const auto a = plot().toFloat(); return { a.getX() + v[(size_t) (eqFreq + b)] * a.getWidth(), a.getBottom() - (eqKind (v.data(), b) > eqHighShelf ? 0.5f : v[(size_t) (eqGain + b)]) * a.getHeight() }; } // cuts and notches have no gain, so they sit on the line
void RackView::Card::Graph::paint (juce::Graphics& g)
{
    const auto a = plot(); g.setColour (juce::Colour (0xff101010)); g.fillRect (a); g.setFont (sans (11));
    auto y = [&] (double db) { return (float) a.getCentreY() - (float) (juce::jlimit (-18.0, 18.0, db) / 36) * (float) a.getHeight(); };
    for (int d : { 18, 12, 6, 0, -6, -12, -18 }) { g.setColour (d == 0 ? col::line : col::beat); g.drawHorizontalLine ((int) y (d), (float) a.getX(), (float) a.getRight()); g.setColour (col::dim); g.drawText ((d > 0 ? "+" : "") + String (d), 0, juce::jlimit (0, a.getBottom() - 13, (int) y (d) - 7), 23, 14, juce::Justification::centredRight); }
    for (int f : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) { const int x = a.getX() + (int) (std::log10 (f / 20.0) / 3 * a.getWidth()); g.setColour (col::beat); g.drawVerticalLine (x, (float) a.getY(), (float) a.getBottom()); g.setColour (col::dim); g.drawText (f >= 1000 ? String (f / 1000) + "k" : String (f), x - 16, a.getBottom() + 2, 32, 13, juce::Justification::centred); }
    juce::Path line; for (int x = 0; x <= a.getWidth(); ++x) { const float yy = y (eq10Db (v.data(), eqHz ((float) x / (float) a.getWidth()), card.rack.p.rate())); if (x == 0) line.startNewSubPath ((float) a.getX(), yy); else line.lineTo ((float) (a.getX() + x), yy); }
    auto fill = line; fill.lineTo ((float) a.getRight(), y (0)); fill.lineTo ((float) a.getX(), y (0)); fill.closeSubPath(); g.setColour (col::fx.withAlpha (0.22f)); g.fillPath (fill); g.setColour (col::fx); g.strokePath (line, juce::PathStrokeType (2));
    for (int b = 0; b < kEqBands; ++b)
    {
        const bool on = b == card.band; const auto h = handle (b); g.setColour (on ? juce::Colours::white : col::fx); g.fillEllipse (h.x - 7.5f, h.y - 7.5f, 15, 15); g.setColour (col::bg); g.setFont (sans (11, true)); g.drawText (String (b + 1), (int) h.x - 9, (int) h.y - 7, 18, 14, juce::Justification::centred);
        auto f = fader (b); const float gain = (v[(size_t) (eqGain + b)] - 0.5f) * 36; if (on) { g.setColour (col::raised.brighter (0.25f)); g.fillRect (f.reduced (1, 0)); }
        g.setFont (sans (11.5f, true)); g.setColour (on || std::abs (gain) > 0.04f ? juce::Colours::white : col::dim); g.drawFittedText ((gain > 0.04f ? "+" : "") + String (std::abs (gain) < 0.05f ? 0.0f : gain, 1), f.removeFromTop (15), juce::Justification::centred, 1, 0.7f);
        const double hz = eqHz (v[(size_t) (eqFreq + b)]); g.setFont (sans (11)); g.setColour (col::text.withAlpha (0.8f)); g.drawFittedText (hz >= 1000 ? String (hz / 1000, hz >= 9950 ? 0 : 1) + "k" : String (juce::roundToInt (hz)), f.removeFromBottom (15), juce::Justification::centred, 1, 0.7f);
        f = f.reduced (0, 3).withSizeKeepingCentre (8, f.getHeight() - 6); g.setColour (juce::Colour (0xff101010)); g.fillRect (f); const int at = f.getBottom() - (int) (v[(size_t) (eqGain + b)] * (float) f.getHeight()), mid = f.getCentreY(); g.setColour (col::fx.withAlpha (0.7f)); g.fillRect (f.getX(), std::min (at, mid), f.getWidth(), std::abs (at - mid)); g.setColour (juce::Colours::white); g.fillRect (f.getX() - 5, at - 2, f.getWidth() + 10, 4);
    }
    if (hold == 4) // the width while it is being dragged
    {
        const auto c = handle (card.band); auto box = juce::Rectangle<float> (120, 20).withCentre ({ c.x, c.y - 24 }).constrainedWithin (plot().toFloat()); g.setColour (juce::Colour (0xf0101010)); g.fillRoundedRectangle (box, 3); g.setColour (col::text); g.setFont (sans (13, true)); g.drawText (card.rack.p.keyText (fxKey (card.id, eqWidth + card.band), v[(size_t) (eqWidth + card.band)]), box, juce::Justification::centred);
    }
}
void RackView::Card::Graph::put (int k, float x) { auto& p = card.rack.p; p.setParam (p.ui.track, fxKey (card.id, k), juce::jlimit (0.0f, 1.0f, x)); }
void RackView::Card::Graph::mouseDown (const juce::MouseEvent& e)
{
    hold = 0; int b = -1; if (e.y >= getHeight() - eqFaders) { b = juce::jlimit (0, kEqBands - 1, e.x / std::max (1, getWidth() / kEqBands)); hold = 2; }
    else { float best = 26; for (int i = 0; i < kEqBands; ++i) if (const float d = handle (i).getDistanceFrom (e.position); d < best || (d < 9 && i == card.band)) { best = i == card.band ? 0 : d; b = i; } if (b >= 0) hold = 1; }
    if (b < 0) return; card.pickBand (b); auto& p = card.rack.p; if (e.mods.isPopupMenu()) { hold = 3; from = { v[(size_t) (eqWidth + b)], 0 }; return; } // a drag sets the width; letting go without one opens the menu
    p.touch (p.ui.track, fxKey (card.id, eqGain + b), true); if (hold == 1) p.touch (p.ui.track, fxKey (card.id, eqFreq + b), true); from = { v[(size_t) (eqFreq + b)], v[(size_t) (eqGain + b)] }; if (hold == 2) mouseDrag (e);
}
void RackView::Card::Graph::bandMenu (bool all)
{
    PopupMenu m, w; const int b = card.band; auto* p = &card.rack.p; const int slot = card.id; m.addSectionHeader ("Band " + String (b + 1)); const int now = eqKind (v.data(), b); for (int k = 0; k < kEqKinds; ++k) m.addItem (eqKindName (k), true, now == k, [p, slot, b, k] { p->edit ([=] (Song& g) { if (auto* x = g.slot (slot)) setEqKind (x->v.data(), b, k); }); });
    if (! all) { m.showMenuAsync (PopupMenu::Options().withTargetComponent (card.shape)); return; } m.addSeparator(); struct W { const char* n; double oct; }; for (auto [n, oct] : { W { "Pin sharp", 0.1 }, { "Very narrow", 0.25 }, { "Narrow", 0.5 }, { "Medium", 1 }, { "Wide", 2 }, { "Very wide", 3 }, { "Broad", 4 } }) { const float x = (float) (std::log (oct * 10) / std::log (40.0)); w.addItem (String (n) + "    Q " + String (eqBandQ (x), 2), true, std::abs (v[(size_t) (eqWidth + b)] - x) < 0.02f, [p, slot, b, x] { p->edit ([=] (Song& g) { if (auto* y = g.slot (slot)) y->v[(size_t) (eqWidth + b)] = x; }); }); } m.addSubMenu ("Width", w, now != eqLowShelf && now != eqHighShelf);
    PopupMenu a; auto* r = &card.rack; a.addItem ("Gain", [r, slot, b] { r->automate (fxKey (slot, eqGain + b)); }); a.addItem ("Frequency", [r, slot, b] { r->automate (fxKey (slot, eqFreq + b)); }); a.addItem ("Width", [r, slot, b] { r->automate (fxKey (slot, eqWidth + b)); }); m.addSubMenu ("Automate or learn", a);
    m.addItem ("Reset this band", [p, slot, b] { p->edit ([=] (Song& g) { if (auto* x = g.slot (slot)) { const auto d = makeFx (fxEq10, 0); for (int k : { eqGain + b, eqFreq + b, eqWidth + b }) x->v[(size_t) k] = d.v[(size_t) k]; if (b == 0) x->v[38] = 0; else if (b == kEqBands - 1) x->v[39] = 0; else setEqKind (x->v.data(), b, eqBell); } }); }); m.showMenuAsync (PopupMenu::Options());
}
void RackView::Card::Graph::mouseDrag (const juce::MouseEvent& e)
{
    if (hold == 0) return; const float fine = e.mods.isShiftDown() ? 0.15f : 1.0f;
    if (hold >= 3) { if (hold == 3) { if (e.getDistanceFromDragStart() < 4) return; hold = 4; card.rack.p.touch (card.rack.p.ui.track, fxKey (card.id, eqWidth + card.band), true); } put (eqWidth + card.band, from.x + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 220.0f * fine); repaint(); return; }
    auto snap = [] (float x) { return std::abs (x - 0.5f) < 0.012f ? 0.5f : x; }; // settles on 0 dB
    if (hold == 2) { const auto f = fader (card.band).withTrimmedTop (18).withTrimmedBottom (18); put (eqGain + card.band, snap (fine < 1 ? from.y - (float) e.getDistanceFromDragStartY() / (float) f.getHeight() * fine : (float) (f.getBottom() - e.y) / (float) f.getHeight())); return; }
    const auto a = plot(); put (eqGain + card.band, snap (from.y - (float) e.getDistanceFromDragStartY() / (float) a.getHeight() * fine)); if (std::abs (e.getDistanceFromDragStartX()) > 3) put (eqFreq + card.band, from.x + (float) e.getDistanceFromDragStartX() / (float) a.getWidth() * fine);
}
void RackView::Card::Graph::mouseUp (const juce::MouseEvent&) { if (hold == 0) return; auto& p = card.rack.p; if (hold >= 3) { const bool dragged = std::exchange (hold, 0) == 4; if (dragged) p.touch (p.ui.track, fxKey (card.id, eqWidth + card.band), false); else bandMenu (true); repaint(); return; } p.touch (p.ui.track, fxKey (card.id, eqGain + card.band), false); if (hold == 1) p.touch (p.ui.track, fxKey (card.id, eqFreq + card.band), false); hold = 0; }
void RackView::Card::Graph::mouseDoubleClick (const juce::MouseEvent&) { const int b = card.band; auto& p = card.rack.p; p.edit ([=, slot = card.id] (Song& s) { if (auto* x = s.slot (slot)) { const auto d = makeFx (fxEq10, 0); for (int k : { eqGain + b, eqFreq + b, eqWidth + b }) x->v[(size_t) k] = d.v[(size_t) k]; } }); }
void RackView::Card::Graph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (handle (card.band).getDistanceFrom (e.position) > 26) { Component::mouseWheelMove (e, w); return; } put (eqWidth + card.band, v[(size_t) (eqWidth + card.band)] + (w.deltaY > 0 ? 0.03f : -0.03f)); }
void RackView::Card::mouseDown (const juce::MouseEvent& e)
{
    if (e.y >= titleH) return;
    if (e.mods.isPopupMenu()) return menu();
    const int slot = id; auto& p = rack.p; // removing rebuilds the cards, so do it after this click is over
    if (e.x > getWidth() - 24) { juce::MessageManager::callAsync ([w = juce::Component::SafePointer<RackView> (&rack), slot] { if (w) w->p.removeEffect (slot); }); return; }
    if (e.x > getWidth() - 82) { const int by = e.x < getWidth() - 55 ? -1 : 1; juce::MessageManager::callAsync ([w = juce::Component::SafePointer<RackView> (&rack), slot, by] { if (w) w->nudge (slot, by); }); return; }
    if (switchBox().expanded (2, 4).contains (e.getPosition())) { p.edit ([slot] (Song& s) { if (auto* x = s.slot (slot)) x->on = ! x->on; }); repaint(); }
}
void RackView::Card::mouseDrag (const juce::MouseEvent& e)
{
    if (e.getMouseDownY() >= titleH || e.getMouseDownX() >= switchBox().getX() || e.getDistanceFromDragStart() < 6 || e.mods.isPopupMenu()) return;
    dragging = true; rack.dropAt = rack.slotAt (e.getEventRelativeTo (&rack.strip).y); rack.repaint(); repaint();
}
void RackView::Card::mouseUp (const juce::MouseEvent&)
{
    if (! std::exchange (dragging, false)) return;
    const int to = std::exchange (rack.dropAt, -1), slot = id, c = rack.sel, t = rack.p.ui.track; rack.repaint();
    juce::MessageManager::callAsync ([w = juce::Component::SafePointer<RackView> (&rack), to, slot, c, t]
    {
        if (! w) return;
        const auto& ch = w->p.song().chain (t, c); const auto at = std::find_if (ch.begin(), ch.end(), [slot] (auto& x) { return x.id == slot; }); if (at == ch.end()) return;
        const int from = (int) (at - ch.begin()), dest = to > from ? to - 1 : to; if (dest == from) return;
        w->p.edit ([&] (Song& s) { auto& v = s.chain (t, c); const auto x = v[(size_t) from]; v.erase (v.begin() + from); v.insert (v.begin() + dest, x); });
    });
}
void RackView::nudge (int slot, int by)
{
    const int t = p.ui.track, c = sel; const auto ch = chain(); const auto at = std::find_if (ch.begin(), ch.end(), [slot] (auto& x) { return x.id == slot; }); if (at == ch.end()) return;
    const int from = (int) (at - ch.begin()), to = from + by; if (to < 0 || to >= (int) ch.size()) return; p.edit ([=] (Song& s) { auto& v = s.chain (t, c); std::swap (v[(size_t) from], v[(size_t) to]); });
}
int RackView::slotAt (int y) const { int i = 0; for (auto& c : cards) { if (y < c->getBounds().getCentreY()) break; ++i; } return i; }

void RackView::Card::menu()
{
    PopupMenu m, move; const int slot = id, t = rack.p.ui.track, c = rack.sel; auto* p = &rack.p; const auto* s = p->song().slot (id);
    const bool splitter = s->type == fxReturn;
    for (int k = 0; k < kPaths + kReturns; ++k)
        if (k != c && ! splitter) move.addItem (chainName (k), [=] { p->edit ([=] (Song& g) { const auto x = *g.slot (slot); std::erase_if (g.chain (t, c), [=] (auto& y) { return y.id == slot; }); g.chain (t, k).push_back (x); if (x.type == fxSend && x.target <= k) g.slot (slot)->target = std::min (kPaths + kReturns - 1, k + 1); }); });
    m.addItem (s->on ? "Turn off" : "Turn on", [=] { p->edit ([=] (Song& g) { if (auto* x = g.slot (slot)) x->on = ! x->on; }); });
    m.addItem ("Duplicate", [=] { p->edit ([=] (Song& g) { auto& ch = g.chain (t, c); for (size_t i = 0; i < ch.size(); ++i) if (ch[i].id == slot) { auto x = ch[i]; x.id = g.newFx (x.type); ch.insert (ch.begin() + (long) i + 1, x); return; } }); });
    auto* r = &rack; m.addItem ("Move up", [=] { r->nudge (slot, -1); }); m.addItem ("Move down", [=] { r->nudge (slot, 1); });
    if (! isNoteFx (s->type)) m.addSubMenu ("Move to another chain", move, ! splitter);
    if (s->type == fxCrush) { PopupMenu q; for (int hz : { 48000, 44100, 32000, 22050, 16000, 11025, 8000, 4000, 2000 }) q.addItem (String (hz) + " Hz" + (hz == 44100 ? "   (CD)" : ""), [=] { p->setParam (t, fxKey (slot, 1), std::sqrt (std::max (0.0f, (48000.0f / (float) hz - 1) / 39))); }); m.addSubMenu ("Sample rate", q); }
    if (s->type == fxCab) m.addItem ("Remove the loaded file", s->ir != nullptr, false, [=] { p->edit ([=] (Song& g) { if (auto* x = g.slot (slot)) { x->ir = nullptr; x->v[0] = fxSpec (fxCab).knobs[0].def; } }); });
    if (s->plugin) { m.addSeparator(); addPluginKnobItems (m, *p, slot, *s->plugin); m.addSeparator(); }
    m.addItem ("Remove", [=] { p->removeEffect (slot); });
    m.showMenuAsync (PopupMenu::Options());
}
static bool earThere (const Song& s, int e) { if (e < 0) return true; if (e < kTracks) return s.has (e); if (e < kEarPad) return e - kEarGroup < kGroups && s.groups[(size_t) (e - kEarGroup)].used; const int k = (e - kEarPad) / 64; return k < (int) s.instruments.size() && s.instruments[(size_t) k] && s.instruments[(size_t) k]->rack; }
static String padTitle (const Song& s, int slot, int pad) { const auto& x = s.instruments[(size_t) slot]->rack->pads[(size_t) pad]; return String::charToString ((juce::juce_wchar) ('A' + pad / 16)) + String (pad % 16 + 1) + (x.sample ? "  " + x.sample->name.substring (0, 24) : String()); }
static String earName (const Song& s, int e)
{
    if (e < 0) return "itself"; if (! earThere (s, e)) return "something that is gone"; if (e < kTracks) return String (s.posOf (e) + 1) + " " + s.tracks[(size_t) e].name; if (e < kEarPad) return "group " + s.groups[(size_t) (e - kEarGroup)].name; return "pad " + padTitle (s, (e - kEarPad) / 64, (e - kEarPad) % 64);
}
void RackView::earMenu (int id)
{
    const auto& s = p.song(); const int now = s.slot (id)->ear; PopupMenu m; auto put = [this, id] (int e) { return [this, id, e] { p.edit ([=] (Song& g) { if (auto* x = g.slot (id)) x->ear = e; }); }; };
    m.addItem ("Itself", true, now < 0, put (-1)); m.addSectionHeader ("Channels"); for (int t : s.layout) if (sel >= kPaths || t != p.ui.track) m.addItem (earName (s, t), true, now == t, put (t));
    bool any = false; for (int g = 0; g < kGroups; ++g) if (s.groups[(size_t) g].used) { if (! std::exchange (any, true)) m.addSectionHeader ("Groups"); m.addItem (s.groups[(size_t) g].name, true, now == kEarGroup + g, put (kEarGroup + g)); } any = false;
    for (int k = 0; k < (int) s.instruments.size(); ++k) if (s.instruments[(size_t) k] && s.instruments[(size_t) k]->rack) { PopupMenu q; int n = 0; for (int pad = 0; pad < kPads; ++pad) if (const auto& x = s.instruments[(size_t) k]->rack->pads[(size_t) pad]; x.sample || x.synthOn() || x.useCode || now == earPad (k, pad)) { ++n; q.addItem (padTitle (s, k, pad), true, now == earPad (k, pad), put (earPad (k, pad))); } if (n == 0) continue; if (! std::exchange (any, true)) m.addSectionHeader ("One drum pad"); m.addSubMenu (hex2 (k) + "  " + s.instruments[(size_t) k]->name, q); }
    m.addSeparator(); m.addItem ("Hear only what it listens to", true, p.engine.listenTo == id, [this, id] { p.engine.listenTo = p.engine.listenTo == id ? 0 : id; }); m.showMenuAsync (PopupMenu::Options());
}
void RackView::targetMenu (int id)
{
    const auto* s = p.song().slot (id); PopupMenu m; const bool send = s->type == fxSend;
    for (int c = sel >= kGroupChain ? kPaths : sel + 1; c < (send ? kPaths + kReturns : kPaths); ++c)
        m.addItem (c < kPaths ? chainName (c) + "  (inside this track)" : p.song().hasBack (c - kPaths) ? p.song().backName (c - kPaths) + "  (send track)" : "New send track " + String (c - kPaths + 1), true, s->target == c, [this, id, c] { p.edit ([=] (Song& g) { if (auto* x = g.slot (id)) x->target = c; if (c >= kPaths) g.returns[(size_t) (c - kPaths)].shown = true; }); });
    m.showMenuAsync (PopupMenu::Options());
}
// Everything that can go in a chain, in one list that narrows as you type.
struct RackView::Finder : juce::Component, juce::ListBoxModel, juce::KeyListener
{
    struct Item { String title, group, about; std::function<void()> act; juce::Colour colour; bool head = false; };
    explicit Finder (RackView& q) : r (q)
    {
        addAndMakeVisible (find); addAndMakeVisible (list); addAndMakeVisible (shut); find.setFont (sans (17)); find.setTextToShowWhenEmpty ("Find an effect", col::dim.brighter (0.3f)); find.onTextChange = [this] { fill(); }; find.addKeyListener (this); find.onReturnKey = [this] { go (list.getSelectedRow()); }; find.onEscapeKey = [this] { close(); }; shut.onClick = [this] { close(); };
        list.setModel (this); list.setRowHeight (38); list.setColour (juce::ListBox::backgroundColourId, col::bg); auto& p = r.p; const int t = p.ui.track, sel = r.sel; auto top = [this] { juce::Timer::callAfterDelay (150, [q = juce::Component::SafePointer<RackView> (&r)] { if (q && ! q->cards.empty()) q->port.setViewPosition (0, q->cards.back()->getY()); }); }; // the new one, once its card is there
        auto fx = [&] (int type, const char* group, const char* about) { all.push_back ({ fxSpec (type).name, group, about, [this, type, t, sel, top] { r.p.addEffect (t, sel, type); top(); }, colourOf (type) }); };
        auto more = [&] (const char* kind, const char* group) { for (int f = fxAmp; f < fxLooper; ++f) if (juce::String (faustGroup (f)) == kind) fx (f, group, faustAbout (f)); };
        if (sel == kNoteChain)
        {
            for (int k = kNoteFx; k < nfEnd; ++k) fx (k, "Note effects", noteAbout (k)); for (auto& q : noteStacks()) all.push_back ({ q.name, "Ready-made", q.about, [this, t, &q] { r.p.edit ([&] (Song& s) { q.make (s, t); }); }, col::inst }); find.setTextToShowWhenEmpty ("Find a note effect", col::dim.brighter (0.3f)); fill(); return;
        }
        const char *dirt = "Amps, dirt and cabinets", *tone = "Tone", *level = "Level", *pitch = "Pitch", *move = "Movement", *space = "Space and stereo";
        more ("Distortion", dirt); fx (fxDrive, dirt, "tube, hard clip, fuzz, fold, distortion"); fx (fxCrush, dirt, "bits and sample rate"); fx (fxCab, dirt, "guitar and bass cabinets, or your own impulse file");
        fx (fxFilter, tone, "low, high and band pass, with an LFO in lines"); more ("Filter", tone); fx (fxEq10, tone, "equalizer, 10 bands on a graph"); fx (fxEq, tone, "equalizer, 4 bands");
        fx (fxComp, level, "compressor: level control"); all.push_back ({ "Side-chain duck", level, "goes down when another channel plays: a kick, a voice", [this, t, sel, top] { r.p.addEffect (t, sel, fxComp); auto& ch = r.p.song().chain (t, sel); if (ch.empty()) return; const int id = ch.back().id; r.p.edit ([=] (Song& g) { auto* x = g.slot (id); if (! x) return; x->v[0] = 0.4f; x->v[1] = 0.7f; x->v[2] = 0.1f; x->v[3] = 0.55f; for (int k : g.layout) if (k != t || sel >= kPaths) if (const auto n = g.tracks[(size_t) k].name.toLowerCase(); n.contains ("kick") || n.contains ("drum") || n.contains ("beat")) { x->ear = k; break; } }, false); top(); if (r.p.song().slot (id)->ear < 0) r.earMenu (id); }, colourOf (fxComp) }); more ("Dynamics", level); fx (fxLimit, level, "nothing gets louder than the ceiling"); fx (fxMax, level, "louder, without clipping");
        more ("Pitch", pitch); fx (fxTune, pitch, "pitch correction for a voice, auto tune");
        fx (fxChop, move, "rhythmic gate on the lane's clock"); fx (fxChorus, move, "chorus and flanger"); fx (fxPhaser, move, "6 stages"); more ("Movement", move);
        fx (fxDelay, space, "echo in lines, with ping-pong"); fx (fxReverb, space, "room and hall, with pre-delay"); more ("Space and stereo", space); fx (fxStereo, space, "pan, width and surround"); fx (fxLooper, "Looper", "a loop pedal: record, overdub, undo, reverse. Pedals and keys can work it");
        if (sel < kPaths + kReturns - 1 || (sel >= kGroupChain && sel != kMasterChain)) fx (fxSend, "Send and return", "split to a path or a shared return"); if (sel < kPaths - 1) fx (fxReturn, "Send and return", "bring a path back here");
        if (sel == 0) { const std::pair<const char*, const char*> st[] = { { "Guitar rig", "drive, cabinet, delay, reverb" }, { "Parallel crush", "dry plus a smashed copy" }, { "Two-band split", "clean lows, driven highs" },
                { "Clean guitar", "compressor, black amp, 1x12, spring" }, { "Crunch guitar", "gate, plexi amp, 4x12, plate" }, { "Lead guitar", "gate, lead amp, 4x12, echo, plate" }, { "Metal guitar", "gate, EQ, tight drive, lead amp, 4x12" }, { "Dream guitar", "vibe, chime amp, 2x12, echo, shimmer" }, { "Bass rig", "compressor, bass amp, 8x10" } }; for (int k = 0; k < (int) std::size (st); ++k) all.push_back ({ st[k].first, "Ready-made stacks", st[k].second, [this, k] { r.stack (k); }, col::fx }); }
        auto put = [this, t, sel, top] (juce::PluginDescription d) { r.p.addPluginEffect (d, t, sel); top(); };
        for (auto& l : patchLanguages())
        {
            const auto* q = &l; const auto portal = "Portal: " + l.name; all.push_back ({ "New " + l.name + " effect", portal, l.program.isEmpty() ? "blank: write your own code" : "a blank patch", [put, q] { put (PatchPlug::describe (*q, "New patch", {}, false)); }, col::play }); for (auto& f : ownPatches (l)) if (l.either || ! l.isInstrument (f.loadFileAsString())) all.push_back ({ f.getFileNameWithoutExtension(), portal + ", my patches", f.getFileName(), [put, q, f] { put (PatchPlug::describe (*q, f.getFileNameWithoutExtension(), f.getFullPathName(), false)); }, col::play });
            for (auto& e : l.examples()) if (! e.instrument) all.push_back ({ e.name, portal + ", " + e.group.toLowerCase(), e.about, [put, q, n = e.name] { put (PatchPlug::describe (*q, n, n, false)); }, col::play });
            all.push_back ({ "From a file...", portal, "a file of yours", [this, put, q] { patchMenu (*q, false, put).showMenuAsync (PopupMenu::Options().withTargetComponent (r.add)); }, col::play });
        }
        if (p.plugins.vst) { for (auto& d : p.plugins.found (false)) all.push_back ({ d.name, "VST plug-ins", d.manufacturerName, [put, d] { put (d); }, col::inst }); all.push_back ({ "More VST plug-ins...", "VST plug-ins", "look for new ones, or in another folder", [this, put] { r.p.plugins.menu (false, put).showMenuAsync (PopupMenu::Options().withTargetComponent (r.add)); }, col::inst }); }
        fill();
    }
    void fill()
    {
        items.clear(); const auto words = juce::StringArray::fromTokens (find.getText().trim(), " ", {}); const bool open = find.getText().trim().isEmpty(); String now; if (open) { juce::StringArray was; was.addTokens (settings().getValue ("recentFx"), "|", ""); for (auto& w : was) for (auto& i : all) if (w.isNotEmpty() && w == i.title) { if (now.isEmpty()) { now = "Lately"; items.push_back ({ now, {}, {}, {}, {}, true }); } items.push_back (i); break; } }
        auto rank = [&] (const Item& i) { int n = 0; for (auto& w : words) { if (w.isEmpty()) continue; const int k = i.title.startsWithIgnoreCase (w) ? 1 : i.title.containsIgnoreCase (w) ? 2 : i.group.containsIgnoreCase (w) ? 4 : i.about.containsIgnoreCase (w) ? 5 : 100; if (k == 100) return 100; n += k; } return n; };
        if (open) { for (auto& i : all) { if (i.group != now) { now = i.group; items.push_back ({ now, {}, {}, {}, {}, true }); } items.push_back (i); } } else { std::vector<std::pair<int, const Item*>> v; for (auto& i : all) if (const int k = rank (i); k < 100) v.push_back ({ k, &i }); std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.first < b.first; }); for (auto& x : v) items.push_back (*x.second); }
        list.updateContent(); list.repaint(); int first = 0; while (first < (int) items.size() && items[(size_t) first].head) ++first; if (first < (int) items.size()) list.selectRow (first); else list.deselectAllRows(); if (open) list.scrollToEnsureRowIsOnscreen (0);
    }
    void go (int k) { if (k < 0 || k >= (int) items.size() || items[(size_t) k].head) return; const auto i = items[(size_t) k]; juce::StringArray was; was.addTokens (settings().getValue ("recentFx"), "|", ""); was.removeString (i.title); if (! i.title.endsWith ("...")) was.insert (0, i.title); while (was.size() > 5) was.remove (5); settings().setValue ("recentFx", was.joinIntoString ("|")); auto act = i.act; act(); close(); }
    void close() { juce::Component::SafePointer<RackView> q (&r); juce::MessageManager::callAsync ([q] { if (q) { q->finder.reset(); if (auto* e = q->findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); } }); }
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override { const int by = k == juce::KeyPress::downKey ? 1 : k == juce::KeyPress::upKey ? -1 : 0; if (by == 0) return false; int n = list.getSelectedRow() + by; while (n >= 0 && n < (int) items.size() && items[(size_t) n].head) n += by; if (n >= 0 && n < (int) items.size()) list.selectRow (n); return true; }
    int getNumRows() override { return (int) items.size(); } void listBoxItemClicked (int k, const juce::MouseEvent&) override { go (k); }
    void paintListBoxItem (int k, juce::Graphics& g, int w, int h, bool on) override
    {
        if (k < 0 || k >= (int) items.size()) return; const auto& i = items[(size_t) k]; if (i.head) { g.setColour (col::inst); g.setFont (sans (14, true)); g.drawText (i.title, 10, 8, w - 16, h - 10, juce::Justification::centredLeft); return; } if (on) { g.setColour (col::cursor.withAlpha (0.8f)); g.fillRect (0, 0, w, h); } g.setColour (i.colour); g.fillRect (0, 3, 4, h - 6);
        g.setColour (col::text); g.setFont (sans (16)); g.drawText (i.title, 14, 2, w - 20, 20, juce::Justification::centredLeft); g.setColour (on ? col::text.withAlpha (0.9f) : col::text.withAlpha (0.6f)); g.setFont (sans (12.5f)); g.drawText (find.getText().trim().isEmpty() ? i.about : i.about + "   (" + i.group + ")", 14, 20, w - 20, 16, juce::Justification::centredLeft);
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); } void resized() override { auto a = getLocalBounds(); auto t = a.removeFromTop (32); shut.setBounds (t.removeFromRight (64)); t.removeFromRight (4); find.setBounds (t); a.removeFromTop (5); list.setBounds (a); if (std::exchange (fresh, false)) list.setVerticalPosition (0); } bool fresh = true;
    RackView& r; juce::TextEditor find; juce::ListBox list; Btn shut { "Close" }; std::vector<Item> all, items;
};
void RackView::addMenu() { if (finder != nullptr) { finder.reset(); return; } auto f = std::make_unique<Finder> (*this); auto* q = f.get(); finder = std::move (f); findFor = p.ui.track * 10000 + sel; addAndMakeVisible (*finder); resized(); q->find.grabKeyboardFocus(); }
void RackView::stack (int which) { p.edit ([&] (Song& s) { readyStack (s, p.ui.track, which); }); }
void RackView::loadCab (int id)
{
    chooser = std::make_unique<juce::FileChooser> ("Load a cabinet impulse response", juce::File (settings().getValue ("cabFolder")), audioWildcard());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, id] (const juce::FileChooser& c)
    {
        const auto f = c.getResult(); if (! f.existsAsFile()) return;
        settings().setValue ("cabFolder", f.getParentDirectory().getFullPathName());
        if (auto s = loadAudioFile (f, 1.0)) p.edit ([&] (Song& g) { if (auto* x = g.slot (id)) { x->ir = s; x->v[0] = 1.0f; } }); // 1 = "My file"
        else tell ("Could not load", f.getFileName());
    });
}
