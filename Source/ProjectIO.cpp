#include <sndfile.h>
#include "ProjectIO.h"
#include "SampleEdit.h"
#include "UserSynths.h"
#include "Engine.h"
#include "Kits.h"
#include "Font.h"
#include "SynthLibrary.h"
#include <juce_data_structures/juce_data_structures.h>
#include <juce_dsp/juce_dsp.h>
#include <map>

namespace tl
{
using juce::ValueTree; using juce::Identifier; using juce::String;

struct StepField { const char* key; float Step::* m; float def; };
static const StepField stepFields[] = { { "pr", &Step::prob, 1 }, { "ln", &Step::len, 0 }, { "cu", &Step::cut, 1 }, { "de", &Step::dec, 1 }, { "pa", &Step::pan, 0 }, { "be", &Step::bend, 0 }, { "sp", &Step::speed, 0 } };

static void saveCode (ValueTree& v, const CodeCells& c)
{
    if (! c.any() && c.to < 0 && c.order == CodeCells().order) return; ValueTree k ("CODE"); if (c.to >= 0) k.setProperty ("to", c.to, nullptr); int bits = 0; for (int i = 0; i < kFxBlocks; ++i) bits |= c.fx[(size_t) i] << i; String order; for (int r : c.blocks()) order << r << " "; k.setProperty ("playing", c.playing, nullptr).setProperty ("effects", bits, nullptr).setProperty ("order", order.trim(), nullptr);
    for (int i = 0; i < kCodeRows; ++i) if (c.text[(size_t) i].isNotEmpty()) { k.setProperty (Identifier ("b" + String (i)), c.text[(size_t) i], nullptr); if (c.lang[(size_t) i].isNotEmpty()) k.setProperty (Identifier ("lang" + String (i)), c.lang[(size_t) i], nullptr); if (c.names[(size_t) i].isNotEmpty()) k.setProperty (Identifier ("name" + String (i)), c.names[(size_t) i], nullptr); }
    v.appendChild (k, nullptr);
}
static void loadCode (const ValueTree& v, CodeCells& c)
{
    const auto k = v.getChildWithName ("CODE"); if (! k.isValid()) return;
    c.playing = juce::jlimit (-1, kClips - 1, (int) k["playing"]);
    if (! k.hasProperty ("order")) // from before 0.16: four clips, then one effect
    {
        c.order.clear(); for (int i = 0; i < 4; ++i) { c.text[(size_t) i] = k[Identifier ("c" + String (i))].toString(); if (c.text[(size_t) i].isNotEmpty()) c.order.push_back (i); } if (c.order.empty()) c.order.push_back (0); c.text[(size_t) kFxRow] = k["c4"].toString(); c.order.push_back (kFxRow); c.fx[0] = k["fx"]; c.to = k.hasProperty ("to") ? juce::jlimit (-1, kMaster, (int) k["to"]) : -1; return;
    }
    const int bits = k["effects"]; for (int i = 0; i < kFxBlocks; ++i) c.fx[(size_t) i] = (bits >> i) & 1; c.order.clear(); for (auto& w : juce::StringArray::fromTokens (k["order"].toString(), " ", {})) if (const int r = w.getIntValue(); w.isNotEmpty() && r >= 0 && r < kCodeRows && std::find (c.order.begin(), c.order.end(), r) == c.order.end()) c.order.push_back (r); if (c.order.empty()) c.order = CodeCells().order;
    c.to = k.hasProperty ("to") ? juce::jlimit (-1, kMaster, (int) k["to"]) : -1; for (int i = 0; i < kCodeRows; ++i) { c.text[(size_t) i] = k[Identifier ("b" + String (i))].toString(); c.lang[(size_t) i] = k[Identifier ("lang" + String (i))].toString(); c.names[(size_t) i] = k[Identifier ("name" + String (i))].toString(); }
}

// A library synth is kept by its name and its settings' names, so that the library can grow.
static void savePlug (ValueTree& v, const PluginRef& r) { String k; for (auto& x : r.knobs) k << x.id << "\t" << x.name << "\n"; v.setProperty ("plug", r.name, nullptr).setProperty ("plugMaker", r.maker, nullptr).setProperty ("plugInfo", r.xml, nullptr).setProperty ("plugState", r.state, nullptr).setProperty ("plugKnobs", k, nullptr); }
static std::shared_ptr<const PluginRef> loadPlug (const ValueTree& v)
{
    if (! v.hasProperty ("plug")) return nullptr; auto r = std::make_shared<PluginRef>(); r->name = v["plug"].toString(); r->maker = v["plugMaker"].toString(); r->xml = v["plugInfo"].toString(); r->state = v["plugState"].toString();
    for (auto& l : juce::StringArray::fromLines (v["plugKnobs"].toString())) if (l.containsChar ('\t') && r->knobs.size() < kPlugKnobs) r->knobs.push_back ({ l.upToFirstOccurrenceOf ("\t", false, false), l.fromFirstOccurrenceOf ("\t", false, false) }); return r;
}
static Identifier libKey (const LibParam& p) { return Identifier ("lib_" + p.name.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")); }
static void saveLib (ValueTree& v, const LibPatch& l) { v.setProperty ("lib", l.name, nullptr); if (const auto& x = synthLibrary()[(size_t) l.index]; x.user) v.setProperty ("libDef", x.original.toBase64Encoding(), nullptr).setProperty ("libFrom", x.source, nullptr); const auto& ps = synthLibrary()[(size_t) l.index].params; for (size_t k = 0; k < ps.size() && k < l.v.size(); ++k) v.setProperty (libKey (ps[k]), l.v[k], nullptr); }
static std::shared_ptr<const LibPatch> loadLib (const ValueTree& v)
{
    int k = v.hasProperty ("lib") ? librarySynth (v["lib"].toString()) : -1; if (v.hasProperty ("libDef")) { juce::MemoryBlock m; if (m.fromBase64Encoding (v["libDef"].toString())) k = addUserSynth (v["lib"].toString(), m, v["libFrom"].toString()); } /* your own synths travel with the song */ if (k < 0) return nullptr; auto q = std::make_shared<LibPatch> (*makeLibrary (k)->lib); const auto& ps = synthLibrary()[(size_t) k].params;
    for (size_t n = 0; n < q->v.size(); ++n) q->v[n] = juce::jlimit (0.0f, 1.0f, (float) v.getProperty (libKey (ps[n]), q->v[n])); return q;
}

void saveSong (const Song& s, juce::OutputStream& out)
{
    ValueTree root ("TWINLANE");
    if (s.stage) root.setProperty ("stage", true, nullptr); root.setProperty ("version", 8, nullptr).setProperty ("bpm", s.bpm, nullptr).setProperty ("lpb", s.lpb, nullptr); { const auto& x = s.sheet; root.appendChild (ValueTree ("SHEET").setProperty ("title", x.title, nullptr).setProperty ("composer", x.composer, nullptr).setProperty ("beats", x.beats, nullptr).setProperty ("unit", x.unit, nullptr).setProperty ("key", x.key, nullptr).setProperty ("minor", x.minor, nullptr).setProperty ("swing", x.swing, nullptr), nullptr); }
    juce::StringArray ord; for (int o : s.order) ord.add (String (o));
    root.setProperty ("order", ord.joinIntoString (","), nullptr); if (s.anyLoop()) { juce::StringArray l; for (int i = 0; i < (int) s.order.size(); ++i) if (s.looped (i)) l.add (juce::String (i)); root.setProperty ("loops", l.joinIntoString (","), nullptr); }
    juce::StringArray lay; for (int t : s.layout) lay.add (String (t)); root.setProperty ("layout", lay.joinIntoString (","), nullptr);
    for (int g = 0; g < kGroups; ++g) if (const auto& x = s.groups[(size_t) g]; x.used) root.appendChild (ValueTree ("GROUP").setProperty ("i", g, nullptr).setProperty ("name", x.name, nullptr).setProperty ("colour", x.colour, nullptr)
        .setProperty ("level", x.level, nullptr).setProperty ("mute", x.mute, nullptr).setProperty ("solo", x.solo, nullptr).setProperty ("folded", x.folded, nullptr), nullptr);

    for (auto& b : s.boards) root.appendChild (ValueTree ("BOARD").setProperty ("name", b.name, nullptr).setProperty ("t", b.track, nullptr).setProperty ("i", b.inst, nullptr).setProperty ("hand", b.byHand, nullptr), nullptr);
    for (auto& l : s.lfos)
    {
        ValueTree v ("LFO"); v.setProperty ("name", l.name, nullptr).setProperty ("on", l.on, nullptr).setProperty ("shape", lfoShapeText (l.shape), nullptr).setProperty ("shapeName", l.shape.name, nullptr).setProperty ("len", l.length, nullptr).setProperty ("hz", l.hz, nullptr).setProperty ("speed", l.speed, nullptr).setProperty ("amount", l.amount, nullptr).setProperty ("free", l.free, nullptr)
            .setProperty ("clock", l.clock, nullptr).setProperty ("restart", l.restart, nullptr).setProperty ("once", l.once, nullptr).setProperty ("smooth", l.smooth, nullptr).setProperty ("phase", l.phase, nullptr);
        for (auto& x : l.to) v.appendChild (ValueTree ("To").setProperty ("t", x.track, nullptr).setProperty ("p", x.key, nullptr).setProperty ("a", x.from, nullptr).setProperty ("b", x.to, nullptr).setProperty ("on", x.on, nullptr), nullptr); root.appendChild (v, nullptr);
    }
    for (auto& k : s.launches) root.appendChild (ValueTree ("LAUNCH").setProperty ("key", k.key, nullptr).setProperty ("does", k.does, nullptr).setProperty ("t", k.channel, nullptr).setProperty ("row", k.row, nullptr), nullptr);
    for (auto& m : s.ccMap) root.appendChild (ValueTree ("CC").setProperty ("cc", m.cc, nullptr).setProperty ("t", m.track, nullptr).setProperty ("p", m.param, nullptr).setProperty ("kind", m.kind, nullptr).setProperty ("ch", m.channel, nullptr).setProperty ("turned", m.turned, nullptr).setProperty ("pickup", m.pickup, nullptr).setProperty ("speed", m.speed, nullptr), nullptr);

    ValueTree samples ("SAMPLES");
    std::map<const SampleData*, int> ids;
    auto idOf = [&] (const SamplePtr& p) -> int
    {
        if (! p) return -1;
        if (auto f = ids.find (p.get()); f != ids.end()) return f->second;
        const int id = (int) ids.size(); ids[p.get()] = id;
        juce::MemoryBlock mb;
        for (int c = 0; c < p->audio.getNumChannels(); ++c) mb.append (p->audio.getReadPointer (c), sizeof (float) * (size_t) p->length());
        ValueTree v ("S");
        v.setProperty ("name", p->name, nullptr).setProperty ("rate", p->rate, nullptr)
         .setProperty ("ch", p->audio.getNumChannels(), nullptr).setProperty ("n", p->length(), nullptr).setProperty ("data", mb, nullptr);
        samples.appendChild (v, nullptr);
        return id;
    };

    auto saveLane = [&] (ValueTree& tv, const PatternTrack& pt, int lines) // its notes, commands and sounds
    {
            for (int l = 0; l < lines; ++l)
            {
                for (int c = 0; c < kCols; ++c)
                    if (auto& e = pt.cell (l, c); ! e.empty())
                    {
                        ValueTree n ("N"); n.setProperty ("l", l, nullptr).setProperty ("c", c, nullptr).setProperty ("n", e.note, nullptr)
                                            .setProperty ("i", e.inst, nullptr).setProperty ("v", e.vol, nullptr).setProperty ("d", e.delay, nullptr);
                        for (auto& [k, m, d] : stepFields) if (e.step.*m != d) n.setProperty (Identifier (k), e.step.*m, nullptr);
                        tv.appendChild (n, nullptr);
                    }
                if (auto& f = pt.fx[(size_t) l]; f.any())
                {
                    ValueTree n ("F"); n.setProperty ("l", l, nullptr).setProperty ("c", (int) f.cmd, nullptr).setProperty ("v", f.val, nullptr); if (f.cmd2 != 0) n.setProperty ("c2", (int) f.cmd2, nullptr).setProperty ("v2", f.val2, nullptr); tv.appendChild (n, nullptr);
                }
            }
            for (auto& c : pt.clips)
            {
                ValueTree cv ("C");
                if (c.warp) cv.setProperty ("warp", juce::MemoryBlock (c.warp->data(), c.warp->size() * sizeof (Clip::Warp)), nullptr).setProperty ("org", c.origin, nullptr);
                tv.appendChild (cv.setProperty ("l", c.startLine, nullptr).setProperty ("spl", c.samplesPerLine, nullptr).setProperty ("s", idOf (c.sample), nullptr)
                                 .setProperty ("o", c.offset, nullptr).setProperty ("n", c.length, nullptr).setProperty ("g", c.gain, nullptr), nullptr);
                if (c.fadeIn > 0) cv.setProperty ("fi", c.fadeIn, nullptr); if (c.fadeOut > 0) cv.setProperty ("fo", c.fadeOut, nullptr); if (c.pitch != 0) cv.setProperty ("p", c.pitch, nullptr); if (c.mute) cv.setProperty ("m", true, nullptr); if (c.speed > 0) cv.setProperty ("x", c.speed, nullptr);
            }
    };
    auto saveParts = [&] (ValueTree& v, const CodeCells& c) { for (int r = 0; r < kClips; ++r) if (const auto* x = c.part (r)) { ValueTree q ("CLIP"); q.setProperty ("r", r, nullptr).setProperty ("lines", x->lines, nullptr); if (x->once) q.setProperty ("once", true, nullptr); if (x->sound) q.setProperty ("sound", true, nullptr); saveLane (q, x->body, x->lines); v.appendChild (q, nullptr); } };

    s.eachChain ([&] (int t, int c, const FxChain& chain)
    {
        for (auto& x : chain)
        {
            ValueTree v ("FX");
            v.setProperty ("t", t, nullptr).setProperty ("c", c, nullptr).setProperty ("type", x.type, nullptr).setProperty ("id", x.id, nullptr).setProperty ("on", x.on, nullptr).setProperty ("to", x.target, nullptr); if (x.ear >= 0) v.setProperty ("ear", x.ear, nullptr);
            for (int k = 0; k < fxIds (x.type) * 8; ++k) v.setProperty (Identifier ("v" + String (k)), x.v[(size_t) k], nullptr);
            if (x.ir) v.setProperty ("ir", idOf (x.ir), nullptr); if (x.plugin) savePlug (v, *x.plugin);
            root.appendChild (v, nullptr);
        }
    });
    for (auto& b : s.returns) root.appendChild (ValueTree ("RETURN").setProperty ("level", b.level, nullptr).setProperty ("mute", b.mute, nullptr).setProperty ("shown", b.shown, nullptr).setProperty ("name", b.name, nullptr), nullptr);

    { ValueTree v ("MASTER"); v.setProperty ("level", s.master.level, nullptr).setProperty ("code", s.master.codeLevel, nullptr).setProperty ("mute", s.master.mute, nullptr); if (s.master.notebook.isNotEmpty()) v.setProperty ("notebook", s.master.notebook, nullptr); saveCode (v, s.master.code); v.setProperty ("doc", s.master.doc, nullptr).setProperty ("patternDoc", s.master.patternDoc, nullptr); for (auto* list : { &s.master.docs, &s.master.patterns }) for (auto& d : *list) { ValueTree x (list == &s.master.docs ? "DOC" : "PATTERNDOC"); if (list == &s.master.patterns) { const auto& q = d.setup; x.setProperty ("inst", q.inst, nullptr).setProperty ("clock", q.clock, nullptr).setProperty ("vary", q.vary, nullptr).setProperty ("ratio", q.ratio, nullptr).setProperty ("bang", q.bang, nullptr).setProperty ("bangFrom", q.bangFrom, nullptr).setProperty ("record", q.record, nullptr).setProperty ("rounds", q.rounds, nullptr).setProperty ("keep", q.keep, nullptr); } if (d.lang.isNotEmpty()) x.setProperty ("lang", d.lang, nullptr); x.setProperty ("name", d.name, nullptr).setProperty ("text", d.text, nullptr).setProperty ("file", d.file, nullptr).setProperty ("saved", d.saved, nullptr); if (d.channel >= 0) x.setProperty ("channel", d.channel, nullptr); v.appendChild (x, nullptr); } root.appendChild (v, nullptr); }
    for (auto& t : s.tracks)
    {
        ValueTree v ("TRACK");
        v.setProperty ("name", t.name, nullptr).setProperty ("num", t.num, nullptr).setProperty ("den", t.den, nullptr).setProperty ("cols", t.cols, nullptr).setProperty ("wide", t.wide, nullptr).setProperty ("twoFx", t.twoFx, nullptr).setProperty ("codeColumn", t.codeColumn, nullptr)
         .setProperty ("mute", t.mute, nullptr).setProperty ("solo", t.solo, nullptr).setProperty ("trig", t.triggers, nullptr).setProperty ("codeOn", t.codeOn, nullptr)
         .setProperty ("audio", t.audio, nullptr).setProperty ("own", t.recordOwnOutput, nullptr).setProperty ("picMuted", t.videoMuted, nullptr).setProperty ("ownCode", t.recordCode, nullptr).setProperty ("ownNotes", t.recordNotes, nullptr).setProperty ("direct", t.direct, nullptr)
         .setProperty ("ownBpm", t.ownBpm, nullptr).setProperty ("bpm", t.bpm, nullptr).setProperty ("sync", t.sync, nullptr)
         .setProperty ("over", t.overflow, nullptr).setProperty ("overTo", t.sendTo, nullptr).setProperty ("overEnd", t.sendToEnd, nullptr).setProperty ("group", t.group, nullptr);
        if (t.twinOwn) v.setProperty ("twinPart", String (t.twinNum) + ":" + String (t.twinDen), nullptr); if (t.twinStay) v.setProperty ("twinStay", true, nullptr); if (t.stretch != stTape) v.setProperty ("stretch", t.stretch, nullptr);
        if (t.part.as != 0 || t.part.tuning != 0 || t.part.strings.isNotEmpty()) v.setProperty ("partAs", t.part.as, nullptr).setProperty ("partTuning", t.part.tuning, nullptr).setProperty ("partStrings", t.part.strings, nullptr);
        if (t.synth.live || t.synth.plays >= 0) v.setProperty ("gsLive", t.synth.live, nullptr).setProperty ("gsPlays", t.synth.plays, nullptr); if (t.synth.on || t.synth.live || t.synth.inst >= 0) v.setProperty ("gs", t.synth.on, nullptr).setProperty ("gsBypass", t.synth.bypass, nullptr).setProperty ("gsNotes", t.synth.byNotes, nullptr).setProperty ("gsInst", t.synth.inst, nullptr).setProperty ("gsSense", t.synth.sense, nullptr);
        for (int p = 0; p < kParams; ++p) v.setProperty (Identifier ("p" + String (p)), t.params[(size_t) p], nullptr);
        saveCode (v, t.code); saveParts (v, t.code);
        root.appendChild (v, nullptr);
    }
    for (auto& i : s.instruments)
    {
        ValueTree v ("INST");
        if (i)
        {
            juce::StringArray sl; for (int x : i->slices) sl.add (String (x));
            v.setProperty ("name", i->name, nullptr).setProperty ("sample", idOf (i->sample), nullptr).setProperty ("root", i->root, nullptr)
             .setProperty ("loop", i->loop, nullptr).setProperty ("start", i->start, nullptr).setProperty ("end", i->end, nullptr)
             .setProperty ("ls", i->loopStart, nullptr).setProperty ("le", i->loopEnd, nullptr).setProperty ("gain", i->gain, nullptr)
             .setProperty ("fine", i->fine, nullptr).setProperty ("a", i->attack, nullptr).setProperty ("d", i->decay, nullptr)
             .setProperty ("s", i->sustain, nullptr).setProperty ("r", i->release, nullptr).setProperty ("rev", i->reverse, nullptr)
             .setProperty ("one", i->oneShot, nullptr).setProperty ("out", i->out, nullptr).setProperty ("slices", sl.joinIntoString (","), nullptr);
            if (i->fromRack >= 0) v.setProperty ("fromRack", i->fromRack, nullptr);
            if (i->piano) v.setProperty ("piano", true, nullptr);
            if (i->font) v.setProperty ("font", i->font->file, nullptr).setProperty ("fontPreset", i->font->preset, nullptr).setProperty ("fontBank", i->font->bank, nullptr).setProperty ("fontProgram", i->font->program, nullptr);
            if (const auto& k = i->keys; ! (k == KeyPlay())) v.setProperty ("kMode", k.mode, nullptr).setProperty ("kOrder", k.order, nullptr).setProperty ("kOct", k.octaves, nullptr).setProperty ("kChord", k.chord, nullptr).setProperty ("kGrid", k.grid, nullptr).setProperty ("kLatch", k.latch, nullptr).setProperty ("kFree", k.free, nullptr).setProperty ("kSteps", k.steps, nullptr).setProperty ("kHz", k.hz, nullptr).setProperty ("kGate", k.gate, nullptr);
            if (i->lib) saveLib (v, *i->lib);
            if (i->plugin) { savePlug (v, *i->plugin); v.setProperty ("plugId", i->plugId, nullptr); for (int k = 0; k < kPlugKnobs; ++k) v.setProperty (Identifier ("pv" + String (k)), i->plugV[(size_t) k], nullptr); }
            if (i->rack)
            {
                juce::StringArray notes; for (int x : i->rack->notes) notes.add (String (x)); v.setProperty ("rack", notes.joinIntoString (","), nullptr).setProperty ("home", i->rack->home, nullptr);
                for (int k = 0; k < kPads; ++k)
                {
                    const auto& p = i->rack->pads[(size_t) k]; if (! p.sample && p.name.isEmpty() && p.out < 0 && ! p.lib && p.code.isEmpty() && p.via < 0) continue; ValueTree x ("PAD");
                    x.setProperty ("i", k, nullptr).setProperty ("name", p.name, nullptr).setProperty ("s", idOf (p.sample), nullptr).setProperty ("mode", p.mode, nullptr).setProperty ("choke", p.choke, nullptr).setProperty ("out", p.out, nullptr).setProperty ("loop", p.loop, nullptr).setProperty ("rev", p.reverse, nullptr)
                     .setProperty ("level", p.level, nullptr).setProperty ("pitch", p.pitch, nullptr).setProperty ("pan", p.pan, nullptr).setProperty ("a", p.attack, nullptr).setProperty ("r", p.release, nullptr).setProperty ("start", p.start, nullptr).setProperty ("end", p.end, nullptr);
                    if (p.plays != padSample) x.setProperty ("plays", p.plays, nullptr); if (p.useCode) x.setProperty ("useCode", true, nullptr); if (p.code.isNotEmpty()) x.setProperty ("code", p.code, nullptr); if (p.keys >= 0) x.setProperty ("keys", p.keys, nullptr); if (p.via >= 0) x.setProperty ("via", p.via, nullptr); if (p.lib) saveLib (x, *p.lib);
                    if (p.layering) x.setProperty ("layering", p.layering, nullptr); for (auto& l : p.more) x.appendChild (ValueTree ("LAYER").setProperty ("s", idOf (l.sample), nullptr).setProperty ("name", l.name, nullptr).setProperty ("level", l.level, nullptr).setProperty ("pitch", l.pitch, nullptr), nullptr);
                    v.appendChild (x, nullptr);
                }
            }
            if (i->synth)
            {
                v.setProperty ("synth", true, nullptr);
                for (auto& m : i->synth->modules) { ValueTree x ("M"); x.setProperty ("t", m.type, nullptr).setProperty ("n", m.num, nullptr).setProperty ("id", m.id, nullptr); for (int k = 0; k < 6; ++k) x.setProperty (Identifier ("v" + String (k)), m.v[(size_t) k], nullptr); v.appendChild (x, nullptr); }
                for (auto& c : i->synth->cables) v.appendChild (ValueTree ("W").setProperty ("f", c.from, nullptr).setProperty ("o", c.out, nullptr).setProperty ("t", c.to, nullptr).setProperty ("i", c.in, nullptr).setProperty ("a", c.amount, nullptr), nullptr);
            }
        }
        root.appendChild (v, nullptr);
    }
    for (auto& p : s.patterns)
    {
        ValueTree v ("PATTERN");
        v.setProperty ("lines", p->lines, nullptr); if (p->bar > 0) v.setProperty ("bar", p->bar, nullptr);
        for (int t = 0; t < kTracks; ++t)
        {
            const auto& pt = p->tracks[(size_t) t];
            ValueTree tv ("PT"); if (const int off = pt.noNotes + 2 * pt.noTwin + 4 * pt.noCode) tv.setProperty ("off", off, nullptr); if (pt.loops()) { juce::StringArray q; for (int n : pt.loop) q.add (String (n)); tv.setProperty ("loops", q.joinIntoString (" "), nullptr); }
            saveLane (tv, pt, p->lines);
            for (auto& c : pt.code) tv.appendChild (ValueTree ("S").setProperty ("l", c.line, nullptr).setProperty ("c", c.clip, nullptr), nullptr);
            for (auto& [k, curve] : pt.curves)
                for (auto& pnt : curve)
                    tv.appendChild (ValueTree ("A").setProperty ("p", k, nullptr).setProperty ("l", pnt.line, nullptr).setProperty ("v", pnt.v, nullptr), nullptr);
            v.appendChild (tv, nullptr);
        }
        root.appendChild (v, nullptr);
    }
    root.appendChild (samples, nullptr);
    { const juce::ScopedLock l (s.video->lock); if (! s.video->data.isEmpty()) root.setProperty ("video", s.video->data, nullptr); }
    juce::GZIPCompressorOutputStream gz (out, 3);
    root.writeToStream (gz);
}

std::shared_ptr<Song> loadSong (juce::InputStream& in)
{
    juce::GZIPDecompressorInputStream gz (in);
    auto root = ValueTree::readFromStream (gz);
    if (! root.hasType ("TWINLANE")) return nullptr;
    auto s = std::make_shared<Song>();
    s->patterns.clear(); s->order.clear(); if (auto* mb = root["video"].getBinaryData()) s->video->data = *mb;
    s->stage = (bool) root["stage"]; s->bpm = juce::jlimit (20.0, 999.0, (double) root["bpm"]); s->lpb = juce::jlimit (1, 32, (int) root["lpb"]);

    std::vector<SamplePtr> smp;
    for (auto v : root.getChildWithName ("SAMPLES"))
    {
        auto d = std::make_shared<SampleData>();
        d->name = v["name"].toString(); d->rate = juce::jmax (1000.0, (double) v["rate"]);
        const int ch = juce::jlimit (1, 2, (int) v["ch"]), n = juce::jmax (0, (int) v["n"]);
        d->audio.setSize (ch, n); d->audio.clear();
        if (auto* mb = v["data"].getBinaryData(); mb != nullptr && mb->getSize() >= sizeof (float) * (size_t) n * (size_t) ch)
            for (int c = 0; c < ch; ++c) std::memcpy (d->audio.getWritePointer (c), static_cast<const float*> (mb->getData()) + (size_t) c * (size_t) n, sizeof (float) * (size_t) n);
        d->buildPeaks();
        smp.push_back (d);
    }
    auto sampleAt = [&] (int i) { return i >= 0 && i < (int) smp.size() ? smp[(size_t) i] : SamplePtr(); };
    auto ints = [] (const String& str) { std::vector<int> r; for (auto& x : juce::StringArray::fromTokens (str, ",", "")) if (x.isNotEmpty()) r.push_back (x.getIntValue()); return r; };

    auto loadPiece = [&] (const ValueTree& e, PatternTrack& pt, int lines) // one note, command or sound of a lane
    {
                    const int l = juce::jlimit (0, lines - 1, (int) e["l"]);
                    if (e.hasType ("N"))
                    {
                        auto& x = pt.cell (l, juce::jlimit (0, kCols - 1, (int) e["c"])); x = { juce::jlimit (-2, 127, (int) e["n"]), e["i"], e["v"], e["d"] };
                        for (auto& [k, m, d] : stepFields) x.step.*m = e.getProperty (Identifier (k), d);
                        x.step.speed = juce::jlimit (0.0f, 8.0f, x.step.speed); x.step.len = std::max (0.0f, x.step.len);
                    }
                    else if (e.hasType ("F")) 
                    {
                        auto letter = [] (int c) { return c > 0 && String (kFxLetters).containsChar ((juce::juce_wchar) c) ? (char) c : (char) 0; }; Fx f { letter (e["c"]), (int) e["v"] & 255, letter (e["c2"]), (int) e["v2"] & 255 };
                        if ((int) root["version"] < 8 && f.cmd == 'R' && f.val > 15) f.val = 0x80; // the number was all hits then; 16 is the most now
                        pt.fx[(size_t) l] = f;
                    }
                    else if (e.hasType ("C"))
                    {
                        Clip c; c.startLine = e["l"]; c.samplesPerLine = juce::jmax (1.0, (double) e["spl"]); c.sample = sampleAt (e["s"]); c.offset = e["o"]; c.length = e["n"]; c.gain = e["g"]; c.fadeIn = std::max (0, (int) e["fi"]); c.fadeOut = std::max (0, (int) e["fo"]); c.pitch = juce::jlimit (-24.0f, 24.0f, (float) e["p"]); c.mute = e["m"]; c.speed = juce::jlimit (0.0, 16.0, (double) e["x"]);
                        if (auto* mb = e["warp"].getBinaryData(); mb != nullptr && mb->getSize() >= 2 * sizeof (Clip::Warp))
                        {
                            auto w = std::make_shared<std::vector<Clip::Warp>> (mb->getSize() / sizeof (Clip::Warp));
                            std::memcpy (w->data(), mb->getData(), w->size() * sizeof (Clip::Warp));
                            c.warp = w; c.origin = e["org"];
                        }
                        if (c.sample) pt.clips.push_back (c);
                    }
    };
    auto loadParts = [&] (const ValueTree& v, CodeCells& c) { for (auto q : v) if (const int r = q["r"]; q.hasType ("CLIP") && r >= 0 && r < kClips) { auto x = std::make_shared<StackClip> (juce::jlimit (1, 512, (int) q["lines"]), (bool) q["sound"]); x->once = q["once"]; for (auto e : q) loadPiece (e, x->body, x->lines); c.setPart (r, x, juce::String (c.names[(size_t) r])); } };

    int ti = 0, ri = 0; std::array<std::array<float, 7>, kTracks> old {}; // effect knobs of a 0.2 project
    for (auto v : root)
    {
        if (v.hasType ("TRACK") && ti < kTracks)
        {
            auto& t = s->tracks[(size_t) ti++];
            t.name = v["name"].toString(); t.num = juce::jlimit (1, 64, (int) v["num"]); t.den = juce::jlimit (1, 64, (int) v["den"]); t.cols = juce::jlimit (1, kCols, (int) v["cols"]); t.wide = v["wide"]; t.twoFx = v["twoFx"]; t.codeColumn = v["codeColumn"];
            t.mute = v["mute"]; t.solo = v["solo"]; t.triggers = v["trig"]; t.audio = v["audio"]; t.videoMuted = v["picMuted"]; t.codeOn = v.getProperty ("codeOn", true); t.recordOwnOutput = v["own"]; t.recordCode = v["ownCode"]; t.recordNotes = v["ownNotes"]; t.direct = v["direct"];
            t.ownBpm = v["ownBpm"]; t.bpm = juce::jlimit (5.0, 999.0, (double) v["bpm"]); t.sync = v["sync"];
            if (const auto part = v["twinPart"].toString(); part.isNotEmpty()) { t.twinOwn = true; t.twinNum = juce::jlimit (1, 64, part.upToFirstOccurrenceOf (":", false, false).getIntValue()); t.twinDen = juce::jlimit (1, 64, part.fromFirstOccurrenceOf (":", false, false).getIntValue()); }
            t.twinStay = v["twinStay"]; t.stretch = juce::jlimit (0, kStretches - 1, (int) v["stretch"]); // songs from before this play as they did, like tape
            t.overflow = juce::jlimit (0, 2, (int) v["over"]); t.sendTo = juce::jmax (0, (int) v["overTo"]); t.sendToEnd = v["overEnd"]; t.group = juce::jlimit (-1, kGroups - 1, (int) v.getProperty ("group", -1));
            for (int p = 0; p < kParams; ++p) t.params[(size_t) p] = juce::jlimit (0.0f, 1.0f, (float) v.getProperty (Identifier ("p" + String (p)), paramDefault (p)));
            t.synth = { (bool) v["gs"], (bool) v["gsBypass"], (bool) v["gsNotes"], juce::jlimit (-1, kMaxInst - 1, (int) v.getProperty ("gsInst", -1)), juce::jlimit (0.0f, 1.0f, (float) v.getProperty ("gsSense", 0.5f)), (bool) v["gsLive"], juce::jlimit (-1, kMaxInst - 1, (int) v.getProperty ("gsPlays", -1)) };
            if ((int) root["version"] < 3) for (int p = pWidth; p < kParams; ++p) t.params[(size_t) p] = paramDefault (p); // those numbers meant other knobs then
            t.part = { juce::jlimit (0, 30, (int) v["partAs"]), juce::jlimit (0, 30, (int) v["partTuning"]), v["partStrings"].toString() }; loadCode (v, t.code); loadParts (v, t.code); if (const auto n = deviceName (v["midiFrom"].toString()); n.isNotEmpty() && s->boardOf (n) == nullptr) s->boards.push_back ({ n, ti - 1, juce::jlimit (-1, kMaxInst - 1, (int) v.getProperty ("midiInst", -1)) }); // up to 0.12
            static const float was[] = { 0, 0, 0, 0.45f, 0.4f, 0, 0.5f };
            for (int p = 0; p < 7; ++p) old[(size_t) ti - 1][(size_t) p] = (float) v.getProperty (Identifier ("p" + String (p + 7)), was[p]);
        }
        else if (v.hasType ("FX"))
        {
            const int t = v["t"], raw = v["c"], c = raw >= kPadChain && raw < padChain (kMaxInst, 0) ? raw : juce::jlimit ((int) kNoteChain, (int) kMasterChain, raw);
            FxSlot x; x.type = v["type"]; if (x.type < 0 || (c < 0 ? ! isNoteFx (x.type) : x.type >= kFxTypes) || (c < kPaths && (t < 0 || t >= kTracks))) continue; // from a newer version: skip it
            x.id = juce::jmax (1, (int) v["id"]); x.on = v["on"]; { const int e = v.getProperty ("ear", -1); x.ear = hasEar (x.type) && ((e >= 0 && e < kTracks) || (e >= kEarGroup && e < kEarGroup + kGroups) || (e >= kEarPad && e < earPad (kMaxInst, 0))) ? e : -1; } x.target = juce::jlimit (1, kPaths + kReturns - 1, (int) v["to"]);
            for (int k = 0; k < fxIds (x.type) * 8; ++k) x.v[(size_t) k] = juce::jlimit (0.0f, 1.0f, (float) v[Identifier ("v" + String (k))]);
            if (v.hasProperty ("ir")) x.ir = sampleAt (v["ir"]); x.plugin = loadPlug (v); if (x.type == fxPlugin && ! x.plugin) continue;
            if (s->slot (x.id) != nullptr) x.id = s->nextFx;
            s->nextFx = juce::jmax (s->nextFx, x.id + fxIds (x.type)); s->chain (juce::jmax (0, t), c).push_back (x);
        }
        else if (v.hasType ("SHEET")) s->sheet = { v["title"].toString(), v["composer"].toString(), juce::jlimit (1, 32, (int) v["beats"]), (int) v["unit"] == 8 ? 8 : 4, (int) v["key"] == 99 ? 99 : juce::jlimit (-7, 7, (int) v["key"]), (bool) v["minor"], (bool) v["swing"] };
        else if (v.hasType ("GROUP")) { auto& x = s->groups[(size_t) juce::jlimit (0, kGroups - 1, (int) v["i"])]; x.used = true; x.name = v["name"].toString(); x.colour = v["colour"]; x.level = v["level"]; x.mute = v["mute"]; x.solo = v["solo"]; x.folded = v["folded"]; }
        else if (v.hasType ("MASTER")) { auto& m = s->master; m.level = juce::jlimit (0.0f, 1.0f, (float) v["level"]); m.codeLevel = juce::jlimit (0.0f, 1.0f, (float) v["code"]); m.mute = v["mute"]; loadCode (v, m.code); m.notebook = v["notebook"].toString(); m.doc = v["doc"]; m.patternDoc = v["patternDoc"]; for (auto x : v) if (const bool pat = x.hasType ("PATTERNDOC"); pat || x.hasType ("DOC")) { auto& to = pat ? m.patterns : m.docs; to.push_back ({ x["name"].toString(), x["text"].toString(), x["file"].toString(), (juce::int64) x["saved"], x.hasProperty ("channel") ? juce::jlimit (-1, kTracks - 1, (int) x["channel"]) : -1, x["lang"].toString() }); if (! pat) continue; auto& q = to.back().setup; q.inst = juce::jlimit (-1, kMaxInst - 1, (int) x.getProperty ("inst", -1)); q.clock = juce::jlimit (0, (int) kMaster, (int) x.getProperty ("clock", kMaster)); q.vary = x["vary"]; q.ratio = juce::jlimit (0.01f, 100.0f, (float) x.getProperty ("ratio", 1)); q.bang = juce::jlimit (-64.0f, 64.0f, (float) x["bang"]); q.bangFrom = juce::jlimit (-1, kTracks - 1, (int) x.getProperty ("bangFrom", -1)); q.record = juce::jlimit (1, 3, (int) x.getProperty ("record", 1)); q.rounds = juce::jlimit (-1, 64, (int) x.getProperty ("rounds", 1)); q.keep = x["keep"]; } }
        else if (v.hasType ("RETURN") && ri < kReturns) { auto& b = s->returns[(size_t) ri++]; b.level = v["level"]; b.mute = v["mute"]; b.shown = v["shown"]; b.name = v["name"].toString(); }
        else if (v.hasType ("BOARD") && s->boards.size() < 32) { if (const auto n = deviceName (v["name"].toString()); n.isNotEmpty() && s->boardOf (n) == nullptr) s->boards.push_back ({ n, juce::jlimit (0, kTracks - 1, (int) v["t"]), juce::jlimit (-1, kMaxInst - 1, (int) v["i"]), (bool) v["hand"] }); }
        else if (v.hasType ("LFO") && s->lfos.size() < (size_t) kLfos)
        {
            Lfo l; auto num = [&] (const char* n, double d, double lo, double hi) { const double x = v.getProperty (n, d); return std::isfinite (x) ? juce::jlimit (lo, hi, x) : d; };
            l.name = v["name"].toString(); l.on = v.getProperty ("on", true); readLfoShape (v["shape"].toString(), l.shape); l.shape.name = v["shapeName"].toString(); l.length = num ("len", 16, 0.25, 1024); l.hz = (float) num ("hz", 1, 0.01, 40); l.speed = juce::jlimit (0.0f, 1.0f, (float) v.getProperty ("speed", 0.5f)); l.amount = juce::jlimit (0.0f, 1.0f, (float) v.getProperty ("amount", 1.0f)); l.free = v["free"];
            l.clock = (int) num ("clock", -1, -1, kTracks - 1); l.restart = (int) num ("restart", lfoPattern, 0, 2); l.once = v["once"]; l.smooth = (float) num ("smooth", 0.1, 0, 1); l.phase = (float) num ("phase", 0, 0, 1);
            for (auto x : v) l.to.push_back ({ juce::jlimit (0, kTracks - 1, (int) x["t"]), (int) x["p"], juce::jlimit (0.0f, 1.0f, (float) x["a"]), juce::jlimit (0.0f, 1.0f, (float) x["b"]), (bool) x.getProperty ("on", true) }); s->lfos.push_back (std::move (l));
        }
        else if (v.hasType ("LAUNCH")) { const LaunchKey k { juce::jlimit (0, 17 * 256, (int) v["key"]), juce::jlimit (0, LaunchKey::kDoes - 1, (int) v["does"]), juce::jlimit (0, (int) kMaster, (int) v["t"]), juce::jlimit (0, kCodeRows - 1, (int) v["row"]) }; if (s->launches.size() < 256) s->launches.push_back (k); }
        else if (v.hasType ("CC")) { CcMap m { juce::jlimit (0, 128, (int) v["cc"]), juce::jlimit (-1, kTracks - 1, (int) v["t"]), (int) v["p"] }; m.kind = juce::jlimit (0, CcMap::kCcKinds - 1, (int) v["kind"]); m.channel = juce::jlimit (0, 16, (int) v["ch"]); m.turned = v["turned"]; m.pickup = v["pickup"]; m.speed = juce::jlimit (0.05f, 20.0f, (float) v.getProperty ("speed", 1.0f)); s->ccMap.push_back (m); }
        else if (v.hasType ("INST"))
        {
            if (! v.hasProperty ("name")) { s->instruments.push_back (nullptr); continue; }
            auto i = std::make_shared<Instrument>();
            i->name = v["name"].toString(); i->sample = sampleAt (v["sample"]); i->root = v["root"]; i->loop = v["loop"];
            i->start = v["start"]; i->end = v["end"]; i->loopStart = v["ls"]; i->loopEnd = v["le"]; i->gain = v["gain"]; i->fine = v["fine"];
            i->attack = v["a"]; i->decay = v["d"]; i->sustain = v["s"]; i->release = v["r"]; i->reverse = v["rev"]; i->oneShot = v["one"]; i->out = v.hasProperty ("out") ? juce::jlimit (-1, kTracks - 1, (int) v["out"]) : -1;
            i->slices = ints (v["slices"].toString());
            i->plugin = loadPlug (v); if (i->plugin) { i->plugId = juce::jmax (0, (int) v["plugId"]); for (int k = 0; k < kPlugKnobs; ++k) i->plugV[(size_t) k] = juce::jlimit (0.0f, 1.0f, (float) v[Identifier ("pv" + String (k))]); s->nextFx = juce::jmax (s->nextFx, i->plugId + fxIds (fxPlugin)); }
            i->lib = loadLib (v); i->fromRack = juce::jlimit (-1, kMaxInst - 1, (int) v.getProperty ("fromRack", -1));
            { KeyPlay k; auto num = [&] (const char* n, double d, double lo, double hi) { const double x = v.getProperty (n, d); return std::isfinite (x) ? juce::jlimit (lo, hi, x) : d; }; k.mode = (int) num ("kMode", 0, 0, 2); k.order = (int) num ("kOrder", 0, 0, kArpOrders - 1); k.octaves = (int) num ("kOct", 1, 1, 4); k.chord = (int) num ("kChord", 0, 0, (double) arpChords().size() - 1); k.grid = v["kGrid"]; k.latch = v["kLatch"]; k.free = v["kFree"]; k.steps = num ("kSteps", 1, 0.0625, 256); k.hz = (float) num ("kHz", 8, 0.25, 60); k.gate = (float) num ("kGate", 0.6, 0.05, 1); i->keys = k; }
            if (v["piano"]) { const auto q = makePiano(); i->piano = true; i->zones = q->zones; }
            if (v.hasProperty ("font")) restoreFont (*i, { v["font"].toString(), v["fontPreset"].toString(), (int) v["fontBank"], (int) v["fontProgram"], {}, false });
            if (v.hasProperty ("rack"))
            {
                auto k = std::make_shared<Rack>(); const auto notes = ints (v["rack"].toString()); for (size_t q = 0; q < notes.size() && q < (size_t) kPads; ++q) k->notes[q] = juce::jlimit (-1, 127, notes[q]); k->home = juce::jlimit (0, kTracks - 1, (int) v["home"]);
                for (auto x : v) if (x.hasType ("PAD") && (int) x["i"] >= 0 && (int) x["i"] < kPads)
                {
                    auto& p = k->pads[(size_t) (int) x["i"]]; p.name = x["name"].toString(); p.sample = sampleAt (x["s"]); p.mode = juce::jlimit (0, 2, (int) x["mode"]); p.choke = juce::jlimit (0, 8, (int) x["choke"]); p.out = juce::jlimit (-1, kTracks - 1, (int) x.getProperty ("out", -1)); p.loop = x["loop"]; p.reverse = x["rev"];
                    p.level = juce::jlimit (0.0f, 1.0f, (float) x["level"]); p.pitch = juce::jlimit (-48.0f, 48.0f, (float) x["pitch"]); p.pan = juce::jlimit (-1.0f, 1.0f, (float) x["pan"]); p.attack = juce::jlimit (0.0f, 4.0f, (float) x["a"]); p.release = juce::jlimit (0.0f, 4.0f, (float) x["r"]); p.start = juce::jlimit (0.0, 1.0, (double) x["start"]); p.end = juce::jlimit (p.start, 1.0, (double) x.getProperty ("end", 1.0));
                    p.plays = juce::jlimit (0, 2, (int) x["plays"]); p.useCode = x["useCode"]; p.code = x["code"].toString(); p.keys = juce::jlimit (-1, kMaxInst - 1, (int) x.getProperty ("keys", -1)); p.via = juce::jlimit (-1, kMaxInst - 1, (int) x.getProperty ("via", -1)); p.lib = loadLib (x);
                    p.layering = juce::jlimit (0, 4, (int) x["layering"]); for (auto l : x) if (l.hasType ("LAYER") && p.more.size() < kPadLayers - 1) if (auto q = sampleAt (l["s"])) p.more.push_back ({ q, l["name"].toString(), juce::jlimit (0.0f, 1.0f, (float) l["level"]), juce::jlimit (-48.0f, 48.0f, (float) l["pitch"]) });
                }
                i->rack = k;
            }
            if (v["synth"])
            {
                auto sp = std::make_shared<SynthPatch>();
                for (auto x : v)
                {
                    if (x.hasType ("M")) { SynthModule m; m.type = x["t"]; m.id = x["id"]; m.num = x["n"]; if (m.type < 0 || m.type >= kModTypes || m.id < 0 || m.id >= kMaxModules || sp->find (m.id)) continue; for (int k = 0; k < 6; ++k) m.v[(size_t) k] = juce::jlimit (0.0f, 1.0f, (float) x[Identifier ("v" + String (k))]); sp->modules.push_back (m); }
                    else if (x.hasType ("W"))
                    {
                        const SynthCable c { x["f"], x["o"], x["t"], x["i"], juce::jlimit (-1.0f, 1.0f, (float) x["a"]) }; const auto *a = sp->find (c.from), *b = sp->find (c.to);
                        if (a && b && c.out >= 0 && c.out < (int) modSpec (a->type).outs.size() && c.in >= 0 && c.in < (int) modSpec (b->type).ins.size()) sp->cables.push_back (c);
                    }
                }
                sp->number(); i->synth = sp;
            }
            s->instruments.push_back (i);
        }
        else if (v.hasType ("PATTERN"))
        {
            auto p = std::make_shared<Pattern> ((int) v["lines"]); p->bar = juce::jlimit (0, 512, (int) v.getProperty ("bar", 0));
            for (int t = 0; t < std::min (kTracks, v.getNumChildren()); ++t)
            {
                auto& pt = p->tracks[(size_t) t]; { const int off = v.getChild (t)["off"]; pt.noNotes = off & 1; pt.noTwin = off & 2; pt.noCode = off & 4; const auto q = juce::StringArray::fromTokens (v.getChild (t)["loops"].toString(), " ", ""); for (int c = 0; c < std::min (kCols, q.size()); ++c) pt.loop[(size_t) c] = juce::jlimit (0, p->lines, q[c].getIntValue()); }
                for (auto e : v.getChild (t))
                {
                    const int l = juce::jlimit (0, p->lines - 1, (int) e["l"]);
                    if (e.hasType ("S")) pt.setCode (l, juce::jlimit (-1, kClips - 1, (int) e["c"]));
                    else if (e.hasType ("A")) pt.curves[(int) e["p"]].push_back ({ (double) e["l"], (float) e["v"] });
                    else loadPiece (e, pt, p->lines);
                }
            }
            s->patterns.push_back (p);
        }
    }
    if (s->patterns.empty()) s->patterns.push_back (std::make_shared<Pattern>());
    if ((int) root["version"] < 3) // 0.2 had one fixed chain per lane: drive, crush, filter, delay, reverb
        for (int t = 0; t < kTracks; ++t)
        {
            enum { drive = 7, crush, delay, delayTime, feedback, reverb, size };
            const auto& o = old[(size_t) t]; auto& tr = s->tracks[(size_t) t]; auto& chain = tr.fx[0];
            auto used = [&] (int key) { for (auto& p : s->patterns) for (auto& q : p->tracks[(size_t) t].curves[key]) if (q.v > 0) return true; return key >= 7 && o[(size_t) key - 7] > 0; };
            auto move = [&] (int from, int id, int knob) // carry a knob's automation over to the new effect
            {
                for (auto& p : s->patterns) if (! p->tracks[(size_t) t].curves[from].empty()) { auto n = std::make_shared<Pattern> (*p); n->tracks[(size_t) t].curves[fxKey (id, knob)] = std::as_const (*p).tracks[(size_t) t].curves[from]; p = n; }
                for (auto& m : s->ccMap) if (m.param == from && (m.track == t || m.track < 0)) m.param = fxKey (id, knob);
            };
            auto add = [&] (int type) -> FxSlot& { chain.push_back (makeFx (type, s->newFx (type))); return chain.back(); };
            const bool dirt = used (drive) || used (crush);
            if (used (drive)) { auto& x = add (fxDrive); x.v[0] = o[0]; move (drive, x.id, 0); }
            if (used (crush)) { auto& x = add (fxCrush); x.v[0] = x.v[1] = o[1]; move (crush, x.id, 0); move (crush, x.id, 1); }
            bool filtered = tr.params[pCutoff] < 0.999f || tr.params[pReso] > 0; for (auto& p : s->patterns) filtered |= ! p->tracks[(size_t) t].curves[pCutoff].empty() || ! p->tracks[(size_t) t].curves[pReso].empty();
            if (dirt && filtered) // the strip filter now comes first, so keep its old place after the dirt with a Filter effect
            {
                auto& x = add (fxFilter); x.v[0] = tr.params[pCutoff]; x.v[1] = tr.params[pReso]; move (pCutoff, x.id, 0); move (pReso, x.id, 1);
                tr.params[pCutoff] = 1; tr.params[pReso] = 0;
                for (auto& p : s->patterns) { auto n = std::make_shared<Pattern> (*p); n->tracks[(size_t) t].curves.erase (pCutoff); n->tracks[(size_t) t].curves.erase (pReso); p = n; }
            }
            if (used (delay)) { auto& x = add (fxDelay); x.v[kMix] = o[2]; x.v[0] = o[3]; x.v[1] = o[4]; move (delay, x.id, kMix); move (delayTime, x.id, 0); move (feedback, x.id, 1); }
            if (used (reverb)) { auto& x = add (fxReverb); x.v[kMix] = o[5]; x.v[0] = o[6]; move (reverb, x.id, kMix); move (size, x.id, 0); }
            for (auto& p : s->patterns) { auto n = std::make_shared<Pattern> (*p); std::erase_if (n->tracks[(size_t) t].curves, [] (auto& c) { return c.first >= 7 && c.first < 1000; }); p = n; }
        }
    s->layout.clear(); for (int t : ints (root["layout"].toString())) if (t >= 0 && t < kTracks && ! s->has (t)) s->layout.push_back (t);
    if (s->layout.empty()) // before 0.6 there were always eight tracks: keep the ones with something on them
    {
        for (int t = 0; t < 8; ++t)
        {
            const auto& tr = s->tracks[(size_t) t]; bool mine = tr.name != "Track " + String (t + 1) || tr.ownBpm || tr.num != tr.den; for (auto& c : tr.fx) mine |= ! c.empty(); for (int p = 0; p < kParams; ++p) mine |= std::abs (tr.params[(size_t) p] - paramDefault (p)) > 1.0e-4f;
            for (auto& p : s->patterns) { const auto& q = p->tracks[(size_t) t]; mine |= ! q.clips.empty(); for (auto& c : q.curves) mine |= ! c.second.empty(); for (auto& c : q.cells) mine |= ! c.empty(); for (auto& f : q.fx) mine |= f.cmd != 0; }
            if (mine) s->layout.push_back (t);
        }
        if (s->layout.empty()) s->layout.push_back (0);
    }
    for (auto& t : s->tracks) if (t.group >= 0 && ! s->groups[(size_t) t.group].used) t.group = -1;
    s->tidyGroups();
    std::erase_if (s->ccMap, [] (auto& m) { return m.param < 0 || (m.param >= kParams && m.param < 1000 && ! isBusKey (m.param)); });
    if ((int) root["version"] < 4) // up to 0.3 every new project held four demo sounds; drop the ones nobody used
    {
        static const std::pair<const char*, int> kit[] = { { "Kick", 15360 }, { "Snare", 12480 }, { "Hat", 3360 }, { "Bass", 43200 } };
        for (int k = 0; k < std::min (4, (int) s->instruments.size()); ++k)
        {
            auto& i = s->instruments[(size_t) k]; if (! i || ! i->sample || i->name != kit[k].first || i->sample->length() != kit[k].second || i->sample->rate != 48000) continue;
            bool used = false; for (auto& p : s->patterns) for (auto& t : p->tracks) for (auto& c : t.cells) used |= c.inst == k;
            if (! used) i = nullptr;
        }
        bool blank = true; for (auto& p : s->patterns) for (auto& t : p->tracks) { blank &= t.clips.empty(); for (auto& c : t.cells) blank &= c.empty(); }
        if (blank) for (int k = 0; k < 4; ++k) if (s->tracks[(size_t) k].name == kit[k].first) { s->tracks[(size_t) k].name = "Track " + String (k + 1); s->tracks[(size_t) k].params[pVolume] = paramDefault (pVolume); }
        while (! s->instruments.empty() && ! s->instruments.back()) s->instruments.pop_back();
        if (s->instruments.empty()) s->instruments.push_back (makeSynth (0));
    }
    for (int o : ints (root["order"].toString())) if (o >= 0 && o < (int) s->patterns.size()) s->order.push_back (o);
    if (root.hasProperty ("loops")) for (int l : ints (root["loops"].toString())) if (l >= 0 && l < (int) s->order.size()) { s->loops.resize (s->order.size(), 0); s->loops[(size_t) l] = 1; }
    if (s->order.empty()) s->order.push_back (0);
    return s;
}

static const char* const kMoreSounds = ".aifc;.w64;.rf64;.caf;.au;.snd;.voc;.iff;.8svx;.svx;.sf;.paf;.xi;.wve;.sds;.avr;.sd2"; // read by libsndfile
SamplePtr loadWithWindows (const juce::File&, double maxSeconds); const char* windowsSounds(); // WindowsMedia.cpp
juce::String audioWildcard() { juce::AudioFormatManager fm; fm.registerBasicFormats(); juce::StringArray all = juce::StringArray::fromTokens (fm.getWildcardForAllFormats(), ";", ""); for (auto& e : juce::StringArray::fromTokens (juce::String (kMoreSounds) + ";" + windowsSounds(), ";", "")) if (e.isNotEmpty()) all.addIfNotAlreadyThere ("*" + e); return all.joinIntoString (";") + ";" + kPictures; }

static SamplePtr loadOther (const juce::File& f, double maxSeconds)
{
    juce::FileInputStream in (f); if (! in.openedOk()) return nullptr; SF_VIRTUAL_IO io {}; io.get_filelen = [] (void* u) { return (sf_count_t) static_cast<juce::FileInputStream*> (u)->getTotalLength(); }; io.tell = [] (void* u) { return (sf_count_t) static_cast<juce::FileInputStream*> (u)->getPosition(); }; io.write = [] (const void*, sf_count_t, void*) { return (sf_count_t) 0; };
    io.seek = [] (sf_count_t to, int from, void* u) { auto* s = static_cast<juce::FileInputStream*> (u); s->setPosition (from == SEEK_CUR ? s->getPosition() + to : from == SEEK_END ? s->getTotalLength() + to : to); return (sf_count_t) s->getPosition(); }; io.read = [] (void* d, sf_count_t n, void* u) { return (sf_count_t) static_cast<juce::FileInputStream*> (u)->read (d, (int) n); };
    SF_INFO info {}; auto* s = sf_open_virtual (&io, SFM_READ, &info, &in); if (s == nullptr) return nullptr; SamplePtr done; auto len = (juce::int64) info.frames; if (maxSeconds > 0) len = std::min (len, (juce::int64) (maxSeconds * info.samplerate));
    if (len >= 2 && len <= (juce::int64) 1 << 28 && info.samplerate > 0 && info.channels > 0 && info.channels <= 64)
    {
        auto d = std::make_shared<SampleData>(); const int chans = std::min (2, info.channels); d->audio.setSize (chans, (int) len); d->audio.clear(); std::vector<float> part ((size_t) (4096 * info.channels)); for (int at = 0; at < len;) { const auto got = (int) sf_readf_float (s, part.data(), std::min<sf_count_t> (4096, len - at)); if (got <= 0) break; for (int c = 0; c < chans; ++c) for (int i = 0; i < got; ++i) d->audio.setSample (c, at + i, part[(size_t) (i * info.channels + c)]); at += got; }
        d->rate = info.samplerate; d->name = f.getFileNameWithoutExtension(); d->buildPeaks(); done = d;
    }
    sf_close (s); return done;
}
SamplePtr loadAudioFile (const juce::File& f, double maxSeconds)
{
    if (isPicture (f)) return soundFromPicture (juce::ImageFileFormat::loadFrom (f), f.getFileNameWithoutExtension());
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (! r || r->lengthInSamples < 2 || r->sampleRate <= 0) { if (auto s = loadOther (f, maxSeconds)) return s; return loadWithWindows (f, maxSeconds); }
    const auto len = maxSeconds > 0 ? std::min (r->lengthInSamples, (juce::int64) (maxSeconds * r->sampleRate)) : r->lengthInSamples;
    if (len > (juce::int64) 1 << 28) return nullptr;
    auto d = std::make_shared<SampleData>();
    d->audio.setSize (juce::jlimit (1, 2, (int) r->numChannels), (int) len);
    r->read (&d->audio, 0, (int) len, 0, true, true);
    d->rate = r->sampleRate; d->name = f.getFileNameWithoutExtension(); if (maxSeconds <= 0) d->file = f.getFullPathName(); d->buildPeaks();
    return d;
}

bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double rate, int bits)
{
    const auto shape = b.getNumChannels() == 6 ? juce::AudioChannelSet::create5point1() : b.getNumChannels() == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    f.deleteFile();
    auto os = f.createOutputStream();
    if (! os) return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, shape, bits, {}, 0));
    if (! w) return false;
    os.release();
    return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static String safeName (int t, const String& n) { return String (t + 1).paddedLeft ('0', 2) + " " + juce::File::createLegalFileName (n); }

constexpr double ppq = 960;
static juce::MidiMessageSequence trackMidi (const Song& s, int t, std::vector<Played>* played = nullptr)
{
        const auto& tr = s.tracks[(size_t) t];
        juce::MidiMessageSequence seq;
        const double tick = ppq / s.lpb;
        struct On { int note = -1; double at = 0; int vel = 100; double until = 1.0e18; int inst = -1; }; std::array<int, kCols> insts; insts.fill (-1); int anyInst = -1; bool ccs = false;
        for (auto& p : s.patterns) for (auto& c : p->tracks[(size_t) t].cells) ccs |= c.step.cut < 1 || c.step.pan != 0;
        std::array<On, (size_t) kNoteLive + 64> held; // by column; the ones past the grid's are for notes that effects make
        double base = 0; const bool changed = notesChanged (tr); const auto chain = NoteChain::nodes (tr); const auto notes = std::make_unique<NoteChain>(); std::vector<NoteMsg> in; // what its note effects make of it is what gets written
        auto close = [&] (int c, double at)
        {
            auto& h = held[(size_t) c];
            if (h.note < 0) return;
            seq.addEvent (juce::MidiMessage::noteOn (1, h.note, (juce::uint8) h.vel), h.at);
            seq.addEvent (juce::MidiMessage::noteOff (1, h.note), std::max (h.at + 1, std::min (at, h.until)));
            if (played) played->push_back ({ h.at / ppq, std::max (h.at + 1, std::min (at, h.until)) / ppq, h.note, h.vel, h.inst }); h.note = -1;
        };
        std::array<Cell, kCols> last;
        double lane = 0; // the lane's own position, which may run on across patterns
        for (int o : s.order)
        {
            const auto& p = *s.patterns[(size_t) o];
            const auto& pt = p.tracks[(size_t) t];
            const auto& tempo = pt.curves[pTempo];
            if (tr.sync) lane = 0;
            constexpr int div = 32; // follow tempo moves in 1/32-line steps of the master
            const bool speedy = pt.hasSpeed();
            for (double now = 0, next = 0; now < p.lines - 1.0e-9; now = next)
            {
                const double rate = tr.ratio (s.bpm) * tempoScale (tempo.empty() ? tr.params[pTempo] : evalCurve (tempo, std::fmod (lane, (double) p.lines))) * (speedy ? pt.speedAt ((int) ((long) std::floor (lane + 1.0e-7) % p.lines)) : 1.0);
                next = (std::floor (now * div + 1.0e-6) + 1) / div;
                if (speedy) next = std::min (next, std::max (now + 1.0e-6, now + (std::floor (lane + 1.0e-7) + 1 - lane) / rate));
                const double end = lane + rate * (next - now); constexpr int fine = 64; const double linc = (end - lane) / fine; in.clear();
                for (long k = (long) std::floor (lane); (double) k < end; ++k)
                {
                    const int l = (int) (k % p.lines);
                    const auto fx = pt.fx[(size_t) l]; const Retrig ret (fx);
                    for (int c = 0; c < tr.cols; ++c)
                    {
                        auto e = pt.played (l, c);
                        const bool re = ret.on, again = e.note == kEmpty; if (again && re) e = last[(size_t) c]; const int vol = e.vol;
                        if (e.note == kEmpty) continue;
                        const int hits = re && e.note >= 0 ? ret.hits : 1;
                        for (int h = 0; h < hits; ++h)
                        {
                            const double line = k + e.delay / 256.0 + (double) h / hits;
                            if (line < lane || line >= end || line >= k + 1) continue;
                            if (changed) { if (re && e.note >= 0) e.vol = ret.volume (vol, h, again); NoteMsg m { juce::jlimit (0, fine - 1, (int) std::ceil ((line - lane) / linc - 1.0e-6)), e.note >= 0 ? 0 : 1, c, std::max (0, e.note), e.inst, e.vol, 0, 0, false, e.step }; in.push_back (m); if (e.note >= 0) last[(size_t) c] = e; continue; }
                            const double at = std::round (base + (now + (line - lane) / rate) * tick);
                            close (c, at); if (re && e.note >= 0) e.vol = ret.volume (vol, h, again);
                            if (e.inst >= 0) insts[(size_t) c] = anyInst = e.inst;
                            if (e.note >= 0) { held[(size_t) c] = { e.note, at, e.vol < 0 ? 100 : juce::jlimit (1, 127, e.vol), e.step.len > 0 ? at + e.step.len / rate * tick : 1.0e18, insts[(size_t) c] >= 0 ? insts[(size_t) c] : anyInst }; last[(size_t) c] = e;
                                if (ccs) { seq.addEvent (juce::MidiMessage::controllerEvent (1, 74, juce::roundToInt (e.step.cut * 127)), at); seq.addEvent (juce::MidiMessage::controllerEvent (1, 10, juce::jlimit (0, 127, juce::roundToInt (64 + e.step.pan * 63))), at); } }
                        }
                    }
                }
                if (changed)
                {
                    std::stable_sort (in.begin(), in.end(), [] (auto& x, auto& y) { return x.offset < y.offset; }); notes->run (chain, [&] (const FxSlot& x, float* v) { noteValues (x, pt, std::fmod (lane, (double) p.lines), v); }, in.data(), (int) in.size(), fine, { linc, lane, true, 1 });
                    for (int i = 0; i < notes->numOut; ++i) { const auto& m = notes->out[(size_t) i]; if (m.type > 1 || m.col < 0) continue; const double at = std::round (base + (now + (double) m.offset / fine * (next - now)) * tick); close (m.col, at); if (m.inst >= 0) anyInst = m.inst; if (m.type == 0) held[(size_t) m.col] = { m.note, at, m.vol < 0 ? 100 : juce::jlimit (1, 127, m.vol), m.step.len > 0 ? at + m.step.len / rate * tick : 1.0e18, m.inst >= 0 ? m.inst : anyInst }; }
                }
                lane = end;
            }
            base += p.lines * tick;
        }
        for (int c = 0; c < (int) held.size(); ++c) close (c, base);
        seq.sort(); seq.updateMatchedPairs(); return seq;
}
std::vector<Played> playedNotes (const Song& s, int t) { std::vector<Played> v; trackMidi (s, t, &v); std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.at != b.at ? a.at < b.at : a.note < b.note; }); return v; }
int exportMidi (const Song& s, const juce::File& folder, int how, std::vector<int> only)
{
    folder.createDirectory(); int written = 0; juce::MidiFile all; all.setTicksPerQuarterNote ((int) ppq); int channel = 0;
    auto save = [&] (const juce::MidiFile& mf, const String& name) { auto f = folder.getChildFile (name + ".mid"); f.deleteFile(); if (auto os = f.createOutputStream(); os && mf.writeTo (*os, 1)) ++written; };
    auto tempo = [&] (juce::MidiMessageSequence& q) { q.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::llround (60000000.0 / s.bpm)), 0); q.addEvent (juce::MidiMessage::timeSignatureMetaEvent (s.sheet.beats, s.sheet.unit), 0); };
    if (how == midiTogether) { juce::MidiMessageSequence q; tempo (q); double at = 0; for (int o : s.order) { q.addEvent (juce::MidiMessage::textMetaEvent (6, "Block " + String (o + 1)), at); at += s.patterns[(size_t) o]->lines * ppq / s.lpb; } all.addTrack (q); }
    for (int t : s.layout)
    {
        if (! only.empty() && std::find (only.begin(), only.end(), t) == only.end()) continue; auto seq = trackMidi (s, t); if (seq.getNumEvents() == 0) continue; const auto& tr = s.tracks[(size_t) t]; juce::MidiMessageSequence head; head.addEvent (juce::MidiMessage::textMetaEvent (3, tr.name), 0);
        if (how == midiTogether) { const int ch = channel % 16 + 1; ++channel; for (auto* e : seq) e->message.setChannel (ch); head.addSequence (seq, 0); all.addTrack (head); continue; }
        tempo (head); head.addSequence (seq, 0); juce::MidiFile mf; mf.setTicksPerQuarterNote ((int) ppq); mf.addTrack (head); save (mf, safeName (s.posOf (t), tr.name));
    }
    if (how == midiTogether && all.getNumTracks() > 1) save (all, s.sheet.title.isNotEmpty() ? juce::File::createLegalFileName (s.sheet.title) : String ("Song")); return written;
}

