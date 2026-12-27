#include "Editor.h"
#include "Plugins.h"
#include "Patch.h"
#include "Kits.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu; using juce::Colour;

// The drum rack: sixteen pads at a time, laid out like the controller (pad 1 bottom left), and the chosen pad's settings.
PadsView::PadsView (Processor& pr) : p (pr)
{
    for (int i = 0; i < 4; ++i) { auto* b = banks.add (new Btn (String::charToString ((juce::juce_wchar) ('A' + i)), col::play)); addAndMakeVisible (b); b->setTooltip ("Pads " + String (i * 16 + 1) + " to " + String (i * 16 + 16)); b->onClick = [this, i] { bank = i; sel = i * 16 + sel % 16; if (matching >= 0) matchTo (sel); refresh(); }; }
    for (auto* b : { &learn, &kit, &home, &out, &mode, &choke, &loop, &rev, &load, &waveB, &files, &asSample, &asSynth, &asBoth, &synthB, &editB, &keysB, &layersB, &fxB }) addAndMakeVisible (b); fxB.setTooltip ("Effects for this pad alone. After them its sound goes to its Out. Not for pads that play your own SuperCollider code"); fxB.onClick = [this] { if (! rack() || ! onFx) return; const int c = padChain (p.ui.inst, sel); int used = 0; for (auto& [k, x] : p.song().padFx) used += ! x.empty(); if (p.song().chain (0, c).empty() && used >= kPadBuses) return tell ("That is as many as there can be", String (kPadBuses) + " pads have effects of their own already."); onFx (c); }; for (auto* b : { &backM, &skipM, &fillM, &wipeM, &doneM }) addChildComponent (b);
    files.setTooltip ("Shows the file browser under the pads, to drag sounds onto them"); files.onClick = [this] { filesOpen = ! filesOpen; if (onFiles) onFiles(); refresh(); };
    asSample.setTooltip ("This pad plays its sample"); asSynth.setTooltip ("This pad plays a synth: one from the library, or your own SuperCollider code"); asBoth.setTooltip ("Its sample and its synth together"); synthB.setTooltip ("Which synth is on this pad"); editB.setTooltip ("The synth's settings, or its code"); keysB.setTooltip ("The pads of your controller, and any keyboard, play this pad's sound as notes, a semitone each. Click another pad here to play that one. Press it again to go back to drums");
    auto plays = [this] (int v) { return [this, v] { const auto* q = rack(); if (! q) return; const auto& x = q->pads[(size_t) sel]; const bool none = v != padSample && ! x.lib && x.code.isEmpty() && x.via < 0; change ([v] (Pad& y) { y.plays = v; }); if (none) synthMenu(); }; }; asSample.onClick = plays (padSample); asSynth.onClick = plays (padSynth); asBoth.onClick = plays (padBoth);
    synthB.onClick = [this] { synthMenu(); }; editB.onClick = [this] { editSynth(); }; keysB.onClick = [this] { switchKeys(); };
learn.setTooltip ("Teaches Twinlane which pad on your controller is which. Click a pad here, then hit the real one"); layersB.setTooltip ("More samples on the same pad: all at once, by how hard you hit, or taking turns"); layersB.onClick = [this] { layerMenu(); };
    kit.setTooltip ("Fill the pads from a folder of samples, or load the starter kit"); home.setTooltip ("The track that SuperCollider code plays this rack on");
    out.setTooltip ("The track this pad plays on: it gets that track's effects, volume and twinlane. The notes stay on the rack's track"); mode.setTooltip ("One-shot: plays to the end. While held: stops when you let go. On / off: hit once to start, again to stop"); choke.setTooltip ("Pads with the same choke number cut each other off, like an open and a closed hat");
    learn.onClick = [this] { if (matching < 0) beginMatch (bank * 16); else endMatch(); }; doneM.onClick = [this] { endMatch(); }; skipM.onClick = [this] { if (matching + 1 < kPads) matchTo (matching + 1); else endMatch(); }; backM.onClick = [this] { if (matching > 0) matchTo (matching - 1); };
    wipeM.onClick = [this] { p.clearPadMap(); matched.clear(); said = "Cleared. Start with the bottom left pad."; saidBad = false; matchTo (0); }; fillM.setTooltip ("For controllers whose pads count upwards: gives every pad after this one the next note");
    fillM.onClick = [this] { const int at = std::max (0, matching - 1), c = p.padCodes[(size_t) at]; if (c < 0) { said = "Match one pad first, then the rest can follow it."; saidBad = true; refresh(); return; } for (int i = at + 1; i < kPads; ++i) if (const int n = c % 128 + i - at; n < 128) p.setPadCode (i, c / 128 * 128 + n); said = "Filled from " + padName (at) + " on. Hit some pads to check them, then press Done."; saidBad = false; for (int i = at; i < kPads; ++i) matched.insert (i); refresh(); };
    kit.onClick = [this] { if (p.kits.progress >= 0) p.kits.stop = true; else kitMenu(); }; load.onClick = [this] { loadPad(); }; waveB.setTooltip ("Edit this pad's sample: trim, cut, fade, loop and more"); waveB.onClick = [this] { p.ui.pad = sel; editSample (p); };
    home.onClick = [this] { trackMenu (home, false); }; out.onClick = [this] { trackMenu (out, true); };
    mode.onClick = [this] { change ([] (Pad& x) { x.mode = (x.mode + 1) % 3; if (x.mode == padOneShot) x.loop = false; }); }; loop.onClick = [this] { change ([] (Pad& x) { x.loop = ! x.loop; if (x.loop && x.mode == padOneShot) x.mode = padGate; }); }; rev.onClick = [this] { change ([] (Pad& x) { x.reverse = ! x.reverse; }); };
    choke.onClick = [this] { PopupMenu m; const auto* r = rack(); if (! r) return; const int now = r->pads[(size_t) sel].choke; for (int i = 0; i <= 8; ++i) m.addItem (i == 0 ? String ("No choke") : "Choke " + String (i), true, now == i, [this, i] { change ([i] (Pad& x) { x.choke = i; }); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (choke)); };
    struct D { const char* n; float reset; std::function<String (float)> text; };
    auto secs = [] (float v) { const float s = 4 * v * v * v; return s < 1 ? String (juce::roundToInt (s * 1000)) + " ms" : String (s, 2) + " s"; }; auto pct = [] (float v) { return String (v * 100, 1) + "%"; };
    const D d[] = { { "Level", 0.8f, [] (float v) { return paramText (pVolume, v); } }, { "Pitch", 0.5f, [] (float v) { const float s = std::round ((v - 0.5f) * 480) / 10; return (s > 0 ? "+" : "") + String (s, 1) + " st"; } }, { "Pan", 0.5f, [] (float v) { return paramText (pPan, v); } }, { "Attack", 0, secs }, { "Release", std::cbrt (0.005f), secs }, { "Start", 0, pct }, { "End", 1, pct } };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i]; addAndMakeVisible (k); k.name = d[i].n; k.reset = d[i].reset; k.text = d[i].text; k.colour = col::inst; k.centred = i == 1 || i == 2; k.nameW = 56; k.valueW = i == 1 ? 98 : 66; if (i == 1) k.wheel = 1 / 48.0f;
        k.onTouch = [this] (bool on) { if (on) p.pushUndo(); };
        k.onChange = [this, i] (float v) { change ([=] (Pad& x) { switch (i) { case 0: x.level = v; break; case 1: x.pitch = std::round ((v - 0.5f) * 480) / 10; break; case 2: x.pan = std::round ((v - 0.5f) * 200) / 100; break; case 3: x.attack = 4 * v * v * v; break; case 4: x.release = 4 * v * v * v; break; case 5: x.start = std::min ((double) v, x.end - 0.001); break; default: x.end = std::max ((double) v, x.start + 0.001); } }, false); };
    }
}
const Rack* PadsView::rack() const { const auto& v = p.song().instruments; return p.ui.inst < (int) v.size() && v[(size_t) p.ui.inst] ? v[(size_t) p.ui.inst]->rack.get() : nullptr; }
void PadsView::changeRack (const std::function<void (Rack&)>& f, bool undoable) { if (rack()) p.editInstrument (p.ui.inst, [&] (Instrument& i) { auto r = std::make_shared<Rack> (*i.rack); f (*r); i.rack = r; }, undoable); }
void PadsView::change (const std::function<void (Pad&)>& f, bool undoable) { const auto k = (size_t) sel; changeRack ([&] (Rack& r) { f (r.pads[k]); }, undoable); }
// ---------------------------------------------------------------- matching the controller
String PadsView::codeText (int c) const { if (c < 0) return {}; return juce::MidiMessage::getMidiNoteName (c % 128, true, true, 4) + (c >= 2048 ? String() : " ch " + String (c / 128 + 1)); }
void PadsView::beginMatch (int pad) { changeRack ([] (Rack& r) { r.fillNotes(); }, false); matched.clear(); said = {}; saidBad = false; rawSeen = p.engine.rawCount; matchTo (pad); resized(); }
void PadsView::matchTo (int pad) { matching = juce::jlimit (0, kPads - 1, pad); sel = matching; bank = sel / 16; rawSeen = p.engine.rawCount; refresh(); }
void PadsView::endMatch() { matching = -1; heard = p.engine.heardCount; resized(); refresh(); }
void PadsView::put (int pad, SamplePtr s) { if (s && pad >= 0 && pad < kPads) changeRack ([&] (Rack& r) { auto& x = r.pads[(size_t) pad]; x.sample = s; x.name = s->name; x.start = 0; x.end = 1; }); }

