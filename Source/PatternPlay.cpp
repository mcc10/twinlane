#include "Processor.h"
#include "Patterns.h"
#include "Tracks.h"
using namespace tl; using juce::String;

// The program's side of the Patterns window: which documents play, on what, and recording them. The window itself is in Terminal.cpp.
static const char* const kFull = "Twelve patterns play already. Stop one first";
int Processor::patternOf (const String& doc) const { for (int i = 0; i < PatternRack::kPats; ++i) if (playing[(size_t) i].on && playing[(size_t) i].doc.name == doc) return i; return -1; }
int Processor::patternState (const String& doc) const { const int i = patternOf (doc); if (i < 0) return PatternRack::stopped; const auto& x = playing[(size_t) i]; if (! x.doc.lang.isEmpty()) return x.error.isNotEmpty() ? PatternRack::broken : x.waits ? PatternRack::armed : engine.patterns->state[(size_t) i].load(); return x.waits ? PatternRack::queued : code.patternIs[(size_t) i]; }
String Processor::patternError (const String& doc) const { const int i = patternOf (doc); return i < 0 ? String() : playing[(size_t) i].doc.lang.isEmpty() ? code.patternError[(size_t) i] : playing[(size_t) i].error; }
juce::uint32 Processor::patternBangs (const String& doc) const { const int i = patternOf (doc); return i < 0 ? 0 : engine.patterns->bangs[(size_t) i].load(); }
int Processor::patternChannel (const Song::CodeText& d) const { return model.has (d.channel) ? d.channel : model.layout.front(); }
double Processor::clockBpm (int channel) const { return channel != kMaster && model.has (channel) && engine.trackBpm[(size_t) channel] > 1 ? engine.trackBpm[(size_t) channel].load() : engine.linesPerSample > 0 ? engine.linesPerSample * rate() * 60 / model.lpb : model.bpm; }

