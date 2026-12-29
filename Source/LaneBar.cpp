#include "Editor.h"
#include "Carry.h"
#include "ClipEdit.h"
using namespace tl; using juce::String; using juce::PopupMenu;

// ---------------------------------------------------------------- all of a track's notes or audio in this pattern, sent to another track or cleared
LaneBar::LaneBar (Processor& pr, PatternView& v) : p (pr), view (v)
{
    for (auto* b : { &genB, &rollB, &patB, &textB, &renderB, &notes, &noNotes, &gridEvery, &audio, &noAudio, &every, &noEvery }) addAndMakeVisible (b);
    notes.onClick = [this] { sendMenu (false); }; audio.onClick = [this] { sendMenu (true); }; noNotes.onClick = [this] { clear (false); }; noAudio.onClick = [this] { clear (true); };
    notes.setTooltip ("Puts all the notes of this track in this pattern on another track, with their settings and step commands"); audio.setTooltip ("Puts all the audio on this track's twinlane in this pattern on another track's twinlane");
    every.setTooltip ("Locks each twinlane together over the patterns. Take any clip, and all the audio of its channel comes along, in every pattern, or in the patterns you have chosen in the song row. Drag it to another channel and it keeps its time. Delete, Mute, volume and the other settings reach all of it too. Press again to work on single clips");
    every.onClick = [this]
    {
        const bool on = ! view.locked(); settings().setValue ("twinLock", on); view.key (juce::KeyPress (juce::KeyPress::escapeKey)); if (! on) { say ("Unlocked: clips move one at a time again"); return p.sendChangeMessage(); }
        if (! p.ui.master) view.chooseEverywhere (p.ui.track); say ("Locked " + (view.everyPatterns() > 0 ? "in the " + String (view.everyPatterns()) + " patterns you chose" : String ("in all patterns")) + ". Drag any clip to another channel, and the rest of its twinlane goes with it"); p.sendChangeMessage();
    };
    textB.setTooltip ("The pattern as text, in a window: type drums, notes, chords and rules, and they are on the grid"); textB.onClick = [this] { openWindow (p, textWindow); };
    rollB.setTooltip ("The notes of this channel with pitch up and time across: draw them, drag them, make them longer. The same notes as in the grid"); rollB.onClick = [this] { openWindow (p, rollWindow); };
    genB.setTooltip ("Algorithms write the notes: drums for DrumGizmo or a drum rack, and a bass, chords and a melody to go with them, on this channel and others"); genB.onClick = [this] { openWindow (p, generateWindow); };
    patB.setTooltip ("Code that plays the instruments: Pbinds, Pure Data, Csound or ChucK, with a Bang button and a BPM of its own. Record writes what it plays into the grid or the twinlane  (Tab+P)"); patB.onClick = [this] { openWindow (p, patternWindow); };
    renderB.setTooltip ("Turns this pattern into sound: this channel or all of them, effects included, as a new instrument, on a drum pad, or in the twinlane of a new channel. It is exactly as long as the pattern, so it loops"); renderB.onClick = [this] { carry::renderMenu (p, renderB); };
    noEvery.setTooltip ("Takes all the audio off this track's twinlane in every pattern of the song. Undo brings it back");
    noEvery.onClick = [this] { if (p.ui.master) return; const int t = p.ui.track; int k = 0; const auto ids = clipsEverywhere (p.song(), t, &k); p.edit ([&] (Song& s) { takeEverywhere (s, ids, t); }); say (p.song().tracks[(size_t) t].name + ": twinlane cleared in " + String (k) + (k == 1 ? " pattern" : " patterns") + ". Undo brings it back"); };
    gridEvery.setTooltip ("Takes all the notes and step commands of this track out of every pattern of the song. Its audio stays. Undo brings them back");
    gridEvery.onClick = [this] { if (p.ui.master) return; const int t = p.ui.track; int k = 0; p.edit ([&] (Song& s) { k = clearNotesEverywhere (s, t); }); say (p.song().tracks[(size_t) t].name + ": grid cleared in " + String (k) + (k == 1 ? " pattern" : " patterns") + ". Undo brings it back"); };
    noNotes.setTooltip ("Takes all the notes and step commands of this track out of this pattern. Its code clips, automation and audio stay. Undo brings them back"); noAudio.setTooltip ("Takes all the audio off this track's twinlane in this pattern. Undo brings it back");
}
void LaneBar::say (const String& s) { p.earSays = s; p.earSaid = juce::Time::getMillisecondCounter(); }
void LaneBar::refresh()
{
    const Place at { p.patternIndex(), p.ui.track }; const bool any = ! p.ui.master; bool commands = false; if (any) for (auto& f : p.pattern().tracks[(size_t) p.ui.track].fx) commands |= f.any(); bool cells = false; if (any) for (auto& c : p.pattern().tracks[(size_t) p.ui.track].cells) if (! c.empty()) { cells = true; break; }
    notes.setEnabled (cells || commands); noNotes.setEnabled (cells || commands); gridEvery.setEnabled (any && gridAnywhere (p.song(), p.ui.track)); const bool clips = any && clipsOn (p.song(), at) > 0; audio.setEnabled (clips); noAudio.setEnabled (clips); { const bool some = any && ! clipsEverywhere (p.song(), p.ui.track).empty(); noEvery.setEnabled (some); } every.setToggleState (view.locked(), juce::dontSendNotification); repaint();
}
void LaneBar::resized()
{
    auto r = getLocalBounds().reduced (8, 3); name = r.removeFromLeft (juce::jlimit (0, 120, r.getWidth() - 1112)); const int w = std::min (140, (r.getWidth() - 78 - 52 - 56 - 74 - 84 - 84) / 7);
    for (auto* b : { &genB, &rollB, &patB, &textB, &renderB, &notes, &noNotes, &gridEvery, &audio, &noAudio, &every, &noEvery }) { b->setBounds (r.removeFromLeft (b == &genB || b == &rollB ? 80 : b == &patB ? 74 : b == &textB ? 52 : b == &renderB ? 70 : w)); r.removeFromLeft (b == &gridEvery || b == &noAudio ? 14 : 4); }
}
void LaneBar::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setColour (juce::Colours::black); g.fillRect (0, 0, getWidth(), 1); if (name.getWidth() < 40) return;
    g.setFont (sans (13, true)); g.setColour (p.ui.master ? col::dim : col::text); g.drawFittedText (p.ui.master ? String ("Master") : String (p.song().posOf (p.ui.track) + 1) + "  " + p.song().tracks[(size_t) p.ui.track].name, name.withTrimmedRight (8), juce::Justification::centredLeft, 1, 0.8f);
}
void LaneBar::sendMenu (bool sound)
{
    if (p.ui.master) return; const auto& s = p.song(); const int here = p.patternIndex(), from = p.ui.track; juce::Component::SafePointer<LaneBar> me (this); const bool add = settings().getBoolValue ("sendAdds", false), keep = settings().getBoolValue ("sendKeeps", true);
    auto list = [&] (PopupMenu& m, int pattern) { for (int t : s.layout) { if (pattern == here && t == from) continue; const int n = sound ? clipsOn (s, { pattern, t }) : notesOn (s, { pattern, t }); const String what = n == 0 ? String() : "    (" + String (n) + (sound ? " clip" : " note") + (n == 1 ? ")" : "s)"); m.addItem (String (s.posOf (t) + 1) + "  " + s.tracks[(size_t) t].name + what, [me, sound, pattern, t] { if (me) me->send (sound, pattern, t); }); } };
    PopupMenu m; m.addSectionHeader (String (sound ? "Send the audio of " : "Send the notes of ") + s.tracks[(size_t) from].name + " to"); list (m, here);
    if (s.patterns.size() > 1) { PopupMenu all; for (int k = 0; k < std::min (100, (int) s.patterns.size()); ++k) if (k != here) { PopupMenu one; list (one, k); all.addSubMenu ("Pattern " + String (k + 1), one); } m.addSubMenu ("In another pattern", all); }
    m.addSeparator(); auto flip = [me, sound] (const char* key, bool to) { return [me, sound, key, to] { settings().setValue (key, to); if (me) me->sendMenu (sound); }; };
    m.addItem ("Replace what is there", true, ! add, flip ("sendAdds", false)); m.addItem (sound ? "Lay it over what is there" : "Add to what is there", true, add, flip ("sendAdds", true)); m.addSeparator(); m.addItem (sound ? "Keep it here too" : "Keep them here too", true, keep, flip ("sendKeeps", ! keep));
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (sound ? audio : notes));
}
void LaneBar::send (bool sound, int pattern, int track)
{
    const Place from { p.patternIndex(), p.ui.track }, to { pattern, track }; const bool add = settings().getBoolValue ("sendAdds", false), keep = settings().getBoolValue ("sendKeeps", true); const int had = sound ? clipsOn (p.song(), from) : notesOn (p.song(), from); int n = 0;
    p.edit ([&] (Song& s) { n = sound ? sendClips (s, from, to, add, keep) : sendNotes (s, from, to, add, keep); });
    String s = String (n) + (sound ? " clip" : " note") + (n == 1 ? "" : "s") + (keep || n < had ? " copied to " : " moved to ") + p.song().tracks[(size_t) track].name + (pattern != from.pattern ? " in pattern " + String (pattern + 1) : String()); if (n < had) s += ". " + String (had - n) + " did not fit: that pattern is shorter, or its columns are full" + (keep ? "" : ", so all of it stays here too"); say (s);
}
void LaneBar::clear (bool sound)
{
    if (p.ui.master) return; const Place at { p.patternIndex(), p.ui.track }; p.edit ([&] (Song& s) { if (sound) clearClips (s, at); else clearNotes (s, at); }); say (p.song().tracks[(size_t) at.track].name + (sound ? ": twinlane cleared" : ": grid cleared") + ". Undo brings it back");
}