void PadsView::tick()
{
    { const float k = p.kits.progress; kit.setButtonText (k < 0 ? String ("Kit") : String (juce::roundToInt (k * 100)) + "%  Stop"); }
    const auto* r = rack(); if (! r) return; const int n = p.engine.heardCount;
    if (n != heard)
    {
        heard = n; const int note = p.engine.heardNote;
        if (matching < 0 && playing < 0 && ! keysOn()) if (const int k = r->padFor (note); k >= 0 && k != sel) { sel = k; bank = k / 16; refresh(); } // follows the pad you hit
    }
    if (matching >= 0 && p.engine.rawCount != rawSeen)
    {
        rawSeen = p.engine.rawCount; const int code = p.engine.rawHit; const auto now = juce::Time::getMillisecondCounter(); const auto from = p.boardName (p.engine.rawFrom); int was = -1; for (int i = 0; i < kPads; ++i) if (p.padCodes[(size_t) i] == code) was = i;
        if (was >= 0 && was == matching - 1 && now - lastRaw < 250) { lastRaw = now; return; } lastRaw = now; // the same hit, bouncing
        if (was >= 0 && was != matching && matched.count (was)) { said = "That one is already " + padName (was) + " (" + codeText (code) + "). Hit another, or click a different pad here."; saidBad = true; refresh(); return; }
        p.padsFrom = from; p.setPadCode (matching, code); matched.insert (matching); said = padName (matching) + " is " + codeText (code) + (from.isNotEmpty() ? " from " + from : String()) + "." + (matched.size() == 1 ? " If your pads count upwards from here, press Fill the rest in order." : ""); saidBad = false; if (matching + 1 >= kPads) endMatch(); else matchTo (matching + 1);
    }
    repaint (grid);
}
void PadsView::refresh()
{
    const auto* r = rack(); if (! r) return; const auto& x = r->pads[(size_t) sel]; auto on = [] (Btn& b, bool v) { b.setToggleState (v, juce::dontSendNotification); };
    for (int i = 0; i < 4; ++i) on (*banks[i], bank == i); const bool m = matching >= 0; on (learn, m); on (keysB, keysOn()); for (auto* b : { &kit, &home, &out, &mode, &choke, &loop, &rev, &load, &waveB, &files, &asSample, &asSynth, &asBoth, &synthB, &editB, &keysB, &layersB, &fxB }) b->setVisible (! m); { const auto n = p.song().chain (0, padChain (p.ui.inst, sel)).size(); fxB.setButtonText (n > 0 ? "fx " + String (n) : String ("fx")); on (fxB, n > 0); } for (auto& k : knobs) k.setVisible (! m); for (auto* b : { &backM, &skipM, &fillM, &wipeM, &doneM }) b->setVisible (m); backM.setEnabled (matching > 0);
    layersB.setButtonText (x.more.empty() ? String ("+ Layer") : String (x.more.size() + 1) + " layers"); on (layersB, ! x.more.empty());
    home.setButtonText ("Code: " + String (p.song().posOf (r->home) + 1)); on (files, filesOpen); on (asSample, x.plays == padSample); on (asSynth, x.plays == padSynth); on (asBoth, x.plays == padBoth); const bool syn = x.plays != padSample, has = x.useCode || x.lib || x.via >= 0;
    p.ui.pad = sel; waveB.setEnabled (x.sample != nullptr); synthB.setEnabled (syn); editB.setEnabled (syn && has); synthB.setButtonText (x.via >= 0 ? viaName (x) : x.useCode ? String ("Own code") : x.lib ? synthLibrary()[(size_t) x.lib->index].label : String ("Choose a synth")); out.setButtonText (x.out < 0 ? String ("Out: rack's track") : "Out: track " + String (p.song().posOf (x.out) + 1)); on (out, x.out >= 0);
    mode.setButtonText (x.mode == padOneShot ? "One-shot" : x.mode == padGate ? "While held" : "On / off"); choke.setButtonText (x.choke == 0 ? String ("No choke") : "Choke " + String (x.choke)); on (choke, x.choke > 0); on (loop, x.loop); on (rev, x.reverse);
    const float v[] = { x.level, x.pitch / 48 + 0.5f, x.pan / 2 + 0.5f, std::cbrt (x.attack / 4), std::cbrt (x.release / 4), (float) x.start, (float) x.end };
    for (size_t i = 0; i < knobs.size(); ++i) if (! knobs[i].held) knobs[i].set (v[i]);
    repaint();
}
void PadsView::resized()
{
    auto r = getLocalBounds(); auto a = r.removeFromTop (25); for (auto* b : banks) { b->setBounds (a.removeFromLeft (28)); a.removeFromLeft (3); } a.removeFromLeft (4);
    const int w = (a.getWidth() - 9) / 4; for (auto* b : { &learn, &kit, &home, &files }) { b->setBounds (a.removeFromLeft (w)); a.removeFromLeft (3); } r.removeFromTop (5);
    if (matching >= 0) { auto q = r; grid = q.removeFromTop (juce::jlimit (160, 330, q.getHeight() - 190)); q.removeFromTop (8); auto z = q.removeFromBottom (30); const int w5 = (z.getWidth() - 8) / 3; for (auto* b : { &backM, &skipM, &doneM }) { b->setBounds (z.removeFromLeft (w5)); z.removeFromLeft (4); } q.removeFromBottom (4); z = q.removeFromBottom (26); wipeM.setBounds (z.removeFromLeft (z.getWidth() / 3)); z.removeFromLeft (4); fillM.setBounds (z); q.removeFromBottom (6); guide = q; title = {}; return; }
    const int need = 25 + 4 + 25 + 4 + 25 + 6 + 4 * (kRowSmall + 1) + 24; grid = r.removeFromTop (juce::jlimit (112, 300, r.getHeight() - need)); r.removeFromTop (2); title = r.removeFromTop (22); layersB.setBounds (title.removeFromRight (84).withTrimmedBottom (2)); title.removeFromRight (4);
    auto row = r.removeFromTop (25); keysB.setBounds (row.removeFromRight (50)); row.removeFromRight (3); editB.setBounds (row.removeFromRight (44)); row.removeFromRight (3); for (auto* b : { &asSample, &asSynth, &asBoth }) { b->setBounds (row.removeFromLeft (54)); row.removeFromLeft (3); } synthB.setBounds (row); r.removeFromTop (4);
    row = r.removeFromTop (25); load.setBounds (row.removeFromRight (46)); row.removeFromRight (3); waveB.setBounds (row.removeFromRight (42)); row.removeFromRight (3); mode.setBounds (row.removeFromRight ((row.getWidth() - 3) / 2)); row.removeFromRight (3); fxB.setBounds (row.removeFromRight (40)); row.removeFromRight (3); out.setBounds (row); r.removeFromTop (4);
    row = r.removeFromTop (25); const int w3 = (row.getWidth() - 6) / 3; for (auto* b : { &choke, &loop, &rev }) { b->setBounds (row.removeFromLeft (w3)); row.removeFromLeft (3); } r.removeFromTop (6);
    const int half = (r.getWidth() - 8) / 2; for (int i = 0; i < (int) knobs.size(); ++i) knobs[(size_t) i].setBounds (r.getX() + (i % 2) * (half + 8), r.getY() + (i / 2) * (kRowSmall + 1), half, kRowSmall - 1);
}
Rectangle<int> PadsView::cell (int k) const { const int w = (grid.getWidth() + 4) / 4, h = (grid.getHeight() + 4) / 4; return { grid.getX() + (k % 4) * w, grid.getY() + (3 - k / 4) * h, w - 4, h - 4 }; }
int PadsView::padAt (juce::Point<int> at) const { for (int k = 0; k < 16; ++k) if (cell (k).contains (at)) return bank * 16 + k; return -1; }
void PadsView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); const auto* r = rack(); if (! r) return; const auto now = juce::Time::getMillisecondCounter(); const bool mine = p.engine.litSlot == p.ui.inst;
    for (int k = 0; k < 16; ++k)
    {
        const int i = bank * 16 + k; const auto& x = r->pads[(size_t) i]; auto c = cell (k); const auto ago = now - p.engine.padLit[(size_t) i].load(); const float glow = mine && ago < 220 ? 1 - (float) ago / 220 : 0; const bool next = i == matching;
        const bool has = x.sample != nullptr || x.synthOn(), bad = x.useCode && x.plays != padSample && p.code.padErrors.count ({ p.ui.inst, i }) > 0; g.setColour ((has ? col::raised : col::bg).interpolatedWith (next ? col::rec : col::play, next ? 0.6f : glow)); g.fillRect (c); if (i == sel) { g.setColour (col::inst); g.drawRect (c, 2); }
        if (matching >= 0) { c.reduce (6, 3); const int code = p.padCodes[(size_t) i]; g.setColour (next ? juce::Colours::white : glow > 0.5f ? col::bg : col::text); g.setFont (sans (next ? 20 : 15, true)); g.drawText (padName (i), c.removeFromTop (c.getHeight() * 3 / 5), juce::Justification::centred); g.setFont (sans (12)); g.setColour (next ? juce::Colours::white : glow > 0.5f ? col::bg : code < 0 ? col::dim : matched.count (i) ? Colour (0xff62d272) : col::text); g.drawText (next ? "hit this one" : code < 0 ? "not matched" : codeText (code), c, juce::Justification::centredTop); continue; }
        if (c.getHeight() < 46) // the files are open: one line
        {
            c.reduce (5, 1); g.setFont (sans (11)); g.setColour (glow > 0.5f ? col::bg : col::dim); g.drawText (padName (i), c.removeFromLeft (24), juce::Justification::centredLeft); g.setFont (sans (12)); g.setColour (glow > 0.5f ? col::bg : x.plays != padSample ? (bad ? col::rec : col::code) : has ? col::text : col::dim);
            g.drawFittedText (x.plays == padSynth && x.via >= 0 ? viaName (x) : x.plays == padSynth && x.useCode ? String ("code") : x.plays == padSynth && x.lib ? synthLibrary()[(size_t) x.lib->index].label : x.name.isNotEmpty() ? x.name : String ("empty"), c, juce::Justification::centredLeft, 1, 0.7f); continue;
        }
        c.reduce (5, 3); auto top = c.removeFromTop (14); g.setFont (sans (11)); g.setColour (glow > 0.5f ? col::bg : col::dim); g.drawText (i < 16 ? padName (i) : padName (i) + "   = " + String (i + 1), top, juce::Justification::centredLeft); // code counts the pads 1 to 64
         if (x.choke > 0) g.drawText ("choke " + String (x.choke), top, juce::Justification::centredRight);
        auto low = c.removeFromBottom (14); if (keysOn()) { g.setColour (col::inst); g.setFont (sans (12, true)); g.drawText (juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, p.engine.keysBase.load() + i), true, true, 4), low, juce::Justification::centredRight); } else g.drawText (r->notes[(size_t) i] < 0 ? String ("no note") : juce::MidiMessage::getMidiNoteName (r->notes[(size_t) i], true, true, 4), low, juce::Justification::centredLeft); if (x.out >= 0) { g.setColour (glow > 0.5f ? col::bg : col::audio); g.drawText ("to " + String (p.song().posOf (x.out) + 1), low, juce::Justification::centredRight); }
        g.setFont (sans (13)); const String syn = x.via >= 0 ? viaName (x) : x.useCode ? String ("code") : x.lib ? synthLibrary()[(size_t) x.lib->index].label : String(); if (x.plays != padSample) { g.setColour (bad ? col::rec : col::code); g.drawFittedText (syn, x.plays == padBoth ? c.removeFromBottom (15) : c, juce::Justification::centredLeft, 1, 0.8f); }
        g.setColour (glow > 0.5f ? col::bg : has ? col::text : col::dim); if (x.plays != padSynth || syn.isEmpty()) g.drawFittedText (x.name.isNotEmpty() ? x.name : String ("empty"), c, juce::Justification::centredLeft, 1, 0.8f);
    }
    if (matching >= 0)
    {
        auto q = guide; g.setColour (juce::Colours::white); g.setFont (sans (21, true)); g.drawFittedText ("Hit the pad you want as " + padName (matching), q.removeFromTop (30), juce::Justification::centredLeft, 1, 0.8f); g.setFont (sans (14)); g.setColour (said.isEmpty() ? Colour (0xffb8b8b8) : saidBad ? Colour (0xffffb060) : Colour (0xff62d272)); g.drawFittedText (said.isEmpty() ? String (p.engine.rawCount > 0 ? "It moves on by itself. Or click any pad here to choose it first." : "Nothing has come from a controller yet. If hitting pads does nothing here, check Options > Audio/MIDI Settings.") : said, q, juce::Justification::topLeft, 3, 0.9f); return;
    }
    const auto& x = r->pads[(size_t) sel]; g.setFont (sans (13, true)); g.setColour (col::inst); if (keysOn()) { const auto& v = p.song().instruments; const int k = p.engine.keysInst; g.drawFittedText ("Keys: the pads play  " + (k < (int) v.size() && v[(size_t) k] ? v[(size_t) k]->name.replace (" keys", "") : String()) + "  as notes", title, juce::Justification::centredLeft, 1, 0.8f); return; } g.drawText ("Pad " + padName (sel) + "   " + (x.sample || x.synthOn() ? (p.code.padErrors.count ({ p.ui.inst, sel }) ? p.code.padErrors[{ p.ui.inst, sel }] : x.name) : String ("empty: drop a sample on it, or press Load")), title, juce::Justification::centredLeft);
}
void PadsView::play (int pad, int vel)
{
    auto send = [this] (juce::MidiMessage m) { p.keys.addMessageToQueue (m.withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001)); };
    if (playing >= 0) send (juce::MidiMessage::noteOff (1, playing)); playing = -1; if (pad < 0) return; const auto* r = rack(); if (! r || r->notes[(size_t) pad] < 0 || (p.engine.recording && ! p.engine.playing)) return; // a click while editing only selects
    playing = keysOn() ? 60 : r->notes[(size_t) pad]; send (juce::MidiMessage::noteOn (1, playing, (juce::uint8) juce::jlimit (1, 127, vel)));
}
void PadsView::mouseDown (const juce::MouseEvent& e)
{
    if (auto* ed = getParentComponent() ? getParentComponent()->getParentComponent() : nullptr) ed->grabKeyboardFocus();
    const int k = padAt (e.getPosition()); if (k < 0) return; sel = k; if (matching >= 0) { said = {}; matchTo (k); return; } if (e.mods.isPopupMenu()) { refresh(); return padMenu(); }
    if (keysOn()) playKeys (true); const auto c = cell (k % 16); play (k, 127 - 87 * (e.y - c.getY()) / c.getHeight()); refresh(); // harder towards the top
}
void PadsView::mouseUp (const juce::MouseEvent&) { play (-1, 0); }
void PadsView::padMenu()
{
    PopupMenu m; const auto* r = rack(); if (! r) return; const bool has = r->pads[(size_t) sel].sample != nullptr;
    m.addItem ("Edit sample...", has, false, [this] { p.ui.pad = sel; editSample (p); }); m.addItem ("Load sample...", [this] { loadPad(); }); m.addItem ("Rename...", [this] { ask ("Pad name", {}, rack()->pads[(size_t) sel].name, [this] (String s) { change ([&] (Pad& x) { x.name = s; }); }); });
    m.addItem ("Match it to a pad on my controller", [this] { beginMatch (sel); });
    PopupMenu copy; for (int i = 0; i < kPads; ++i) copy.addItem (padName (i) + "  " + r->pads[(size_t) i].name, i != sel, false, [this, i] { changeRack ([&] (Rack& x) { x.pads[(size_t) i] = x.pads[(size_t) sel]; }); }); m.addSubMenu ("Copy to", copy, has);
    m.addItem ("Make a sample instrument from it", has, false, [this] { auto i = makeInstrument (rack()->pads[(size_t) sel].sample); p.addInstrument (i); });
    m.addItem ("Clear pad", [this] { change ([] (Pad& x) { x = {}; }); const int c = padChain (p.ui.inst, sel); p.edit ([c] (Song& s) { s.padFx.erase (c); }, false); }); m.showMenuAsync (PopupMenu::Options());
}
void PadsView::kitMenu()
{
    PopupMenu m; m.addItem ("Load a folder of samples from this bank on...", [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a folder of drum samples"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c)
        {
            const auto f = c.getResult(); if (! f.isDirectory() || takeKit (f)) return; auto files = f.findChildFiles (juce::File::findFiles, false, audioWildcard()); struct { static int compareElements (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()); } } order; files.sort (order);
            juce::StringArray names; for (auto& x : files) names.add (x.getFullPathName()); if (names.isEmpty()) tell ("No samples there", f.getFileName()); else fill (bank * 16, names);
        });
    });
    m.addItem ("Load samples...", [this] { loadPad(); }); gizmoMenu (m); m.addSeparator(); m.addItem ("Starter kit into this bank", [this] { const int b = bank * 16; changeRack ([b] (Rack& r) { const auto k = makeRack (true); for (size_t i = 0; i < 16; ++i) r.pads[(size_t) b + i] = k->rack->pads[i]; }); });
    m.addItem ("Clear this bank", [this] { const int b = bank * 16; changeRack ([b] (Rack& r) { for (size_t i = 0; i < 16; ++i) r.pads[(size_t) b + i] = {}; }); });
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (kit));
}
// ---- DrumGizmo kits
void PadsView::gizmoMenu (PopupMenu& m)
{
    auto& g = p.kits; if (! g.looked) g.look(); PopupMenu s; const int layers = settings().getIntValue ("dgLayers", 8);
    if (g.found.empty()) s.addItem (g.looking ? "Looking for kits..." : "None found. A kit is a folder with .xml and .wav files", false, false, [] {}); for (auto& k : g.found) s.addItem (k.name, [this, k] { loadGizmo (k.file); }); s.addSeparator();
    PopupMenu l; for (int n : { 1, 4, 8, 16 }) l.addItem (n == 1 ? String ("1, the hardest hit: smallest") : String (n) + (n == 4 ? ": light" : n == 8 ? ": good" : ": everything a pad can hold, large"), true, layers == n, [n] { settings().setValue ("dgLayers", n); }); s.addSubMenu ("Hits for each drum: " + String (layers), l);
    s.addItem ("Open a kit file...", [this] { chooser = std::make_unique<juce::FileChooser> ("Choose the kit's .xml file", juce::File (settings().getValue ("dgFolder")), "*.xml"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) loadGizmo (c.getResult()); }); });
    s.addItem ("Look in another folder...", [this] { chooser = std::make_unique<juce::FileChooser> ("A folder with DrumGizmo kits in it", juce::File (settings().getValue ("dgFolder"))); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { if (c.getResult().isDirectory()) { settings().setValue ("dgFolder", c.getResult().getFullPathName()); p.kits.look(); } }); });
    s.addItem ("Look again", ! g.looking, false, [this] { p.kits.look(); }); m.addSubMenu ("DrumGizmo kit", s);
}
void PadsView::openKits() // the kits by themselves; waits a little for the first look round
{
    if (! p.kits.looked) p.kits.look(); if (p.kits.looking && p.kits.found.empty() && kitWait++ < 12) { juce::Component::SafePointer<PadsView> me (this); juce::Timer::callAfterDelay (250, [me] { if (me) me->openKits(); }); return; } kitWait = 0;
    PopupMenu m; gizmoMenu (m); PopupMenu::MenuItemIterator i (m); if (i.next() && i.getItem().subMenu) i.getItem().subMenu->showMenuAsync (PopupMenu::Options().withTargetComponent (kit));
}
bool PadsView::takeKit (const juce::File& f) // a kit's own file, or a folder with one in it, however it got here
{
    if (f.isDirectory()) { const auto start = juce::Time::getMillisecondCounter(); const auto k = findDrumGizmo ({ f }, [start] { return juce::Time::getMillisecondCounter() - start > 3000; }); if (k.empty()) return false; if (k.size() == 1) { loadGizmo (k[0].file); return true; } PopupMenu m; m.addSectionHeader ("Which kit?"); for (auto& x : k) m.addItem (x.name, [this, x] { loadGizmo (x.file); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (kit)); return true; }
    if (! f.hasFileExtension ("xml")) return false; DrumGizmoKit k; String why; if (readDrumGizmo (f, k, why)) loadGizmo (f); else tell ("The kit did not load", why); return true;
}
void PadsView::loadGizmo (juce::File f)
{
    juce::Component::SafePointer<PadsView> me (this); const int slot = p.ui.inst;
    p.kits.load (f, settings().getIntValue ("dgLayers", 8), [me, slot] (DrumGizmoLoad r)
    {
        if (me == nullptr) return; auto& p = me->p; if (! r.inst) { tell ("The kit did not load", r.report); return; } const auto& is = p.song().instruments; if (slot >= (int) is.size() || ! is[(size_t) slot] || ! is[(size_t) slot]->rack) { tell ("The kit did not load", "Its drum rack was removed meanwhile"); return; }
        p.editInstrument (slot, [&] (Instrument& i) { auto n = std::make_shared<Rack> (*r.inst->rack); n->home = i.rack->home; i.rack = n; i.name = r.inst->name; }); me->sel = me->bank = 0; me->refresh(); me->play (0, 118); juce::Timer::callAfterDelay (700, [me] { if (me) me->play (-1, 0); }); tell (r.inst->name, r.report + ".\n\nYou should be hearing the first drum now, " + r.inst->rack->pads[0].name + ".");
    });
    refresh();
}

void PadsView::fill (int from, const juce::StringArray& files)
{
    std::vector<SamplePtr> got; String bad; for (auto& f : files) { if (from + (int) got.size() >= kPads) break; if (auto s = loadAudioFile (juce::File (f), 60)) got.push_back (s); else bad << juce::File (f).getFileName() << "\n"; }
    if (! got.empty()) changeRack ([&] (Rack& r) { for (size_t i = 0; i < got.size(); ++i) { auto& x = r.pads[(size_t) from + i]; x.sample = got[i]; x.name = got[i]->name; x.start = 0; x.end = 1; } }); if (bad.isNotEmpty()) tell ("Could not load", bad);
}
void PadsView::loadPad()
{
    chooser = std::make_unique<juce::FileChooser> ("Load samples: the first goes on pad " + padName (sel), juce::File(), audioWildcard());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this] (const juce::FileChooser& c) { juce::StringArray n; for (auto& f : c.getResults()) n.add (f.getFullPathName()); if (! n.isEmpty()) fill (sel, n); });
}
void PadsView::filesDropped (const juce::StringArray& f, int x, int y) { const int k = padAt ({ x, y }) >= 0 ? padAt ({ x, y }) : sel; sel = k; refresh(); const auto* r = rack(); if (! r || (f.size() == 1 && takeKit (juce::File (f[0])))) return; const auto& q = r->pads[(size_t) k];
    if (f.size() == 1 && q.sample && q.more.size() < 3) { PopupMenu m; m.addItem ("Replace " + q.name, [this, k, f] { fill (k, f); refresh(); }); m.addItem ("Add as a layer", [this, f] { if (auto s = loadAudioFile (juce::File (f[0]), 60)) addLayer (s); }); m.showMenuAsync (PopupMenu::Options()); return; } fill (k, f); refresh(); }