// How long the longest sent clip runs past its pattern, in frames.
static juce::int64 overhang (const Song& s, double rate)
{
    double most = 0;
    for (size_t t = 0; t < kTracks; ++t) if (s.tracks[t].overflow == ovSend && s.tracks[t].sendTo == 0)
        for (auto& p : s.patterns) for (auto& c : p->tracks[t].clips) most = std::max (most, (c.endLine() - p->lines) * samplesPerLine (s, rate) / s.tracks[t].twinRatio (s.bpm));
    return (juce::int64) std::min (most, rate * 600);
}

int exportFiles (const Song& whole, const juce::File& folder, double rate, const ExportJob& job, const std::function<void (String)>& progress)
{
    folder.createDirectory(); int written = 0; auto write = [&job] (const juce::File& f, const juce::AudioBuffer<float>& b, double r) { const double to = job.to > 0 ? job.to : r; return writeWav (f, std::abs (to - r) < 0.5 ? b : wave::toRate (b, r, to), to, job.bits); }; auto want = [&job] (int t) { return job.tracks.empty() || std::find (job.tracks.begin(), job.tracks.end(), t) != job.tracks.end(); }; bool all = true; for (int t : whole.layout) all &= want (t);
    std::vector<std::pair<String, std::vector<int>>> parts; if (job.patterns.empty()) parts.push_back ({ {}, whole.order }); else if (job.each) for (int k : job.patterns) parts.push_back ({ " - Pattern " + String (k + 1), { k } }); else parts.push_back ({ {}, job.patterns });
    for (auto& [suffix, order] : parts)
    {
        Song s (whole); s.order = order; const auto frames = (juce::int64) (songLines (s) * samplesPerLine (s, rate)); auto say = [&] (const String& n) { if (progress) progress ("Writing " + n + suffix); };
        auto render = [&] (std::shared_ptr<Song> song, int channels = 2) // echoes and reverb ring out past the end, then the silence is cut
        {
            auto b = renderOffline (song, rate, true, 0, frames, usesTails (*song) ? (juce::int64) (rate * 12) + overhang (*song, rate) : 0, channels); int end = b.getNumSamples(); while (end - 1024 > (int) frames && b.getMagnitude (end - 1024, 1024) < 1.0e-4f) end -= 1024; b.setSize (channels, end, true); return b;
        };
        if (job.mix)
        {
            auto m = std::make_shared<Song> (s); if (! all) for (int t = 0; t < kTracks; ++t) if (! want (t)) m->tracks[(size_t) t].mute = true; say ("the mix"); if (write (folder.getChildFile ("00 Mix" + suffix + ".wav"), render (m), rate)) ++written;
            bool behind = false; for (int t : s.layout) if (want (t)) { behind |= s.tracks[(size_t) t].params[pSurround] > 0; for (auto& p : s.patterns) for (auto& q : p->tracks[(size_t) t].curves[pSurround]) behind |= q.v > 0; } if (behind && write (folder.getChildFile ("00 Mix 5.1" + suffix + ".wav"), render (m, 6), rate)) ++written; // left, right, centre, sub, left and right surround
        }
        if (job.stems) for (int t : s.layout) if (want (t)) for (int half = job.split ? 0 : -1; half < (job.split ? 2 : 0); ++half)
        {
            auto c = std::make_shared<Song> (s); for (int k = 0; k < kTracks; ++k) { c->tracks[(size_t) k].solo = false; if (k != t) { if (! c->tracks[(size_t) k].mute) c->ghosts |= 1u << k; c->tracks[(size_t) k].mute = true; } } for (auto& g : c->groups) g.solo = false; auto& tr = c->tracks[(size_t) t]; if (half == 0) tr.audio = false; if (half == 1) tr.triggers = false; if (! job.tracks.empty()) tr.mute = false; // you asked for it by name
            if (job.dry) { for (int k = 0; k < kPaths; ++k) tr.fx[(size_t) k].clear(); tr.group = -1; c->master.fx.clear(); } const auto name = safeName (s.posOf (t), s.tracks[(size_t) t].name) + (half == 0 ? " grid" : half == 1 ? " twinlane" : ""); say (name); auto b = render (c); if (b.getMagnitude (0, b.getNumSamples()) > 1.0e-5f && write (folder.getChildFile (name + suffix + ".wav"), b, rate)) ++written;
        }
        if (job.midi) { say ("MIDI"); if (suffix.isEmpty()) written += exportMidi (s, folder, midiPerTrack, job.tracks); else written += exportMidi (s, folder.getChildFile ("MIDI" + suffix), midiPerTrack, job.tracks); }
    }
    return written;
}
int exportStems (const Song& s, const juce::File& folder, double rate) { return exportFiles (s, folder, rate, {}); }