std::shared_ptr<PatchCore> Processor::buildPattern (const Song::CodeText& d, String& error)
{
    const auto* l = patchLanguage (d.lang); if (l == nullptr || ! l->makePattern) { error = "This version of Twinlane has no patterns in that language"; return nullptr; }
    auto p = l->makePattern (d.text, rate()); if (p->broken) { error = p->problem; return nullptr; } if (! l->makeBlock) for (size_t k = 0; k < p->knobs.size(); ++k) p->set ((int) k, p->knobs[k].start); return p;
}
void Processor::setPattern (const Song::CodeText& d)
{
    const int i = patternOf (d.name); if (i < 0) return; const auto& q = d.setup; auto& to = engine.patterns->set[(size_t) i]; const int c = patternChannel (d), clock = model.has (q.clock) ? q.clock : kMaster; playing[(size_t) i].doc.setup = q; playing[(size_t) i].doc.channel = d.channel;
    to.to = c; to.inst = q.inst; to.clock = clock; to.ratio = (float) q.speed(); to.bangEvery = std::max (0.0f, q.bang); to.bangFrom = model.has (q.bangFrom) ? q.bangFrom : -1; if (d.lang.isEmpty()) code.setPattern (i, c, clock, q.speed(), std::max (0.0f, q.bang));
}
// how: at the next bar while the song plays, at once, or only made ready for when the song starts.
String Processor::playPattern (const Song::CodeText& d, PatternHow how, bool bangToo)
{
    int i = patternOf (d.name); if (i < 0) for (int k = 0; k < PatternRack::kPats && i < 0; ++k) if (! playing[(size_t) k].on) i = k; if (i < 0) return kFull; auto& x = playing[(size_t) i]; std::shared_ptr<PatchCore> core;
    if (d.lang.isNotEmpty()) { String e; core = buildPattern (d, e); if (! core) { code.note ("ERROR in " + d.name + ": " + e); if (x.on) x.error = e; else patternTrouble = { d.name, e }; return e; } if (core->problem.isNotEmpty()) code.note (d.name + ": " + core->problem); }
    patternTrouble = {}; const bool moved = x.on && x.doc.lang.isEmpty() != d.lang.isEmpty(); if (moved) { if (x.doc.lang.isEmpty()) code.stopPattern (i); else engine.patterns->stop (i); } x = {}; x.on = true; x.doc = d; auto& to = engine.patterns->set[(size_t) i]; to.muted = false; to.wanted = true; engine.patternLead = true; setPattern (d);
    if (d.lang.isEmpty()) { x.waits = true; x.how = how; x.bangToo = bangToo; if (code.state != CodeBridge::ready && code.state != CodeBridge::starting) { if (code.state == CodeBridge::failed) code.shutdown(); startCode(); } patternTick(); return {}; }
    engine.useBlocks (true); x.waits = how == patternWaits; if (! x.waits) { x.core = core; engine.patterns->launch (i, core, how == patternNow ? 0 : code.quantBars, bangToo); } patternTick(); return {};
}
void Processor::stopPattern (const String& doc)
{
    bool any = false; for (int i = 0; i < PatternRack::kPats; ++i) { auto& x = playing[(size_t) i]; if (! x.on || (doc.isNotEmpty() && x.doc.name != doc)) { any |= x.on; continue; } auto& to = engine.patterns->set[(size_t) i]; to.wanted = false; to.muted = true; engine.patterns->letGo |= 1u << i; engine.patterns->stop (i); if (x.doc.lang.isEmpty()) code.stopPattern (i); x = {}; } engine.patternLead = any;
}
void Processor::bangPattern (const Song::CodeText& d)
{
    const int i = patternOf (d.name); const float wait = std::max (0.0f, -d.setup.bang); if (i < 0 || playing[(size_t) i].waits) { playPattern (d, wait > 0 ? patternNextBar : patternNow, true); return; } if (d.lang.isEmpty()) code.bangPattern (i, wait); else engine.patterns->bang (i, wait);
}
void Processor::patternTick()
{
    if (! code.onPatternBang) code.onPatternBang = [this] (int i) { ++engine.patterns->bangs[(size_t) i]; }; engine.patterns->tidy(); if (patternsOf != songsOpened) { patternsOf = songsOpened; stopPattern(); patternRecord = {}; engine.patternRecord.phase = 0; engine.patternRecord.tape = 0; }
    if (patternRate != rate()) { if (patternRate > 0) for (int i = 0; i < PatternRack::kPats; ++i) if (auto x = playing[(size_t) i]; x.on && x.doc.lang.isNotEmpty()) { playing[(size_t) i] = {}; playPattern (x.doc, engine.playing ? patternNextBar : x.waits ? patternWaits : patternNow, false); } patternRate = rate(); }
    for (int i = 0; i < PatternRack::kPats; ++i)
    {
        auto& x = playing[(size_t) i]; if (! x.on) continue; for (auto& d : model.master.patterns) if (d.name == x.doc.name && d.lang == x.doc.lang) { setPattern (d); break; }
        if (x.doc.lang.isEmpty()) { if (! x.waits && code.state == CodeBridge::starting) { x.waits = true; x.how = patternNextBar; x.bangToo = false; } if (x.waits && code.state == CodeBridge::ready) { x.waits = false; setPattern (x.doc); code.runPattern (i, x.doc.text, x.how == patternWaits ? 2 : x.how == patternNow ? 1 : 0, x.bangToo); } else if (x.waits && (code.state == CodeBridge::missing || code.state == CodeBridge::failed)) x = {}; continue; }
        if (x.waits && engine.playing) x.waits = false;
        if (! engine.patterns->hasSpare (i) || x.spareOf != x.doc.text) { x.spareOf = x.doc.text; String e; if (auto c = buildPattern (x.doc, e)) { engine.patterns->keepSpare (i, c); } } // ready for when the song starts
        if (x.core) { const auto t = x.core->printed(); if (t.length() < x.heard) x.heard = t.length(); else if (t.length() > x.heard) { code.note (t.substring (x.heard)); x.heard = t.length(); } }
    }
    // ---- recording
    auto& r = patternRecord; auto& e = engine.patternRecord; if (r.stage == 0) return;
    if (r.stage == 1) // wait until each of them is ready to go
    {
        for (auto& d : r.docs) { const int i = patternOf (d); if (i < 0 || patternState (d) == PatternRack::broken) { r.says = d + " has a mistake, so nothing was recorded"; for (auto& q : r.docs) if (patternOf (q) >= 0 && patternState (q) == PatternRack::armed) stopPattern (q); r.stage = 0; e.phase = 0; e.tape = 0; sendChangeMessage(); return; } if (playing[(size_t) i].doc.lang.isEmpty() ? playing[(size_t) i].waits || code.patternIs[(size_t) i] == PatternRack::queued : ! engine.patterns->hasSpare (i)) return; }
        prepareTakes(); pushUndo(); e.done = false; e.phase = 1; r.stage = 2; if (! engine.playing) { if (r.whole) { engine.seqPos = 0; engine.songMode = true; } setHushed (false); configureStandalone(); engine.play (0); } sendChangeMessage(); return;
    }
    if (r.stage == 2 && e.done.exchange (false)) { r.stage = 3; r.after = 4; return; } if (r.stage != 3 || --r.after > 0) return; // the last of its sound is on its way
    r.stage = 0; const auto tape = e.tape.exchange (0); for (auto& d : r.docs) stopPattern (d); // the grid plays what was recorded
    edit ([&] (Song& s)
    {
        for (int t : s.layout) { auto& x = s.tracks[(size_t) t]; if ((tape >> t) & 1) x.audio = true; if ((e.notes >> t) & 1) x.triggers = true; }
        for (auto& [pat, t] : r.taped) if (pat < (int) s.patterns.size()) { auto n = std::make_shared<Pattern> (*s.patterns[(size_t) pat]); auto& x = n->tracks[(size_t) t]; x.noTwin = false; for (auto& c : x.cells) if (c.note >= 0) x.noNotes = true; s.patterns[(size_t) pat] = n; } // its notes are in the sound now, so they would be heard twice
    }, false);
    r.says = r.count > 0 ? String (r.count) + (r.count == 1 ? " note" : " notes") + " recorded" : String(); if (! r.taped.empty()) r.says << (r.says.isEmpty() ? "Audio recorded" : ", and audio") << ". The notes are muted there, so that you do not hear both"; if (r.says.isEmpty()) r.says = "Nothing was played, so nothing was recorded"; code.note (r.says); sendChangeMessage();
}
String Processor::recordPatterns (const std::vector<Song::CodeText>& docs)
{
    if (patternRecord.stage != 0) return stopPatternRecord(), String(); if (docs.empty()) return "There is no pattern to record"; patternRecord = {}; auto& r = patternRecord; auto& e = engine.patternRecord; r.whole = docs[0].setup.rounds == 0; const bool rolling = engine.playing || engine.waiting;
    for (auto& d : docs) { if (rolling && patternOf (d.name) >= 0 && patternState (d.name) != PatternRack::broken) { r.docs.push_back (d.name); continue; } if (const auto why = playPattern (d, rolling ? patternNextBar : patternWaits, false); why.isNotEmpty()) return why; r.docs.push_back (d.name); }
    juce::uint32 ids = 0, notes = 0, tape = 0; for (auto& d : docs) { const int c = patternChannel (d); if (d.setup.record & 1) { ids |= 1u << patternOf (d.name); notes |= 1u << c; } if (d.setup.record & 2) tape |= 1u << c; }
    juce::uint32 all = 0; for (auto& d : docs) all |= 1u << patternOf (d.name); e.midi = ids; e.ids = all; e.notes = notes; e.tape = tape; e.keep = docs[0].setup.keep; e.left = r.whole ? (int) model.order.size() : docs[0].setup.rounds; r.stage = 1; patternTick(); sendChangeMessage(); return {};
}
void Processor::stopPatternRecord()
{
    auto& r = patternRecord; auto& e = engine.patternRecord; if (r.stage == 1 || (r.stage == 2 && e.phase == 1)) { e.phase = 0; e.tape = 0; r.stage = 0; r.says = {}; sendChangeMessage(); } else if (r.stage == 2) { e.left = 1; r.says = "It stops at the end of this pattern"; sendChangeMessage(); } // the seam stays clean
}
String Processor::patternRecordText() const { const auto& r = patternRecord; const auto& e = engine.patternRecord; return r.stage == 0 ? r.says : r.stage == 1 ? String ("Getting ready") : r.stage == 3 ? String ("Finishing") : e.phase == 1 ? String ("Waits for the start of the pattern") : "Recording" + (r.count > 0 ? ": " + String (r.count) + " notes" : String()) + (e.left > 1 ? ", " + String (e.left.load()) + " patterns to go" : String()); }