void PadsView::addLayer (SamplePtr s) { if (s) change ([&] (Pad& x) { if (! x.sample) { x.sample = s; x.name = s->name; x.start = 0; x.end = 1; } else if (x.more.size() < 3) x.more.push_back ({ s, s->name }); if (x.plays == padSynth) x.plays = padBoth; }); refresh(); }
void PadsView::layerMenu()
{
    const auto* r = rack(); if (! r) return; const auto& x = r->pads[(size_t) sel]; PopupMenu m; m.addItem ("Add a sample...", x.more.size() < 3, false, [this] { chooser = std::make_unique<juce::FileChooser> ("Add a sample to pad " + padName (sel), juce::File(), audioWildcard()); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { if (auto s = loadAudioFile (c.getResult(), 60)) addLayer (s); else tell ("Could not load", c.getResult().getFileName()); } }); });
    if (! x.more.empty())
    {
        m.addSectionHeader ("When you hit the pad"); static const char* const how[] = { "All together", "By how hard: soft first, hard last", "Taking turns", "One at random", "By how hard, with small changes so repeats differ" }; for (int i = 0; i < 5; ++i) m.addItem (how[i], true, x.layering == i, [this, i] { change ([i] (Pad& y) { y.layering = i; }); }); m.addSectionHeader ("Layers"); m.addItem ("1  " + x.name, false, false, [] {});
        for (int i = 0; i < (int) x.more.size(); ++i)
        {
            const auto& l = x.more[(size_t) i]; PopupMenu q, lv, pt; for (int db : { 6, 3, 0, -3, -6, -9, -12, -18, -24 }) { const float v = 0.8f * std::pow (10.0f, (float) db / 40); if (v <= 1) lv.addItem ((db > 0 ? "+" : "") + String (db) + " dB", true, std::abs (l.level - v) < 0.01f, [this, i, v] { change ([i, v] (Pad& y) { y.more[(size_t) i].level = v; }); }); } for (int st : { 24, 12, 7, 5, 2, 1, 0, -1, -2, -5, -7, -12, -24 }) pt.addItem ((st > 0 ? "+" : "") + String (st) + " st", true, std::abs (l.pitch - (float) st) < 0.01f, [this, i, st] { change ([i, st] (Pad& y) { y.more[(size_t) i].pitch = (float) st; }); });
            q.addSubMenu ("Level", lv); q.addSubMenu ("Pitch", pt); q.addItem ("Edit sample...", [this, i] { p.ui.pad = sel; editSample (p, i + 1); }); q.addItem ("Remove", [this, i] { change ([i] (Pad& y) { y.more.erase (y.more.begin() + i); }); }); m.addSubMenu (String (i + 2) + "  " + l.name, q);
        }
    }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (layersB));
}
void PadsView::trackMenu (Btn& at, bool forPad)
{
    const auto* r = rack(); if (! r) return; PopupMenu m; const int now = forPad ? r->pads[(size_t) sel].out : r->home; if (forPad) m.addItem ("The rack's own track", true, now < 0, [this] { change ([] (Pad& x) { x.out = -1; }); });
    for (int t : p.song().layout) m.addItem (String (p.song().posOf (t) + 1) + "  " + p.song().tracks[(size_t) t].name, true, now == t, [this, t, forPad] { if (forPad) change ([t] (Pad& x) { x.out = t; }); else changeRack ([t] (Rack& x) { x.home = t; }); });
    if (forPad && now >= 0) { m.addSeparator(); m.addItem ("Move its notes there", [this, now] { const int slot = p.ui.inst, note = rack()->notes[(size_t) sel]; p.edit ([&] (Song& s) { movePadNotes (s.patterns, s.tracks, s.layout, slot, note, now); }); }); }
    if (forPad) { m.addSeparator(); m.addItem ("A new track for this pad", [this] { const int k = sel, was = p.ui.track, inst = p.ui.inst; const int t = p.addTrack ((int) p.song().layout.size()); if (t < 0) return; const auto n = rack()->pads[(size_t) k].name; p.edit ([&] (Song& s) { if (n.isNotEmpty()) s.tracks[(size_t) t].name = n; }, false); change ([t] (Pad& x) { x.out = t; }, false); p.selectTrack (was); p.selectInstrument (inst); }); }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (at));
}

