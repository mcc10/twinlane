#include "Carry.h"
#include "Resample.h"
#include "Kits.h"
#include "ClipEdit.h"
using namespace tl; using juce::String; using juce::PopupMenu;

namespace carry
{
static const char* const kInst = "twinlane-instrument:"; static const char* const kPad = "twinlane-pad:";
String instrument (int slot) { return kInst + String (slot); }
String pad (int slot, int k) { return kPad + String (slot) + ":" + String (k); }
bool isOurs (const juce::var& v) { const auto s = v.toString(); return s.startsWith (kInst) || s.startsWith (kPad); }
static void say (Processor& p, const String& s) { p.earSays = s; p.earSaid = juce::Time::getMillisecondCounter(); }
static InstPtr at (const Processor& p, int slot) { const auto& v = p.song().instruments; return slot >= 0 && slot < (int) v.size() ? v[(size_t) slot] : InstPtr(); }
static String two (int n) { return String (n).paddedLeft ('0', 2); }

void start (juce::Component& from, const String& what, const String& name)
{
    auto* d = juce::DragAndDropContainer::findParentDragContainerFor (&from); if (d == nullptr || d->isDragAndDropActive()) return;
    juce::Image im (juce::Image::ARGB, 180, 22, true); { juce::Graphics g (im); g.setColour (col::inst); g.fillRoundedRectangle (0, 0, 180, 22, 4); g.setColour (col::bg); g.setFont (sans (13)); g.drawText (name, 8, 0, 166, 22, juce::Justification::centredLeft); }
    d->startDragging (what, &from, juce::ScaledImage (im));
}

static void setPad (Processor& p, int rackSlot, int k, const Pad& x) { p.editInstrument (rackSlot, [&] (Instrument& i) { if (! i.rack) return; auto r = std::make_shared<Rack> (*i.rack); auto& q = r->pads[(size_t) k]; const int choke = q.choke, out = q.out; q = x; if (q.choke == 0) q.choke = choke; if (q.out < 0) q.out = out; i.rack = r; }); }
static void instToPad (Processor& p, int slot, int rackSlot, int k, bool layer)
{
    const auto i = at (p, slot), r = at (p, rackSlot); if (! i || ! r || ! r->rack) return; auto x = padFrom (*i, slot);
    if (layer) p.editInstrument (rackSlot, [&] (Instrument& q) { auto n = std::make_shared<Rack> (*q.rack); auto& y = n->pads[(size_t) k]; if (y.more.size() < 3) y.more.push_back ({ x.sample, x.name, x.level, x.pitch }); q.rack = n; }); else setPad (p, rackSlot, k, x);
    p.selectInstrument (rackSlot); p.ui.pad = k; say (p, i->name + (layer ? " is a layer on pad " : " is on pad ") + padName (k) + (i->slices.empty() ? String() : String (", as one whole sound: its slices stay with the instrument")));
}
void toPad (Processor& p, const juce::var& v, int rackSlot, int k)
{
    const auto s = v.toString(); const auto r = at (p, rackSlot); if (! r || ! r->rack || k < 0 || k >= kPads) return; const auto& there = r->rack->pads[(size_t) k]; auto* q = &p;
    if (s.startsWith (kPad))
    {
        const auto n = juce::StringArray::fromTokens (s.fromFirstOccurrenceOf (":", false, false), ":", ""); if (n.size() < 2) return; const int from = n[0].getIntValue(), j = n[1].getIntValue(); const auto f = at (p, from); if (! f || ! f->rack || j < 0 || j >= kPads || (from == rackSlot && j == k)) return; const Pad x = f->rack->pads[(size_t) j];
        if (from != rackSlot || ! there.sounds()) return setPad (p, rackSlot, k, x);
        PopupMenu m; m.addItem ("Swap " + padName (j) + " and " + padName (k), [q, rackSlot, j, k] { q->editInstrument (rackSlot, [&] (Instrument& i) { if (! i.rack) return; auto w = std::make_shared<Rack> (*i.rack); std::swap (w->pads[(size_t) j], w->pads[(size_t) k]); i.rack = w; }); }); m.addItem ("Copy " + padName (j) + " over " + padName (k), [q, rackSlot, k, x] { setPad (*q, rackSlot, k, x); }); m.showMenuAsync (PopupMenu::Options()); return;
    }
    const int slot = s.fromFirstOccurrenceOf (":", false, false).getIntValue(); const auto i = at (p, slot); if (! i) return; if (! padCanHold (*i)) return tell ("That can't go on a pad", i->name + " is a " + (i->rack ? "drum rack" : i->synth ? "modular synth" : "multisample") + ". Pads hold samples, library synths and plug-ins. You can render a pattern of it and put that on a pad.");
    if (! there.sounds()) return instToPad (p, slot, rackSlot, k, false);
    PopupMenu m; m.addItem ("Replace " + (there.name.isNotEmpty() ? there.name : padName (k)), [q, slot, rackSlot, k] { instToPad (*q, slot, rackSlot, k, false); }); m.addItem ("Add as a layer", there.sampleOn() && there.more.size() < 3 && padFrom (*i, slot).sample != nullptr, false, [q, slot, rackSlot, k] { instToPad (*q, slot, rackSlot, k, true); }); m.showMenuAsync (PopupMenu::Options());
}
int slotOf (const juce::var& v) { const auto s = v.toString(); return isOurs (v) && ! s.startsWith (kPad) ? s.fromFirstOccurrenceOf (":", false, false).getIntValue() : -1; }
void toSlot (Processor& p, const juce::var& v, int slot)
{
    const auto s = v.toString(); auto* q = &p; InstPtr made; int from = -1; const auto there = at (p, slot);
    if (s.startsWith (kPad))
    {
        const auto n = juce::StringArray::fromTokens (s.fromFirstOccurrenceOf (":", false, false), ":", ""); if (n.size() < 2) return; const auto f = at (p, n[0].getIntValue()); const int j = n[1].getIntValue(); if (! f || ! f->rack || j < 0 || j >= kPads) return; const auto& x = f->rack->pads[(size_t) j];
        made = instrumentFrom (x); if (! made) return tell ("Nothing to take", x.via >= 0 ? "That pad plays instrument " + two (x.via) + ", which is already in the list." : x.synthOn() ? String ("That pad plays its own code, which belongs to the pad.") : String ("That pad is empty.")); if (slot == n[0].getIntValue()) slot = -1;
    }
    else
    {
        from = s.fromFirstOccurrenceOf (":", false, false).getIntValue(); const auto i = at (p, from); if (! i || from == slot || slot < 0) return;
        if (there && there->rack && ! i->rack) { int k = 0; while (k < kPads && there->rack->pads[(size_t) k].sounds()) ++k; if (k == kPads) return tell ("That rack is full", "Clear a pad first."); return toPad (p, v, slot, k); } made = std::make_shared<Instrument> (*i);
    }
    const auto name = made->name; auto fresh = [q, made, name] { const int n = q->addInstrument (made); if (n < 0) tell ("No empty slot", "Remove an instrument first."); else say (*q, name + " is instrument " + two (n)); };
    if (slot < 0) return fresh(); if (! there) { p.replaceInstrument (slot, made); return; }
    PopupMenu m; m.addItem ("Replace " + there->name, [q, slot, made] { q->replaceInstrument (slot, made); }); m.addItem ("Put it in an empty slot", [fresh] { fresh(); }); m.showMenuAsync (PopupMenu::Options());
}
PopupMenu padMenu (Processor& p, int slot)
{
    PopupMenu m; auto* q = &p; const auto& all = p.song().instruments;
    for (int r = 0; r < (int) all.size(); ++r) if (all[(size_t) r] && all[(size_t) r]->rack && r != slot)
    {
        PopupMenu rack; for (int b = 0; b < kPads / 16; ++b) { PopupMenu bank; for (int k = b * 16; k < b * 16 + 16; ++k) { const auto& x = all[(size_t) r]->rack->pads[(size_t) k]; bank.addItem (padName (k) + "  " + (x.sounds() ? x.name : String ("empty")), [q, slot, r, k] { toPad (*q, instrument (slot), r, k); }); } rack.addSubMenu ("Bank " + String::charToString ((juce::juce_wchar) ('A' + b)), bank); }
        m.addSubMenu (two (r) + "  " + all[(size_t) r]->name, rack);
    }
    return m;
}

// ---------------------------------------------------------------- a pattern as a sample
enum Goes { toInstrument, toRackPad, toChannel };
static void render (Processor& p, int track, Goes goes, int rackSlot, int k)
{
    static bool busy = false; if (busy) return say (p, "Still rendering the last one"); busy = true; const int pi = p.patternIndex(); const auto id = p.song().patterns[(size_t) pi]; auto s = std::make_shared<Song> (p.songToSave()); const double rate = p.rate(); const String name = (track >= 0 ? s->tracks[(size_t) track].name : String ("Everything")) + ", pattern " + String (pi + 1);
    bool code = track < 0 && s->master.code.running(); for (int t : s->layout) if (track < 0 || t == track) code |= s->tracks[(size_t) t].code.running() || s->tracks[(size_t) t].code.steps (s->patterns[(size_t) pi]->tracks[(size_t) t]);
    say (p, "Rendering " + name + "..."); juce::WeakReference<Processor> me (&p);
    juce::Thread::launch ([=]
    {
        float level = 1; auto d = renderPattern (*s, pi, track, rate, name, &level);
        juce::MessageManager::callAsync ([=]
        {
            busy = false; auto* q = me.get(); if (! q) return; if (! d) return say (*q, "That pattern is too long to render: 10 minutes at most"); String done; const String no = code ? ".  Live code is not in it" : "";
            if (d->audio.getMagnitude (0, d->length()) < 1.0e-5f) return say (*q, name + " is silent, so nothing was made" + no);
            if (goes == toInstrument) { const int n = q->addInstrument (patternInstrument (d, level)); if (n < 0) return tell ("No empty slot", "Remove an instrument first."); done = name + " is instrument " + two (n) + ". C-4 plays it as it was"; }
            else if (goes == toRackPad) { const auto r = at (*q, rackSlot); if (! r || ! r->rack) return; auto x = padFrom (*patternInstrument (d, level), 0); setPad (*q, rackSlot, k, x); q->selectInstrument (rackSlot); q->ui.pad = k; done = name + " is on pad " + padName (k) + " of " + r->name; }
            else
            {
                if ((int) q->song().layout.size() >= kTracks) return tell ("No room for another channel", "Delete one first."); int home = pi; const auto& ps = q->song().patterns; if (home >= (int) ps.size()) return; int t = -1;
                q->edit ([&] (Song& w)
                {
                    const auto was = w.layout; t = w.addTrack (track >= 0 ? w.posOf (track) + 1 : (int) w.layout.size()); if (t < 0) return; w.tracks[(size_t) t].name = track >= 0 ? w.tracks[(size_t) track].name + " rendered" : String ("Rendered"); w.tracks[(size_t) t].triggers = false; w.tracks[(size_t) t].audio = true; w.tidyGroups();
                    auto x = std::make_shared<Pattern> (*w.patterns[(size_t) home]); for (int o : was) if (track < 0 || o == track) { x->tracks[(size_t) o].noNotes = true; x->tracks[(size_t) o].noTwin = true; } x->tracks[(size_t) t].overlay (patternClip (w, d, t, level)); w.patterns[(size_t) home] = x;
                });
                if (t < 0) return; q->selectTrack (t); done = name + " is on a new channel. What it was made from is muted in this pattern";
            }
            say (*q, done + no); q->sendChangeMessage();
        });
    });
}
void renderMenu (Processor& p, juce::Component& from)
{
    auto* q = &p; const auto& s = p.song(); PopupMenu m;
    auto places = [&] (int track)
    {
        m.addItem ("As a new instrument", [q, track] { render (*q, track, toInstrument, 0, 0); });
        PopupMenu racks; for (int r = 0; r < (int) s.instruments.size(); ++r) if (s.instruments[(size_t) r] && s.instruments[(size_t) r]->rack) { int k = 0; const auto& ps = s.instruments[(size_t) r]->rack->pads; while (k < kPads && ps[(size_t) k].sounds()) ++k; if (k < kPads) racks.addItem (two (r) + "  " + s.instruments[(size_t) r]->name + ", pad " + padName (k), [q, track, r, k] { render (*q, track, toRackPad, r, k); }); }
        m.addSubMenu ("On an empty drum pad", racks, racks.getNumItems() > 0); m.addItem ("Into the twinlane of a new channel", [q, track] { render (*q, track, toChannel, 0, 0); });
    };
    if (! p.ui.master) { m.addSectionHeader ("Render " + s.tracks[(size_t) p.ui.track].name + " in this pattern"); places (p.ui.track); }
    m.addSectionHeader ("Render the whole pattern"); places (-1); m.showMenuAsync (PopupMenu::Options().withTargetComponent (from));
}
}