// A note from a pattern, into the grid.
void Processor::recordMade (const NoteEvent& n)
{
    if (n.pattern >= (int) model.patterns.size() || ! model.has (n.track)) return; auto p = std::make_shared<Pattern> (*model.patterns[(size_t) n.pattern]); auto& pt = p->tracks[(size_t) n.track]; if (n.line >= p->lines) return;
    if (n.kind == NoteEvent::wipe) { std::fill (pt.cells.begin(), pt.cells.end(), Cell()); std::fill (pt.fx.begin(), pt.fx.end(), Fx()); pt.noNotes = false; pt.loop = {}; }
    else
    {
        const auto ip = n.inst >= 0 && n.inst < (int) model.instruments.size() ? model.instruments[(size_t) n.inst] : nullptr; bool holds = ip && ip->stopsOnRelease(); if (holds && ip->rack) { const int k = ip->rack->padFor (n.note); holds = k >= 0 && ip->rack->pads[(size_t) k].mode == padGate; } const float len = holds ? std::max (0.05f, n.len) : 0.0f; // one-shots ring out by themselves
        if (n.kind == NoteEvent::ends) { if (! holds) return; bool found = false; for (int c = 0; c < kCols && ! found; ++c) if (auto& x = pt.cell (n.line, c); x.note == n.note && x.delay == n.delay && x.step.len <= 0) { x.step.len = len; found = true; } if (! found) return; }
        else
        {
            const int cols = model.tracks[(size_t) n.track].cols; int c = -1; for (int k = 0; k < cols && c < 0; ++k) if (const auto& x = pt.cell (n.line, k); x.note == n.note && std::abs (x.delay - n.delay) < 48) c = k;
            auto busy = [&] (int k) { if (pt.cell (n.line, k).note != kEmpty) return true; const double at = n.line + n.delay / 256.0; for (int l = n.line - 1; l >= 0; --l) if (const auto& x = pt.cell (l, k); x.note != kEmpty) return x.note >= 0 && x.step.len > 0 && l + x.delay / 256.0 + x.step.len > at + 0.02; return false; }; // a note that still sounds keeps its column
            for (int k = 0; k < cols && c < 0; ++k) if (! busy (k)) c = k; if (c < 0 && cols < kCols) { c = cols; addColumn (n.track); } if (c < 0) c = pt.columnFor (n.line, n.note, n.delay, cols);
            Cell x { n.note, n.inst, n.vel, n.delay }; x.step.len = len; pt.cell (n.line, c) = x; ++patternRecord.count;
        }
    }
    model.patterns[(size_t) n.pattern] = p; publish();
}