String PadsView::viaName (const Pad& x) const { const auto& v = p.song().instruments; return x.via >= 0 && x.via < (int) v.size() && v[(size_t) x.via] && v[(size_t) x.via]->plugin ? v[(size_t) x.via]->name : String ("Choose a synth"); }
void PadsView::synthMenu()
{
    const auto* r = rack(); if (! r) return; const auto& x = r->pads[(size_t) sel]; PopupMenu m = LibraryView::menu (p, [this] (int k) { change ([k] (Pad& y) { y.lib = makeLibrary (k)->lib; y.useCode = false; y.via = -1; if (y.plays == padSample) y.plays = padSynth; if (y.name.isEmpty()) y.name = synthLibrary()[(size_t) k].label; }); });
    PopupMenu all; all.addItem ("Write code for this pad...", true, x.useCode, [this] { change ([] (Pad& y) { y.useCode = true; y.via = -1; if (y.plays == padSample) y.plays = padSynth; if (y.code.isEmpty()) y.code = "// one hit. freq follows Pitch and Keys, amp how hard you hit\n{ |freq = 261, amp = 0.5|\n\tvar env = Env.perc(0.001, 0.3).kr(2);\n\tSinOsc.ar(freq * 0.25 * (1 + (env * 2))) * env * amp\n}"; }); editSynth(); });
    const int home = p.ui.inst; auto play = [this, home] (int slot) { p.selectInstrument (home); bool drums = false; if (const auto& v = p.song().instruments; slot < (int) v.size() && v[(size_t) slot]) for (auto& l : patchLanguages()) for (auto& e : l.examples()) drums |= e.group == "Drums" && e.name == v[(size_t) slot]->name; change ([slot, drums, k = sel] (Pad& y) { if (drums) y.pitch = (float) (k - 24); /* a drum machine has another drum on every note, from 36 up like the pads */ y.via = slot; y.useCode = false; if (y.plays == padSample) y.plays = padSynth; }); }; const auto& is = p.song().instruments; PopupMenu mine; for (int k = 0; k < (int) is.size(); ++k) if (is[(size_t) k] && is[(size_t) k]->plugin) mine.addItem (String (k) + "  " + is[(size_t) k]->name, true, x.via == k, [play, k] { play (k); });
    if (mine.getNumItems() > 0) all.addSubMenu ("An instrument of this song", mine); if (const int slot = p.emptySlot (-1); slot >= 0) for (auto& l : patchLanguages()) all.addSubMenu ("New " + l.name + " instrument", patchMenu (l, true, [this, slot, play] (juce::PluginDescription d) { p.addPlugin (d, slot); const auto& v = p.song().instruments; if (slot < (int) v.size() && v[(size_t) slot] && v[(size_t) slot]->plugin) play (slot); }));
    all.addSectionHeader ("Library, no SuperCollider needed"); for (PopupMenu::MenuItemIterator i (m); i.next();) all.addItem (i.getItem()); all.showMenuAsync (PopupMenu::Options().withTargetComponent (synthB));
}
void PadsView::editSynth()
{
    const auto* r = rack(); if (! r) return; const auto& x = r->pads[(size_t) sel]; auto* top = getTopLevelComponent(); auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>(); if (ed == nullptr) return; juce::ignoreUnused (top); std::unique_ptr<juce::Component> c;
    if (x.via >= 0) { const auto& v = p.song().instruments; if (x.via < (int) v.size() && v[(size_t) x.via] && v[(size_t) x.via]->plugin) p.plugins.open (v[(size_t) x.via]->plugId, v[(size_t) x.via]->name); return; }
    if (x.useCode) { auto q = std::make_unique<PadCode> (p, p.ui.inst, sel, [this, k = sel] { play (k, 100); }); q->setSize (560, 380); c = std::move (q); }
    else if (x.lib) { auto q = std::make_unique<LibraryView> (p, [] (int) {}, sel); q->setSize (400, 420); q->refresh(); c = std::move (q); } else return;
    juce::CallOutBox::launchAsynchronously (std::move (c), ed->getLocalArea (this, editB.getBounds()), ed);
}
// The pad's sound as an instrument of its own, so that what you play with it is written as notes. It is made once and found again. The rack stays in view.
void PadsView::switchKeys() { if (keysOn()) { p.openKeys (-1, -1); refresh(); p.sendChangeMessage(); } else playKeys(); }
bool PadsView::keysOn() const { return p.engine.keysInst >= 0 && p.engine.keysRack == p.ui.inst; }
void PadsView::playKeys (bool quiet)
{
    const auto* r = rack(); if (! r) return; const auto x = r->pads[(size_t) sel]; if (! x.sounds()) { if (! quiet) tell ("Nothing on this pad yet", "Give it a sample or a synth first."); return; } const int home = p.ui.inst; const auto& is = p.song().instruments; if (x.via >= 0 && x.plays == padSynth) { p.openKeys (home, x.via); p.sendChangeMessage(); return refresh(); }
    if (x.plays == padSynth && x.useCode) { if (! quiet) tell ("Keys for code pads", "Press Keys on a pad with a sample or a library synth. For your own code, use a clip in the Code view."); return; }
    auto i = std::make_shared<Instrument>(); const bool had = x.keys >= 0 && x.keys < (int) is.size() && is[(size_t) x.keys] && is[(size_t) x.keys]->fromRack == home; if (had && (x.sampleOn() ? is[(size_t) x.keys]->sample == x.sample : x.lib && is[(size_t) x.keys]->lib && is[(size_t) x.keys]->lib->index == x.lib->index)) { p.openKeys (home, x.keys); p.sendChangeMessage(); return refresh(); }
    if (x.sampleOn()) { i = std::make_shared<Instrument> (*makeInstrument (x.sample)); i->start = x.start; i->end = x.end; i->reverse = x.reverse; i->attack = x.attack; i->release = std::max (0.02f, x.release); i->gain = x.level; i->loop = x.loop ? loopForward : loopOff; i->loopStart = x.start; i->loopEnd = x.end; i->oneShot = x.mode == padOneShot; i->root = juce::jlimit (0, 127, 60 - juce::roundToInt (x.pitch)); i->slices.clear(); }
    else { i = std::make_shared<Instrument> (*makeLibrary (x.lib->index)); i->lib = x.lib; i->gain = x.level; }
    i->name = (x.name.isNotEmpty() ? x.name : padName (sel)) + " keys"; i->fromRack = home; int k = x.keys; if (had) p.editInstrument (k, [&] (Instrument& q) { q = *i; }, false); else k = p.addInstrument (i); if (k < 0) return; const auto pad = (size_t) sel; p.editInstrument (home, [&] (Instrument& q) { auto n = std::make_shared<Rack> (*q.rack); n->pads[pad].keys = k; q.rack = n; }, false); p.selectInstrument (home); p.openKeys (home, k); refresh(); p.sendChangeMessage();
}