InstPtr makeInstrument (SamplePtr s)
{
    auto i = std::make_shared<Instrument>();
    i->name = s->name; i->sample = std::move (s);
    return i;
}

std::vector<int> findTransients (const SampleData& s, size_t most)
{
    // Energy rise between short frames, with a minimum gap of 45 ms.
    const int hop = std::max (32, (int) (s.rate * 0.004)), frames = s.length() / hop;
    std::vector<float> e ((size_t) std::max (frames, 1));
    for (int f = 0; f < frames; ++f) e[(size_t) f] = std::log (1.0e-4f + s.audio.getRMSLevel (0, f * hop, hop));
    std::vector<int> out { 0 };
    for (int f = 2; f < frames; ++f)
    {
        const float rise = e[(size_t) f] - std::min (e[(size_t) f - 1], e[(size_t) f - 2]);
        if (rise > 0.9f && e[(size_t) f] > -5.0f && f * hop - out.back() > s.rate * 0.045 && out.size() < most) out.push_back (std::max (0, (f * hop) - hop / 2));
    }
    return out;
}

// The spectrum in bands from low to high, on a scale of loudness, and how much of it rises from one moment to the next. A soft hat over a loud
// kick shows up in the top bands even though the sound as a whole does not get louder.
std::vector<Hit> findHits (const SampleData& s)
{
    constexpr int order = 9, size = 1 << order, bands = 24; const int n = s.length(), hop = std::max (32, (int) (s.rate * 0.003)); std::vector<Hit> out; if (n < size) return { { 0, 1 } };
    const int frames = (n + size / 2) / hop; juce::dsp::FFT fft (order); std::vector<float> win (size), b (size * 2), mono ((size_t) n); juce::dsp::WindowingFunction<float>::fillWindowingTables (win.data(), size, juce::dsp::WindowingFunction<float>::hann, false);
    for (int c = 0; c < s.audio.getNumChannels(); ++c) juce::FloatVectorOperations::addWithMultiply (mono.data(), s.audio.getReadPointer (c), 1.0f / (float) s.audio.getNumChannels(), n); const auto top = juce::FloatVectorOperations::findMinAndMax (mono.data(), n); const float peak = std::max (-top.getStart(), top.getEnd()); if (peak < 1.0e-5f) return { { 0, 1 } };
    std::array<int, bands + 1> edge {}; for (int k = 0; k <= bands; ++k) edge[(size_t) k] = std::max (k + 1, (int) std::lround (std::pow (size / 2.0, (double) (k + 1) / (bands + 1)))); std::vector<std::array<float, bands>> e ((size_t) frames);
    for (int f = 0; f < frames; ++f)
    {
        const int a = f * hop - size / 2; for (int i = 0; i < size; ++i) b[(size_t) i] = a + i >= 0 && a + i < n ? mono[(size_t) (a + i)] / peak * win[(size_t) i] : 0.0f; std::fill (b.begin() + size, b.end(), 0.0f); fft.performFrequencyOnlyForwardTransform (b.data());
        for (int k = 0; k < bands; ++k) { float m = 0; const int lo = edge[(size_t) k], hi = std::min (size / 2, std::max (lo + 1, edge[(size_t) k + 1])); for (int i = lo; i < hi; ++i) m += b[(size_t) i] * b[(size_t) i]; e[(size_t) f][(size_t) k] = std::log1p (std::sqrt (m) * 4); }
    }
    std::vector<float> rise ((size_t) frames, 0.0f); for (int f = 0; f < frames; ++f) for (int k = 0; k < bands; ++k) rise[(size_t) f] += std::max (0.0f, e[(size_t) f][(size_t) k] - (f >= 3 ? std::max (e[(size_t) f - 3][(size_t) k], f >= 4 ? e[(size_t) f - 4][(size_t) k] : 0.0f) : 0.0f));
    float most = 1.0e-6f; for (float x : rise) most = std::max (most, x); const int near = std::max (2, (int) (0.02 * s.rate / hop)), wide = std::max (4, (int) (0.1 * s.rate / hop));
    for (int f = 0; f < frames; ++f)
    {
        bool top2 = rise[(size_t) f] > most * 0.01f; for (int k = std::max (0, f - near); k <= std::min (frames - 1, f + near) && top2; ++k) top2 = rise[(size_t) k] < rise[(size_t) f] || (rise[(size_t) k] == rise[(size_t) f] && k >= f); if (! top2) continue;
        std::vector<float> around; for (int k = std::max (0, f - wide); k <= std::min (frames - 1, f + wide); ++k) around.push_back (rise[(size_t) k]); std::nth_element (around.begin(), around.begin() + (long) around.size() / 2, around.end()); const float how = (rise[(size_t) f] - around[around.size() / 2] * 1.5f) / most; if (how <= 0.01f) continue;
        // the exact place: where the change from one sample to the next, which is what a hit adds, first grows clearly
        const int from = std::max (1, f * hop - size / 2), to = std::min (n, f * hop + size / 4), step = 16; std::vector<float> m; for (int i = from; i + step <= to; i += step) { float x = 0; for (int k = i; k < i + step; ++k) x = std::max (x, std::abs (mono[(size_t) k] - mono[(size_t) k - 1])); m.push_back (x); }
        int at = std::max (0, f * hop - size / 4); if (m.size() > 4) { float before = 0, high = 0; size_t hi = 0; for (size_t k = 0; k < m.size(); ++k) if (m[k] > high) { high = m[k]; hi = k; } before = high; for (size_t k = 0; k <= hi; ++k) before = std::min (before, m[k]); const float over = before + (high - before) * 0.25f; size_t k = hi; while (k > 0 && m[k - 1] > over) --k; at = from + (int) k * step; }
        for (int k = 0; k < (int) (0.001 * s.rate) && at - k > 1; ++k) if ((mono[(size_t) (at - k)] >= 0) != (mono[(size_t) (at - k) - 1] >= 0) || std::abs (mono[(size_t) (at - k)]) < peak * 0.002f) { at -= k; break; } // begin where the wave crosses zero
        float loud = 0; for (int k = at; k < std::min (n, at + (int) (0.03 * s.rate)); ++k) loud = std::max (loud, std::abs (mono[(size_t) k]) / peak);
        if (! out.empty() && at - out.back().at < s.rate * 0.02) { if (how > out.back().how) out.back() = { at, how, loud }; continue; } // one hit
        const bool ripple = ! out.empty() && at - out.back().at < s.rate * 0.05 && how < out.back().how * 0.7f; out.push_back ({ at, ripple ? how * 0.08f : how, loud }); // right behind a stronger one it is most likely the way that one rings
    }
    if (out.empty() || out.front().at > s.rate * 0.03) out.insert (out.begin(), Hit { 0, 1 }); else out.front() = { 0, 1 }; return out;
}
std::vector<int> pickHits (const std::vector<Hit>& all, float sens)
{
    const float less = 1 - juce::jlimit (0.0f, 1.0f, sens), over = 0.6f * std::pow (less, 5.5f) + 0.09f * less + 0.01f, byLevel = std::max (0.0f, 1 - 2 * sens); std::vector<Hit> v; for (auto& h : all) if (h.at == 0 || h.how * std::pow (h.loud, byLevel) >= over) v.push_back (h);
    if ((int) v.size() > kMaxSlices) { std::stable_sort (v.begin() + 1, v.end(), [] (auto& a, auto& b) { return a.how > b.how; }); v.resize ((size_t) kMaxSlices); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.at < b.at; }); } // no key left for the faintest
    std::vector<int> out; for (auto& h : v) out.push_back (h.at); return out;
}
int layHits (PatternTrack& t, int lines, int col, int inst, const Instrument& in, double steps)
{
    if (! in.sample || in.slices.empty() || steps <= 0) return 0; for (int l = 0; l < lines; ++l) for (int c = col; c < std::min (kCols, col + 2); ++c) if (c == col || t.cell (l, c).inst == inst) t.cell (l, c) = {};
    int n = 0; const double len = in.sample->length(); for (int turn = 0; turn * steps < lines; ++turn) for (size_t s = 0; s < in.slices.size() && (int) s < kMaxSlices; ++s)
    {
        const long at = std::lround ((turn * steps + in.slices[s] / len * steps) * 256), near = (at + 6) / 256 * 256, on = near > at ? near : at; const int line = (int) (on / 256); if (line >= lines) break; int c = col; while (c < kCols && ! t.cell (line, c).empty()) ++c; if (c >= kCols) continue; t.cell (line, c) = { kSliceBase + (int) s, inst, -1, (int) (on % 256) }; ++n; // two within a step: side by side
    }
    return n;
}

