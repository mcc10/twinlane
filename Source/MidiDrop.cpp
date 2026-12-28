#include "Editor.h"
#include "MidiIn.h"
#include "Kits.h"
using namespace tl; using juce::String; using juce::PopupMenu;

// MIDI files dropped on a channel. One part goes right in; with several you are asked how to share them out.
bool isMidiFile (const String& path) { return path.endsWithIgnoreCase (".mid") || path.endsWithIgnoreCase (".midi"); }

String midiSays (const juce::File& f) { juce::FileInputStream in (f); MidiSong m; if (! in.openedOk() || ! readMidi (in, m)) return "No notes in " + f.getFileName(); const int n = (int) m.parts.size(); return "MIDI  " + (m.bpm > 0 ? String (m.bpm, 1) + " bpm  " : String()) + String (n) + (n == 1 ? " part" : " parts") + ". Drag it onto a channel"; }
static bool playsNothing (const Song& s, int t) { for (auto& q : s.patterns) { const auto& x = q->tracks[(size_t) t]; if (! x.clips.empty() || ! x.code.empty()) return false; for (auto& c : x.cells) if (! c.empty()) return false; } return true; }
static int usedOn (const Song& s, int t) { std::map<int, int> n; for (auto& q : s.patterns) for (auto& c : q->tracks[(size_t) t].cells) if (c.note >= 0 && c.inst >= 0 && c.inst < (int) s.instruments.size() && s.instruments[(size_t) c.inst]) ++n[c.inst]; int best = -1, most = 0; for (auto& [i, k] : n) if (k > most) { most = k; best = i; } return best; }
static int put (Song& s, InstPtr i) { int k = 0; while (k < (int) s.instruments.size() && s.instruments[(size_t) k]) ++k; if (k >= kMaxInst) return -1; if (k >= (int) s.instruments.size()) s.instruments.resize ((size_t) k + 1); s.instruments[(size_t) k] = i; return k; }
static int voiceFor (Song& s, const MidiPart& part, int t, int selected, bool own)
{
    const int used = usedOn (s, t); if (part.drums) { if (used >= 0 && (s.instruments[(size_t) used]->rack || s.instruments[(size_t) used]->plugin)) return used; const int d = drumsIn (s, selected); return d >= 0 ? d : put (s, makeRack (true)); }
    if (used >= 0) return used; if (! own && selected >= 0 && selected < (int) s.instruments.size() && s.instruments[(size_t) selected] && ! s.instruments[(size_t) selected]->rack) return selected;
    const int g = part.program; const auto n = part.name.toLowerCase(); return put (s, (g >= 0 && g < 8) || n.contains ("piano") ? makePiano() : makeSynth ((g >= 32 && g < 40) || n.contains ("bass") ? 1 : g >= 88 && g < 96 ? 3 : 0));
}

static void take (Processor& p, const MidiSong& file, const std::vector<MidiPart>& parts, int track)
{
    const int pattern = p.patternIndex(), selected = p.engine.currentInst; MidiPlaced all; std::vector<int> fresh; int noRoom = 0, first = -1; double was = p.song().bpm; String voice; bool clock = false; const bool daw = p.wrapperType != juce::AudioProcessor::wrapperType_Standalone;
    { const auto& t = p.song().tracks[(size_t) track]; clock = t.num != t.den || t.ownBpm || ! t.sync; }
    p.edit ([&] (Song& s)
    {
        if (file.bpm > 0) s.bpm = file.bpm; int at = track;
        for (size_t i = 0; i < parts.size(); ++i)
        {
            if (i > 0) { const int k = s.posOf (at) + 1; if (k < (int) s.layout.size() && playsNothing (s, s.layout[(size_t) k])) at = s.layout[(size_t) k]; else { const int made = s.addTrack (k); if (made < 0) { noRoom += (int) (parts.size() - i); break; } at = made; fresh.push_back (at); } if (parts[i].name.isNotEmpty()) s.tracks[(size_t) at].name = parts[i].name.substring (0, 24); }
            const int inst = voiceFor (s, parts[i], at, selected, i > 0); if (inst < 0) { ++noRoom; continue; } if (first < 0) { first = inst; voice = s.instruments[(size_t) inst]->name; }
            const auto r = placeMidi (s, parts[i], at, pattern, inst); all.notes += r.notes; all.lost += r.lost; all.added += r.added; if (r.patterns.size() > all.patterns.size()) { all.patterns = r.patterns; all.block = r.block; }
        }
        s.tidyGroups();
    });
    for (int t : fresh) { p.engine.armed[(size_t) t] = false; p.engine.monitor[(size_t) t] = false; p.ui.curve[(size_t) t] = -1; }
    if (all.patterns.size() > 1 && ! p.engine.playing) { p.engine.songMode = true; p.engine.seqPos = all.block; } p.ui.line = 0; p.selectTrack (track); if (first >= 0) p.selectInstrument (first);
    String m = String (all.notes) + " notes" + (parts.size() > 1 ? " on " + String ((int) parts.size() - noRoom) + " channels" : "") + (all.patterns.size() > 1 ? ", " + String ((int) all.patterns.size()) + " patterns" : "") + ", played by " + voice + ". ";
    m << (file.bpm <= 0 ? "The file has no tempo, so the song keeps " + String (was, 1) + " bpm" : daw ? "The file is at " + String (file.bpm, 1) + " bpm: set your DAW to that" : "Song set to " + String (file.bpm, 1) + " bpm") << (file.changes ? ", its first tempo (it changes later)" : ""); if (clock) m << ". This channel is on the song's own clock now"; if (all.lost > 0) m << ". " << all.lost << " did not fit"; if (noRoom > 0) m << ". No room for " << noRoom << " parts";
    p.earSays = m; p.earSaid = juce::Time::getMillisecondCounter(); p.sendChangeMessage();
}

void dropMidi (Processor& p, const juce::StringArray& paths, int track)
{
    MidiSong all; juce::StringArray bad; for (auto& f : paths) if (isMidiFile (f)) { juce::FileInputStream in { juce::File (f) }; MidiSong one; if (! in.openedOk() || ! readMidi (in, one)) { bad.add (juce::File (f).getFileName()); continue; } if (all.bpm <= 0) all.bpm = one.bpm; all.changes |= one.changes; for (auto& x : one.parts) { if (one.parts.size() == 1 && paths.size() > 1) x.name = juce::File (f).getFileNameWithoutExtension(); all.parts.push_back (std::move (x)); } }
    if (all.parts.empty()) return tell ("No notes in there", bad.isEmpty() ? String ("That MIDI file holds no notes.") : bad.joinIntoString (", ") + " could not be read as MIDI."); if (all.parts.size() == 1) return take (p, all, all.parts, track);
    PopupMenu m; const auto file = std::make_shared<MidiSong> (std::move (all)); const int n = (int) file->parts.size(); m.addSectionHeader (String (n) + " parts in this MIDI" + (file->bpm > 0 ? ", " + String (file->bpm, 1) + " bpm" : String()));
    m.addItem ("A channel for each part", [&p, file, track] { take (p, *file, file->parts, track); }); m.addItem ("All of it on this channel", [&p, file, track] { take (p, *file, { together (file->parts) }, track); }); m.addSectionHeader ("Only one part, on this channel");
    for (int i = 0; i < std::min (40, n); ++i) { const auto& x = file->parts[(size_t) i]; m.addItem (x.name + "   " + String ((int) x.notes.size()) + " notes" + (x.drums ? "   drums" : ""), [&p, file, track, i] { take (p, *file, { file->parts[(size_t) i] }, track); }); } m.showMenuAsync (PopupMenu::Options());
}