// ---------------------------------------------------------------- a pad's own code
PadCode::PadCode (Processor& q, int s, int k, std::function<void()> h) : p (q), slot (s), pad (k), hit (std::move (h))
{
    box.onHelp = [this] (const String& w) { showHelp (p, w); }; box.names = [this] { return codeNames (p); };
    for (juce::Component* c : { (juce::Component*) &box, (juce::Component*) &go, (juce::Component*) &play, (juce::Component*) &ideas }) addAndMakeVisible (c); const auto& i = p.song().instruments[(size_t) slot]; if (i && i->rack) box.loadContent (i->rack->pads[(size_t) pad].code);
    go.onClick = box.onRun = [this] { run(); }; box.onEval = [this] { if (p.code.state == CodeBridge::ready) p.code.eval (box.block()); }; play.onClick = [this] { if (hit) hit(); };
    ideas.onClick = [this]
    {
        static const std::pair<const char*, const char*> es[] = {
            { "Kick", "{ |freq = 261, amp = 0.5|\n\tvar env = Env.perc(0.001, 0.35).kr(2), drop = Env.perc(0.001, 0.06).kr;\n\t(SinOsc.ar(freq * 0.2 * (1 + (drop * 6))) * env * 2).tanh * amp\n}" },
            { "Snare", "{ |freq = 261, amp = 0.5|\n\tvar env = Env.perc(0.001, 0.18).kr(2);\n\t(HPF.ar(WhiteNoise.ar, 1800) + (SinOsc.ar(freq * 0.75) * 0.6)) * env * amp\n}" },
            { "Metal hit", "{ |freq = 261, amp = 0.5|\n\tvar ratios = [1, 1.47, 2.09, 2.56, 3.39, 4.08];\n\tKlank.ar(`[ratios, 1/(1..6), 0.6/(1..6)], PinkNoise.ar(Env.perc(0, 0.01).kr), freq * 1.5) * 0.4 * amp\n}" },
            { "Zap", "{ |freq = 261, amp = 0.5|\n\tvar env = Env.perc(0.001, 0.2).kr(2);\n\tSaw.ar(XLine.kr(freq * 16, freq * 0.5, 0.15)) * env * amp\n}" },
            { "A SynthDef", "SynthDef(\\mine, { |out = 0, freq = 261, amp = 0.5, pan = 0|\n\tvar sig = Pulse.ar(freq * [1, 1.01]).sum * Env.perc(0.001, 0.25).kr(2);\n\tOut.ar(out, Pan2.ar(RLPF.ar(sig, freq * 6, 0.3), pan, amp));\n})" } };
        PopupMenu m; for (auto& e : es) m.addItem (e.first, [this, c = String (e.second)] { box.loadContent (c); run(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (ideas));
    };
    startTimerHz (15);
}
PadCode::~PadCode() { store(); }
void PadCode::store() { const auto t = box.doc.getAllContent(); const auto& i = p.song().instruments; if (slot >= (int) i.size() || ! i[(size_t) slot] || ! i[(size_t) slot]->rack || i[(size_t) slot]->rack->pads[(size_t) pad].code == t) return; p.editInstrument (slot, [&] (Instrument& x) { auto r = std::make_shared<Rack> (*x.rack); auto& y = r->pads[(size_t) pad]; y.code = t; if (y.name.isEmpty()) y.name = "Code"; x.rack = r; }); }
void PadCode::run() { const auto t = box.doc.getAllContent(); if (! t.containsNonWhitespaceChars()) return; p.allow (t); store(); p.code.padCode.erase ({ slot, pad }); p.padsDirty = true; waiting = true; if (p.code.state != CodeBridge::ready && p.code.state != CodeBridge::starting) p.startCode(); }
void PadCode::timerCallback()
{
    const auto it = p.code.padErrors.find ({ slot, pad }); const auto st = p.code.state; String now = it != p.code.padErrors.end() ? it->second : st == CodeBridge::starting ? String ("Starting SuperCollider...") : st == CodeBridge::missing ? String ("This needs SuperCollider installed") : ! p.allowed (box.doc.getAllContent()) ? String ("Press Run to use this code") : st == CodeBridge::ready && p.code.padCode.count ({ slot, pad }) ? String ("Ready") : String();
    if (waiting && now == "Ready" && ++count > 4) { waiting = false; count = 0; if (hit) hit(); } if (now != said) { said = now; repaint(); }
}
void PadCode::resized() { auto r = getLocalBounds().reduced (8); auto b = r.removeFromTop (26); go.setBounds (b.removeFromLeft (140)); b.removeFromLeft (4); play.setBounds (b.removeFromLeft (56)); b.removeFromLeft (4); ideas.setBounds (b.removeFromLeft (90)); r.removeFromTop (6); r.removeFromBottom (22); box.setBounds (r); }
void PadCode::paint (juce::Graphics& g) { g.fillAll (col::panel); g.setFont (sans (13)); g.setColour (p.code.padErrors.count ({ slot, pad }) ? col::rec : said == "Ready" ? col::code : col::dim); g.drawFittedText (said, getLocalBounds().reduced (10, 6).removeFromBottom (18), juce::Justification::centredLeft, 1, 0.8f); }
