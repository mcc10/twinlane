#include "Editor.h"
#include "SynthText.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

// The guitar synth in the order the sound goes through it, in plain words. Each strip works on the modules of the patch that do that part,
// so nothing here is a second set of settings: the patch itself is on the Sound tab, with everything that is not shown here.
namespace
{
constexpr int kFirst = 14, kSounds = 8; // among synthPresetNames()
const char* const shortNames[kSounds] = { "Lead", "Sub", "Harmony", "Growl", "Slide", "Pad", "Machine", "Siren" };
const char* const about[kSounds] = { "Two oscillators lock on to your string: your note, and an octave below. Pick harder and it gets louder and brighter.", "One and two octaves below what you play. Single low notes work best.", "Your note, a fifth above it and an octave above. One string becomes a chord.",
    "Low and dirty, with an octave and two below. It slides from each note to the next, and a hard pick makes it growl.", "An ordinary synth that plays the notes it hears. It slides from one to the next, and bends with you.", "A slow, wide synth that plays the notes it hears and rings on after you stop.", "A square fuzz of your guitar with an octave above and one and two octaves below, all locked to your string. Play one note at a time.", "Your note and its octave with a fast vibrato, over an octave below that stands still." };
String apart (int semis, const char* fine) { return semis == 0 ? String ("your note") : String (fine) + (semis < 0 ? " below" : " above"); }
String ratioWords (float v)
{
    static const char* n[] = { "2 octaves", "octave + fifth", "octave", "fifth", "fourth", "", "third", "fourth", "fifth", "octave", "octave + fifth", "2 octaves", "2 oct. + third", "3 octaves" };
    const int k = juce::jlimit (0, 13, (int) (v * 14)); return apart (k - 5, n[k]);
}
String octaveWords (float v) { const int o = juce::jlimit (0, 6, (int) (v * 7)) - 3; return apart (o, std::abs (o) == 1 ? "octave" : std::abs (o) == 2 ? "2 octaves" : "3 octaves"); }
String pc (float v) { return String (juce::roundToInt (v * 100)) + "%"; }
}

// Switched on for the first time, it gets a patch of its own, and the input is heard.
void switchGuitar (Processor& p, int t, bool on)
{
    const auto& is = p.song().instruments; const int had = p.song().tracks[(size_t) t].synth.inst; int inst = had;
    if (on && ! (had >= 0 && had < (int) is.size() && is[(size_t) had] && is[(size_t) had]->synth)) { inst = p.addInstrument (makeSynth (kFirst)); if (inst < 0) return tell ("No room", "All instrument slots are in use. Remove one first."); }
    p.edit ([=] (Song& s) { auto& y = s.tracks[(size_t) t].synth; y.on = on; y.inst = inst; }, inst == had);
    if (on) { if (! p.engine.monitor[(size_t) t]) { p.engine.monitor[(size_t) t] = true; p.earSays = "Your input is heard on this track now. If it is a microphone, use headphones, or it will howl"; p.earSaid = juce::Time::getMillisecondCounter(); } p.selectInstrument (inst); }
    p.sendChangeMessage();
}

