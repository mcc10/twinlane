#include "Editor.h"
#include "Generators.h"
#include <map>
#include <set>
using namespace tl; using juce::String; using juce::StringArray; using juce::Rectangle; using juce::PopupMenu;

// Notes from an algorithm, on one channel or several: the drums and what goes with them. Turn a knob and what was made is made again.
struct GeneratorView : juce::Component, private juce::Timer
{
    struct Dial { const char *key, *name, *about; float GenSettings::* value; };
    static const std::vector<Dial>& dials()
    {
        static const std::vector<Dial> v { { "busy", "Busy", "More hits between the main ones", &GenSettings::busy }, { "chop", "Chop", "Cuts the bar up and stutters pieces of it", &GenSettings::chop }, { "rolls", "Rolls", "Snare rolls and quick repeats", &GenSettings::rolls }, { "kicks", "Double kick", "Bursts on two pedals", &GenSettings::kicks }, { "toms", "Toms", "Runs down the toms", &GenSettings::toms }, { "cymbals", "Cymbals", "Crashes, chinas and splashes", &GenSettings::cymbals }, { "gaps", "Gaps", "Moments of silence", &GenSettings::gaps }, { "change", "Change", "How fast it drifts away from where it began", &GenSettings::change }, { "wild", "Wild", "How far it may go from what is usual", &GenSettings::wild }, { "squash", "Even", "Loudness: 0 lets it breathe, 100 makes every hit hard", &GenSettings::squash }, { "human", "Human", "Small differences in loudness", &GenSettings::human }, { "loud", "Loud", "How hard everything is played", &GenSettings::loud } }; return v;
    }
    explicit GeneratorView (Processor& q) : p (q)
    {
        load(); for (auto* b : { &drumsB, &styleB, &hatsB, &feelB, &fillB, &keyB, &scaleB, &bassB, &chordsB, &melodyB, &lengthB, &learnB, &rollB, &backB, &goB, &songB, &crashB }) addAndMakeVisible (b); for (auto& t : toB) addAndMakeVisible (t);
        for (auto& d : dials()) { auto k = std::make_unique<Knob>(); k->name = d.name; k->nameW = 84; k->valueW = 44; k->reset = GenSettings().*d.value; k->value = g.*d.value; k->text = [] (float v) { return String (juce::roundToInt (v * 100)); }; k->setTooltip (d.about); k->onChange = [this, f = d.value] (float v) { g.*f = v; again(); }; addAndMakeVisible (*k); knobs.push_back (std::move (k)); }
        auto pick = [this] (Btn& b, std::function<StringArray()> names, int GenSettings::* f) { b.onClick = [this, &b, names, f] { PopupMenu m; const auto n = names(); for (int i = 0; i < n.size(); ++i) m.addItem (n[i], true, i == g.*f, [this, f, i] { g.*f = i; if (f == &GenSettings::drums) { g.style = 0; mine.clear(); } if (f == &GenSettings::style) mine.clear(); again(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (b)); }; };
        pick (drumsB, [] { return genDrumNames(); }, &GenSettings::drums); pick (styleB, [this] { return genStyles (g.drums); }, &GenSettings::style); pick (hatsB, [this] { return g.drums == genLearned ? StringArray { "As learned", "As learned", "Ride", "Open now and then" } : genHats(); }, &GenSettings::hats); pick (feelB, [] { return StringArray { "Normal", "Half speed", "Double speed" }; }, &GenSettings::feel); pick (fillB, [] { return genFills(); }, &GenSettings::fill);
        pick (keyB, [] { return keys(); }, &GenSettings::key); pick (scaleB, [] { return genScales(); }, &GenSettings::scale); pick (bassB, [] { return genBasses(); }, &GenSettings::bass); pick (chordsB, [] { return genChordParts(); }, &GenSettings::chords); pick (melodyB, [] { return genMelodies(); }, &GenSettings::melody);
        crashB.onClick = [this] { g.crash = ! g.crash; again(); }; rollB.onClick = [this] { past.push_back (g.dice); g.dice = (juce::uint32) juce::Random::getSystemRandom().nextInt (1000000); again(); if (! written) write (true); }; backB.onClick = [this] { if (past.empty()) return; g.dice = past.back(); past.pop_back(); again(); }; goB.onClick = [this] { write (true); };
        lengthB.onClick = [this] { PopupMenu m; m.addItem ("This pattern", true, length == 0, [this] { length = 0; again(); }); for (int n : { 4, 8, 16, 32, 64 }) m.addItem (String (n) + " bars, on into the next patterns", true, length == n, [this, n] { length = n; written = false; again(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (lengthB)); }; learnB.onClick = [this] { learnMenu(); }; songB.onClick = [this] { songMenu(); };
        for (int k = 0; k < 4; ++k) toB[(size_t) k].onClick = [this, k] { targetMenu (k); };
        rollB.setTooltip ("Other notes of the same kind"); backB.setTooltip ("The roll before"); goB.setTooltip ("Puts the notes on the channels, in place of what is there. After that they follow the knobs until you change something in the grid"); learnB.setTooltip ("Learns from drums that are already on the grid, and writes more like them"); songB.setTooltip ("Writes a whole song of these parts behind what you have: intro, verse, chorus and so on"); hatsB.setTooltip ("The hats go round by themselves, so a loop of 13 or 14 drifts against the break");
        setSize (860, 640); startTimerHz (8); again();
    }
    ~GeneratorView() override { save(); }
    static StringArray keys() { return { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; }
    void load() { const auto w = StringArray::fromTokens (settings().getValue ("generator"), " ", ""); if (w.size() < 13 + (int) dials().size()) { targets[0] = p.ui.track; return; } int i = 0; for (auto f : ints()) g.*f = w[i++].getIntValue(); g.crash = w[i++].getIntValue() != 0; g.dice = (juce::uint32) w[i++].getLargeIntValue(); for (auto& d : dials()) g.*d.value = juce::jlimit (0.0f, 1.0f, w[i++].getFloatValue()); g.drums = juce::jlimit (0, (int) kGenDrums - 1, g.drums); targets[0] = p.ui.track; }
    void save() { StringArray w; for (auto f : ints()) w.add (String (g.*f)); w.add (g.crash ? "1" : "0"); w.add (String ((juce::int64) g.dice)); for (auto& d : dials()) w.add (String (g.*d.value, 3)); settings().setValue ("generator", w.joinIntoString (" ")); }
    static std::vector<int GenSettings::*> ints() { return { &GenSettings::drums, &GenSettings::style, &GenSettings::hats, &GenSettings::feel, &GenSettings::fill, &GenSettings::bars, &GenSettings::key, &GenSettings::scale, &GenSettings::bass, &GenSettings::chords, &GenSettings::melody }; }
    double beats() const { return length > 0 ? length * 4.0 : (double) p.pattern().lines / p.song().lpb; }
    bool on (int k) const { return targets[k] != off && (k == 0 || (k == 1 ? g.bass : k == 2 ? g.chords : g.melody) > 0); }
    void again() // works it out, and writes it where it was written before
    {
        g.style = juce::jlimit (0, std::max (0, genStyles (g.drums).size() - 1), g.style); g.bars = std::max (1, (int) std::ceil (beats() / 4 - 0.001)); made = generate (g, mine.empty() ? nullptr : &mine); for (auto* x : { &made.drums, &made.bass, &made.chords, &made.melody }) std::erase_if (x->notes, [this] (auto& n) { return n.at >= beats() - 0.001; });
        if (written && ! touched()) write (false); show();
    }
    bool touched() const { if (last.empty()) return false; const auto& ps = p.song().patterns; for (auto& [at, was] : last) if (at >= (int) ps.size() || ps[(size_t) at].get() != was) return true; return length == 0 && ! last.count (p.patternIndex()); }
    void write (bool fresh)
    {
        if (! on (0) && ! on (1) && ! on (2) && ! on (3)) return; const int pattern = fresh || last.empty() ? p.patternIndex() : last.begin()->first, first = p.ui.track; std::set<int> used; String full; std::vector<int> made_;
        p.edit ([&] (Song& s)
        {
            int beside = targets[0] >= 0 && s.has (targets[0]) ? targets[0] : first;
            for (int k = 0; k < 4; ++k)
            {
                if (! on (k)) continue; auto& t = targets[k]; if (t == next || ! s.has (t)) { t = s.addTrack (s.posOf (beside) + 1); if (t < 0) { t = next; full = "There is no room for more channels"; continue; } s.tracks[(size_t) t].name = genPart (made, k).name; made_.push_back (t); } beside = t;
                const int inst = voiceFor (s, genPart (made, k), t, p.engine.currentInst, k > 0); if (inst < 0) { full = "There is no room for another instrument"; continue; } voices[k] = inst; auto part = genPart (made, k); if (k == 0 && s.instruments[(size_t) inst]->rack) for (auto& n : part.notes) if (n.note == 54) n.note = 52; const auto r = placeMidi (s, part, t, pattern, inst); used.insert (r.patterns.begin(), r.patterns.end());
            }
            s.tidyGroups();
        }, fresh);
        for (int t : made_) { p.engine.armed[(size_t) t] = false; p.engine.monitor[(size_t) t] = false; p.ui.curve[(size_t) t] = -1; } last.clear(); for (int k : used) last[k] = p.song().patterns[(size_t) k].get(); written = true; said = full; p.sendChangeMessage(); show();
    }
    void targetMenu (int k)
    {
        PopupMenu m; m.addItem ("Nowhere", true, targets[k] == off, [this, k] { targets[k] = off; written = false; show(); }); m.addItem ("A new channel", true, targets[k] == next, [this, k] { targets[k] = next; written = false; show(); }); m.addSeparator();
        for (int t : p.song().layout) m.addItem (String (p.song().posOf (t) + 1) + "  " + p.song().tracks[(size_t) t].name, true, targets[k] == t, [this, k, t] { for (auto& x : targets) if (x == t) x = next; targets[k] = t; written = false; show(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (toB[(size_t) k]));
    }
    void learnMenu()
    {
        const auto& s = p.song(); PopupMenu m; m.addSectionHeader ("More like the drums on"); int n = 0; std::vector<int> all ((size_t) s.patterns.size()); for (int i = 0; i < (int) all.size(); ++i) all[(size_t) i] = i;
        for (int t : s.layout) for (bool only : { true, false }) { const auto found = groovesIn (s, t, only ? std::vector<int> { p.patternIndex() } : all); if (found.empty() || (! only && s.patterns.size() < 2)) continue; ++n; m.addItem (s.tracks[(size_t) t].name + (only ? ", this pattern" : ", every pattern"), [this, found, t] { mine = found; from = p.song().tracks[(size_t) t].name; g.drums = genLearned; if (written) { written = false; } again(); said = "Learned. Press Generate to write more like it. Choose another channel or pattern first if you want to keep the original"; show(); }); }
        if (n == 0) m.addItem ("There are no drums on the grid yet that I can read", false, false, [] {}); if (! mine.empty()) { m.addSeparator(); m.addItem ("Forget what it learned", [this] { mine.clear(); again(); }); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (learnB));
    }
    void songMenu()
    {
        PopupMenu m; m.addSectionHeader ("Write a song behind what is there"); const auto n = genForms(); for (int i = 0; i < n.size(); ++i) { int bars = 0; StringArray parts; for (auto& x : genForm (i)) { bars += x.bars; parts.add (x.name); } m.addItem (n[i] + "   " + String (bars) + " bars:  " + parts.joinIntoString (", "), [this, i] { writeForm (i); }); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (songB));
    }
    void writeForm (int form)
    {
        int start = -1; const bool fresh = p.song().order.size() == 1 && empty (p.pattern()); std::vector<int> news;
        p.edit ([&] (Song& s) { GenTargets to; int beside = targets[0] >= 0 && s.has (targets[0]) ? targets[0] : p.ui.track; int* const at[] { &to.drums, &to.bass, &to.chords, &to.melody }; for (int k = 0; k < 4; ++k) { if (! on (k)) continue; auto& t = targets[k]; if (t == next || ! s.has (t)) { t = s.addTrack (s.posOf (beside) + 1); if (t < 0) { t = next; continue; } s.tracks[(size_t) t].name = genPart (made, k).name; news.push_back (t); } beside = t; const int inst = voiceFor (s, genPart (made, k), t, p.engine.currentInst, k > 0); if (inst < 0) continue; *at[k] = t; to.voice[k] = inst; } start = writeSong (s, g, to, genForm (form), mine.empty() ? nullptr : &mine); if (start > 0 && fresh) { s.order.erase (s.order.begin()); --start; } s.tidyGroups(); });
        for (int t : news) { p.engine.armed[(size_t) t] = false; p.engine.monitor[(size_t) t] = false; p.ui.curve[(size_t) t] = -1; } if (start >= 0 && ! p.engine.playing) { p.engine.songMode = true; p.engine.seqPos = start; } written = false; said = start < 0 ? "The song has too many steps to a beat for this" : genForms()[form] + " is written, from place " + String (start + 1) + " in the song. A part that comes back is the same pattern, so a change in one is in all. Undo takes it out"; p.sendChangeMessage(); show();
    }
    static bool empty (const Pattern& q) { for (auto& t : q.tracks) { if (! t.clips.empty() || ! t.code.empty()) return false; for (auto& c : t.cells) if (! c.empty()) return false; } return true; }
    void timerCallback() override { const String now = String (p.patternIndex()) + " " + String (p.pattern().lines) + " " + String (p.song().lpb) + " " + String ((int) p.song().layout.size()); if (now != shape) { shape = now; again(); } if (written && touched()) { written = false; show(); } }
    void show()
    {
        drumsB.setButtonText (genDrumNames()[g.drums]); styleB.setButtonText (mine.empty() ? genStyles (g.drums)[g.style] : "Yours: " + from); hatsB.setButtonText ("Hats: " + (g.drums == genLearned ? StringArray { "as learned", "as learned", "ride", "open now and then" }[std::min (3, g.hats)] : genHats()[std::min (g.hats, genHats().size() - 1)])); feelB.setButtonText (StringArray { "Normal speed", "Half speed", "Double speed" }[g.feel]); fillB.setButtonText (genFills()[g.fill]); keyB.setButtonText ("Key " + keys()[g.key]); scaleB.setButtonText (genScales()[g.scale]); bassB.setButtonText (genBasses()[g.bass]); chordsB.setButtonText (genChordParts()[g.chords]); melodyB.setButtonText (genMelodies()[g.melody]);
        crashB.setToggleState (g.crash, juce::dontSendNotification); lengthB.setButtonText (length == 0 ? String ("This pattern") : String (length) + " bars"); backB.setEnabled (! past.empty()); goB.setToggleState (written, juce::dontSendNotification); goB.setButtonText (written ? "Following the knobs" : "Generate"); for (int k = 0; k < 4; ++k) { auto& b = toB[(size_t) k]; const int t = targets[k]; b.setButtonText (t == off ? String ("nowhere") : t == next || ! p.song().has (t) ? String ("a new channel") : String (p.song().posOf (t) + 1) + "  " + p.song().tracks[(size_t) t].name); b.setEnabled (k == 0 || on (k) || t == off); }
        hatsB.setEnabled (genUses (g.drums, "hats")); feelB.setEnabled (genUses (g.drums, "feel")); fillB.setEnabled (genUses (g.drums, "fill")); for (size_t i = 0; i < knobs.size(); ++i) { knobs[i]->set (g.*dials()[i].value); const bool use = genUses (g.drums, dials()[i].key); knobs[i]->setEnabled (use); knobs[i]->setAlpha (use ? 1.0f : 0.35f); } repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 10); const int gap = 5; auto row = [&] (int h) { auto a = r.removeFromTop (h); r.removeFromTop (gap); return a; }; auto a = row (30); drumsB.setBounds (a.removeFromLeft (180)); a.removeFromLeft (gap); styleB.setBounds (a.removeFromLeft (200)); a.removeFromLeft (gap); learnB.setBounds (a.removeFromLeft (150)); a.removeFromLeft (gap); crashB.setBounds (a.removeFromRight (70));
        a = row (28); const int w = (a.getWidth() - 2 * gap) / 3; for (auto* b : { &hatsB, &feelB, &fillB }) { b->setBounds (a.removeFromLeft (w)); a.removeFromLeft (gap); } r.removeFromTop (4);
        const int cols = getWidth() > 760 ? 3 : 2, kw = (r.getWidth() - (cols - 1) * 14) / cols, rows = ((int) knobs.size() + cols - 1) / cols; auto k = r.removeFromTop (rows * 26); for (size_t i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (k.getX() + (int) (i % (size_t) cols) * (kw + 14), k.getY() + (int) (i / (size_t) cols) * 26, kw, 23); r.removeFromTop (8);
        a = row (28); a.removeFromLeft (90); keyB.setBounds (a.removeFromLeft (90)); a.removeFromLeft (gap); scaleB.setBounds (a.removeFromLeft (190)); a.removeFromLeft (12); chordText = a; Btn* const what[] { nullptr, &bassB, &chordsB, &melodyB }; for (int i = 0; i < 4; ++i) { a = row (28); names[i] = a.removeFromLeft (90); if (what[i]) what[i]->setBounds (a.removeFromLeft (285)); else a.removeFromLeft (285); a.removeFromLeft (40); toB[(size_t) i].setBounds (a.removeFromLeft (std::min (230, a.getWidth()))); }
        r.removeFromTop (4); auto foot = r.removeFromBottom (34); r.removeFromBottom (6); note = r.removeFromBottom (36); lengthB.setBounds (foot.removeFromLeft (130)); foot.removeFromLeft (14); backB.setBounds (foot.removeFromLeft (34)); foot.removeFromLeft (4); rollB.setBounds (foot.removeFromLeft (80)); foot.removeFromLeft (gap); goB.setBounds (foot.removeFromLeft (180)); songB.setBounds (foot.removeFromRight (130)); picture = r;
    }
    void paint (juce::Graphics& c) override
    {
        c.fillAll (col::panel); c.setFont (sans (14, true)); c.setColour (col::text); const char* const n[] { "Drums", "Bass", "Chords", "Melody" }; for (int i = 0; i < 4; ++i) { c.drawText (n[i], names[i], juce::Justification::centredLeft); c.setColour (col::dim); c.setFont (sans (13)); c.drawText ("on", toB[(size_t) i].getBounds().translated (-32, 0).withWidth (28), juce::Justification::centredLeft); c.setFont (sans (14, true)); c.setColour (col::text); } c.setFont (sans (13)); c.setColour (col::dim); c.drawText ("Key", keyB.getBounds().withX (names[0].getX()).withWidth (80), juce::Justification::centredLeft); if (on (1) || on (2) || on (3)) c.drawFittedText ("Chords:  " + made.about, chordText, juce::Justification::centredLeft, 1, 0.7f);
        c.setColour (col::text.withAlpha (0.8f)); c.drawFittedText (said.isNotEmpty() ? said : written ? String ("The notes follow the knobs. Change something in the grid and they are yours") : on (0) ? String ("Dice ") + String ((juce::int64) g.dice) + ": the same dice and knobs give the same notes" : String(), note, juce::Justification::centredLeft, 2, 0.8f);
        // what it will play: a row for each drum, then the others by pitch
        auto b = picture; if (b.getHeight() < 40) return; c.setColour (col::bg); c.fillRect (b); const double all = std::min (beats(), 16.0); static const std::pair<const char*, std::vector<int>> rows[] { { "cymbals", { 49, 57, 52, 54, 55 } }, { "ride", { 51 } }, { "hats", { 42, 44, 46 } }, { "toms", { 48, 47, 43, 41 } }, { "snare", { 38, 37 } }, { "kick", { 36, 35 } } }; const int left = 62; auto drums = b.removeFromTop (on (1) || on (2) || on (3) ? b.getHeight() * 6 / 10 : b.getHeight()); const float h = (float) drums.getHeight() / 6, w = (float) (b.getWidth() - left - 6); auto x = [&] (double at) { return (float) (b.getX() + left) + (float) (at / all) * w; };
        for (int q = 0; q <= (int) all; ++q) { c.setColour (q % 4 == 0 ? col::beat.brighter (0.3f) : col::beat); c.fillRect (x (q), (float) picture.getY(), 1.0f, (float) picture.getHeight()); }
        for (int i = 0; i < 6; ++i) { const float y = (float) drums.getY() + (float) i * h; c.setColour (col::dim); c.setFont (sans (11)); c.drawText (rows[i].first, b.getX() + 4, (int) y, left - 6, (int) h, juce::Justification::centredLeft); if (targets[0] == off) continue; for (auto& e : made.drums.notes) if (e.at < all && std::find (rows[i].second.begin(), rows[i].second.end(), e.note) != rows[i].second.end()) { const float v = (float) e.vel / 127; c.setColour (col::inst.withAlpha (0.25f + 0.75f * v * v)); c.fillRect (x (e.at) + 1, y + h * (0.5f - 0.4f * v), std::max (2.0f, w / (float) all / 4 - 2), h * 0.8f * v); } }
        const juce::Colour cs[] { col::inst, col::audio, col::code, col::play }; for (int k = 1; k < 4; ++k) if (on (k)) for (auto& e : genPart (made, k).notes) if (e.at < all) { c.setColour (cs[k].withAlpha (0.8f)); const float y = (float) b.getBottom() - 3 - (float) (e.note - 26) / 72 * (float) (b.getHeight() - 6); c.fillRect (x (e.at) + 1, y, std::max (2.0f, (float) (e.len / all) * w - 1), 3.0f); }
    }
    enum { off = -1, next = -2 }; Processor& p; GenSettings g; GenResult made; std::vector<Groove> mine; String from, said, shape; int targets[4] { 0, next, next, next }, voices[4] { -1, -1, -1, -1 }, length = 0; bool written = false; std::map<int, const Pattern*> last; std::vector<juce::uint32> past; std::vector<std::unique_ptr<Knob>> knobs;
    Btn drumsB { "" }, styleB { "" }, hatsB { "" }, feelB { "" }, fillB { "" }, keyB { "" }, scaleB { "" }, bassB { "", col::audio }, chordsB { "" }, melodyB { "" }, lengthB { "" }, learnB { "More like mine..." }, rollB { "Roll" }, backB { "<" }, goB { "Generate", col::play }, songB { "Whole song..." }, crashB { "Crash" }; std::array<Btn, 4> toB { Btn { "" }, Btn { "" }, Btn { "" }, Btn { "" } }; Rectangle<int> names[4], chordText, note, picture;
};
juce::Component* makeGeneratorView (Processor& p) { return new GeneratorView (p); }