std::shared_ptr<Song> starterSong (bool demo)
{
    auto s = std::make_shared<Song>();
    s->bpm = 170;
    for (auto& t : s->tracks) { t.overflow = ovSend; t.stretch = stSmooth; } // new songs: long audio runs on into the next block
    if (! demo) { s->layout = { 0 }; s->instruments = { makeSynth (0) }; return s; }
    s->layout = { 0, 1, 2, 3, 4 };

    // The demo is played by the modular synth throughout.
    enum { bass = 1, kick = 8, snare = 9, hat = 10 };
    s->instruments = { makeSynth (kick), makeSynth (snare), makeSynth (hat), makeSynth (bass) };
    const char* names[] = { "Kick", "Snare", "Hat", "Bass" };
    for (int i = 0; i < 4; ++i) { s->tracks[(size_t) i].name = names[i]; s->tracks[(size_t) i].params[pVolume] = 0.54f; }
    s->tracks[4].name = "Guitar";
    { auto& g = s->groups[0]; g.used = true; g.name = "Drums"; for (size_t i = 0; i < 3; ++i) s->tracks[i].group = 0; }

    auto p = std::make_shared<Pattern> (64);
    auto put = [&] (int t, int l, int n, int v = -1) { p->tracks[(size_t) t].cell (l, 0) = { n, t, v, 0 }; };
    for (int b = 0; b < 64; b += 16)
    {
        for (int l : { 0, 2, 10, 11 }) put (0, b + l, 60);
        for (int l : { 4, 12 }) put (1, b + l, 60, 110);
        for (int l : { 7, 9, 15 }) put (1, b + l, 60, 34);
        for (int l = 0; l < 16; l += 2) put (2, b + l, 60, l % 4 ? 50 : 90);
        for (int l : { 0, 3, 6, 10, 13 }) put (3, b + l, std::array<int, 4> { 36, 36, 39, 34 }[(size_t) (b / 16)] + (l == 6 ? 12 : 0));
    }
    p->tracks[1].fx[31] = { 'R', 6 }; p->tracks[1].fx[62] = { 'R', 3 }; p->tracks[1].fx[63] = { 'R', 8 };
    p->tracks[2].fx[14] = { 'R', 4 }; for (int l = 3; l < 64; l += 8) { put (2, l, 60, 60); p->tracks[2].fx[(size_t) l] = { 'Y', 0x90 }; }
    s->tracks[2].num = 3; s->tracks[2].den = 2; s->tracks[2].sync = false;
    s->tracks[3].params[pReso] = 0.45f;
    p->tracks[3].curves[pCutoff] = { { 0, 0.42f }, { 30, 0.78f }, { 32, 0.4f }, { 56, 0.9f }, { 63, 0.5f } };
    // Effects: driven bass, crushed hats, snares split into a crushed parallel path, and single
    // snare hits thrown into a delay that sits on a return shared by every lane.
    auto add = [&] (int t, int c, int type, bool wet = false) -> FxSlot& { auto& ch = s->chain (t, c); ch.push_back (makeFx (type, s->newFx (type), wet)); return ch.back(); };
    s->tracks[3].params[pVolume] = 0.43f; add (3, 0, fxDrive).v[0] = 0.3f;
    { auto& x = add (2, 0, fxCrush); x.v[0] = 0.25f; x.v[1] = 0.25f; }
    { auto& x = add (1, 0, fxSend); x.target = 1; x.v[kMix] = 0.5f; }
    { auto& x = add (1, 1, fxCrush); x.v[0] = 0.8f; x.v[1] = 0.45f; } add (1, 1, fxComp);
    auto& thrown = add (1, 0, fxSend); thrown.target = 3; thrown.v[kMix] = 0;
    p->tracks[1].curves[fxKey (thrown.id, kMix)] = { { 0, 0 }, { 27.9, 0 }, { 28, 0.7f }, { 28.9, 0.7f }, { 29, 0 }, { 59.9, 0 }, { 60, 0.7f }, { 60.9, 0.7f }, { 61, 0 } };
    { auto& x = add (0, 3, fxDelay, true); x.v[1] = 0.5f; x.v[3] = 1; } add (0, 3, fxReverb).v[kMix] = 0.25f;
    s->patterns[0] = p;
    // Code clips, from the user's own code clips file. None runs until it is launched.
    s->tracks[0].code.text[0] = "// break\nPpar([\n\tPbind(\\instrument, \\cc_kick, \\dur, 0.25,\n\t\t\\amp, Pseq([1,0,0,0, 0,0,0,0, 0,0,1,0, 0,0,0,0] * 0.7, inf)),\n\tPbind(\\instrument, \\cc_snare, \\dur, 0.25,\n\t\t\\amp, Pseq([0,0,0,0, 1,0,0,0.3, 0,0.3,0,0, 1,0,0,0] * 0.5, inf)),\n\tPbind(\\instrument, \\cc_hat, \\dur, 0.5, \\amp, Pwhite(0.08, 0.2))\n])";
    s->tracks[3].code.text[0] = "// root bass\nPbind(\\instrument, \\cc_bass, \\scale, Scale.minor, \\octave, 3,\n\t\\degree, Pseq([0, 0, 2, 0, 5, 4], inf),\n\t\\dur, Pseq([0.75, 0.75, 0.5, 1, 0.5, 0.5], inf),\n\t\\amp, 0.35)";
    s->tracks[3].code.text[1] = "// random walk\nPbind(\\instrument, \\cc_bass, \\scale, Scale.minor, \\octave, 3,\n\t\\degree, Pbrown(-3, 7, 2),\n\t\\dur, Prand([0.25, 0.5], inf), \\amp, 0.35)";
    s->tracks[4].code.text[0] = "// slow chords\nPbind(\\instrument, \\cc_pad, \\scale, Scale.minor, \\octave, 4,\n\t\\degree, Pseq([[0, 2, 4, 6], [5, 7, 9, 11]], inf),\n\t\\dur, 8, \\legato, 0.9, \\amp, 0.08)";
    s->tracks[4].code.text[1] = "// drone (a synth function)\n{\n\tvar f = 55 * [1, 1.005];\n\tLPF.ar(Saw.ar(f), SinOsc.kr(0.1).exprange(200, 1200)) * 0.12\n}";
    s->tracks[4].code.text[(size_t) kFxRow] = "// reverb\n{ |in| FreeVerb2.ar(in[0], in[1], 0.4, 0.8, 0.4) }";
    return s;
}
} // namespace tl