struct GuitarView : juce::Component, private juce::Timer
{
    enum Step { sIn, sHear, sVoices, sTone, sOut, kSteps };
    explicit GuitarView (Processor& q) : p (q)
    {
        port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); addAndMakeVisible (port);
        for (int k = 0; k < kSounds; ++k) { auto* b = sounds.add (new Btn (shortNames[k], col::inst)); b->setTooltip (about[k]); b->onClick = [this, k] { choose (k); }; page.addAndMakeVisible (b); }
        for (auto* b : { &power, &hearB, &findB, &rulesB, &tune, &bypass, &back, &next, &again, &patchB, &recB }) page.addAndMakeVisible (b); findB.setTooltip ("Which input your guitar is on. It can find it for you"); findB.onClick = [this] { openWindow (p, inputWindow); }; rulesB.setTooltip ("Which of the notes that it hears are written: only what a hand can play, and a key if you want one"); rulesB.onClick = [this] { guitarRulesMenu (p).showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rulesB)); };
        power.onClick = [this] { switchGuitar (p, p.ui.track, ! gs().on); timerCallback(); }; hearB.onClick = [this] { auto& m = p.engine.monitor[(size_t) p.ui.track]; m = ! m; p.sendChangeMessage(); }; bypass.onClick = [this] { p.edit ([this] (Song& s) { auto& b = s.tracks[(size_t) p.ui.track].synth.bypass; b = ! b; }); };
        hearB.setTooltip ("Whether your guitar comes in on this track"); bypass.setTooltip ("Only your clean guitar, right away. Nothing is lost: press it again and the synth is back"); again.setTooltip ("Puts this sound back to how it came"); again.onClick = [this] { if (const int k = preset(); k >= 0) p.edit ([this, k] (Song& s) { s.instruments[(size_t) gs().inst] = makeSynth (kFirst + k); }); };
        patchB.setTooltip ("Every module and cable of this sound, on the Sound tab. What you change there shows here too"); patchB.onClick = [this] { p.selectInstrument (gs().inst); if (p.openSound) p.openSound(); };
        recB.setTooltip ("When you record: the clean guitar goes into the twinlane, and the notes into the grid when the take ends"); recB.onClick = [this] { const auto t = (size_t) p.ui.track; p.recordGuitar ((int) t, ! (p.engine.armed[t] && p.song().tracks[t].recordsNotes())); };
        tune.setTooltip ("Hold the strings still and press it. For two seconds it listens to the hum and hiss, and then sets the mark just above that"); tune.onClick = [this] { quiet = 0; tuning = 40; };
        back.onClick = [this] { lesson = std::max (0, lesson - 1); page.repaint(); }; next.onClick = [this] { lesson = (lesson + 1) % count(); timerCallback(); page.repaint(); }; setSize (900, 800); startTimerHz (20); timerCallback();
    }
    const Track::GuitarSynth& gs() const { return p.song().tracks[(size_t) p.ui.track].synth; }
    const Instrument* inst() const { const auto& is = p.song().instruments; const int i = gs().inst; return i >= 0 && i < (int) is.size() && is[(size_t) i] && is[(size_t) i]->synth ? is[(size_t) i].get() : nullptr; }
    int preset() const { const auto* i = inst(); if (i == nullptr) return -1; for (int k = 0; k < kSounds; ++k) if (i->name == synthPresetNames()[kFirst + k]) return k; return -1; }
    bool changed() const { const int k = preset(); return k < 0 || patchText (*inst()->synth) != patchText (*makeSynth (kFirst + k)->synth); }
    // Another sound takes the place of one that you have not touched. One that you have changed is kept, and the new one gets a slot of its own.
    void choose (int k)
    {
        if (k == preset()) return; const int t = p.ui.track; if (! changed()) { p.edit ([this, k] (Song& s) { s.instruments[(size_t) gs().inst] = makeSynth (kFirst + k); }); return; }
        const int i = p.addInstrument (makeSynth (kFirst + k)); if (i < 0) return tell ("No room", "All instrument slots are in use. Remove one first."); p.edit ([=] (Song& s) { s.tracks[(size_t) t].synth.inst = i; }, false);
    }

    // ---- the settings of the patch that is there
    void add (int step, const String& name, const String& help, std::function<float()> get, std::function<void (float)> set, std::function<String (float)> text, float reset, int steps = 0, int key = -1)
    {
        auto* k = knobs.add (new Knob()); k->name = name; k->setTooltip (help); k->text = std::move (text); k->reset = reset; k->steps = steps; k->colour = col::inst; k->onTouch = [this, key] (bool d) { if (key >= 0) p.touch (p.ui.track, key, d); else if (d) p.pushUndo(); }; k->onChange = std::move (set); gets.push_back (std::move (get)); where.push_back (step); page.addAndMakeVisible (k);
    }
    void addModule (int step, const String& name, const String& help, std::vector<int> ids, int knob, std::function<String (float)> text, bool turned = false, int steps = 0)
    {
        const int i = gs().inst, key = synKey (i, ids[0], knob); const auto* m = inst()->synth->find (ids[0]); const float def = makeModule (m->type, 0).v[(size_t) knob], here = preset() >= 0 ? [&] { const auto fresh = makeSynth (kFirst + preset()); const auto* q = fresh->synth->find (ids[0]); return q != nullptr && q->type == m->type ? q->v[(size_t) knob] : def; }() : def;
        if (! text) text = modSpec (m->type).knobs[(size_t) knob].text; auto flip = [turned] (float v) { return turned ? 1 - v : v; };
        add (step, name, help, [this, i, id = ids[0], knob, flip] { const auto& is = p.song().instruments; const auto* q = i < (int) is.size() && is[(size_t) i] && is[(size_t) i]->synth ? is[(size_t) i]->synth->find (id) : nullptr; return q ? flip (q->v[(size_t) knob]) : 0.0f; }, [this, i, ids, knob, flip] (float v) { for (int id : ids) p.setParam (p.ui.track, synKey (i, id, knob), flip (v)); }, std::move (text), flip (here), steps, key);
    }
    void build()
    {
        knobs.clear(); gets.clear(); where.clear(); pll = false; const auto* in = inst(); if (! gs().on || in == nullptr) return; const auto& patch = *in->synth; std::vector<int> of[kModTypes]; for (auto& m : patch.modules) of[(size_t) m.type].push_back (m.id); pll = ! of[mPll].empty();
        add (sIn, "Sensitivity", "How softly you can pick and still start a note. It moves the mark on the bar", [this] { return gs().sense; }, [this] (float v) { p.edit ([this, v] (Song& s) { s.tracks[(size_t) p.ui.track].synth.sense = v; }, false); }, pc, 0.5f);
        if (! of[mAudioIn].empty()) addModule (sIn, "Drive in", "How loud your guitar goes into the synth. More also opens the sound up more", of[mAudioIn], 0, {});
        if (pll)
        {
            addModule (sHear, "Grip", "How fast it catches your string. High: it sticks to every note. Low: it is late, and swoops", of[mPll], 2, pc); addModule (sHear, "Wobble", "How far it swings past the note before it settles", of[mPll], 3, pc, true);
            addModule (sHear, "Reach", "How far it may stray from where it started", of[mPll], 4, [] (float v) { const double o = 0.05 * std::pow (60.0, (double) v); return o < 0.95 ? String (juce::roundToInt (o * 12)) + (juce::roundToInt (o * 12) == 1 ? " semitone" : " semitones") : String (o, 1) + " octaves"; }); addModule (sHear, "Lock", "Firm holds on. Rough is dirtier, and jumps to overtones", of[mPll], 5, [] (float v) { return String (v < 0.5f ? "Rough" : "Firm"); }, false, 2);
        }
        else if (! of[mKeys].empty()) addModule (sHear, "Slide", "How long it takes to slide from one note to the next", { of[mKeys][0] }, 0, {});
        const auto& voice = pll ? of[mPll] : of[mOsc]; const int mix = of[mMixer].empty() ? -1 : of[mMixer][0]; for (size_t k = 0; k < std::min<size_t> (3, voice.size()); ++k)
        {
            const String n = "Voice " + String ((int) k + 1); addModule (sVoices, n, "Which note this voice plays, against yours", { voice[k] }, 1, pll ? ratioWords : octaveWords); int port2 = -1; for (auto& c : patch.cables) if (c.from == voice[k] && c.to == mix && c.out == 0) port2 = c.in;
            if (port2 >= 0) addModule (sVoices, "Loudness", "How loud voice " + String ((int) k + 1) + " is", { mix }, port2, pc); addModule (sVoices, "Shape", "Its raw sound: sine is soft, saw is bright, square is hollow", { voice[k] }, 0, {}, false, pll ? 4 : 5);
        }
        if (! of[mFilter].empty())
        {
            const int f = of[mFilter][0]; addModule (sTone, "Brightness", "Low is dark and round, high is bright and sharp", { f }, 1, {}); addModule (sTone, "Edge", "A ring at the point where the brightness ends", { f }, 2, pc);
            int from = -1, out = 0, in2 = 0; for (auto& c : patch.cables) if (c.to == f && (c.in == 1 || c.in == 2)) if (const auto* m = patch.find (c.from); m && (m->type == mAudioIn || m->type == mEnv)) { from = c.from; out = c.out; in2 = c.in; break; }
            if (from >= 0) { auto find = [from, out, f, in2] (auto& q) { return std::find_if (q.begin(), q.end(), [=] (auto& c) { return c.from == from && c.out == out && c.to == f && c.in == in2; }); }; add (sTone, "Pick opens it", "How much harder picking brightens the sound", [this, find] { const auto* x = inst(); if (! x) return 0.0f; const auto c = find (x->synth->cables); return c == x->synth->cables.end() ? 0.0f : juce::jlimit (0.0f, 1.0f, c->amount); }, [this, find] (float v) { p.editSynth (gs().inst, [&] (SynthPatch& q) { if (auto c = find (q.cables); c != q.cables.end()) c->amount = v; }, false); }, pc, 0.35f); }
            addModule (sTone, "Dirt", "Drives the filter until it breaks up", { f }, 3, pc);
        }
        add (sOut, "Clean / synth", "Your clean guitar on the left, the synth on the right, both at full in the middle", [this] { return p.song().tracks[(size_t) p.ui.track].params[pGuitar]; }, [this] (float v) { p.setParam (p.ui.track, pGuitar, v); }, [] (float v) { return paramText (pGuitar, v); }, 0.5f, 0, pGuitar);
        if (! of[mOut].empty()) addModule (sOut, "Synth level", "How loud the synth is against the clean guitar", { of[mOut][0] }, 0, pc); if (pll && ! of[mAudioIn].empty()) addModule (sOut, "Ring on", "How long the synth takes to fade when your string does", of[mAudioIn], 1, {}); else if (! of[mEnv].empty()) addModule (sOut, "Ring on", "How long a note rings after the string stops", { of[mEnv][0] }, 3, {});
    }
    // ---- what it says
    bool there() const { return gs().on && inst() != nullptr; }
    float mark() const { return std::pow (10.0f, (-62 + 40 * (1 - gs().sense)) / 20); } // as in PitchEar
    static float along (float v) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -70.0f) + 70) / 70); }
    String title (int s) const { static const char* n[] = { "Your guitar", "", "Voices", "Tone", "Out" }; return s == sHear ? String (pll ? "Chase" : "Listen") : String (n[s]); }
    String words (int s) const
    {
        const auto t = (size_t) p.ui.track; switch (s)
        {
            case sIn: return ! p.engine.monitor[t] ? "Your guitar is not coming in. Press Hear my guitar." : tuning > 0 ? "Hold the strings still..." : top > 0.98f ? "Too loud: turn down the gain on your audio interface, or it will crackle." : silentFor > 100 ? "Nothing is coming in. Is the guitar turned up, and is the right input chosen in Options > Audio settings?" : "Pick a string. The bar should pass the white mark when you play, and stay under it when you don't.";
            case sHear: return pll ? "An oscillator chases your string, as a second player who follows by ear. Lit: it has the note." : "It works out which note you are playing, one at a time, and hands it to the synth. Damp the other strings.";
            case sVoices: return "What sounds. Each voice can play your note or another beside it, always moving along with you.";
            case sTone: return "Shapes the voices. Dark or bright, and how much your picking opens it.";
            default: return "Your clean guitar and the synth, mixed. Then they go on through this track's effects.";
        }
    }
    int count() const { return 8; }
    std::pair<int, String> lessonNow() const
    {
        switch (lesson)
        {
            case 0: return { sIn, "Pick one low string and let it ring. The bar should pass the white mark. If it moves while you play nothing, hold the strings still and press Set it for me." };
            case 1: return { sHear, "Look at the big note name while you play. Try a few notes, one at a time. If it jumps about, damp the other strings with your hand." };
            case 2: return { sOut, "Turn Clean / synth all the way right. Now you hear only the synth. Then find the blend you like." };
            case 3: return { sVoices, "Turn Voice 1 to an octave below, then to a fifth above. Play the same note each time and hear what it adds." };
            case 4: return pll ? std::pair<int, String> { sHear, "Turn Reach up and Grip down while a note rings. It starts to slip and swoop. That is what a PLL is for. Put it back makes it steady again." } : std::pair<int, String> { sHear, "Turn Slide up and play two notes far apart. Then try the Growl sound at the top, which locks on to the string itself." };
            case 5: return { sTone, "Turn Brightness down and Pick opens it up. Play softly, then hard." };
            case 6: return { sOut, "Press Bypass, play, and press it again. That is your clean guitar, any time, and no setting is lost." };
            default: return { sOut, "To record, press Rec: in+notes here, then Rec / edit and Play in the main window. The clean guitar is kept, and the notes come when you stop." };
        }
    }

    void timerCallback() override
    {
        const auto t = (size_t) p.ui.track; String key; key << p.ui.track << " " << (int) gs().on << " " << gs().inst << " "; if (const auto* i = inst()) { key << i->name; for (auto& m : i->synth->modules) key << " " << m.id << ":" << m.type; key << " c"; for (auto& c : i->synth->cables) key << " " << c.from << c.to << c.in; }
        if (key != seen && ! held()) { seen = key; build(); resized(); }
        for (int i = 0; i < knobs.size(); ++i) if (! knobs[i]->held) knobs[i]->set (gets[(size_t) i]());
        const float now = p.engine.guitarLevel[t].exchange (0); level = std::max (now, level * 0.8f); top = std::max (now, top * 0.97f); silentFor = now > 0.0002f ? 0 : std::min (10000, silentFor + 1); lock += 0.3f * (p.engine.guitarLock[t] - lock);
        if (tuning > 0) { if (tuning < 34) quiet = std::max (quiet, now); if (--tuning == 0) { const float db = juce::jlimit (-62.0f, -22.0f, juce::Decibels::gainToDecibels (quiet * 2.5f, -100.0f)); p.edit ([&] (Song& s) { s.tracks[t].synth.sense = 1 - (db + 62) / 40; }); } }
        auto on = [] (Btn& b, bool v) { b.setToggleState (v, juce::dontSendNotification); }; const bool ok = there(); const int now2 = preset(); on (power, gs().on); power.setButtonText (gs().on ? "On" : "Turn it on"); on (hearB, p.engine.monitor[t]); on (bypass, gs().bypass); on (recB, p.engine.armed[t] && p.song().tracks[t].recordsNotes()); for (int k = 0; k < kSounds; ++k) { on (*sounds[k], k == now2); sounds[k]->setVisible (ok); }
        for (auto* b : { &hearB, &tune, &bypass, &back, &next, &again, &patchB, &recB, &rulesB }) b->setVisible (ok); tune.setEnabled (tuning == 0 && p.engine.monitor[t]); tune.setButtonText (tuning > 0 ? "Listening..." : "Set it for me"); again.setEnabled (now2 >= 0 && changed()); back.setEnabled (lesson > 0); next.setButtonText (lesson + 1 == count() ? "From the start" : "Next"); page.repaint();
    }
    bool held() const { for (auto* k : knobs) if (k->held) return true; return false; }
    int rowsOf (int s) const { int n = 0; for (int w : where) n += w == s; const int across = s == sVoices ? 3 : 2; return std::max (2, (n + across - 1) / across); }
    void resized() override
    {
        port.setBounds (getLocalBounds()); const int w = std::max (720, port.getWidth() - 12); int y = 12; power.setBounds (w - 120, y, 106, 28); findB.setBounds (w - 212, y, 86, 28); y += 38;
        const int each = std::min (92, (w - 14 - 240) / kSounds); for (int k = 0; k < kSounds; ++k) sounds[k]->setBounds (14 + k * each, y, each - 4, 28); patchB.setBounds (w - 14 - 128, y, 128, 28); again.setBounds (w - 14 - 128 - 96, y, 92, 28); y += 64; const int left = 206, mid = 200;
        for (int s = 0; s < kSteps; ++s)
        {
            const int h = std::max (96, rowsOf (s) * kRow + 14); strips[(size_t) s] = { 10, y, w - 20, h }; const int across = s == sVoices ? 3 : 2, x0 = s == sVoices ? left + 20 : left + mid + 20, cw = (w - 24 - x0) / across; int k = 0; for (int i = 0; i < knobs.size(); ++i) if (where[(size_t) i] == s) { knobs[i]->nameW = 70; knobs[i]->valueW = 90; knobs[i]->setBounds (x0 + (k % across) * cw, y + 8 + (k / across) * kRow, cw - 12, kRow - 2); ++k; }
            const int bx = 10 + 10, by = y + h - 32; if (s == sIn) { hearB.setBounds (bx, by, 112, 25); tune.setBounds (bx + 116, by, 84, 25); } if (s == sOut) { bypass.setBounds (bx, by, 84, 25); recB.setBounds (bx + 88, by, 112, 25); rulesB.setBounds (bx + 204, by, 108, 25); } y += h + 6;
        }
        lessonAt = { 10, y + 4, w - 20, 84 }; next.setBounds (lessonAt.getRight() - 112, lessonAt.getY() + 10, 100, 27); back.setBounds (lessonAt.getRight() - 112, lessonAt.getY() + 43, 100, 27); page.setSize (w, y + 100);
    }
    void draw (juce::Graphics& g)
    {
        const auto t = (size_t) p.ui.track; g.fillAll (col::bg); g.setColour (juce::Colours::white); g.setFont (sans (19, true)); g.drawText ("Guitar synth on track " + String (p.song().posOf (p.ui.track) + 1) + ", " + p.song().tracks[t].name, 14, 10, page.getWidth() - 240, 30, juce::Justification::centredLeft);
        if (! there()) { g.setFont (sans (16)); g.setColour (col::text); g.drawFittedText ("Your guitar plays a synth, live, and your clean guitar stays one button away.\n\nSelect the track for your guitar in the main window, then press Turn it on. With a microphone, use headphones.", 14, 60, page.getWidth() - 40, 120, juce::Justification::topLeft, 6); return; }
        const int k = preset(); g.setFont (sans (14)); g.setColour (col::text); g.drawFittedText (k >= 0 ? String (about[k]) + (changed() ? "  (changed)" : "") : "Your own patch: " + inst()->name, 14, 82, page.getWidth() - 28, 26, juce::Justification::centredLeft, 1, 0.8f);
        const auto lit = lessonNow(); for (int s = 0; s < kSteps; ++s)
        {
            auto r = strips[(size_t) s]; g.setColour (col::panel); g.fillRect (r); g.setColour (lit.first == s ? col::play : col::line); g.fillRect (r.withWidth (lit.first == s ? 4 : 2)); if (s + 1 < kSteps) { juce::Path a; const float x = 34, y = (float) r.getBottom(); a.addTriangle (x - 6, y, x + 6, y, x, y + 6); g.setColour (col::line); g.fillPath (a); }
            auto a = r.withTrimmedLeft (12).withWidth (190).withTrimmedTop (7); g.setColour (juce::Colours::white); g.setFont (sans (16, true)); g.drawText (String (s + 1) + "  " + title (s), a.removeFromTop (22), juce::Justification::centredLeft);
            if (s == sIn) { auto b = a.removeFromTop (22).withTrimmedTop (6).withTrimmedRight (4); g.setColour (col::bg); g.fillRect (b); g.setColour (top > 0.98f ? col::rec : level > mark() ? col::audio : col::dim); g.fillRect (b.withWidth ((int) (along (level) * (float) b.getWidth()))); g.setColour (juce::Colours::white); g.fillRect (b.getX() + (int) (along (mark()) * (float) b.getWidth()), b.getY() - 3, 2, b.getHeight() + 6); }
            if (s == sHear)
            {
                const float h = p.engine.heard[t]; const int n = juce::roundToInt (h); g.setFont (sans (30, true)); g.setColour (h > 0 ? col::code : col::line); g.drawText (h > 0 ? noteName (n) : String ("--"), a.removeFromLeft (84).withHeight (40), juce::Justification::centredLeft); g.setFont (sans (13)); auto c = a.withHeight (40);
                if (pll) { g.setColour (lock > 0.6f ? col::audio : lock > 0.25f ? col::play : col::line); g.fillEllipse ((float) c.getX(), (float) c.getCentreY() - 6, 12, 12); g.setColour (col::text); g.drawText (h <= 0 && lock < 0.25f ? "waiting" : lock > 0.6f ? "locked on" : "chasing", c.withTrimmedLeft (18), juce::Justification::centredLeft); }
                else if (h > 0) { const int ct = juce::roundToInt ((h - (float) n) * 100); g.setColour (col::text); g.drawText (ct == 0 ? String ("in tune") : String (std::abs (ct)) + (ct > 0 ? " cents high" : " cents low"), c, juce::Justification::centredLeft); }
            }
            const bool warn = s == sIn && (! p.engine.monitor[t] || top > 0.98f || silentFor > 100); g.setFont (sans (13)); g.setColour (warn ? col::rec.brighter (0.3f) : col::text.withAlpha (0.85f)); g.drawFittedText (words (s), s == sVoices ? r.withTrimmedLeft (12).withWidth (186).withTrimmedTop (30).withTrimmedBottom (6) : r.withTrimmedLeft (212).withWidth (194).reduced (0, 7), s == sVoices ? juce::Justification::topLeft : juce::Justification::centredLeft, 6, 0.85f);
        }
        g.setColour (col::panel); g.fillRect (lessonAt); g.setColour (col::play); g.drawRect (lessonAt); g.setColour (col::play); g.setFont (sans (13, true)); g.drawText ("Try it   " + String (lesson + 1) + " of " + String (count()) + "   step " + String (lit.first + 1) + ", " + title (lit.first), lessonAt.reduced (12, 8).removeFromTop (18), juce::Justification::centredLeft); g.setColour (juce::Colours::white); g.setFont (sans (15)); g.drawFittedText (lit.second, lessonAt.reduced (12, 8).withTrimmedTop (20).withTrimmedRight (116), juce::Justification::topLeft, 3, 0.9f);
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::bg); }
    struct Page : juce::Component { GuitarView& v; explicit Page (GuitarView& q) : v (q) {} void paint (juce::Graphics& g) override { v.draw (g); } };
    Processor& p; Page page { *this }; juce::Viewport port; juce::OwnedArray<Btn> sounds; Btn power { "Turn it on", col::audio }, hearB { "Hear my guitar" }, findB { "Input..." }, rulesB { "Note rules..." }, tune { "Set it for me" }, bypass { "Bypass", col::rec }, back { "Back" }, next { "Next" }, again { "Put it back" }, patchB { "Open the patch" }, recB { "Rec: in+notes", col::rec };
    juce::OwnedArray<Knob> knobs; std::vector<std::function<float()>> gets; std::vector<int> where; std::array<Rectangle<int>, kSteps> strips; Rectangle<int> lessonAt; String seen { "?" }; bool pll = false; float level = 0, top = 0, lock = 0, quiet = 0; int silentFor = 0, tuning = 0, lesson = 0;
};
juce::Component* makeGuitarView (Processor& p) { return new GuitarView (p); }
