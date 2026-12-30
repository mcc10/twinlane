#include "Signals.h"
#include "ProjectIO.h"
#include "SynthLibrary.h"
#include "Engine.h"
#include "Blocks.h"
#include "Patterns.h"

namespace tl
{
static inline float hermite (const float* d, int len, double pos)
{
    const int i = (int) pos;
    const float f = (float) (pos - i);
    auto at = [&] (int k) { return k < 0 || k >= len ? 0.0f : d[k]; };
    const float a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
    const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c);
    return ((c3 * f + c2) * f + c1) * f + b;
}

static bool runsOver (const Clip&, int len);

Engine::~Engine() = default;
Engine::Engine() : blocks (std::make_unique<BlockRack>()), patterns (std::make_unique<PatternRack>()) { for (auto& x : padMap) x = -1; for (auto& x : partRow) x = -1; for (auto& x : partNext) x = kNoPart; for (auto& x : listenOn) x = -1; padScratch.ensureSize (8192); setSong (std::make_shared<Song>()); std::swap (graph, pending); hasPending = false; song = graph->song; prepare (44100, 512); }

void Engine::prepare (double newRate, int block)
{
    const bool changed = newRate != rate;
    {
        const juce::ScopedLock sl (buildLock);
        rate = newRate; block = std::max (block, 16);
        for (auto& l : lfoState) { l.now.assign ((size_t) block / 32 + 2, l.value); l.depth.assign (l.now.size(), 0.0f); } work.setSize (2, block); guitarIn.setSize (2, block); twinFade.setSize (2, block); post.setSize (2, block); tapWork.setSize (kTaps * 2, block); tapWork.clear(); unheard.setSize (2, block); for (auto& b : sends) { b.setSize (2, block); b.clear(); } for (auto& b : groupBus) { b.setSize (4, block); b.clear(); }
        for (auto& t : tracks)
        {
            t.filter.rate = newRate; t.filter.reset(); t.space.prepare (newRate);
            for (auto& v : t.voices) v.active = false;
            for (auto& v : t.synths) v.prepare (newRate); t.guitar.prepare (newRate); t.ear.prepare (newRate); t.keyEar.prepare (newRate); t.pickedNote = -1;
            for (auto& x : t.tails) x.on = false;
        }
        for (auto& [id, d] : devices) { d->prepare (newRate); d->fresh = true; }
        if (changed) { irs.clear(); twins = nullptr; }
    }
    if (changed && latest) setSong (latest); // impulse responses depend on the rate
}

// A plug-in effect. The engine works in small pieces of any size; this gathers them into blocks of 64, which costs 64 samples
// of delay on top of the plug-in's own. The other tracks are held back by as much (see Graph::lines).
struct PlugDevice : Device
{
    std::shared_ptr<PluginBox> box; float in[2][PluginBox::kBlock] {}, out[2][PluginBox::kBlock] {}; int at = 0, knobs = 0, wait; std::vector<float> dry[2]; size_t d = 0;
    explicit PlugDevice (std::shared_ptr<PluginBox> b) : box (std::move (b)), wait (box->latency()) { for (auto& x : dry) x.assign ((size_t) (wait + PluginBox::kBlock), 0.0f); }
    void prepare (double) override {} void reset() override { std::memset (in, 0, sizeof in); std::memset (out, 0, sizeof out); }
    void process (float* l, float* r, int n, const float* v, const Context& cx) override
    {
        for (int k = 0; k < knobs; ++k) if (const float x = v[plugSlot (k)]; std::abs (x - box->sent[(size_t) k].load()) > 1.0e-5f) { box->sent[(size_t) k] = x; box->set (k, x); }
        for (int i = 0; i < n; ++i)
        {
            const float m = cx.sendFrom + (cx.sendTo - cx.sendFrom) * (float) (i + 1) / (float) n; in[0][at] = l[i]; in[1][at] = r[i]; std::swap (l[i], dry[0][d]); std::swap (r[i], dry[1][d]); if (++d >= dry[0].size()) d = 0; l[i] += m * (out[0][at] - l[i]); r[i] += m * (out[1][at] - r[i]);
            if (++at == PluginBox::kBlock) { at = 0; std::memcpy (out, in, sizeof out); box->run (out[0], out[1], cx.bpm, cx.beat, cx.playing); for (auto& c : out) if (! (juce::FloatVectorOperations::findMaximum (c, PluginBox::kBlock) < 40.0f)) std::memset (c, 0, sizeof c); }
        }
    }
};
// Pairs every effect slot with its sound memory. Memory follows the slot id, so moving or
// editing an effect does not interrupt it.
void Engine::buildGraph (Graph& g)
{
    std::map<int, std::shared_ptr<Device>> used; std::vector<SamplePtr> usedIr;
    auto build = [&] (const FxChain& chain, std::vector<Node>& out)
    {
        for (auto& s : chain)
        {
            Node n { &s, nullptr, nullptr };
            if (auto it = devices.find (s.id); it != devices.end() && it->second && it->second->type == s.type) n.dev = it->second; else { n.dev = makeDevice (s.type, rate); if (auto* l = dynamic_cast<Looper*> (n.dev.get()); l && s.ir) l->load (*s.ir); }
            if (auto l = std::dynamic_pointer_cast<Looper> (n.dev)) { l->leader = g.loops.empty(); g.loops.push_back ({ s.id, l }); }
            if (s.type == fxPlugin && shelf != nullptr && s.plugin) if (auto b = shelf->box (s.id)) { auto was = std::dynamic_pointer_cast<PlugDevice> (n.dev); if (! was || was->box != b || was->wait != b->latency()) { was = std::make_shared<PlugDevice> (b); was->type = s.type; } was->knobs = std::min (kPlugKnobs, (int) s.plugin->knobs.size()); n.dev = was; }
            if (n.dev) used[s.id] = n.dev;
            if (s.type == fxCab && s.ir && s.ir->length() > 0)
            {
                for (auto& [k, v] : irs) if (k == s.ir) n.ir = v;
                if (! n.ir) { n.ir = CabIR::make (*s.ir, rate); irs.emplace_back (s.ir, n.ir); }
                usedIr.push_back (s.ir);
            }
            out.push_back (std::move (n));
        }
    };
    for (size_t t = 0; t < kTracks; ++t) for (size_t c = 0; c < kPaths; ++c) build (g.song->tracks[t].fx[c], g.lanes[t][c]);
    std::map<int, std::shared_ptr<NoteStage>> stages; for (size_t t = 0; t < kTracks; ++t) for (auto& x : g.song->tracks[t].fx[kPaths]) { auto& m = stages[x.id]; if (const auto it = noteStages.find (x.id); it != noteStages.end() && it->second->type == x.type) m = it->second; else m = std::make_shared<NoteStage> (x.type); g.notes[t].push_back ({ &x, m }); } noteStages = std::move (stages);
    for (size_t c = 0; c < kReturns; ++c) build (g.song->returns[c].fx, g.returns[c]);
    for (size_t c = 0; c < kGroups; ++c) build (g.song->groups[c].fx, g.groups[c]);
    build (g.song->master.fx, g.master);
    for (auto& [c, x] : g.song->padFx) { const int slot = (c - kPadChain) / 64, pad = (c - kPadChain) % 64; if (x.empty() || g.pads.size() >= (size_t) kPadBuses || slot >= (int) g.song->instruments.size() || ! g.song->instruments[(size_t) slot] || ! g.song->instruments[(size_t) slot]->rack) continue; g.pads.push_back ({ slot, pad, {} }); build (x, g.pads.back().nodes); }
    // Side-chains. A drum pad that is listened to is put together apart from the others, like one with effects of its own.
    auto hears = [&] (const FxSlot& x, std::vector<int>* who) { if (! hasEar (x.type) || x.ear < 0) return; if (who) who->push_back (x.ear); if (g.tapOf (x.ear) >= 0 || g.taps.size() >= (size_t) kTaps) return; g.taps.push_back (x.ear); if (x.ear >= kEarPad) { const int slot = (x.ear - kEarPad) / 64, pad = (x.ear - kEarPad) % 64; if (slot < (int) g.song->instruments.size() && g.song->instruments[(size_t) slot] && g.song->instruments[(size_t) slot]->rack && g.pads.size() < (size_t) kPadBuses && std::none_of (g.pads.begin(), g.pads.end(), [&] (auto& b) { return b.slot == slot && b.pad == pad; })) g.pads.push_back ({ slot, pad, {} }); } };
    for (int t : g.song->layout) for (int c = 0; c < kPaths; ++c) for (auto& x : g.song->tracks[(size_t) t].fx[(size_t) c]) hears (x, &g.ears[(size_t) t]);
    for (auto& b : g.song->groups) for (auto& x : b.fx) hears (x, nullptr); for (auto& b : g.song->returns) for (auto& x : b.fx) hears (x, nullptr); for (auto& x : g.song->master.fx) hears (x, nullptr);
    for (size_t k = 0; k < g.pads.size(); ++k) for (size_t i = 0; i < g.pads[k].nodes.size(); ++i) hears (*g.pads[k].nodes[i].slot, &g.padEars[k]);
    for (int t = 0; t < kTracks; ++t) { auto& to = g.incoming[(size_t) t]; if (const auto& tr = g.song->tracks[(size_t) t]; tr.overflow != ovStay && (tr.overflow == ovWrap || tr.sendTo > 0)) for (int k = 0; k < (int) g.song->patterns.size(); ++k) to.push_back (arrivals (*g.song, t, k)); }
    for (int t : g.song->layout) for (auto& p : g.song->patterns) g.speedy[(size_t) t].push_back (p->tracks[(size_t) t].hasSpeed());
    std::map<SamplePtr, std::shared_ptr<const std::vector<int>>> found; bool moved = false;
    for (int t : g.song->layout)
    {
        const auto& tr = g.song->tracks[(size_t) t];
        auto look = [&] (const Clip& c)
        {
            moved |= tr.stretch != stTape || tr.twinStay || c.pitch != 0; if (tr.stretch != stDrums || ! c.sample || found.count (c.sample)) return;
            auto& h = found[c.sample]; if (const auto old = hits.find (c.sample); old != hits.end()) h = old->second; else h = std::make_shared<std::vector<int>> (findTransients (*c.sample, 1 << 20));
        };
        for (auto& p : g.song->patterns) for (auto& c : p->tracks[(size_t) t].clips) look (c); for (auto& x : tr.code.parts) if (x) if (const auto* c = x->audio()) look (*c);
    }
    hits = std::move (found); for (auto& [s, h] : hits) g.hits[s.get()] = h; if (moved && ! twins) twins = makeTwinPool (rate); g.twins = twins;
    std::vector<std::shared_ptr<const SynthPlan>> kept;
    for (auto& i : g.song->instruments)
    {
        std::shared_ptr<const SynthPlan> plan;
        if (i && i->synth) { for (auto& x : plans) if (x->inst == i) plan = x; if (! plan) plan = makePlan (i); kept.push_back (plan); }
        g.synths.push_back (plan);
    }
    plans = std::move (kept);
    for (auto& i : g.song->instruments) { g.plugs.push_back (i && i->plugin && shelf != nullptr ? shelf->box (i->plugId) : nullptr); g.anyPlug |= g.plugs.back() != nullptr; }
    auto late = [] (const std::vector<Node>& ns) { int n = 0; for (auto& x : ns) if (auto* d = dynamic_cast<PlugDevice*> (x.dev.get()); d && x.slot->on) n += PluginBox::kBlock + d->wait; else if (x.dev && x.slot->on) n += x.dev->late(); return n; }; std::array<int, kTracks> own {};
    for (int t : g.song->layout) { own[(size_t) t] = late (g.lanes[(size_t) t][0]) + (g.song->tracks[(size_t) t].group >= 0 ? late (g.groups[(size_t) g.song->tracks[(size_t) t].group]) : 0); if (g.song->instruments.size() > 0) g.latency = std::max (g.latency, own[(size_t) t]); }
    for (int t : g.song->layout) { auto& l = delayLines_[(size_t) t]; const int need = std::min (g.latency - own[(size_t) t], (int) rate * 2); if (need <= 0) l = nullptr; else if (! l || (int) l->l.size() != need) { l = std::make_shared<Graph::Line>(); l->l.assign ((size_t) need, 0.0f); l->r = l->l; } g.lines[(size_t) t] = l; }
    g.latency += late (g.master); lastLatency = g.latency;
    g.loopKeys = loopKeys; loopList = g.loops; devices = std::move (used);
    std::erase_if (irs, [&] (auto& x) { return std::find (usedIr.begin(), usedIr.end(), x.first) == usedIr.end(); });
}

void Engine::setSong (SongPtr s)
{
    const juce::ScopedLock bl (buildLock);
    auto hold = [this] (std::shared_ptr<const void> p)
    {
        for (auto& k : keep) if (k == p) return;
        keep.push_back (std::move (p));
    };
    for (auto& i : s->instruments) if (i) { hold (i); if (i->sample) hold (i->sample); }
    for (size_t t = 0; t < kTracks; ++t)
        if (s->tracks[t].overflow == ovSend && s->tracks[t].sendTo == 0)
            for (auto& p : s->patterns) for (auto& c : p->tracks[t].clips) if (runsOver (c, p->lines)) { hold (c.sample); if (c.warp) hold (c.warp); } // tails outlive their pattern
    auto g = std::make_shared<Graph>(); g->song = s; buildGraph (*g); latest = s;

    GraphPtr old;
    {
        const juce::SpinLock::ScopedLockType sl (swapLock);
        old = std::move (pending); // whatever the audio thread handed back dies here
        pending = std::move (g);
        hasPending = true;
    }
    old.reset();
    keep.erase (std::remove_if (keep.begin(), keep.end(), [] (auto& p) { return p.use_count() == 1; }), keep.end());
}

void Engine::setHost (std::shared_ptr<SynthHost> h)
{
    std::shared_ptr<SynthHost> old; { const juce::SpinLock::ScopedLockType sl (swapLock); old = std::move (nextHost); nextHost = std::move (h); hasNextHost = true; }
}
void Engine::useBlocks (bool on) { if (on == blocksOn) return; blocksOn = on; if (! codeSet) { auto none = std::shared_ptr<CodeSource>(); setCode (none); } }
void Engine::setCode (std::shared_ptr<CodeSource> c)
{
    codeSet = c; if (! c && blocksOn) c = std::make_shared<QuietCode>();
    std::shared_ptr<CodeSource> old;
    { const juce::SpinLock::ScopedLockType sl (swapLock); old = std::move (nextCode); nextCode = std::move (c); hasNextCode = true; }
}

void Engine::dropCode()
{
    std::shared_ptr<CodeSource> old; std::shared_ptr<SynthHost> gone; { const juce::SpinLock::ScopedLockType sl (swapLock); if (! hasNextCode) old = std::move (nextCode); if (! hasNextHost) gone = std::move (nextHost); }
}
void Engine::audition (SamplePtr s, bool again)
{
    auditionLoop = again;
    const juce::ScopedLock bl (buildLock);
    if (s) keep.push_back (s);
    SamplePtr old;
    { const juce::SpinLock::ScopedLockType sl (swapLock); old = std::move (nextClip); nextClip = std::move (s); hasNextClip = true; }
}

int Engine::readCapture (std::vector<float>& l, std::vector<float>& r)
{
    const auto s = capFifo.read (capFifo.getNumReady());
    for (auto [at, n] : { std::pair<int, int> (s.startIndex1, s.blockSize1), std::pair<int, int> (s.startIndex2, s.blockSize2) })
    {
        l.insert (l.end(), capBuf.getReadPointer (0, at), capBuf.getReadPointer (0, at) + n);
        r.insert (r.end(), capBuf.getReadPointer (1, at), capBuf.getReadPointer (1, at) + n);
    }
    return s.blockSize1 + s.blockSize2;
}

void Engine::ensureTakes (int needed, int frames)
{
    for (int i = 0; i < std::min (needed, kTakes); ++i)
    {
        auto* cur = takes[(size_t) i].load();
        if (cur != nullptr && (cur->audio.getNumSamples() >= frames || cur->state != Take::idle)) continue;
        auto t = std::make_unique<Take>();
        t->audio.setSize (2, frames);
        t->audio.clear();
        t->warp.resize ((size_t) (frames / 1024 + 8));
        takes[(size_t) i] = t.get();
        takeStore.push_back (std::move (t));
    }
    // Retired buffers are only released while the transport is fully stopped.
    if (! playing)
        takeStore.erase (std::remove_if (takeStore.begin(), takeStore.end(), [this] (auto& p)
        {
            if (p->state != Take::idle) return false;
            for (auto& t : takes) if (t.load() == p.get()) return false;
            return true;
        }), takeStore.end());
}

bool Engine::popNote (NoteEvent& e)
{
    const auto s = noteFifo.read (1);
    if (s.blockSize1 == 0) return false;
    e = noteBuf[(size_t) s.startIndex1]; return true;
}
bool Engine::popCc (CcEvent& e)
{
    const auto s = ccFifo.read (1);
    if (s.blockSize1 == 0) return false;
    e = ccBuf[(size_t) s.startIndex1]; return true;
}

int Engine::currentPattern() const
{
    const int n = (int) song->patterns.size();
    if (songMode && ! song->order.empty())
        return juce::jlimit (0, n - 1, song->order[(size_t) juce::jlimit (0, (int) song->order.size() - 1, seqPos.load())]);
    return juce::jlimit (0, n - 1, editPattern.load());
}

void Engine::locate (double lines, int blockSize)
{
    clearArps (false);
    absLines = lines;
    free = lines;
    if (songMode)
    {
        const double total = songLines (*song);
        free = std::fmod (lines, total);
        int s = 0;
        while (s < (int) song->order.size() - 1)
        {
            const double len = song->patterns[(size_t) song->order[(size_t) s]]->lines;
            if (free < len) break;
            free -= len; ++s;
        }
        seqPos = s;
    }
    for (int t = 0; t < kTracks; ++t)
    {
        auto& ts = tracks[(size_t) t];
        const auto& tr = song->tracks[(size_t) t];
        ts.local = (tr.sync ? free : lines) * tr.ratio (master());
        ts.scan = ts.local; ts.pass = 0;
        // A host jump can land a few samples past a line; still play that line.
        const double down = std::floor (ts.local);
        if (inc > 0 && (ts.local - down) / (inc * tr.ratio (master())) < blockSize) ts.scan = down;
        ts.skipLine = -1; ts.laps = 0; const auto& pat = *song->patterns[(size_t) currentPattern()]; ts.twin = tr.twinOwn ? (tr.sync ? free : lines) * tr.twinPart() : ts.local; ts.lap = (long) std::floor (ts.twin / pat.lines + 1.0e-9);
        ts.speedLine = (long) std::floor (ts.local + 1.0e-7); ts.speed = pat.tracks[(size_t) t].speedAt ((int) (ts.speedLine % pat.lines));
        chaseTails (t); chasePart (t, lines);
    }
    placeLfos (true);
}

double Engine::laneInc (int t) const
{
    const auto& tr = song->tracks[(size_t) t];
    const auto& pat = *song->patterns[(size_t) currentPattern()];
    const auto& c = pat.tracks[(size_t) t].curves[pTempo];
    const bool hand = touched[(size_t) t] & (1 << pTempo);
    const double base = inc * tr.ratio (master()) * (playing ? tracks[(size_t) t].speed : 1.0);
    if (! playing || c.empty() || hand) return base * tempoScale (tr.params[pTempo]);
    // Read the curve at the middle of the coming 32-sample step, so ramps do not lag.
    auto at = [&] (double line) { return base * tempoScale (evalCurve (c, std::fmod (line, (double) pat.lines))); };
    const double here = tracks[(size_t) t].local;
    return at (here + at (here) * 16.0);
}

double Engine::twinInc (int t) const { const auto& tr = song->tracks[(size_t) t]; return tr.twinOwn ? inc * tr.twinPart() : laneInc (t); }

// Picks up a speed step as the lane reaches it. Segments end on lines where that matters.
void Engine::followSpeed (int t)
{
    auto& ts = tracks[(size_t) t]; const auto& sp = graph->speedy[(size_t) t]; const int k = currentPattern();
    if (k >= (int) sp.size() || ! sp[(size_t) k]) { ts.speed = 1; ts.speedLine = -1; return; }
    const long line = (long) std::floor (ts.local + 1.0e-7); if (line == ts.speedLine) return;
    const auto& pat = *song->patterns[(size_t) k]; const int l = (int) (line % pat.lines); ts.speedLine = line;
    if (l == 0) ts.speed = 1; if (const float v = pat.tracks[(size_t) t].speedOn (l); v > 0) ts.speed = v;
}

// Every clip command that comes within so many seconds. It walks each lane through this pattern and the next ones as the song will.
std::vector<CodeCue> cuesAhead (const Song& s, const SongPlace& at, double seconds)
{
    std::vector<CodeCue> r; if (! at.running || s.patterns.empty()) return r;
    for (int t : s.layout)
    {
        const auto k = (size_t) t; const double speed = at.speed[k], horizon = seconds * at.perSecond * speed; if (! (speed > 1.0e-6)) continue; const bool sync = s.tracks[k].sync;
        double gone = 0, local = at.local[k], shift = at.shift[k], left = 0; int pattern = juce::jlimit (0, (int) s.patterns.size() - 1, at.pattern), pos = at.pos; left = (s.patterns[(size_t) pattern]->lines - at.free) * speed;
        for (int turn = 0; turn < 16 && gone < horizon; ++turn)
        {
            const auto& pat = *s.patterns[(size_t) pattern]; const auto& steps = pat.tracks[k].code; const double room = std::min (left, horizon - gone);
            if (! steps.empty()) for (long n = (long) std::ceil (local - 1.0e-6); (double) n < local + room - 1.0e-6; ++n) for (auto& c : steps) if (c.line == (int) (n % pat.lines)) r.push_back ({ t, c.clip, (double) n + shift });
            gone += std::max (0.0, left); if (at.songMode && ! s.order.empty()) { pos = (pos + 1) % (int) s.order.size(); pattern = juce::jlimit (0, (int) s.patterns.size() - 1, s.order[(size_t) pos]); }
            if (sync) { shift += local + left; local = 0; } else local += left; left = s.patterns[(size_t) pattern]->lines * speed;
        }
    }
    return r;
}

// ---- Code: the server runs 64 samples at a time, a little ahead of the lanes that mix it in.
void Engine::startCode (bool now)
{
    ++codeClock.epoch; codeClock.running = now;
    // The clocks of code never go back: a song starts on a new bar of theirs, so that whatever a terminal is playing keeps its place.
    const double bar = song->lpb * 4.0; auto shiftFor = [bar] (double clockThen, double place) { return std::ceil ((clockThen - place) / bar - 1.0e-6) * bar; };
    for (int t : song->layout) { auto& ts = tracks[(size_t) t]; const double ahead = lead * laneInc (t); if (now) { ts.codeShift = shiftFor (ts.codeLines + ahead, ts.local); ts.codeLines = ts.codeShift + ts.local - ahead; } codeClock.start[(size_t) t] = (ts.codeLines + ahead) / song->lpb; }
    if (now) masterLines = shiftFor (masterLines + lead * inc, free) + free - lead * inc; codeClock.start[kMaster] = (masterLines + lead * inc) / song->lpb;
}
// Swaps a channel's sound for the server's version of it. The server hears a channel one block late,
// so the channel itself waits that long too and the two line up.
void Engine::mixCode (int ch, float& gain, float to, float* l, float* r, int n, float* tapeL, float* tapeR)
{
    if (gain < 0) gain = to; const float d = (to - gain) / (float) n; float grid = 0, made = 0;
    float *a = codeIn.getWritePointer (ch * 2, codePos), *b = codeIn.getWritePointer (ch * 2 + 1, codePos); const float *wa = codeWas.getReadPointer (ch * 2, codePos), *wb = codeWas.getReadPointer (ch * 2 + 1, codePos), *oa = codeOut.getReadPointer (ch * 2, codePos), *ob = codeOut.getReadPointer (ch * 2 + 1, codePos);
    for (int i = 0; i < n; ++i) { gain += d; a[i] = l[i]; b[i] = r[i]; const float x = oa[i] * gain, y = ob[i] * gain; grid = std::max ({ grid, std::abs (wa[i]), std::abs (wb[i]) }); if (std::abs (x) < 16 && std::abs (y) < 16) made = std::max ({ made, std::abs (x), std::abs (y) }); l[i] = wa[i] + (std::abs (x) < 16 ? x : 0); r[i] = wb[i] + (std::abs (y) < 16 ? y : 0); if (tapeL) { tapeL[i] = l[i] - wa[i]; tapeR[i] = r[i] - wb[i]; } } // code can blow up; a NaN fails this test too
    gain = to; auto& p = parts[(size_t) ch]; p[0] = std::max (p[0], grid); p[1] = std::max (p[1], made);
}
// The two meters of a channel on the code page. The parts are taken before the effects and the fader, the level after them, so an echo that goes on is
// put down to what was heard last.
void Engine::shareLevel (int ch, float total)
{
    auto& p = parts[(size_t) ch]; const float most = std::max (p[0], p[1]); const bool any = most > 1.0e-5f && code != nullptr; gridLevel[(size_t) ch] = any ? total * p[0] / most : code ? 0.0f : total; codeLevel[(size_t) ch] = any ? total * p[1] / most : 0.0f; for (auto& x : p) x *= 0.97f;
}
// What Twinlane itself tells all code, as signals: where the song is, the notes of each channel (by its place) and controllers. Only those that some code asked for.
void Engine::ownSignals()
{
    auto& s = Signals::all(); s.next(); auto& o = own; if (const int now = s.taken(); now != o.taken)
    {
        o.taken = now; const char* const names[] { "beat", "bar", "play", "stop", "tempo" }; int* const to[] { &o.beat, &o.bar, &o.play, &o.stop, &o.tempo }; for (int i = 0; i < 5; ++i) *to[i] = s.known (names[i]);
        char b[16]; for (int i = 0; i < kTracks; ++i) { std::snprintf (b, sizeof b, "ch%d", i + 1); o.hit[(size_t) i] = s.known (b); std::snprintf (b, sizeof b, "note%d", i + 1); o.note[(size_t) i] = s.known (b); } for (int i = 0; i < 128; ++i) { std::snprintf (b, sizeof b, "cc%d", i); o.cc[(size_t) i] = s.known (b); }
    }
    // The grid is heard a block late (see mixCode), and so are these.
    constexpr int late = CodeSource::kBlock; const bool on = playing && lead <= 0; const float bpm = (float) (inc / song->lpb * rate * 60); if (on != o.on) { s.fire (on ? o.play : o.stop, late, 0, 1, nullptr); o.on = on; o.last = -1; o.bpm = 0; } if (! on) return;
    if (std::abs (bpm - o.bpm) > 0.001f) { o.bpm = bpm; s.fire (o.tempo, late, 0, bpm, nullptr); } if (inc <= 0) return;
    const double lines = song->patterns[(size_t) currentPattern()]->lines; double zero = -free / inc; // the sample its pattern began on
    const bool fresh = o.last < 0 && zero > -CodeSource::kBlock; // it began within the last block, after this was asked
    for (int turn = 0; turn < 2; ++turn)
    {
        for (auto k = fresh && turn == 0 ? (juce::int64) 0 : (juce::int64) std::max (0.0, std::ceil (-zero * inc / song->lpb - 1.0e-7)); (double) k * song->lpb < lines - 1.0e-6; ++k) { const int at = (int) std::ceil (zero + (double) k * song->lpb / inc - 1.0e-4); if (at >= CodeSource::kBlock) return; if (k == o.last) continue; o.last = k; if (k % 4 == 0) s.fire (o.bar, late, at, (float) (k / 4 + 1), nullptr); s.fire (o.beat, late, at, (float) (k % 4 + 1), nullptr); }
        zero += lines / inc; if (zero >= CodeSource::kBlock) return; o.last = -1; // the next pattern begins in this block
    }
}
void Engine::fireSignal (int id, float v) { const auto s = sigFifo.write (1); if (s.blockSize1 > 0) sigBuf[(size_t) s.startIndex1] = { id, v }; }
void Engine::runCode()
{
    ownSignals(); { const auto r = sigFifo.read (sigFifo.getNumReady()); r.forEach ([&] (int i) { Signals::all().fire (sigBuf[(size_t) i].first, 0, 0, sigBuf[(size_t) i].second, nullptr); }); }
    std::swap (codeIn, codeWas); codeIn.clear(); std::swap (codeLive, codeLiveWas); codeLive.clear();
    const float* in[kCodeChannels * 2] {}; float* out[kCodeChannels * 2] {};
    for (int t = 0; t < kTracks; ++t)
    {
        const auto k = (size_t) t; const bool here = song->has (t); codeClock.used[k] = here; if (! here) continue;
        codeClock.beat[k] = tracks[k].codeLines / song->lpb; codeClock.perSecond[k] = laneInc (t) * rate / song->lpb;
        for (int c = 0; c < 2; ++c) { in[t * 2 + c] = codeWas.getReadPointer (t * 2 + c); out[t * 2 + c] = codeOut.getWritePointer (t * 2 + c); }
    }
    codeClock.used[kMaster] = true; codeClock.beat[kMaster] = masterLines / song->lpb; codeClock.perSecond[kMaster] = inc * rate / song->lpb;
    for (int c = kMaster * 2; c < kMaster * 2 + 2; ++c) { in[c] = codeWas.getReadPointer (c); out[c] = codeOut.getWritePointer (c); }
    const float* live[] { codeLiveWas.getReadPointer (0), codeLiveWas.getReadPointer (1) }; 
    numCodeHits = std::min (numCodeHits, CodeSource::kMaxHits / 2); std::array<CodeSource::PadHit, CodeSource::kMaxHits> hits; const float* through[kCodeChannels * 2]; std::copy_n (in, kCodeChannels * 2, through); blocks->begin (codeClock, through, live, rate); const int got = code->run (through, out, live, codeClock, hits.data()); blocks->finish (in, out);
    for (int i = 0; i < got; ++i) { const auto& h = hits[(size_t) i]; if (h.pattern >= 0) { if (h.pattern < PatternRack::kPats) patterns->add ({ h.offset, h.pattern, h.note, h.velocity, h.track + 1, h.inst, h.seconds < 0 ? -1.0 : std::max (1.0, h.seconds * rate) }); } else if (numCodeHits < CodeSource::kMaxHits) codeHits[(size_t) numCodeHits++] = h; } patterns->begin (codeClock, live, rate, out);
    for (int c = 0; c < kCodeChannels; ++c) if (codeClock.used[(size_t) c]) { auto& h = codeHeard[(size_t) c]; const float m = std::max (codeOut.getMagnitude (c * 2, 0, CodeSource::kBlock), codeOut.getMagnitude (c * 2 + 1, 0, CodeSource::kBlock)); h = m > 0.0005f && m < 16 ? (int) rate : std::max (0, h - CodeSource::kBlock); }
    if (capturing && captureActive == fromCode) captureCode();
}
void Engine::captureCode()
{
    const int c = juce::jlimit (0, kCodeChannels - 1, captureChannel.load()); int from = 0;
    if (const double every = captureBeats; every > 0) // the sample on which its next bar begins
    {
        const double b = codeClock.beat[(size_t) c], per = codeClock.perSecond[(size_t) c] / rate; if (per <= 0) return;
        const double at = (std::ceil (b / every - 1.0e-6) * every - b) / per; if (at >= CodeSource::kBlock) return; from = juce::jlimit (0, CodeSource::kBlock - 1, (int) std::lround (std::max (0.0, at))); captureBeats = 0;
    }
    const auto s = capFifo.write (CodeSource::kBlock - from); for (auto [at, m] : { std::pair<int, int> (s.startIndex1, s.blockSize1), std::pair<int, int> (s.startIndex2, s.blockSize2) }) { for (int k = 0; k < 2; ++k) for (int i = 0; i < m; ++i) { const float x = codeOut.getSample (c * 2 + k, from + i); capBuf.setSample (k, at + i, std::abs (x) < 16 ? x : 0.0f); } from += m; }
}

// An instrument changed places in the list: the notes that sound, and what each column played last, go by its new number.
void Engine::followMove()
{
    const auto was = std::exchange (moveSeen, song->moved); int from, to; if (moveSeen.was == was.id) { from = moveSeen.from; to = moveSeen.to; } else if (was.was == moveSeen.id) { from = was.to; to = was.from; } // undone
    else { for (auto& t : tracks) { for (auto& v : t.synths) v.dying = true; letLibsGo (t, true); } return; }
    auto go = [&] (int& i) { i = movedSlot (i, from, to); }; auto turn = [&] (auto& a, int each) { const auto b = a.begin(); if (from < to) std::rotate (b + from * each, b + (from + 1) * each, b + (to + 1) * each); else std::rotate (b + to * each, b + from * each, b + (from + 1) * each); };
    for (auto& t : tracks) { for (auto& l : t.last) go (l.inst); for (auto& v : t.voices) { go (v.slot); go (v.from); } for (auto& v : t.synths) go (v.inst); for (auto& v : t.libs) { go (v.inst); go (v.rack); } for (auto& a : t.arps) go (a.inst); }
    turn (padOn, 1); turn (turns, 1); turn (fontTurns, 1); turn (padOwner, kPads); std::array<int, kMaxInst> hear; for (size_t i = 0; i < hear.size(); ++i) hear[i] = listenOn[i]; turn (hear, 1); for (size_t i = 0; i < hear.size(); ++i) listenOn[i] = hear[i];
}
void Engine::stopNow()
{
    if (ringOut) for (int t = 0; t < kTracks; ++t) { auto& ts = tracks[(size_t) t]; const auto& pat = *song->patterns[(size_t) currentPattern()]; if (const double line = ts.twin - (double) ts.lap * pat.lines; playing && line > 0.5) carry (t, pat, line); }
    if (patternRecord.phase == 2) endPatternTake(); playing = false; clearArps (true); for (auto& x : padOn) x.fill (false);
    for (int t = 0; t < kTracks; ++t)
    {
        if (! ringOut) for (auto& x : tracks[(size_t) t].tails) x.dying = true;
        endTake (t);
        tracks[(size_t) t].recActive = false;
        tracks[(size_t) t].numSplits = 0;
        for (auto& v : tracks[(size_t) t].voices) v.dying = true; // Stop silences everything, live notes included
        for (auto& v : tracks[(size_t) t].synths) v.dying = true;
        letLibsGo (tracks[(size_t) t], ! ringOut); changePart (t, -1, tracks[(size_t) t].run); tracks[(size_t) t].partWant = kNoPart; tracks[(size_t) t].partTurn = false;
    }
}

void Engine::process (juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, const juce::MidiBuffer& midi, const HostInfo& host)
{
    juce::ScopedNoDenormals nd;
    {
        const juce::SpinLock::ScopedTryLockType sl (swapLock);
        if (sl.isLocked() && hasPending) { std::swap (graph, pending); song = graph->song; hasPending = false; if (song->moved.id != moveSeen.id) followMove(); } // the old graph still holds the old song, so nothing is freed here
        if (sl.isLocked() && hasNextClip) { std::swap (clip, nextClip); hasNextClip = false; clipPos = 0; }
        if (sl.isLocked() && hasNextHost) { std::swap (synthHost, nextHost); hasNextHost = false; hostPos = 0; hostOut.clear(); for (auto& t : tracks) for (auto& v : t.libs) v = {}; }
        if (sl.isLocked() && hasNextCode) { std::swap (code, nextCode); hasNextCode = false; codePos = 0; codeIn.clear(); codeWas.clear(); codeOut.clear(); if (code) startCode (playing); }
    }
    const int n = out.getNumSamples();
    out.clear();
    if (work.getNumSamples() < n) { work.setSize (2, n); guitarIn.setSize (2, n); twinFade.setSize (2, n); post.setSize (2, n); tapWork.setSize (kTaps * 2, n); tapWork.clear(); unheard.setSize (2, n); for (auto& b : sends) b.setSize (2, n); for (auto& b : groupBus) b.setSize (4, n); } // only if a host breaks its own block size promise
    post.clear (0, n); for (auto& b : sends) b.clear (0, n); for (auto& b : groupBus) b.clear (0, n);

    inc = (host.valid ? host.bpm : song->bpm) / 60.0 * song->lpb / rate;
    linesPerSample = inc;

    const bool panicked = std::exchange (panicNow, false), quiet = panicFlag.exchange (false); panicNow = quiet;
    if (panicked) clearArps (true);
    if (panicked) for (auto& t : tracks) { letLibsGo (t, true); for (auto& x : t.tails) x.dying = true; for (auto& v : t.voices) v.dying = true; for (auto& v : t.synths) v.dying = true; }
    if (panicked) { for (auto& t : graph->lanes) for (auto& c : t) for (auto& x : c) if (x.dev) x.dev->reset(); for (auto& c : graph->returns) for (auto& x : c) if (x.dev) x.dev->reset(); for (auto& c : graph->groups) for (auto& x : c) if (x.dev) x.dev->reset(); for (auto& t : tracks) t.space.reset(); }

    // Tracks that came or went since the last block.
    for (int t = 0; t < kTracks; ++t)
    {
        auto& ts = tracks[(size_t) t]; const bool now = song->has (t); if (now == ts.used) continue; ts.used = now;
        for (auto& v : ts.voices) v.active = false; for (auto& v : ts.synths) v.active = false; ts.guitar.active = false; for (auto& x : ts.tails) x.on = false; ts.part = ts.partOld = {}; ts.partWant = kNoPart; partRow[(size_t) t] = -1; partNext[(size_t) t] = kNoPart;
        ts.filter.reset(); ts.space.reset(); ts.gL = -1; ts.last = {}; level[(size_t) t] = 0;
        if (! now) { endTake (t); ts.recActive = false; ts.numSplits = 0; }
        else if (playing) { const auto& tr = song->tracks[(size_t) t]; ts.local = ts.scan = (tr.sync ? free : absLines) * tr.ratio (master()); ts.twin = tr.twinOwn ? (tr.sync ? free : absLines) * tr.twinPart() : ts.local; ts.lap = (long) std::floor (ts.twin / song->patterns[(size_t) currentPattern()]->lines + 1.0e-9); ts.laps = 0; ts.skipLine = -1; }
    }

    const int cmd = command.exchange (0);
    bool wantsLead = false; if (code) { wantsLead = song->master.code.running(); for (int t : song->layout) wantsLead |= song->tracks[(size_t) t].code.running(); for (auto& q : song->patterns) for (int t : song->layout) wantsLead |= ! q->tracks[(size_t) t].code.empty(); wantsLead |= patternLead; }
    if (cmd == 1)
    {
        if (playing) stopNow();
        const int seq = seqPos;
        locate (startLine, 0);
        if (songMode) // start from the chosen place in the sequence
        {
            double before = 0;
            for (int i = 0; i < seq && i < (int) song->order.size(); ++i) before += song->patterns[(size_t) song->order[(size_t) i]]->lines;
            locate (before + startLine, 0);
        }
        lead = wantsLead ? codeSet || blockLead ? (int) (kCodeLead * rate) : 2 * CodeSource::kBlock : 0; // blocks in the built-in languages are ready at once
        if (code && codeBusy) { const double bar = song->lpb * 4.0, soonest = masterLines + kCodeLead * rate * inc; lead = (int) std::lround ((std::ceil ((soonest - free) / bar) * bar + free - masterLines) / inc); }
        playing = lead == 0; // code needs a moment's notice to be on time for the first beat
        if (code) startCode (true); if (patternRecord.phase == 1) beginPatternTake();
    }
    else if (cmd == 2) { stopNow(); lead = 0; if (code) startCode (false); }

    if (host.valid)
    {
        const double target = host.ppq * song->lpb;
        if (host.playing && target >= 0)
        {
            if (! hostWasPlaying || ! playing) { locate (target, n); playing = true; hostWasPlaying = true; lead = 0; if (code) startCode (true); if (patternRecord.phase == 1) beginPatternTake(); }
            else if (std::abs (target - absLines) > 0.02 + inc * 4) locate (target, n);
        }
        else if (hostWasPlaying) { stopNow(); hostWasPlaying = false; if (code) startCode (false); }
    }

    for (int k = 0; k <= numPlayers; ++k) for (const auto m : k == 0 || players[(size_t) k - 1].midi == nullptr ? midi : *players[(size_t) k - 1].midi)
        if (m.getMessage().isPitchWheel()) { const auto s = ccFifo.write (1); if (s.blockSize1 > 0) ccBuf[(size_t) s.startIndex1] = { 128, m.getMessage().getPitchWheelValue(), m.getMessage().getChannel() }; } else if (m.getMessage().isController())
        {
            const auto s = ccFifo.write (1);
            if (s.blockSize1 > 0) ccBuf[(size_t) s.startIndex1] = { m.getMessage().getControllerNumber(), m.getMessage().getControllerValue(), m.getMessage().getChannel() };
            if (code) Signals::all().fire (own.cc[(size_t) (m.getMessage().getControllerNumber() & 127)], 0, (codePos == 0 ? CodeSource::kBlock : codePos) + std::max (0, m.samplePosition), m.getMessage().getControllerValue() / 127.0f, nullptr);
        }

    // Sample recorder: note where the selected lane is as it starts.
    const bool cap = capturing;
    if (cap && ! wasCapturing)
    {
        const int t = midiTrack; const auto& ts = tracks[(size_t) t];
        captureLinc = twinInc (t); capturePattern = currentPattern();
        captureLine = playing ? std::fmod (ts.twin, (double) song->patterns[(size_t) currentPattern()]->lines) : -1.0;
    }
    wasCapturing = cap;

    hosting = synthHost != nullptr || graph->anyPlug; int pos = 0;
    while (pos < n)
    {
        int seg = n - pos;
        if (hosting) { if (hostPos == 0) { ++hostBlock; if (! synthHost) hostOut.clear(); float* o[(kTracks + kPadBuses) * 2] {}; for (int t : song->layout) for (int c = 0; c < 2; ++c) o[t * 2 + c] = hostOut.getWritePointer (t * 2 + c); for (int t = kTracks; t < kTracks + (int) graph->pads.size(); ++t) for (int c = 0; c < 2; ++c) o[t * 2 + c] = hostOut.getWritePointer (t * 2 + c); if (synthHost) synthHost->run (o); if (graph->anyPlug) { std::swap (plugLive, plugLiveWas); plugLive.clear(); runPlugins(); } else taken.fill (false); } seg = std::min (seg, SynthHost::kBlock - hostPos); }
        if (code) { if (codePos == 0) runCode(); seg = std::min (seg, CodeSource::kBlock - codePos); }
        if (lead > 0) seg = std::min (seg, lead);
        double endsAt = -1; // samples until the master pattern ends, if it ends in this segment
        if (playing)
        {
            const auto& pat = *song->patterns[(size_t) currentPattern()];
            // Follow moving lane tempos in small steps.
            for (int t = 0; t < kTracks; ++t)
                if (! pat.tracks[(size_t) t].curves[pTempo].empty() || (touched[(size_t) t] & (1 << pTempo))) { seg = std::min (seg, 32); break; }
            for (int t : song->layout)
                if (const auto& sp = graph->speedy[(size_t) t]; (size_t) currentPattern() < sp.size() && sp[(size_t) currentPattern()])
                {
                    followSpeed (t); const auto& ts = tracks[(size_t) t];
                    seg = std::min (seg, std::max (1, (int) std::ceil (std::min (1.0e9, (std::floor (ts.local + 1.0e-7) + 1 - ts.local) / laneInc (t)) - 1.0e-4)));
                }
                else tracks[(size_t) t].speed = 1;
            const double left = std::max (0.0, (pat.lines - free) / inc);
            // The small allowance stops rounding error from pushing a boundary one sample late.
            const int whole = std::max (0, (int) std::ceil (std::min (left, 1.0e9) - 1.0e-4));
            if (whole <= seg) { seg = whole; endsAt = left; }
        }
        { const bool turning = playing && endsAt >= 0 && seg == 0; int most = seg; for (int t : song->layout) most = std::min (most, cueParts (t, turning)); if (seg > 0 && most < seg) { seg = most; endsAt = -1; } } // clips change where a stretch ends, so that each lands on its step
        const bool ends = endsAt >= 0;
        if (code && seg > 0 && in.getNumChannels() > 0) for (int c = 0; c < 2; ++c) codeLive.copyFrom (c, codePos, in, std::min (c, in.getNumChannels() - 1), pos, seg);
        if (hosting && graph->anyPlug && seg > 0 && in.getNumChannels() > 0) for (int c = 0; c < 2; ++c) plugLive.copyFrom (c, hostPos, in, std::min (c, in.getNumChannels() - 1), pos, seg);
        if (seg > 0) segment (out, in, midi, pos, seg, endsAt);
        pos += seg; clock += seg;
        if (hosting) hostPos = (hostPos + seg) % SynthHost::kBlock;
        if (code) codePos = (codePos + seg) % CodeSource::kBlock;
        if (playing) { free += inc * seg; absLines += inc * seg; }
        else if (lead > 0 && (lead -= seg) == 0) playing = true;
        if (ends)
        {
            const int was = currentPattern(), len = song->patterns[(size_t) was]->lines;
            free = std::max (0.0, free - len);
            if (songMode) seqPos = loopBlocks && patternRecord.phase == 0 ? song->after (seqPos) : (seqPos + 1) % (int) song->order.size();
            const int now = currentPattern(); if (patternRecord.phase == 1) beginPatternTake(); else if (patternRecord.phase == 2) { ++takeTurn; if (patternRecord.left > 0 && --patternRecord.left == 0) endPatternTake(); }
            for (int t = 0; t < kTracks; ++t)
            {
                auto& ts = tracks[(size_t) t]; const bool sync = song->tracks[(size_t) t].sync; if (! sync && now == was) continue;
                carry (t, *song->patterns[(size_t) was], ts.twin - (double) ts.lap * len); ++ts.laps;
                ts.lap = sync ? 0 : (long) std::floor (ts.twin / song->patterns[(size_t) now]->lines);
            }
            for (int t = 0; t < kTracks; ++t)
            {
                auto& ts = tracks[(size_t) t];
                if (! song->tracks[(size_t) t].sync) continue;
                ts.local = 0; ts.speedLine = -1; ts.speed = 1; followSpeed (t);
                ts.local = free / inc * laneInc (t); ts.twin = song->tracks[(size_t) t].twinOwn ? free * song->tracks[(size_t) t].twinPart() : ts.local;
                ts.scan = 0; ++ts.pass; ts.partScan = 0;
                ts.skipLine = ts.skipLine >= len ? ts.skipLine - len : -1;
                if (ts.recActive && ts.numSplits < (int) ts.splits.size())
                    ts.splits[(size_t) ts.numSplits++] = { clock + (ownTape (t) ? 0 : recordLatency.load()), 0.0, currentPattern() };
            }
            placeLfos (false);
        }
    }

    if (cap && captureActive < fromCode)
    {
        const bool own = captureActive == fromOutput; const auto& src = own ? out : in;
        if (src.getNumChannels() > 0)
        {
            const auto s = capFifo.write (n); int done = 0;
            for (auto [at, m] : { std::pair<int, int> (s.startIndex1, s.blockSize1), std::pair<int, int> (s.startIndex2, s.blockSize2) })
            {
                if (m > 0) for (int c = 0; c < 2; ++c) capBuf.copyFrom (c, at, src, std::min (c, src.getNumChannels() - 1), done, m);
                done += m;
            }
        }
    }
    auto hush = [quiet, n] (auto& b) { if (! quiet) return; const int f = std::min (n, 256); for (int c = 0; c < b.getNumChannels(); ++c) { b.applyGainRamp (c, 0, f, 1.0f, 0.0f); if (n > f) b.clear (c, f, n - f); } }; // everything ends in this block without a click, and is put to rest at the start of the next
    hush (out);
    if (out.getNumChannels() > 0)
    {
        const auto at = tapped.load (std::memory_order_relaxed);
        for (int c = 0; c < 2; ++c) { const float* d = out.getReadPointer (std::min (c, out.getNumChannels() - 1)); for (int i = 0; i < n; ++i) tap[(size_t) c][(size_t) ((at + i) & (kTap - 1))].store (d[i], std::memory_order_relaxed); masterPeak[(size_t) c] = std::max (masterPeak[(size_t) c] * std::exp (-(float) n / (float) (rate * 0.35)), out.getMagnitude (std::min (c, out.getNumChannels() - 1), 0, n)); }
        tapped.store (at + n, std::memory_order_release);
    }
    // The click and the sample browser come after the recorder, so they are never recorded.
    if (clip && clip->length() > 1)
    {
        const auto& s = *clip; const float* dl = s.audio.getReadPointer (0); const float* dr = s.audio.getReadPointer (s.audio.getNumChannels() > 1 ? 1 : 0);
        const double step = s.rate / rate; const float g = auditionGain; int i = 0;
        const bool again = auditionLoop;
        for (; i < n && clipPos < s.length(); ++i, clipPos += step) { if (again && clipPos + step >= s.length()) clipPos = 0; const float f = g * (float) std::min (1.0, again ? 1.0 : (s.length() - clipPos) / 64.0); post.addSample (0, i, f * hermite (dl, s.length(), clipPos)); post.addSample (1, i, f * hermite (dr, s.length(), clipPos)); }
        auditioning = clipPos < s.length(); auditionAt = clipPos;
    }
    else auditioning = false;
    hush (post);
    for (int c = 0; c < std::min (2, out.getNumChannels()); ++c) out.addFrom (c, 0, post, c, 0, n);

    if (code)
    {
        const juce::SpinLock::ScopedTryLockType l (placeLock);
        if (l.isLocked()) { place.running = codeClock.running; place.epoch = codeClock.epoch; place.pattern = currentPattern(); place.pos = seqPos; place.songMode = songMode; place.free = free; place.perSecond = inc * rate; for (int t : song->layout) { const auto k = (size_t) t; const auto& ts = tracks[k]; place.local[k] = ts.local; place.shift[k] = lead > 0 ? ts.codeShift : ts.codeLines - ts.local; place.speed[k] = laneInc (t) / std::max (1.0e-12, inc); } }
    }
    waiting = lead > 0;
    masterLine = playing ? std::fmod (free, (double) song->patterns[(size_t) currentPattern()]->lines) : 0.0;
    { const auto& o = song->order; const int k = currentPattern(); int at = seqPos; if (! songMode && (at < 0 || at >= (int) o.size() || o[(size_t) at] != k)) { at = (int) (std::find (o.begin(), o.end(), k) - o.begin()); if (at == (int) o.size()) at = 0; } double b = masterLine; for (int i = 0; i < std::min (at, (int) o.size()); ++i) b += song->patterns[(size_t) o[(size_t) i]]->lines; songLine = b; }
    masterLevel = std::max (masterLevel * 0.9f, out.getMagnitude (0, n)); shareLevel (kMaster, masterLevel);
    if (in.getNumChannels() > 0) inputLevel = std::max (inputLevel * 0.9f, in.getMagnitude (0, n));
}

void Engine::segment (juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, const juce::MidiBuffer& midi, int pos, int n, double endsAt)
{
    segAt = pos; // First every track's events, then the sound: a drum rack may play its pads on other tracks.
    readLive (midi, in, pos, n); playPatterns (n, endsAt);
    for (int t : song->layout) { gather (t, n, endsAt); noteEffects (t, n); arpeggiate (t, n); }
    runLfos (n, true); // those that say where notes go come first
    for (int t : song->layout) sendNotes (t);
    for (int t : song->layout) routePads (t);
    for (int i = 0; i < numCodeHits;)
    {
        const auto h = codeHits[(size_t) i]; if (h.offset >= n) { codeHits[(size_t) i++].offset -= n; continue; }
        codeHits[(size_t) i] = codeHits[(size_t) --numCodeHits]; int slot = -1; for (int k = (int) song->instruments.size(); --k >= 0;) if (song->instruments[(size_t) k] && song->instruments[(size_t) k]->rack) slot = k;
        if (slot < 0 || h.pad < 0 || h.pad >= kPads) continue; if (! h.on) { letGo (h.offset, slot, h.pad); continue; }
        int t = h.track; if (! song->has (t)) t = song->instruments[(size_t) slot]->rack->home; if (! song->has (t)) t = song->layout.front(); hitPad (t, h.offset, slot, h.pad, h.velocity, {});
    }
    runLfos (n, false);
    if (graph->taps.empty()) for (int t : song->layout) renderTrack (t, out, in, pos, n, endsAt);
    else
    {
        for (size_t k = 0; k < graph->taps.size(); ++k) if (const int e = graph->taps[k]; e >= kEarGroup) { const int bus = e >= kEarPad ? padBusOf ((e - kEarPad) / 64, (e - kEarPad) % 64) : -1; if (e < kEarPad || bus < 0 || ! song->has (padOwner[(size_t) (e - kEarPad)] - 1)) for (int c = 0; c < 2; ++c) tapWork.clear ((int) k * 2 + c, pos, n); } else if (! song->has (e)) for (int c = 0; c < 2; ++c) tapWork.clear ((int) k * 2 + c, pos, n);
        std::array<int, kTracks> order; const int count = inOrder (order); for (int k = 0; k < count; ++k) renderTrack (order[(size_t) k], out, in, pos, n, endsAt); // those that are listened to go first, so that nothing is late
    }
    renderGroups (out, pos, n);
    renderReturns (out, pos, n);
    renderMaster (out, pos, n);

    if (metronome && playing)
        for (int i = 0; i < n; ++i)
        {
            const double a = (free + inc * i) / song->lpb, b = (free + inc * (i + 1)) / song->lpb;
            if (std::floor (b) != std::floor (a) || (free == 0 && i == 0))
            {
                clickEnv = 1; clickPhase = 0;
                clickFreq = ((long) std::floor (b)) % 4 == 0 ? 1600 : 1000;
            }
            if (clickEnv > 0.001)
            {
                const float s = (float) (std::sin (clickPhase) * clickEnv * 0.25);
                clickPhase += clickFreq * juce::MathConstants<double>::twoPi / rate;
                clickEnv *= std::exp (-1.0 / (0.012 * rate));
                post.addSample (0, pos + i, s); post.addSample (1, pos + i, s);
            }
        }
}

void Engine::addEvent (int t, Event e)
{
    auto& events = tracks[(size_t) t].events; auto& numEvents = tracks[(size_t) t].numEvents;
    if (numEvents >= (int) events.size()) return;
    int i = numEvents++;
    while (i > 0 && events[(size_t) i - 1].offset > e.offset) { events[(size_t) i] = events[(size_t) i - 1]; --i; }
    events[(size_t) i] = e;
}

void Engine::collect (int t, const PatternTrack& pt, int len, double scanEnd, double linc, int n, int cols)
{
    auto& ts = tracks[(size_t) t];
    if (cols <= 0) cols = song->tracks[(size_t) t].cols;
    for (long k = (long) std::floor (ts.scan); (double) k < scanEnd; ++k)
    {
        const int line = (int) (k % len);
        const auto fx = pt.fx[(size_t) line]; const Retrig re (fx); const int start = fx.get ('S'), cut = fx.get ('C'), glide = fx.get ('G'), maybe = fx.get ('Y'); const bool back = fx.get ('B') >= 0, silent = fx.get ('I') >= 0;
        if (maybe >= 0)
        {
            // Hash, not a running generator, so a line decides once however blocks fall.
            juce::uint32 h = seed * 2654435761u ^ (juce::uint32) k * 40503u ^ (juce::uint32) (t * 7919) ^ ts.pass * 97003u;
            h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
            if ((int) (h & 255) >= maybe) continue;
        }
        auto offsetOf = [&] (double when) { return juce::jlimit (0, n - 1, (int) std::ceil ((when - ts.local) / linc - 1e-6)); };
        auto inside = [&] (double when) { return when >= ts.scan && when < scanEnd; };

        for (int c = 0; c < cols; ++c)
        {
            auto cell = pt.played (line, c);
            const double when = k + cell.delay / 256.0;
            if (cell.note == kOff) { if (inside (when)) addEvent (t, { offsetOf (when), 1, c, 0, 0, 0, 0, 0, false }); continue; }
            if (cell.note >= 0 && cell.step.prob < 1)
            {
                juce::uint32 h = seed * 2246822519u ^ (juce::uint32) k * 668265263u ^ (juce::uint32) (t * 31 + c * 7919) ^ ts.pass * 374761393u; h ^= h >> 15; h *= 2654435761u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
                if ((h & 0xffffff) / 16777216.0 >= cell.step.prob) continue;
            }
            const bool retrig = re.on, again = cell.note < 0;
            if (cell.note < 0)
            {
                if (! retrig || (ts.noteFx ? ts.notes.wrote : ts.last)[(size_t) c].note < 0) continue;
                const int v = cell.vol; cell = (ts.noteFx ? ts.notes.wrote : ts.last)[(size_t) c]; if (v >= 0) cell.vol = v; // retrigger the previous note
            }
            else if (k == ts.skipLine && cell.note >= 0 && ts.skipNotes[(size_t) cell.note]) continue;       // just played live, quantised forward

            if (glide >= 0 && ! again && ! retrig && canGlide (t, c, cell)) { if (inside (when)) addEvent (t, { offsetOf (when), 6, c, cell.note, -1, glide, 0, 0, false }); continue; }
            const int hits = re.hits;
            for (int h = 0; h < hits; ++h)
            {
                const double w = when + (double) h / hits;
                if (w < k + 1 && inside (w))
                    addEvent (t, { offsetOf (w), 0, c, cell.note, cell.inst, retrig ? re.volume (cell.vol, h, again) : cell.vol, h > 0 || again ? 2 : silent ? 1 : 0, start >= 0 ? start / 256.0f : 0.0f, back, cell.step });
            }
        }
        if (cut >= 0 && inside (k + cut / 256.0)) addEvent (t, { offsetOf (k + cut / 256.0), 2, -1, 0, 0, 0, 0, 0, false });
    }
}

// The sample commands that the notes of a column follow: those of the column in the grid that they come from.
auto Engine::modAt (int t, int col) -> ColMod* { if (col >= kSentCol) { t = (col - kSentCol) / 1024; col = (col - kSentCol) % 1024; } const int c = modCol (col); return c >= 0 ? &tracks[(size_t) t].mods[(size_t) c] : nullptr; }
// A note goes on by itself: whatever the commands did to it stays as it is while it fades, and the column is free for the next one.
void Engine::letGoOf (TrackState& ts, const ColMod* m)
{
    const auto by = std::pow (2.0, m->semis() / 12); for (auto& x : tracks) for (auto& v : x.voices) if (v.active && v.mod == m) { v.inc *= by; v.gain *= m->gain(); v.mod = nullptr; v.was = 1; }
    juce::ignoreUnused (ts); for (int t = 0; t < (int) tracks.size(); ++t) for (auto& v : tracks[(size_t) t].synths) if (v.active && v.heldBend == 1000 && modAt (t, v.col) == m) { v.heldBend = (float) m->semis() / 12; v.heldGain = m->gain(); }
}
bool Engine::canGlide (int t, int c, const Cell& cell) const
{
    const auto& ts = tracks[(size_t) t]; const auto& l = ts.last[(size_t) c]; const int i = cell.inst >= 0 ? cell.inst : l.inst; if (ts.noGlide || l.note < 0 || i != l.inst || i < 0 || i >= (int) song->instruments.size()) return false;
    const auto& in = song->instruments[(size_t) i]; if (! in || in->rack || in->lib || in->plugin || ! in->slices.empty()) return false;
    for (auto& v : ts.voices) if (v.active && ! v.dying && v.col == c && v.stage < 3) return true; for (auto& v : ts.synths) if (v.active && ! v.dying && v.gate && v.col == c) return true; return false;
}
// Moves everything on by a small stretch of the lane: slides, glides, arps, vibrato, tremolo and fades.
void Engine::moveMods (int t, const PatternTrack& pt, double line, double lines, int cols)
{
    auto& ts = tracks[(size_t) t]; if (cols <= 0) cols = song->tracks[(size_t) t].cols; static const Fx none; const auto& fx = line >= 0 && ! pt.fx.empty() ? pt.fx[(size_t) std::min ((int) line, (int) pt.fx.size() - 1)] : none;
    const int up = fx.get ('U'), down = fx.get ('D'), arp = fx.get ('A'), vib = fx.get ('V'), trem = fx.get ('T'), in = fx.get ('I'), out = fx.get ('O'); const double part = line - std::floor (line);
    for (int c = 0; c < cols; ++c)
    {
        auto& m = ts.mods[(size_t) c]; if (! fx.any() && m.plain()) continue;
        if (up >= 0) m.bend = std::min (48.0, m.bend + up / 16.0 * lines); if (down >= 0) m.bend = std::max (-48.0, m.bend - down / 16.0 * lines);
        if (m.gliding) { const double by = m.rate * lines; if (std::abs (m.target - m.bend) <= by) { m.bend = m.target; m.gliding = false; } else m.bend += m.target > m.bend ? by : -by; }
        const int third = (int) (part * 6) % 3; m.arp = arp < 0 || third == 0 ? 0.0f : (float) (third == 1 ? arp >> 4 : arp & 15);
        if (vib >= 0 || trem >= 0) m.turn += (double) ((vib >= 0 ? vib : trem) >> 4) / 8 * lines; else m.turn = 0; const double sway = std::sin (m.turn * juce::MathConstants<double>::twoPi);
        m.wave = vib < 0 ? 0.0f : (float) (sway * (vib & 15) / 8); m.dip = trem < 0 ? 1.0f : (float) (1 - (trem & 15) / 15.0 * (0.5 - 0.5 * std::cos (m.turn * juce::MathConstants<double>::twoPi)));
        if (in >= 0) m.vol = std::min (1.0f, m.vol + (float) (in / 255.0 * lines)); if (out >= 0) m.vol = std::max (0.0f, m.vol - (float) (out / 255.0 * lines));
    }
}

// The track that an instrument plays on: a channel of its own, which automation and LFOs may move, or t.
int Engine::routeOf (int inst, int t) const
{
    if (inst < 0 || inst >= (int) song->instruments.size() || ! song->instruments[(size_t) inst]) return t; const auto& in = *song->instruments[(size_t) inst]; const int key = routeKey (inst), n = (int) song->layout.size(); float v = song->has (in.out) ? routeValue (song->posOf (in.out)) : 0.0f;
    if (playing && t >= 0) { const auto& pat = *song->patterns[(size_t) currentPattern()]; if (const auto& c = pat.tracks[(size_t) t].curves[key]; ! c.empty() && ! held (key)) v = evalCurve (c, std::fmod (tracks[(size_t) t].local, (double) pat.lines)); }
    applyLfo (-1, key, 1, &v); const int pos = routePos (v); return pos < 0 ? t : song->layout[(size_t) std::min (pos, n - 1)];
}
// Notes of instruments with a channel of their own go there, each in a column that no other track uses. Where a column's note went, its end goes too.
void Engine::sendNotes (int t)
{
    auto& ts = tracks[(size_t) t]; auto& keep = sendIn; int n = 0; const int all = ts.numEvents; bool any = false; for (int i = 0; i < all && ! any; ++i) { const auto& e = ts.events[(size_t) i]; if (e.col >= kSentCol) continue; const int ii = e.inst >= 0 ? e.inst : e.col >= 0 && e.col < kCols ? ts.last[(size_t) e.col].inst : -1; tick = e.offset / 32; any = e.type == 0 && e.col >= 0 && routeOf (ii, t) != t; } for (short x : ts.sentTo) any |= x >= 0; if (! any) return;
    auto far = [t] (int col) { return kSentCol + t * 1024 + col; }; for (int i = 0; i < all; ++i) keep[(size_t) i] = ts.events[(size_t) i]; ts.numEvents = 0;
    for (int i = 0; i < all; ++i)
    {
        auto e = keep[(size_t) i]; if (e.col < 0 || e.col >= (int) ts.sentTo.size()) { if (e.type == 2 && e.col < kSentCol) for (size_t c = 0; c < ts.sentTo.size(); ++c) if (ts.sentTo[c] >= 0) { addEvent (ts.sentTo[c], { e.offset, 2, far ((int) c), 0, -1, 0, 0, 0, false }); ts.sentTo[c] = -1; } if (n < (int) ts.events.size()) { ts.events[(size_t) n++] = e; ts.numEvents = n; } continue; }
        auto& sent = ts.sentTo[(size_t) e.col]; const bool grid = e.col < kCols; auto* l = grid ? &ts.last[(size_t) e.col] : nullptr; auto stay = [&] (const Event& x) { if (n < (int) ts.events.size()) { ts.events[(size_t) n++] = x; ts.numEvents = n; } };
        if (e.type == 1) { if (sent < 0) { stay (e); continue; } e.col = far (e.col); if (l) { e.note = l->note; e.inst = l->inst; } addEvent (sent, e); sent = -1; continue; }
        if (e.type != 0) { stay (e); continue; } tick = e.offset / 32; const int inst = e.inst >= 0 ? e.inst : l ? l->inst : -1, to = routeOf (inst, t); if (to == t && sent < 0) { stay (e); continue; }
        if (sent >= 0 && sent != to) { Event off { e.offset, 1, far (e.col), l ? l->note : 0, l ? l->inst : -1, 0, 0, 0, false }; addEvent (sent, off); sent = -1; } if (to == t) { stay (e); continue; }
        if (sent < 0) stay ({ e.offset, 1, e.col, 0, -1, 0, 0, 0, false }); // what sounds here in this column ends, as before any new note
        if (l) { l->note = e.note; l->vol = e.vol; l->step = e.step; l->step.prob = 1; l->step.speed = 0; l->inst = inst; } sent = (short) to; e.inst = inst; e.col = far (e.col); addEvent (to, e);
    }
}
void Engine::fire (TrackState& ts, const Event& e, float startParam)
{
    if (e.type == 6) { auto& m = ts.mods[(size_t) e.col]; m.target = e.note - m.base; m.rate = std::max (1, e.vol) / 16.0; m.gliding = true; ts.last[(size_t) e.col].note = e.note; return; }
    if (e.type == 2) { auto hit = [&] (int col) { return e.col >= kSentCol ? col == e.col : col >= 0 && col < kSentCol; }; /* guests from other tracks are cut by their own */ for (auto& v : ts.voices) if (v.active && hit (v.col)) v.dying = true; for (auto& v : ts.synths) if (v.active && hit (v.col)) v.dying = true; if (hosting) for (auto& v : ts.libs) if (v.active && v.held && hit (v.col)) { libOff (hostAt (e.offset), v); v.held = false; } return; }
    if (e.type == 1) // release: pattern OFF by column, live by note (one-shots ignore live releases, unless they are looping)
    {
        for (auto& v : ts.voices)
            if (v.active && v.col == e.col && (e.col >= 0 || (v.note == e.note && (v.looping || ! v.oneShot)))) v.stage = 3;
        for (auto& v : ts.synths) if (v.active && v.col == e.col && (e.col >= 0 || v.note == e.note)) v.gate = false;
        if (hosting) for (auto& v : ts.libs) if (v.active && v.held && v.col == e.col && (e.col >= 0 || v.note == e.note)) { libOff (hostAt (e.offset), v); v.held = false; }
        return;
    }
    if (e.type == 4 || e.type == 5) // pads let go or cut: the synths on them
    {
        auto mine = [&] (int pad) { if (pad == e.note) return true; const auto& ip = song->instruments[(size_t) e.inst]; return e.type == 5 && e.vol > 0 && ip && ip->rack && ip->rack->pads[(size_t) pad].choke == e.vol; };
        if (hosting) for (auto& v : ts.libs) if (v.active && v.pad >= 0 && (v.rack >= 0 ? v.rack : v.inst) == e.inst && mine (v.pad)) { if (v.held) libOff (hostAt (e.offset), v); v.held = false; if (e.type == 5 && v.pad != e.note) { libKill (hostAt (e.offset), v); v = {}; } }
        if (code && &ts == &tracks[(size_t) song->layout.front()]) for (int k = 0; k < kPads; ++k) if (mine (k)) if (const auto& ip = song->instruments[(size_t) e.inst]; ip && ip->rack && ip->rack->pads[(size_t) k].useCode) code->padOff (std::min (CodeSource::kBlock - 1, codePos + e.offset), e.inst, k, e.type == 5);
    }
    if (e.type == 4) { for (auto& v : ts.voices) if (v.active && v.pad == e.note && v.slot == e.inst) v.stage = 3; return; }
    if (e.type == 5) { for (auto& v : ts.voices) if (v.active && v.pad >= 0 && v.slot == e.inst && (v.pad == e.note || (e.vol > 0 && v.inst->rack && v.inst->rack->pads[(size_t) v.pad].choke == e.vol))) { v.dying = true; if (v.mod) { v.inc *= std::pow (2.0, v.mod->semis() / 12); v.gain *= v.mod->gain(); v.mod = nullptr; v.was = 1; } } return; }
    if (e.type == 3)
    {
        const auto& ip = song->instruments[(size_t) e.inst]; if (! ip || ! ip->rack) return; const auto& p = ip->rack->pads[(size_t) e.note]; const int t = (int) (&ts - tracks.data());
        ColMod* mod = nullptr; if (e.slice > 0) { const int k = (e.slice - 1) / 3; auto& from = tracks[(size_t) (k / kCols)]; mod = &from.mods[(size_t) (k % kCols)]; letGoOf (from, mod); mod->begin (e.note, (e.slice - 1) % 3); }
        const int own = padBusOf (e.inst, e.note); if (own >= 0) padOwner[(size_t) (e.inst * kPads + e.note)] = t + 1;
        if (p.synthOn())
        {
            const float level = p.level / 0.8f * (float) std::max (1, e.vol) / 127.0f, note = 60 + p.pitch + e.step.bend, pan = juce::jlimit (-1.0f, 1.0f, p.pan + e.step.pan);
            if (p.via >= 0) { if (p.via < (int) song->instruments.size() && song->instruments[(size_t) p.via] && song->instruments[(size_t) p.via]->plugin) { auto q = e; q.type = 0; q.col = -2; q.inst = p.via; q.note = juce::jlimit (0, 127, 60 + juce::roundToInt (p.pitch)); q.vol = juce::jlimit (1, 127, juce::roundToInt (level * 127)); if (p.mode == padOneShot && q.step.len <= 0) q.step.len = (float) (0.25 * rate * laneInc (t)); viaRack = e.inst; viaPad = e.note; fire (ts, q, startParam); viaRack = viaPad = -1; } }
            else if (! p.useCode) fireLib (t, e, e.inst, *p.lib, note, level, pan, e.note); else if (code) code->padOn (std::min (CodeSource::kBlock - 1, codePos + e.offset), t, e.inst, e.note, level, note, pan);
        }
        if (! p.sampleOn()) return; const int layers = 1 + (int) p.more.size(), pick = p.layering == 1 ? std::min (layers - 1, std::max (0, e.vol) * layers / 128) : p.layering == 2 ? padTurn (e.inst, e.note, layers) : p.layering == 3 ? juce::Random::getSystemRandom().nextInt (layers) : p.layering == 4 ? juce::jlimit (0, layers - 1, (int) std::floor ((float) std::max (0, e.vol) / 127.0f * (float) (layers - 1) + juce::Random::getSystemRandom().nextFloat() * 1.6f - 0.3f)) : -1;
        for (int k = 0; k < layers; ++k)
        {
        if (layers > 1 && pick >= 0 && k != pick) continue; const auto* more = k > 0 ? &p.more[(size_t) k - 1] : nullptr; const auto& data = more ? more->sample : p.sample; if (! data || data->length() < 2) continue;
        Voice* v = &ts.voices[0]; for (auto& c : ts.voices) { if (! c.active) { v = &c; break; } if (c.age < v->age) v = &c; }
        *v = {}; v->pad = e.note; v->slot = e.inst; v->note = e.note; v->gain = p.level / 0.8f * (more ? more->level / 0.8f : 1.0f) * std::pow ((float) std::max (1, e.vol) / 127.0f, 1.5f); const double len = data->length();
        v->start = more ? 0 : p.start * len; v->end = std::max (v->start + 1, more ? len : p.end * len); v->attack = p.attack; v->release = p.release; v->loop = p.loop && p.mode != padOneShot ? loopForward : loopOff; v->oneShot = p.mode == padOneShot;
        v->ls = v->start; v->le = v->end; v->looping = v->loop != loopOff && v->le - v->ls > 8; v->from = e.inst; if (! more) { v->points = true; v->data = data.get(); v->inst = ip; placePoints (t, *v, *firePt, fireLine, true); } v->inc = std::pow (2.0, (p.pitch + (more ? more->pitch : 0) + e.step.bend) / 12.0);
        Step st = e.step; st.bend = 0; st.pan = juce::jlimit (-1.0f, 1.0f, st.pan + p.pan); setShape (v->shape, st); auto ev = e; ev.reverse = p.reverse != e.reverse; begin (*v, ip, *data, ev, startParam); v->mod = mod; v->was = mod ? mod->gain() : 1.0f;
        }
        return;
    }
    if (e.col >= 0)
    {
        if (e.col < kCols) { auto& l = ts.last[(size_t) e.col]; l.note = e.note; l.vol = e.vol; l.step = e.step; l.step.prob = 1; l.step.speed = 0; if (e.inst >= 0) l.inst = e.inst; }
        if (e.col < kCols) { auto& m = ts.mods[(size_t) e.col]; letGoOf (ts, &m); m.begin (e.note, e.slice); }
        else if (const int c = (e.col - kSentCol) % 1024; e.col >= kSentCol && c < kCols) { auto& from = tracks[(size_t) ((e.col - kSentCol) / 1024)]; auto& m = from.mods[(size_t) c]; letGoOf (from, &m); m.begin (e.note, e.slice); }
        for (auto& v : ts.voices) if (v.active && v.col == e.col) v.dying = true; // columns are monophonic
        for (auto& v : ts.synths) if (v.active && v.col == e.col) v.dying = true;
        if (hosting) for (auto& v : ts.libs) if (v.active && v.held && v.col == e.col) { libOff (hostAt (e.offset), v); v.held = false; }
    }
    const int ii = e.inst >= 0 ? e.inst : (e.col >= 0 && e.col < kCols ? ts.last[(size_t) e.col].inst : -1);
    if (ii < 0 || ii >= (int) song->instruments.size()) return;
    const auto& ip = song->instruments[(size_t) ii];
    if (ip && ip->synth) { if (guitarOn && ii == guitarInst && e.col >= 0 && ! song->tracks[(size_t) (&ts - tracks.data())].synth.byNotes) return; fireSynth (ts, e, ii); return; } // the guitar itself plays it: its notes in the grid are written down, not heard twice
    if (ip && ip->plugin)
    {
        if (! hosting || ii >= (int) graph->plugs.size() || ! graph->plugs[(size_t) ii]) return; auto& b = *graph->plugs[(size_t) ii]; const int note = juce::jlimit (0, 127, e.note + juce::roundToInt (e.step.bend)), at = hostAt (e.offset);
        for (auto& x : tracks) for (auto& v : x.libs) if (v.active && v.held && v.synth < 0 && v.inst == ii && v.plugNote == note) libOff (at, v); // the same key twice: let go first
        LibVoice* v = &ts.libs[0]; for (auto& c : ts.libs) { if (! c.active) { v = &c; break; } if (c.age < v->age) v = &c; } if (v->active) libKill (at, *v);
        *v = {}; v->inst = ii; v->col = e.col; v->note = e.note; v->plugNote = note; v->synth = -1; v->active = v->held = true; v->age = clock + e.offset; v->life = e.step.len; v->rack = viaRack; v->pad = viaPad; b.track = (int) (&ts - tracks.data()); b.bus = viaPad >= 0 ? padBusOf (viaRack, viaPad) + 1 : 0; b.midi (at, 0x90, note, juce::jlimit (1, 127, e.vol < 0 ? 100 : e.vol)); return;
    }
    if (ip && ip->lib) { fireLib ((int) (&ts - tracks.data()), e, ii, *ip->lib, (float) e.note + e.step.bend, ip->gain * (e.vol < 0 ? 0.8f : (float) e.vol / 127.0f), e.step.pan); return; }
    if (! ip) return; if (ip->font) return fireFont (ts, e, ii, ip, startParam); const SampleData* data = ip->sample.get(); int root = ip->root; bool deep = false;
    if (ip->zones) { data = nullptr; for (auto& z : *ip->zones) if (e.note >= z.lo && e.note <= z.hi) { data = z.sample.get(); root = z.root; } deep = ip->piano; }
    if (data == nullptr || data->length() < 2) return;

    if (e.col < 0) for (auto& v : ts.voices) if (v.active && v.col < 0 && v.looping && v.note == e.note) v.dying = true; // never stack the same live loop

    Voice* v = &ts.voices[0];
    for (auto& c : ts.voices) { if (! c.active) { v = &c; break; } if (c.age < v->age) v = &c; }
    const auto& in = *ip;
    const double len = data->length();
    *v = {}; v->col = e.col; if (auto* m = modAt ((int) (&ts - tracks.data()), e.col)) { v->mod = m; v->was = v->mod->gain(); } v->note = e.note; v->attack = in.attack; v->decay = in.decay; v->sustain = in.sustain; v->release = in.release; v->loop = in.loop; v->oneShot = in.oneShot && ! in.zones;
    setShape (v->shape, e.step); const float hard = e.vol < 0 ? 1.0f : (float) e.vol / 127.0f; v->gain = in.gain * (deep ? 0.12f + 0.88f * hard * hard : hard);
    if (deep) { v->shape.on = true; v->shape.cut = std::min (v->shape.cut, 0.66f + 0.33f * hard + 0.0012f * (float) (e.note - 60)); } // a soft touch is darker as well as quieter
    v->start = in.start * len; v->end = std::max (v->start + 1, in.end * len);
    double semis = e.note - root + e.step.bend;
    if (! in.slices.empty())
    {
        const int s = sliceOf (e.note, (int) in.slices.size()); for (int q = 0; q < (int) song->instruments.size() && q < kMaxInst; ++q) if (song->instruments[(size_t) q] == ip) sliceLit[(size_t) (q * 128 + s % 128)].fetch_add (1, std::memory_order_relaxed);
        v->start = in.slices[(size_t) s];
        v->end = s + 1 < (int) in.slices.size() ? in.slices[(size_t) s + 1] : len;
        semis = e.step.bend;
    }
    else if (in.loop != loopOff)
    {
        v->ls = std::max (v->start, in.loopStart * len); v->le = std::min (v->end, in.loopEnd * len);
        v->looping = v->le - v->ls > 8;
    }
    v->from = ii; if (in.slices.empty() && ! in.zones) { v->points = true; v->data = data; v->inst = ip; placePoints ((int) (&ts - tracks.data()), *v, *firePt, fireLine, true); }
    v->inc = std::pow (2.0, (semis + in.fine / 100.0) / 12.0); auto ev = e; ev.reverse = in.reverse != e.reverse; begin (*v, ip, *data, ev, startParam);
}
// A note of a SoundFont or SFZ instrument: every zone that has this key, this strength and its turn starts a voice of its own.
void Engine::fireFont (TrackState& ts, const Event& e, int inst, const InstPtr& ip, float startParam)
{
    if (! ip->zones || ip->zones->empty() || e.note < 0 || e.note > 127) return;
    const auto& in = *ip; const int vel = e.vol < 0 ? 127 : juce::jlimit (1, 127, e.vol), turn = fontTurns[(size_t) inst][(size_t) e.note]++; const float hard = (float) vel / 127.0f, dice = juce::Random::getSystemRandom().nextFloat();
    std::array<const Zone*, 16> play; int n = 0;
    for (auto& z : *in.zones)
        if (e.note >= z.lo && e.note <= z.hi && vel >= z.loVel && vel <= z.hiVel && dice >= z.loRand && (dice < z.hiRand || z.hiRand >= 1) && turn % z.turns == z.turn && z.sample && z.sample->length() > 1) { play[(size_t) n++] = &z; if (n == (int) play.size()) break; }
    for (auto& v : ts.voices) // before any of them starts, so that the parts of one note never cut each other
    {
        if (! v.active || v.zone == nullptr || v.from != inst) continue;
        if (e.col < 0 && v.col < 0 && v.note == e.note && ! v.oneShot) v.stage = 3; // the same key again: the old one fades as if let go
        for (int k = 0; k < n; ++k) if (play[(size_t) k]->group != 0 && v.zone->offBy == play[(size_t) k]->group) { if (v.zone->offSlowly) v.stage = 3; else v.dying = true; }
    }
    auto* mod = modAt ((int) (&ts - tracks.data()), e.col);
    for (int k = 0; k < n; ++k)
    {
        const auto& z = *play[(size_t) k]; const auto& data = *z.sample; const int len = data.frames(); const bool plain = in.font->onDisk();
        Voice* v = &ts.voices[0]; for (auto& c : ts.voices) { if (! c.active) { v = &c; break; } if (c.age < v->age) v = &c; }
        *v = {}; v->col = e.col; v->note = e.note; v->from = inst; v->zone = &z; if (mod) { v->mod = mod; v->was = mod->gain(); }
        const float heard = z.velocity >= 0 ? 1 - z.velocity * (1 - hard * hard) : 1 + z.velocity * hard * hard; v->left = z.left; v->right = z.right;
        float by[5] {}; for (auto& m : z.mods) by[m.to] += m.at (e.note, vel); v->gain = in.gain * heard * (by[ZoneMod::loudness] == 0 ? 1.0f : std::pow (10.0f, -std::max (0.0f, by[ZoneMod::loudness]) / 200)); const float cut = z.cut + by[ZoneMod::brightness] / 11959; auto longer = [&] (float t, int k) { return by[k] == 0 ? t : std::min (100.0f, std::max (t, 0.001f) * std::exp2 (by[k] / 1200)); };
        setShape (v->shape, e.step); if (cut < 1) { v->shape.on = true; v->shape.cut = std::min (v->shape.cut, std::max (0.0f, cut)); }
        const auto up = (float) (60 - e.note); v->wait = (int) (z.delay * (float) rate); v->hold = (int) (z.hold * (z.holdPerKey == 0 ? 1.0f : std::exp2 (z.holdPerKey * up)) * (float) rate);
        v->attack = longer (z.attack, ZoneMod::attack) + in.attack; v->decay = longer (z.decay, ZoneMod::decay) * (z.decayPerKey == 0 ? 1.0f : std::exp2 (z.decayPerKey * up)); v->sustain = z.sustain; v->release = longer (z.release, ZoneMod::release) + in.release; v->oneShot = z.oneShot;
        v->start = juce::jlimit (0, len - 2, z.start); v->end = juce::jlimit ((int) v->start + 1, len, z.end > 0 ? z.end : len); v->loop = z.loop;
        if (z.loop != loopOff) { v->ls = std::max ((int) v->start, z.loopStart); v->le = std::min ((int) v->end, z.loopEnd); v->looping = v->le - v->ls > 1; }
        v->inc = std::exp2 (((e.note - z.root) * z.perKey / 100.0 + z.cents / 100.0 + e.step.bend + in.fine / 100.0) / 12.0); auto ev = e;
        if (plain) // the knobs and buttons of a sampler, as for a sample in memory
        {
            v->plain = true; v->gain = in.gain * (e.vol < 0 ? 1.0f : hard); v->left = v->right = 1; v->attack = in.attack; v->decay = in.decay; v->sustain = in.sustain; v->release = in.release; v->oneShot = in.oneShot; v->loop = in.loop; v->start = in.start * len; v->end = std::max (v->start + 1, in.end * len); ev.reverse = in.reverse != e.reverse;
            v->looping = false; if (in.loop != loopOff) { v->ls = std::max (v->start, in.loopStart * len); v->le = std::min (v->end, in.loopEnd * len); v->looping = v->le - v->ls > 8; } v->inc = std::exp2 ((e.note - in.root + e.step.bend + in.fine / 100.0) / 12.0);
        }
        begin (*v, ip, data, ev, startParam); attach (*v);
    }
}
// A sample whose end is on the disk: from here on the voice counts what it has heard, and never turns round itself.
void Engine::attach (Voice& v)
{
    const auto& d = *v.data; if (! d.stream) return; const int head = d.length(); v.streamed = true; v.way = { (juce::int64) v.pos, (juce::int64) v.ls, (juce::int64) v.le, v.dir, v.looping ? v.loop : (int) loopOff };
    const bool more = v.dir < 0 ? v.pos >= head : v.looping ? v.le > head : v.end > head; const auto first = v.dir > 0 ? std::max<juce::int64> (0, head - v.way.from) : 0; if (v.looping) v.oneShot = false;
    v.end = v.looping ? 1.0e15 : v.dir > 0 ? v.end - v.pos : v.pos - v.start + 1; v.start = 0; v.pos = 0; v.dir = 1; v.looping = false; if (! more) return;
    v.tap.slot = feeder->claim (d.stream, v.way, first); for (int i = 0; offline && v.tap.slot == nullptr && i < 2000; ++i) { feeder->hurry(); juce::Thread::sleep (1); v.tap.slot = feeder->claim (d.stream, v.way, first); }
}
int Engine::gather (Voice& v, juce::int64 from, int n, float* l, float* r) // how many are not there yet
{
    const auto& d = *v.data; auto* s = v.tap.slot; const int head = d.length(); const juce::int64 all = d.frames(); const float* a = d.audio.getReadPointer (0); const float* b = d.audio.getReadPointer (d.audio.getNumChannels() > 1 ? 1 : 0); if (s) s->need.store (std::max<juce::int64> (0, from - 4), std::memory_order_release);
    if (offline && s) for (int i = 0; i < 20000 && ! s->failed && s->filled.load() < from + n; ++i) { feeder->hurry(); juce::Thread::sleep (i < 50 ? 0 : 1); } // an export waits for the disk
    int gone = 0; for (int i = 0; i < n; ++i) { const auto k = from + i, p = v.way.at (std::max<juce::int64> (0, k)); l[i] = r[i] = 0; if (k < 0 || p < 0 || p >= all) continue; if (p < head) { l[i] = a[p]; r[i] = b[p]; } else if (s && s->has (k)) { l[i] = s->left (k); r[i] = s->right (k); } else ++gone; } return gone;
}
void Engine::begin (Voice& v, const InstPtr& ip, const SampleData& data, const Event& e, double startParam)
{
    v.inst = ip; v.data = &data; v.active = true; v.age = clock + e.offset; v.inc *= data.rate / rate;
    const double ofs = juce::jlimit (0.0, 0.999, (double) e.startOfs + startParam) * (v.end - v.start);
    if (e.reverse) { v.dir = -1; v.pos = v.end - 1 - ofs; v.looping = false; } else v.pos = v.start + ofs;
    const bool click = v.pos > 0.5 && v.dir > 0;
    v.env = v.attack > 0.0005f || click ? 0.0f : 1.0f;
    v.stage = v.env < 1 ? 0 : 1;
}

void Engine::fireSynth (TrackState& ts, const Event& e, int inst)
{
    const auto& patch = *song->instruments[(size_t) inst]->synth; bool mono = false;
    for (auto& m : patch.modules) if (m.type == mKeys) mono = m.v[1] >= 0.5f;
    SynthVoice* v = nullptr;
    for (auto& c : ts.synths)
    {
        if (c.active && c.col < 0 && e.col < 0 && c.inst == inst && (mono || c.note == e.note)) c.dying = true;
        if (! c.active && v == nullptr) v = &c;
    }
    if (v == nullptr) { v = &ts.synths[0]; for (auto& c : ts.synths) if (c.dying > v->dying || (c.dying == v->dying && c.age < v->age)) v = &c; }
    const float pitch = (float) (e.note - 60) / 12;
    v->start (inst, e.col, e.note, e.vol < 0 ? 0.8f : (float) e.vol / 127.0f, ts.everPlayed ? ts.lastPitch : pitch, clock + e.offset, (juce::uint32) (clock + e.offset) * 31u + (juce::uint32) e.note);
    v->heldBend = 1000; v->heldGain = 1; v->was = 1; if (const auto* m = modAt ((int) (&ts - tracks.data()), e.col)) v->was = m->gain(); setShape (ts.shapes[(size_t) (v - ts.synths.data())], e.step);
    ts.lastPitch = pitch; ts.everPlayed = true;
}

// ---------------------------------------------------------------- library synths
// The server works a block ahead of nothing: a note goes into its next block at the same place, so it always sounds 64 samples late, steadily.
float Engine::libValue (const Instrument& in, int inst, int p, const PatternTrack* pt, double line) const
{
    float v = in.lib->v[(size_t) p]; const int key = synKey (inst, p / 6, p % 6);
    if (pt != nullptr && line >= 0) if (const auto& c = pt->curves[key]; ! c.empty() && ! held (key)) v = evalCurve (c, line);
    applyLfo (-1, key, 1, &v); return v;
}
void Engine::letLibsGo (TrackState& ts, bool now) { if (hosting) for (auto& v : ts.libs) if (v.active) { if (now) { libKill (hostPos, v); v = {}; } else if (v.held) { libOff (hostPos, v); v.held = false; } } }
void Engine::libOff (int offset, LibVoice& v) { if (v.synth >= 0) { if (synthHost) synthHost->off (offset, v.id); return; } if (v.inst < (int) graph->plugs.size()) if (auto& b = graph->plugs[(size_t) v.inst]) b->midi (offset, 0x80, v.plugNote, 0); v.active = false; }
void Engine::libKill (int offset, LibVoice& v) { if (v.synth >= 0) { if (synthHost) synthHost->kill (offset, v.id); } else if (v.held) libOff (offset, v); }
// Once every 64 samples: plug-in instruments are played into the track that last sent them a note, and told what automation says.
void Engine::runPlugins()
{
    taken.fill (false); const bool run = playing; const auto* pat = run ? song->patterns[(size_t) currentPattern()].get() : nullptr;
    for (size_t i = 0; i < graph->plugs.size(); ++i)
    {
        auto* b = graph->plugs[i].get(); if (b == nullptr) continue; const auto& in = *song->instruments[i]; std::array<float, kPlugKnobs> v = in.plugV;
        if (run) for (int t : song->layout) if (const auto& cs = pat->tracks[(size_t) t].curves; cs.hasSynth()) for (int k = 0; k < kPlugKnobs; ++k) { const int key = synKey ((int) i, k / 6, k % 6); if (const auto& c = cs[key]; ! c.empty() && ! held (key)) v[(size_t) k] = evalCurve (c, std::fmod (tracks[(size_t) t].local, (double) pat->lines)); }
        tick = 1 << 20; for (int k = 0; k < kPlugKnobs; k += 6) { const int m = std::min (6, kPlugKnobs - k); applyLfo (-1, synKey ((int) i, k / 6, 0), m, v.data() + k); }
        for (int k = 0; k < (int) std::min<size_t> (kPlugKnobs, in.plugin->knobs.size()); ++k) if (std::abs (v[(size_t) k] - b->sent[(size_t) k].load()) > 1.0e-5f) { b->sent[(size_t) k] = v[(size_t) k]; b->set (k, v[(size_t) k]); }
        float l[PluginBox::kBlock] {}, r[PluginBox::kBlock] {}; if (b->listens()) { int from = listenOn[i]; if (from < 0 || ! song->has (from) || ! monitor[(size_t) from]) from = b->track >= 0 && song->has (b->track) && monitor[(size_t) b->track] ? b->track : -1; if (from >= 0) { taken[(size_t) from] = true; b->track = from; std::copy_n (plugLiveWas.getReadPointer (0), PluginBox::kBlock, l); std::copy_n (plugLiveWas.getReadPointer (1), PluginBox::kBlock, r); } } b->run (l, r, song->bpm, absLines / song->lpb, run); const int t = b->bus > 0 && b->bus <= (int) graph->pads.size() ? kTracks + b->bus - 1 : song->has (b->track) ? b->track : song->layout.front(); const float g = in.gain / 0.8f;
        if (! (juce::FloatVectorOperations::findMaximum (l, PluginBox::kBlock) < 40.0f && juce::FloatVectorOperations::findMaximum (r, PluginBox::kBlock) < 40.0f)) continue; // never pass on a runaway
        juce::FloatVectorOperations::addWithMultiply (hostOut.getWritePointer (t * 2), l, g, PluginBox::kBlock); juce::FloatVectorOperations::addWithMultiply (hostOut.getWritePointer (t * 2 + 1), r, g, PluginBox::kBlock);
    }
}
void Engine::fireLib (int t, const Event& e, int inst, const LibPatch& patch, float note, float level, float pan, int pad)
{
    if (! synthHost) return; auto& ts = tracks[(size_t) t]; const auto& in = *song->instruments[(size_t) inst]; const auto& synth = synthLibrary()[(size_t) patch.index]; const int n = std::min (kLibParams, (int) std::min (patch.v.size(), synth.params.size()));
    LibVoice* v = &ts.libs[0]; for (auto& c : ts.libs) { if (! c.active) { v = &c; break; } if (c.age < v->age) v = &c; }
    if (v->active) libKill (hostAt (e.offset), *v); // out of voices: the oldest goes
    *v = {}; v->id = libId++; if (libId > (1 << 30)) libId = 1 << 24; v->inst = inst; v->col = e.col; v->note = e.note; v->synth = patch.index; v->active = true; v->held = synth.gate >= 0; v->age = clock + e.offset; v->life = e.step.len; v->pad = pad;
    if (pad >= 0) { v->col = -2; if (in.rack->pads[(size_t) pad].mode == padOneShot && v->life <= 0) v->life = 0.25 * rate * laneInc (t); } // a held synth on a one-shot pad is let go after a quarter of a second
    const auto* pt = playing ? &song->patterns[(size_t) currentPattern()]->tracks[(size_t) t] : nullptr; const double line = playing ? std::fmod (ts.local, (double) song->patterns[(size_t) currentPattern()]->lines) : -1; std::array<float, kLibParams> real {};
    for (int p = 0; p < n; ++p) { v->v[(size_t) p] = pad >= 0 ? patch.v[(size_t) p] : libValue (in, inst, p, pt, line); real[(size_t) p] = synth.params[(size_t) p].value (v->v[(size_t) p]); }
    const int own = pad >= 0 ? padBusOf (inst, pad) : -1; synthHost->on (hostAt (e.offset), own >= 0 ? kTracks + own : t, v->id, v->synth, note, level, pan, real.data(), n);
}
void Engine::renderLibs (int t, const PatternTrack& pt, float* l, float* r, int n, double line, double linc)
{
    // hostOut holds this whole block, and l and r are a piece of the segment, which never crosses its end.
    auto& ts = tracks[(size_t) t]; const int at = hostPos + (int) (l - work.getReadPointer (0)); if (at + n > SynthHost::kBlock) return;
    if (at == 0) for (int c = 0; c < 2; ++c) if (! (hostOut.getMagnitude (t * 2 + c, 0, SynthHost::kBlock) < 12.0f)) { hostOut.clear (t * 2, 0, SynthHost::kBlock); hostOut.clear (t * 2 + 1, 0, SynthHost::kBlock); for (auto& v : ts.libs) if (v.active) { libKill (0, v); v = {}; } } // a filter that ran away: silence it
    juce::FloatVectorOperations::add (l, hostOut.getReadPointer (t * 2, at), n); juce::FloatVectorOperations::add (r, hostOut.getReadPointer (t * 2 + 1, at), n);
    for (auto& v : ts.libs)
    {
        if (! v.active) continue; const auto* in = v.inst < (int) song->instruments.size() ? song->instruments[(size_t) v.inst].get() : nullptr;
        if (v.synth < 0) { if (in == nullptr || ! in->plugin) { v = {}; continue; } if (v.life > 0 && (v.life -= linc * n) <= 0) { v.life = 0; if (v.held) libOff (std::min (at + n - 1, SynthHost::kBlock - 1), v); } continue; }
        const auto* patch = in == nullptr ? nullptr : v.pad < 0 ? in->lib.get() : in->rack ? in->rack->pads[(size_t) v.pad].lib.get() : nullptr;
        if (patch == nullptr || patch->index != v.synth) { libKill (std::min (at, SynthHost::kBlock - 1), v); v = {}; continue; } // its instrument was removed or replaced
        if (v.life > 0 && (v.life -= linc * n) <= 0) { v.life = 0; if (v.held) { libOff (std::min (at + n - 1, SynthHost::kBlock - 1), v); v.held = false; } }
        if (at != 0 || (hostBlock & 1)) continue; const auto& synth = synthLibrary()[(size_t) v.synth]; // turned or automated settings, every other block: Sonic Pi's synths notice a change by its edge, and miss one that comes right after another
        for (int p = 0; p < (int) std::min ({ (size_t) kLibParams, patch->v.size(), synth.params.size() }); ++p) if (const float x = v.pad >= 0 ? patch->v[(size_t) p] : libValue (*in, v.inst, p, &pt, line); std::abs (x - v.v[(size_t) p]) > 1.0e-5f) { v.v[(size_t) p] = x; synthHost->set (v.id, v.synth, p, synth.params[(size_t) p].value (x)); }
    }
}

void Engine::synthKnobs (int t, const PatternTrack& pt, const SynthPlan& plan, int inst, double line, SynthKnobs& knobs)
{
    const bool autom = line >= 0 && pt.curves.hasSynth();
    for (auto& m : plan.inst->synth->modules)
    {
        auto& k = knobs[(size_t) m.id]; k = m.v;
        if (autom) for (int i = 0; i < 6; ++i) { const int key = synKey (inst, m.id, i); if (const auto& c = pt.curves[key]; ! c.empty() && ! held (key)) k[(size_t) i] = evalCurve (c, line); }
        applyLfo (t, synKey (inst, m.id, 0), 6, k.data());
    }
}
// One piece of the guitar synth: its ear hears the clean guitar, and one voice that never ends plays what it heard. The clean guitar is left as loud as the mix says.
void Engine::renderGuitar (int t, const PatternTrack& pt, float* l, float* r, int at, int n, double line, double linc, float lean)
{
    auto& ts = tracks[(size_t) t]; auto& v = ts.guitar; const auto& gs = song->tracks[(size_t) t].synth; const auto& plan = *graph->synths[(size_t) guitarInst]; float *gl = guitarIn.getWritePointer (0, at), *gr = guitarIn.getWritePointer (1, at);
    static const float none[kChunk] {}; const bool own = gs.byNotes; const float *hl = ! own ? gl : guitarLive[0] ? guitarLive[0] + at : none, *hr = ! own ? gr : guitarLive[1] ? guitarLive[1] + at : none; // when the notes play it, only the hands do so too
    if (gs.bypass && ts.wet <= 0.0005f) { v.active = false; ts.ear.gate = false; ts.wet = 0; heard[(size_t) t] = 0; guitarLock[(size_t) t] = 0; for (int i = 0; i < n; ++i) { guitarLevel[(size_t) t] = std::max (guitarLevel[(size_t) t].load(), 0.5f * std::abs (hl[i] + hr[i])); const float g = ts.dry + (mixTo[1] - ts.dry) * (float) (i + 1) / (float) n; gl[i] *= g; gr[i] *= g; } ts.dry = mixTo[1]; return; } // bypassed: only the clean guitar goes through, and nothing listens
    const bool plays = ! gs.byNotes || monitor[(size_t) t]; ts.ear.sense = gs.sense; ts.ear.process (hl, hr, n); for (int i = 0; i < n; ++i) guitarLevel[(size_t) t] = std::max (guitarLevel[(size_t) t].load(), 0.5f * std::abs (hl[i] + hr[i])); heard[(size_t) t] = plays && ts.ear.gate ? 60 + 12 * ts.ear.octave : 0.0f;
    const float ease = 1 - std::exp (-(float) n / (0.006f * (float) rate)), wet = ts.wet + ease * ((plays ? mixTo[0] : 0.0f) - ts.wet), dry = ts.dry + ease * (mixTo[1] - ts.dry);
    if (wet > 0.0005f || ts.wet > 0.0005f)
    {
        if (! v.active || v.inst != guitarInst) { v.start (guitarInst, -1, 60, 0.8f, ts.ear.octave, clock, 77); v.gate = false; v.standing = true; }
        v.played = ts.ear.octave; v.velocity = ts.ear.velocity; v.gate = ts.ear.gate; float a[kChunk] {}, b[kChunk] {}; SynthKnobs knobs; synthKnobs (t, pt, plan, guitarInst, line, knobs); v.render (plan, knobs, { hl, hr, linc, line, lean }, a, b, n); guitarLock[(size_t) t] = v.locked (plan);
        for (int i = 0; i < n; ++i) { const float g = ts.wet + (wet - ts.wet) * (float) (i + 1) / (float) n; l[i] += g * a[i]; r[i] += g * b[i]; }
    }
    else v.active = false;
    for (int i = 0; i < n; ++i) { const float g = ts.dry + (dry - ts.dry) * (float) (i + 1) / (float) n; gl[i] *= g; gr[i] *= g; } ts.wet = wet; ts.dry = dry;
}
void Engine::renderSynths (int t, const PatternTrack& pt, const juce::AudioBuffer<float>& in, int inPos, float* l, float* r, int n, double line, double linc, float lean)
{
    SynthKnobs knobs; int ready = -1;
    for (auto& v : tracks[(size_t) t].synths)
    {
        if (! v.active) continue;
        const auto* plan = v.inst < (int) graph->synths.size() ? graph->synths[(size_t) v.inst].get() : nullptr;
        if (plan == nullptr) { v.active = false; continue; } // its instrument was removed or replaced
        if (ready != v.inst)
        {
            ready = v.inst; synthKnobs (t, pt, *plan, v.inst, line, knobs);
        }
        const float* il = in.getNumChannels() > 0 ? in.getReadPointer (0, inPos) : nullptr;
        const float* ir = in.getNumChannels() > 1 ? in.getReadPointer (1, inPos) : il; if (guitarOn && v.inst == guitarInst) { il = guitarIn.getReadPointer (0, inPos - guitarAt); ir = guitarIn.getReadPointer (1, inPos - guitarAt); } auto& sh = tracks[(size_t) t].shapes[(size_t) (&v - tracks[(size_t) t].synths.data())];
        const ColMod* m = modAt (t, v.col); const float moved = m == nullptr ? 0.0f : v.heldBend != 1000 ? v.heldBend : (float) m->semis() / 12, level = m == nullptr ? 1.0f : v.heldBend != 1000 ? v.heldGain : m->gain(); const float bend = lean + moved;
        if (! sh.on && level == 1 && v.was == 1) { v.render (*plan, knobs, { il, ir, linc, line, bend }, l, r, n); continue; }
        if (! sh.on) { float a[kChunk] {}, b[kChunk] {}; v.render (*plan, knobs, { il, ir, linc, line, bend }, a, b, n); for (int i = 0; i < n; ++i) { const float g = v.was + (level - v.was) * (float) i / (float) n; l[i] += g * a[i]; r[i] += g * b[i]; } v.was = level; continue; }
        float a[kChunk] {}, b[kChunk] {}; int at = 0;
        if (sh.life > 0) { const double left = sh.life / linc; if (left <= n) { at = std::min (n, (int) std::ceil (left)); if (at > 0) v.render (*plan, knobs, { il, ir, linc, line, bend + sh.bend / 12 }, a, b, at); v.gate = false; sh.life = 0; } else sh.life -= linc * n; }
        if (at < n && v.active) v.render (*plan, knobs, { il ? il + at : il, ir ? ir + at : ir, linc, line, bend + sh.bend / 12 }, a + at, b + at, n - at);
        if (level != 1 || v.was != 1) { for (int i = 0; i < n; ++i) { const float g = v.was + (level - v.was) * (float) i / (float) n; a[i] *= g; b[i] *= g; } v.was = level; }
        applyShape (sh, a, b, l, r, n);
    }
}

void Engine::setShape (Shape& s, const Step& e) { s = {}; s.on = e.shaped(); s.cut = e.cut; s.dec = e.dec; s.pan = e.pan; s.bend = e.bend; s.life = e.len; }
// A step's own low-pass (12 dB), decay and pan.
void Engine::applyShape (Shape& s, const float* l, const float* r, float* tl, float* tr, int n) const
{
    const bool filter = s.cut < 1; const float g = filter ? (float) std::tan (juce::MathConstants<double>::pi * std::min (0.49, 20.0 * std::pow (1000.0, s.cut) / rate)) : 0, k = 1.2f, a1 = 1 / (1 + g * (g + k));
    const float fall = s.dec < 1 ? (float) std::exp (-4.6 / (decaySeconds (s.dec) * rate)) : 1, pl = std::min (1.0f, 1 - s.pan), pr = std::min (1.0f, 1 + s.pan);
    for (int i = 0; i < n; ++i)
    {
        float x[2] = { l[i], r[i] };
        if (filter) for (int c = 0; c < 2; ++c) { auto& p = s.z[c * 2]; auto& q = s.z[c * 2 + 1]; const float v3 = x[c] - q, v1 = a1 * (p + g * v3), v2 = q + g * v1; p = 2 * v1 - p; q = 2 * v2 - q; x[c] = v2; }
        tl[i] += x[0] * s.env * pl; tr[i] += x[1] * s.env * pr; s.env *= fall;
    }
}

// Where automation and the LFOs have put the start, the end and the loop of a sample, for a note that begins and for one that sounds.
void Engine::placePoints (int t, Voice& v, const PatternTrack& pt, double line, bool first) const
{
    const bool pad = v.pad >= 0; const int key = pad ? padPointKey (v.from, v.pad, 0) : pointKey (v.from, 0), count = pad ? 2 : 4; const double len = v.data->length(); if (len < 128) return;
    double was[4]; for (int k = 0; k < count; ++k) was[k] = pointAt (*v.inst, { v.from, pad ? v.pad : -1, k }); float now[4] {}, base[4] {}; for (int k = 0; k < count; ++k) now[k] = base[k] = (float) was[k];
    if (line >= 0 && pt.curves.hasSynth()) for (int k = 0; k < count; ++k) if (const auto& c = pt.curves[key + k]; ! c.empty() && ! held (key + k)) now[k] = evalCurve (c, line); applyLfo (t, key, count, now);
    bool same = true; for (int k = 0; k < count; ++k) { same &= now[k] == base[k]; if (now[k] != base[k]) was[k] = now[k]; } if (same && ! v.moved) return; v.moved = true;
    const double s = juce::jlimit (0.0, len - 64, was[0] * len), e = juce::jlimit (s + 64, len, was[1] * len); double ls = s, le = e; if (! pad) { ls = juce::jlimit (s, e - 64, was[2] * len); le = juce::jlimit (ls + 64, e, was[3] * len); }
    if (first) { v.start = s; v.end = e; if (v.loop != loopOff) { v.ls = ls; v.le = le; v.looping = true; } return; }
    if (v.looping) { v.start = s; v.end = e; v.ls = ls; v.le = le; return; }
    const double near = 48 * v.inc; // the edge it is heading for came in under it: a short fade instead of a click
    if (v.dir > 0) { v.start = s; if (e - v.pos < near && v.end - v.pos >= near) v.dying = true; else if (! v.dying) v.end = e; } else { v.end = e; if (v.pos - s < near && v.pos - v.start >= near) v.dying = true; else if (! v.dying) v.start = s; }
}
void Engine::playVoice (Voice& v, float* l, float* r, int n, double pitch)
{
    if (v.mod == nullptr || (v.mod->plain() && v.was == 1)) { renderVoice (v, l, r, n, pitch); return; }
    float a[kChunk] {}, b[kChunk] {}; const float to = v.mod->gain(), from = v.was, by = (to - from) / (float) n; v.was = to; renderVoice (v, a, b, n, pitch * std::pow (2.0, v.mod->semis() / 12)); for (int i = 0; i < n; ++i) { const float g = from + by * (float) i; l[i] += a[i] * g; r[i] += b[i] * g; }
}
void Engine::renderVoice (Voice& v, float* l, float* r, int n, double pitch)
{
    const auto& s = *v.data; constexpr int window = 4096; float wl[window], wr[window]; double base = 0; bool late = false;
    int len = s.length();
    const float* dl = s.audio.getReadPointer (0);
    const float* dr = s.audio.getReadPointer (s.audio.getNumChannels() > 1 ? 1 : 0);
    if (v.streamed)
    {
        const double far = v.inc * pitch * n; if (far > window - 8 && n > 1) { const int half = n / 2; renderVoice (v, l, r, half, pitch); if (v.active) renderVoice (v, l + half, r + half, n - half, pitch); return; }
        const auto from = (juce::int64) v.pos - 1; len = std::min (window, (int) std::min (far, 1.0e6) + 6); late = gather (v, from, len, wl, wr) > 0; base = (double) from; dl = wl; dr = wr; if (late) { diskGaps.fetch_add (1, std::memory_order_relaxed); v.have = 0; if (v.tap.slot == nullptr || v.tap.slot->failed) { v.active = false; return; } } // its file has gone
    }
    const float fr = (float) rate;
    const float up = 1.0f / (std::max (v.attack, 0.001f) * fr), dn = 1.0f / (std::max (v.decay, 0.001f) * fr),
                rel = 1.0f / (std::max (v.release, 0.002f) * fr), kill = 1.0f / (0.003f * fr);
    const double step = v.inc * pitch; const bool font = v.zone != nullptr && ! v.plain; if (font && v.stage == 3 && v.zone->untilRelease) v.looping = false; // a SoundFont falls by so many dB in a second, not in a straight line
    const float fall = font ? std::exp (-11.513f / (std::max (v.decay, 0.01f) * fr)) : 1, fade = font ? std::exp (-11.513f / (std::max (v.release, 0.01f) * fr)) : 1; constexpr float gone = 1.0e-5f;
    for (int i = 0; i < n; ++i)
    {
        if (v.wait > 0) { if (v.stage == 3 || v.dying) { v.active = false; return; } --v.wait; continue; }
        if (font && v.stage > 0)
        {
            if (v.stage == 3) { v.env *= fade; if (v.env <= gone) { v.active = false; return; } }
            else if (v.hold > 0) --v.hold;
            else if (v.env > v.sustain) { v.env = std::max (v.sustain, v.env * fall); if (v.env <= gone) { v.active = false; return; } }
        }
        else if (v.stage == 0) { v.env += up; if (v.env >= 1) { v.env = 1; v.stage = 1; } }
        else if (v.stage == 1) { if (v.env > v.sustain) v.env = std::max (v.sustain, v.env - dn); }
        else { v.env -= rel; if (v.env <= 0) { v.active = false; return; } }
        if (v.dying) { v.fade -= kill; if (v.fade <= 0) { v.active = false; return; } }

        float g = v.env * v.fade * v.gain; if (late) g = 0; else if (v.have < 1) g *= v.have = std::min (1.0f, v.have + 1.0f / 64); // the disk was too slow: silence, and softly back in
        if (! v.looping)
        {
            const double left = (v.dir > 0 ? v.end - v.pos : v.pos - v.start) / step;
            if (left <= 0) { v.active = false; return; }
            if (left < 48) g *= (float) (left / 48);
        }
        if (v.ghostLeft > 0) { const float old = (float) v.ghostLeft-- / (float) v.ghostLen; l[i] += g * old * hermite (dl, len, v.ghost); r[i] += g * old * hermite (dr, len, v.ghost); v.ghost += step * v.ghostDir; g *= 1 - old; }
        l[i] += g * v.left * hermite (dl, len, v.pos - base);
        r[i] += g * v.right * hermite (dr, len, v.pos - base);
        v.pos += step * v.dir;
        // A loop whose ends move cannot have been made smooth beforehand, so each time round it blends from the old place into the new one.
        const bool jumps = v.moved && v.looping && (v.dir > 0 ? (v.pos >= v.le && (v.loop != loopPingPong || v.pos > v.le + step)) || (v.entered && v.pos < v.ls) : v.pos < v.ls - step); if (jumps) { v.ghost = v.pos; v.ghostDir = v.dir; v.ghostLeft = v.ghostLen = juce::jlimit (8, 160, (int) ((v.le - v.ls) / step / 2)); }
        if (v.looping)
        {
            if (v.moved && v.entered && v.dir > 0 && v.pos < v.ls) { const double size = v.le - v.ls; v.pos = v.le - std::max (std::fmod (v.ls - v.pos, size), std::min (size / 2, 200 * step)); } // the loop has run ahead of the sound: it is taken along, with room to finish the blend before the next turn
            v.entered |= v.pos >= v.ls;
            if (v.dir > 0 && v.pos >= v.le)
            {
                if (v.loop == loopPingPong) { v.dir = -1; v.pos = std::max (v.ls, 2 * v.le - v.pos); }
                else v.pos = v.ls + std::fmod (v.pos - v.ls, v.le - v.ls);
            }
            else if (v.dir < 0 && v.pos <= v.ls) { v.dir = 1; v.pos = std::min (v.le - 1, 2 * v.ls - v.pos); }
        }
    }
}

static bool runsOver (const Clip& c, int len) { return c.sample != nullptr && c.endLine() > len + 1.0e-6; }

void Engine::carry (int t, const Pattern& pat, double line)
{
    const auto& tr = song->tracks[(size_t) t]; auto& ts = tracks[(size_t) t];
    if (tr.overflow != ovSend || tr.sendTo != 0 || ! tr.audio || pat.tracks[(size_t) t].noTwin || ts.recActive) return;
    for (auto& c : pat.tracks[(size_t) t].clips)
    {
        if (c.mute || ! runsOver (c, pat.lines) || c.startLine >= line || line >= c.endLine()) continue;
        Tail* slot = &ts.tails[0]; for (auto& x : ts.tails) { if (! x.on) { slot = &x; break; } if (x.line > slot->line) slot = &x; }
        slot->clip = c; slot->line = line; slot->on = true; slot->dying = false; slot->fade = 1;
    }
}

// Starting part way through a song: pick up audio that earlier blocks would still be playing.
void Engine::chaseTails (int t)
{
    const auto& tr = song->tracks[(size_t) t]; auto& ts = tracks[(size_t) t];
    for (auto& x : ts.tails) x.dying = true;
    if (! songMode || ! tr.sync || tr.overflow != ovSend || tr.sendTo != 0) return;
    const double speed = tr.twinRatio (master()); double since = free * speed;
    for (int i = seqPos - 1; i >= 0 && since < 8192; --i)
    {
        const auto& pat = *song->patterns[(size_t) song->order[(size_t) i]]; const double end = pat.lines * speed;
        const double lap = std::max (0.0, std::ceil (end / pat.lines - 1.0e-9) - 1);
        carry (t, pat, end - lap * pat.lines + since);
        since += end;
    }
}

void Engine::renderTails (int t, double linc, float* l, float* r, int n)
{
    if (n > kChunk) { for (int i = 0; i < n; i += kChunk) renderTails (t, linc, l + i, r + i, std::min (kChunk, n - i)); return; }
    const auto& tr = song->tracks[(size_t) t]; const bool wanted = tr.overflow == ovSend && tr.sendTo == 0 && song->plays (t, Song::twin, currentPattern()); const float cut = 1 / (0.003f * (float) rate);
    for (auto& x : tracks[(size_t) t].tails)
    {
        if (! x.on) continue;
        if (! wanted) x.dying = true;
        const auto& c = x.clip; float bl[kChunk], br[kChunk]; double pos[kChunk]; readClip (t, c, x.line, linc, bl, br, pos, n); x.line += linc * n;
        for (int i = 0; i < n; ++i)
        {
            if (pos[i] >= c.length || x.fade <= 0) { x.on = false; break; }
            if (x.dying) x.fade -= cut;
            const float g = std::max (0.0f, x.fade) * clipGain (c, pos[i]); l[i] += g * bl[i]; r[i] += g * br[i];
        }
    }
}

void Engine::renderClips (int t, int pattern, double local, double linc, float* l, float* r, int n)
{
    const auto& pat = *song->patterns[(size_t) pattern]; const auto& tr = song->tracks[(size_t) t]; auto& ts = tracks[(size_t) t];
    const int len = pat.lines; const auto& in = graph->incoming[(size_t) t];
    const bool flows = tr.overflow == ovSend && tr.sendTo == 0, ring = tr.overflow == ovWrap && ! songMode; // both run through the join without a gap

    if (const long lap = (long) std::floor (local / len + 1.0e-9); lap != ts.lap) { if (lap == ts.lap + 1) carry (t, pat, local - (double) ts.lap * len); ts.lap = lap; ++ts.laps; }
    double at = std::max (0.0, local - (double) ts.lap * len);

    for (int done = 0; done < n;)
    {
        const int m = juce::jlimit (1, std::min (kChunk, n - done), (int) std::min (1.0e9, std::ceil ((len - at) / linc - 1.0e-4)));
        // One clip over this stretch. It may be cut at `from` and `to`; those edges get a 96-sample fade so they do not click.
        auto play = [&] (const Clip& c, double shift, double from, double to, bool fadeIn, bool fadeOut)
        {
            if (! c.sample || c.mute || at >= to || at + linc * m <= from) return;
            const int i0 = std::max (0, (int) std::ceil ((std::max (from, c.startLine - shift) - at) / linc - 1.0e-6)); if (i0 >= m) return; // it begins in the middle of this stretch
            const double first = at + linc * i0; if (first + shift >= c.endLine() && ! tr.twinStay) return;
            float bl[kChunk], br[kChunk]; double pos[kChunk]; readClip (t, c, first + shift, linc, bl, br, pos, m - i0);
            for (int i = i0; i < m; ++i)
            {
                const double line = at + linc * i, p = std::abs (pos[i - i0]) < 1.0e-4 ? 0.0 : pos[i - i0]; if (line >= to) break; if (p < 0 || p >= c.length) continue;
                double g = clipGain (c, p);
                if (fadeIn) g *= juce::jlimit (0.0, 1.0, (line - from) / linc / 96.0 + 0.01); if (fadeOut) g *= juce::jlimit (0.0, 1.0, (to - line) / linc / 96.0);
                l[done + i] += (float) g * bl[i - i0]; r[done + i] += (float) g * br[i - i0];
            }
        };
        for (auto& c : pat.tracks[(size_t) t].clips) play (c, 0, 0, len, false, ! flows && ! ring && runsOver (c, len));
        if (pattern < (int) in.size())
            for (auto& x : in[(size_t) pattern]) play (*x.clip, x.shift, x.from, x.to, ! ring || ts.laps == 0, ! ring && x.clip->endLine() - x.shift > x.to + 1.0e-6);
        renderTails (t, linc, l + done, r + done, m);
        done += m; at += linc * m;
        if (done < n && at >= len - linc * 1.0e-3) { carry (t, pat, at); at = std::max (0.0, at - len); ++ts.lap; ++ts.laps; }
    }
}

// Notes from every keyboard in this segment. The sustain pedal holds back releases, one pedal per keyboard.
void Engine::readLive (const juce::MidiBuffer& host, const juce::AudioBuffer<float>& in, int pos, int n)
{
    numLive = 0; auto add = [&] (Live e) { if (numLive < (int) live_.size()) live_[(size_t) numLive++] = e; };
    for (int k = 0; k <= numPlayers && k < 9; ++k)
    {
        const auto* m = k == 0 ? &host : players[(size_t) k - 1].midi; if (m == nullptr) continue; auto& held = pedalled[(size_t) k]; auto& down = pedal[(size_t) k];
        const int to = k == 0 ? -1 : players[(size_t) k - 1].track, t = song->has (to) ? to : midiTrack.load(), inst = k > 0 && song->has (to) && players[(size_t) k - 1].inst >= 0 ? players[(size_t) k - 1].inst : currentInst.load();
        for (const auto x : *m)
        {
            const int off = x.samplePosition - pos; if (off < 0 || off >= n) continue; const auto msg = x.getMessage();
            if (msg.isControllerOfType (64)) { const bool on = msg.getControllerValue() >= 64; if (down && ! on) for (int q = 0; q < 128; ++q) if (held[(size_t) q]) add ({ off, q, 0, t, inst, false }); down = on; held.reset(); continue; }
            if ((msg.isController() || msg.isPitchWheel() || msg.isChannelPressure()) && inst < (int) graph->plugs.size()) if (auto& b = graph->plugs[(size_t) inst]) { const auto* d = msg.getRawData(); b->midi (hostAt (off), d[0] & 0xf0, msg.getRawDataSize() > 1 ? d[1] : 0, msg.getRawDataSize() > 2 ? d[2] : 0); }
            if (! msg.isNoteOnOrOff()) continue; const int q = msg.getNoteNumber(); if (msg.isNoteOn()) { heardNote = q; ++heardCount; if (held[(size_t) q]) { held[(size_t) q] = false; add ({ off, q, 0, t, inst, false }); } } else if (down) { held[(size_t) q] = true; continue; }
            tick = lfoTicks - 1; add ({ off, q, msg.isNoteOn() ? msg.getVelocity() : 0, msg.isNoteOn() ? routeOf (inst, t) : t, inst, msg.isNoteOn() });
        }
    }
    // A guitar as a keyboard: every note that is picked goes the same way as a key. A track that does not do this costs nothing.
    for (int t = 0; t < kTracks; ++t)
    {
        auto& ts = tracks[(size_t) t]; const auto& gs = song->tracks[(size_t) t].synth; const bool on = gs.live && song->has (t) && in.getNumChannels() > 0; if (! on && ts.pickedNote < 0) { if (ts.picking) { ts.picking = false; played[(size_t) t] = 0; } continue; }
        auto stop = [&] (int at) { if (ts.pickedNote >= 0) add ({ at, ts.pickedNote, 0, t, ts.pickedInst, false }); ts.pickedNote = -1; }; const int inst = gs.plays >= 0 ? gs.plays : currentInst.load(); if (! on || inst != ts.pickedInst) stop (0); if (! on) continue; if (! ts.picking) { ts.picking = true; ts.keyEar.reset(); }
        ts.pickedInst = inst; ts.keyEar.sense = gs.sense; const float *l = in.getReadPointer (0, pos), *r = in.getReadPointer (std::min (1, in.getNumChannels() - 1), pos);
        for (int i = 0; i < n; i += 32)
        {
            const int m = std::min (32, n - i), at = i + m - 1; auto& e = ts.keyEar; e.process (l + i, r + i, m); const float pitch = 60 + 12 * e.octave; int note = juce::jlimit (0, 127, juce::roundToInt (pitch)); const int keys = pickKeys; bool stray = false; if (keys != 0xfff && ((keys >> (note % 12)) & 1) == 0) { stray = ! pickMove; if (pickMove) for (int d = 1; d < 7; ++d) { if ((keys >> ((note - d + 120) % 12)) & 1) { note -= d; break; } if ((keys >> ((note + d) % 12)) & 1) { note += d; break; } } }
            if (! e.gate) { stop (at); ts.pickedFor = 0; continue; }
            ts.pickedFor = ts.pickedNote >= 0 && e.sure && std::abs (pitch - (float) ts.pickedNote) > 0.65f ? ts.pickedFor + m : 0; // hammered on, pulled off or bent to another note: once it stays there
            if (stray) { if (e.picked || ts.pickedFor > 0.03 * rate) stop (at); continue; } // outside the key, where a key is set
            if (e.picked || ts.pickedNote < 0 || (ts.pickedFor > 0.03 * rate && note != ts.pickedNote)) { stop (at); add ({ at, note, juce::jlimit (1, 127, juce::roundToInt (e.velocity * 127)), t, inst, true }); ts.pickedNote = note; ts.pickedFor = 0; }
        }
        played[(size_t) t] = ts.pickedNote >= 0 ? (float) ts.pickedNote : 0.0f;
    }
}

// ---- loopers
void Engine::forgetLoops() { const juce::ScopedLock sl (buildLock); std::erase_if (devices, [] (auto& x) { return x.second && x.second->type == fxLooper; }); loopsKept.clear(); }
void Engine::keepLoops (Song& s) // what is in the loops goes into the song that is about to be saved
{
    const juce::ScopedLock sl (buildLock); for (auto& l : loopList) if (auto* x = s.slot (l.slot)) { auto& k = loopsKept[l.slot]; if (l.dev->holds() && (! k.sound || k.changes != l.dev->changes || k.sound->length() != l.dev->length)) k = { l.dev->changes, l.dev->copy ("Loop") }; x->ir = l.dev->holds() ? k.sound : nullptr; }
}
void Engine::pedals (juce::MidiBuffer& midi)
{
    if (midi.isEmpty() || graph == nullptr || (graph->loopKeys.empty() && ! pedalLearn && silenceKey < 0 && graph->song->launches.empty())) return; pedalScratch.clear();
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); const int kind = msg.isController() ? 0 : msg.isNoteOnOrOff() ? 1 : -1; if (kind < 0) { pedalScratch.addEvent (msg, m.samplePosition); continue; } const int number = kind ? msg.getNoteNumber() : msg.getControllerNumber(); const bool down = kind ? msg.isNoteOn() : msg.getControllerValue() >= 64;
        if (pedalLearn && down) { pedalChannel = msg.getChannel(); pedalHeard = kind * 128 + number; pedalLearn = false; continue; } if (kind * 128 + number == silenceKey) { if (down) { panicFlag = true; silenceAsked = true; } continue; } bool mine = false;
        for (size_t i = 0; i < graph->song->launches.size() && i < 256; ++i) if (const int key = msg.getChannel() * 256 + kind * 128 + number; graph->song->launches[i].key == key) { mine = true; if (down && (kind || ! launchDown[i])) { const auto s = launchFifo.write (1); if (s.blockSize1 > 0) launchBuf[(size_t) s.startIndex1] = key; } launchDown[i] = down; } if (mine) continue;
        for (size_t i = 0; i < graph->loopKeys.size(); ++i)
        {
            const auto& k = graph->loopKeys[i]; if (k.kind != kind || k.number != number) continue; mine = true; auto& was = pedalDown[i % 64]; const bool press = (k.every && kind == 0) || (down && ! was), up = ! down && was; was = down; const auto at = clock + m.samplePosition;
            for (size_t q = 0; q < graph->loops.size(); ++q) if (k.which < 0 || k.which == (int) q) { auto& d = *graph->loops[q].dev; if (press) d.press (k.act, at); if (k.act == loop::play && (up || k.every)) d.press (loop::playUp, at); }
        }
        if (! mine) pedalScratch.addEvent (msg, m.samplePosition);
    }
    midi.swapWith (pedalScratch);
}
void Engine::mapPads (juce::MidiBuffer& hw, int inst, int from, bool mapped, bool pads)
{
    if (hw.isEmpty()) return; const int slot = inst >= 0 ? inst : currentInst.load(); const auto* rack = song && slot < (int) song->instruments.size() && song->instruments[(size_t) slot] ? song->instruments[(size_t) slot]->rack.get() : nullptr; padScratch.clear(); const int kr = keysRack; const bool keys = keysInst >= 0 && slot == keysInst; const auto* over = keys && song && kr >= 0 && kr < (int) song->instruments.size() && song->instruments[(size_t) kr] ? song->instruments[(size_t) kr]->rack.get() : nullptr;
    for (const auto m : hw)
    {
        const auto msg = m.getMessage(); if (! msg.isNoteOnOrOff()) { padScratch.addEvent (msg, m.samplePosition); continue; } const int raw = (msg.getChannel() - 1) * 128 + msg.getNoteNumber(); if (msg.isNoteOn()) { rawHit = raw; rawFrom = from; ++rawCount; }
        if (keys) // the first pad is the lowest key, and each one after it a semitone higher
        {
            int k = mapped ? padMap[(size_t) raw].load() : -1; const int note = msg.getNoteNumber(); if (k < 0 && pads) { k = note >= 36 && note < 36 + kPads ? note - 36 : -1; if (k < 0 && over != nullptr) k = over->padFor (note); } auto o = msg; if (k >= 0 && k < kPads) o.setNoteNumber (juce::jlimit (0, 127, keysBase.load() + k)); padScratch.addEvent (o, m.samplePosition); continue;
        }
        if (rack == nullptr && song && slot < (int) song->instruments.size() && song->instruments[(size_t) slot] && ! song->instruments[(size_t) slot]->slices.empty()) // matched pads play the slices in the pads' order
        {
            const int k = mapped ? padMap[(size_t) raw].load() : -1; auto o = msg; if (k >= 0 && k < kPads) o.setNoteNumber (std::min (127, kSliceBase + k)); padScratch.addEvent (o, m.samplePosition); continue;
        }
        int pad = mapped && rack != nullptr ? padMap[(size_t) raw].load() : -1; auto out = msg; if (pad < 0 && pads && unmatched && rack != nullptr) pad = msg.getNoteNumber() - 36; if (pad >= 0 && pad < kPads && rack->notes[(size_t) pad] >= 0) out.setNoteNumber (rack->notes[(size_t) pad]); padScratch.addEvent (out, m.samplePosition);
    }
    hw.swapWith (padScratch);
}
// Plays a pad on its own track, wherever the rack is.
void Engine::hitPad (int t, int offset, int slot, int pad, int vel, const Step& step, float from, bool backwards, int column, int how)
{
    const auto& rack = *song->instruments[(size_t) slot]->rack; const auto& p = rack.pads[(size_t) pad]; if (! p.sounds()) return; auto& on = padOn[(size_t) slot][(size_t) pad];
    if (p.mode == padToggle && on) { on = false; for (int k : song->layout) addEvent (k, { offset, 4, -1, pad, slot, 0, 1, 0, false }); return; }
    for (int k : song->layout) addEvent (k, { offset, 5, -1, pad, slot, p.choke, 0, 0, false }); // cuts its own last hit, and its choke group
    if (p.choke > 0) for (int q = 0; q < kPads; ++q) if (rack.pads[(size_t) q].choke == p.choke) padOn[(size_t) slot][(size_t) q] = false;
    on = true; addEvent (song->has (p.out) ? p.out : t, { offset, 3, -1, pad, slot, vel, column < 0 ? 0 : (column >= kSentCol ? (column - kSentCol) / 1024 * kCols + (column - kSentCol) % 1024 : t * kCols + column) * 3 + 1 + how, from, backwards, step }); litSlot = slot; padLit[(size_t) pad] = juce::Time::getMillisecondCounter();
}
void Engine::letGo (int offset, int slot, int pad)
{
    if (song->instruments[(size_t) slot]->rack->pads[(size_t) pad].mode != padGate) return; padOn[(size_t) slot][(size_t) pad] = false; for (int k : song->layout) addEvent (k, { offset, 4, -1, pad, slot, 0, 0, 0, false });
}
// Turns this track's notes for a drum rack into pad hits.
// The track's effects on its notes. What they make goes on to the instrument's own arp, the pads and the voices like any other note.
void Engine::noteEffects (int t, int n)
{
    auto& ts = tracks[(size_t) t]; const auto& chain = graph->notes[(size_t) t]; ts.noteFx = ! chain.empty(); ts.noGlide = false; for (auto& x : chain) ts.noGlide |= x.slot->on && makesNotes (x.slot->type); if (chain.empty() && ! ts.notes.active()) return;
    auto& in = arpIn; const int numIn = ts.numEvents; std::copy_n (ts.events.begin(), numIn, in.begin()); struct At { const Engine& e; const PatternTrack* pt; double line; }; const auto& pat = *song->patterns[(size_t) currentPattern()];
    const At here { *this, &pat.tracks[(size_t) t], playing ? std::fmod (ts.local, (double) pat.lines) : -1.0 }; tick = 0;
    ts.notes.run (chain, [&here] (const FxSlot& s, float* v) { std::copy (s.v.begin(), s.v.end(), v); here.e.values (s, here.pt, here.line, v); }, in.data(), numIn, n, { laneInc (t), ts.local, playing, seed }); ts.numEvents = 0;
    const auto& out = ts.notes; for (int i = 0; i < out.numOut; ++i) addEvent (t, out.out[(size_t) i]);
    for (int i = 0; i < numIn; ++i) if (const auto& e = in[(size_t) i]; e.type == 0 && e.col >= 0 && e.col < kCols) { bool there = false; for (int k = 0; k < out.numOut && ! there; ++k) there = out.out[(size_t) k].type == 0 && out.out[(size_t) k].col == e.col; if (! there) { auto& m = ts.mods[(size_t) e.col]; letGoOf (ts, &m); m.begin (e.note, e.slice); } } // an arp has it: sample commands still begin anew with the note in the grid
}
void Engine::clearArps (bool alsoLive)
{
    for (int t = 0; t < kTracks; ++t) for (size_t c = kCols; c < tracks[(size_t) t].sentTo.size(); ++c) if (auto& at = tracks[(size_t) t].sentTo[c]; at >= 0 && (alsoLive || c < (size_t) kNoteLive)) // what they made that plays on other tracks
    { auto& ts = tracks[(size_t) at]; const int col = kSentCol + t * 1024 + (int) c; at = -1; for (auto& v : ts.voices) if (v.active && v.col == col) v.dying = true; for (auto& v : ts.synths) if (v.active && v.col == col) v.dying = true; if (hosting) for (auto& v : ts.libs) if (v.active && v.held && v.col == col) { libOff (hostAt (0), v); v.held = false; } }
    for (int t = 0; t < kTracks; ++t)
    {
        auto& ts = tracks[(size_t) t]; if (! ts.notes.active()) continue; ts.notes.reset (alsoLive); if (graph) for (auto& x : graph->notes[(size_t) t]) x.stage->reset (alsoLive); auto mine = [&] (int col) { return col >= kNoteCol && col < kSentCol && (alsoLive || col < kNoteLive); };
        for (auto& v : ts.voices) if (v.active && mine (v.col)) v.dying = true; for (auto& v : ts.synths) if (v.active && mine (v.col)) v.dying = true; if (hosting) for (auto& v : ts.libs) if (v.active && v.held && mine (v.col)) { libOff (hostAt (0), v); v.held = false; }
    }
    for (auto& ts : tracks) for (size_t k = 0; k < ts.arps.size(); ++k) if (auto& a = ts.arps[k]; a.on && (alsoLive || ! a.live))
    {
        auto mine = [&] (int col) { return col >= kArpCol + (int) k * 16 && col < kArpCol + (int) k * 16 + 16; }; for (auto& v : ts.voices) if (v.active && mine (v.col)) v.dying = true; for (auto& v : ts.synths) if (v.active && mine (v.col)) v.dying = true;
        if (hosting) for (auto& v : ts.libs) if (v.active && v.held && mine (v.col)) { libOff (hostAt (0), v); v.held = false; } a = {};
    }
}
// Takes the notes of instruments with a repeat or an arp out of the stream, and puts the notes that come of them in. In a moment where several
// things happen, notes end first, then keys go down or up, then the next notes start.
void Engine::arpeggiate (int t, int n)
{
    auto& ts = tracks[(size_t) t]; const double linc = laneInc (t); auto keysOf = [&] (int k) -> const KeyPlay* { return k >= 0 && k < (int) song->instruments.size() && song->instruments[(size_t) k] ? &song->instruments[(size_t) k]->keys : nullptr; };
    bool any = false; for (auto& a : ts.arps) any |= a.on; for (int i = 0; i < ts.numEvents && ! any; ++i) { const auto& e = ts.events[(size_t) i]; if (e.type != 0) continue; const auto* k = keysOf (e.inst >= 0 ? e.inst : e.col >= 0 && e.col < kCols ? ts.last[(size_t) e.col].inst : -1); any = k != nullptr && k->mode != keysNormal && (e.col < 0 || (k->mode == keysArp && k->grid)); } if (! any) return;
    auto& in = arpIn; const int numIn = ts.numEvents; std::copy_n (ts.events.begin(), numIn, in.begin()); ts.numEvents = 0;
    auto lenOf = [&] (const KeyPlay& k) { return k.free ? 1.0 : std::max (0.03125, k.steps); }; auto speedOf = [&] (const KeyPlay& k) { return std::max (1.0e-9, k.free ? k.hz / rate : linc); };
    auto colOf = [&] (const Arp& a, int v) { return kArpCol + (int) (&a - ts.arps.data()) * 16 + v; };
    auto hush = [&] (Arp& a, int at) { for (int v = 0; v < 16; ++v) if (a.off[(size_t) v] >= 0) { addEvent (t, { at, 1, colOf (a, v), a.notes[(size_t) v], a.inst, 0, 0, 0, false }); a.off[(size_t) v] = -1; } };
    auto play = [&] (Arp& a, int at, const Arp::Held& h, int note, double hold) { if (note < 0 || note > 127) return; const int v = a.turn = (a.turn + 1) % 16; if (a.off[(size_t) v] >= 0) addEvent (t, { at, 1, colOf (a, v), a.notes[(size_t) v], a.inst, 0, 0, 0, false }); a.notes[(size_t) v] = note; auto st = h.step; st.len = 0; st.prob = 1; st.speed = 0; addEvent (t, { at, 0, colOf (a, v), note, a.inst, h.vol, 0, 0, false, st }); const auto& in2 = *song->instruments[(size_t) a.inst]; const bool rings = in2.keys.gate >= 0.999f && in2.sample && in2.oneShot && ! in2.zones && in2.loop == loopOff; a.off[(size_t) v] = rings ? -1 : hold; }; // at full length a one-shot sample is left to finish
    auto drop = [&] (Arp& a, int k) { for (int q = k; q + 1 < a.num; ++q) a.held[(size_t) q] = a.held[(size_t) q + 1]; --a.num; };
    auto tickNow = [&] (Arp& a, int at)
    {
        const auto& k = *keysOf (a.inst); const double len = lenOf (k), hold = std::max (0.0, len * k.gate); const bool pads = song->instruments[(size_t) a.inst]->rack != nullptr; if (a.num == 0) return;
        if (k.mode == keysRepeat) { for (int q = 0; q < a.num; ++q) play (a, at, a.held[(size_t) q], a.held[(size_t) q].note, hold); return; }
        struct One { int note, from; }; std::array<One, 80> list; int m = 0; const auto& ch = arpChords()[(size_t) (pads ? 0 : k.chord)]; for (int q = 0; q < a.num; ++q) for (int c = 0; c < ch.count; ++c) { const int note = a.held[(size_t) q].note + ch.up[(size_t) c]; bool have = false; for (int x = 0; x < m; ++x) have |= list[(size_t) x].note == note; if (! have && m < (int) list.size()) list[(size_t) m++] = { note, q }; }
        if (k.order != arpPlayed) std::sort (list.begin(), list.begin() + m, [] (auto& x, auto& y) { return x.note < y.note; }); const int octs = pads ? 1 : k.octaves, all = m * octs; int at2 = 0;
        if (k.order == arpTogether) { for (int x = 0; x < m; ++x) play (a, at, a.held[(size_t) list[(size_t) x].from], list[(size_t) x].note + 12 * (a.pos % octs), hold); ++a.pos; return; }
        if (k.order == arpDown) at2 = all - 1 - a.pos % all; else if (k.order == arpUpDown) { const int turn = std::max (1, 2 * all - 2), x = a.pos % turn; at2 = x < all ? x : turn - x; }
        else if (k.order == arpRandom) { juce::uint32 h = seed * 2654435761u ^ (juce::uint32) a.pos * 668265263u ^ (juce::uint32) t * 7919u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; at2 = (int) (h % (juce::uint32) all); if (all > 1 && at2 == a.made) at2 = (at2 + 1) % all; a.made = at2; } else at2 = a.pos % all;
        const auto& o = list[(size_t) (at2 % m)]; play (a, at, a.held[(size_t) o.from], o.note + 12 * (at2 / m), hold); ++a.pos;
    };
    for (auto& a : ts.arps) if (a.on) if (const auto* k = keysOf (a.inst); k == nullptr || k->mode == keysNormal || k->mode != a.was.mode || (! a.live && ! k->grid) || (a.was.latch && ! k->latch && a.down <= 0)) { hush (a, 0); a = {}; } else a.was = *k;
    int now = 0, ev = 0; auto pass = [&] (int to) { const double d = to - now; if (d > 0) for (auto& a : ts.arps) if (a.on) { const double s = speedOf (*keysOf (a.inst)) * d; a.next -= s; for (auto& x : a.off) if (x >= 0) x = std::max (0.0, x - s); for (int q = 0; q < a.num; ++q) if (auto& x = a.held[(size_t) q].left; x >= 0) x = std::max (0.0, x - linc * d); } now = to; };
    for (int guard = 0; guard < 4096; ++guard)
    {
        // when does the next thing happen?
        int at = n; if (ev < numIn) at = std::min (at, std::max (now, in[(size_t) ev].offset)); auto soon = [&] (double left, double speed) { const double w = std::ceil (left / speed - 1.0e-6); if (w < n - now) at = std::min (at, now + std::max (0, (int) w)); };
        for (auto& a : ts.arps) if (a.on) { const double s = speedOf (*keysOf (a.inst)); if (a.num > 0) soon (a.next, s); for (double x : a.off) if (x >= 0) soon (x, s); for (int q = 0; q < a.num; ++q) if (a.held[(size_t) q].left >= 0) soon (a.held[(size_t) q].left, linc); }
        pass (at); if (at >= n) break; const double tiny = 1.0e-7;
        for (auto& a : ts.arps) if (a.on) { const double s = speedOf (*keysOf (a.inst)) * 1.0e-6 + tiny; for (int v = 0; v < 16; ++v) if (auto& x = a.off[(size_t) v]; x >= 0 && x <= s) { x = -1; addEvent (t, { at, 1, colOf (a, v), a.notes[(size_t) v], a.inst, 0, 0, 0, false }); } for (int q = a.num; --q >= 0;) if (const double x = a.held[(size_t) q].left; x >= 0 && x <= tiny) drop (a, q); }
        for (; ev < numIn && in[(size_t) ev].offset <= at; ++ev)
        {
            const auto e = in[(size_t) ev]; const bool live = e.col < 0;
            if (e.type == 2) for (auto& a : ts.arps) if (a.on && ! a.live) { hush (a, at); a = {}; }
            if (e.type == 1) for (auto& a : ts.arps) if (a.on && a.live == live)
            {
                bool mine = false; for (int q = a.num; --q >= 0;) if (live ? a.held[(size_t) q].note == e.note : a.held[(size_t) q].col == e.col) { mine = true; if (! (live && keysOf (a.inst)->latch)) drop (a, q); }
                if (mine && live) a.down = std::max (0, a.down - 1);
            }
            const int ii = e.type != 0 ? -1 : e.inst >= 0 ? e.inst : ! live && e.col < kCols ? ts.last[(size_t) e.col].inst : -1; const auto* k = keysOf (ii); const bool take = k != nullptr && k->mode != keysNormal && (live || (k->mode == keysArp && k->grid));
            if (e.type == 0 && ! live) for (auto& a : ts.arps) if (a.on && ! a.live) for (int q = a.num; --q >= 0;) if (a.held[(size_t) q].col == e.col) drop (a, q); // a column holds one note
            if (! take) { addEvent (t, e); continue; }
            if (! live) { if (e.col < kCols) { auto& l = ts.last[(size_t) e.col]; l.note = e.note; l.vol = e.vol; l.step = e.step; l.step.prob = 1; l.step.speed = 0; l.inst = ii; } addEvent (t, { at, 1, e.col, 0, ii, 0, 0, 0, false }); } // whatever sounded in that column ends
            Arp* a = nullptr; for (auto& x : ts.arps) if (x.on && x.inst == ii && x.live == live) a = &x; if (a == nullptr) { for (auto& x : ts.arps) if (! x.on) { a = &x; break; } if (a == nullptr) { a = &ts.arps[0]; hush (*a, at); } *a = {}; a->off.fill (-1); a->on = true; a->live = live; a->inst = ii; a->was = *k; }
            if (live && k->latch && a->down == 0) a->num = 0; const bool first = a->num == 0; if (live) ++a->down; for (int q = a->num; --q >= 0;) if (live && a->held[(size_t) q].note == e.note) drop (*a, q); if (a->num < (int) a->held.size()) a->held[(size_t) a->num++] = { e.note, e.vol, e.col, e.step.len > 0 && ! live ? (double) e.step.len : -1.0, e.step };
            if (first || ! live) { a->pos = 0; a->made = -1; a->next = 0; a->pressed = true; } else if (k->mode == keysRepeat) play (*a, at, a->held[(size_t) a->num - 1], e.note, lenOf (*k) * k->gate); // another key joins at once, then falls in with the rest
        }
        for (auto& a : ts.arps) if (a.on)
        {
            const auto& k = *keysOf (a.inst); const double len = lenOf (k), s = speedOf (k); if (a.num > 0 && a.next <= s * 1.0e-6 + tiny)
            {
                tickNow (a, at); a.next += len; if (a.next <= 0) a.next = len;
                if (a.live && playing && ! k.free) { const double here = ts.local + linc * at, q = std::fmod (here + linc * 0.01, len); a.next = len - q + linc * 0.01; if (a.pressed && a.next < len * 0.4) a.next += len; } a.pressed = false; // played by hand: the first note at once, the rest on the grid
            }
            if (a.num == 0) { bool sounding = false; for (double x : a.off) sounding |= x >= 0; if (! a.live) { hush (a, at); sounding = false; } else if (sounding && a.down == 0) { hush (a, at); sounding = false; } if (! sounding) a = {}; }
        }
    }
}
void Engine::routePads (int t)
{
    auto& ts = tracks[(size_t) t]; auto rackAt = [&] (int k) { return k >= 0 && k < (int) song->instruments.size() && song->instruments[(size_t) k] ? song->instruments[(size_t) k]->rack.get() : nullptr; };
    std::array<Event, 128> found; int n = 0, keep = 0;
    for (int i = 0; i < ts.numEvents; ++i)
    {
        const auto& e = ts.events[(size_t) i]; int inst = e.inst; if (e.col >= 0 && e.col < kCols && (e.type == 1 || inst < 0)) inst = ts.last[(size_t) e.col].inst;
        if ((e.type == 0 || e.type == 1) && rackAt (inst) != nullptr) { if (n < (int) found.size()) { found[(size_t) n] = e; found[(size_t) n++].inst = inst; } if (e.type == 0 && e.col >= 0 && e.col < kCols) { auto& l = ts.last[(size_t) e.col]; l.inst = inst; } if (e.type == 0) continue; }
        if (e.type == 2 && n < (int) found.size()) found[(size_t) n++] = e; // the cut of a step reaches the pads its columns played last
        if (e.type == 0 && e.col >= 0 && e.col < kCols && e.inst >= 0) ts.last[(size_t) e.col].inst = e.inst;
        ts.events[(size_t) keep++] = e;
    }
    ts.numEvents = keep;
    for (int i = 0; i < n; ++i)
    {
        if (const auto& x = found[(size_t) i]; x.type == 2) { if (x.col >= kSentCol) continue; for (auto& l : ts.last) if (const auto* r = l.note >= 0 ? rackAt (l.inst) : nullptr) if (const int pad = r->padFor (l.note); pad >= 0) for (int k : song->layout) addEvent (k, { x.offset, 5, -1, pad, l.inst, 0, 0, 0, false }); continue; }
        const auto& e = found[(size_t) i]; const auto& rack = *rackAt (e.inst); auto* l = e.col >= 0 && e.col < kCols ? &ts.last[(size_t) e.col] : nullptr; const int pad = rack.padFor (e.type == 1 && l ? l->note : e.note); if (e.type == 0 && l) { l->note = e.note; l->vol = e.vol; l->step = e.step; l->step.prob = 1; l->step.speed = 0; } if (pad < 0) continue;
        if (e.type == 0) hitPad (t, e.offset, e.inst, pad, e.vol < 0 ? 127 : e.vol, e.step, e.startOfs, e.reverse, e.col < kCols || (e.col >= kSentCol && (e.col - kSentCol) % 1024 < kCols) ? e.col : -1, e.slice); else letGo (e.offset, e.inst, pad);
    }
}

void Engine::gather (int t, int n, double endsAt)
{
    auto& ts = tracks[(size_t) t]; const auto& tr = song->tracks[(size_t) t]; const int pi = currentPattern(); const auto& pat = *song->patterns[(size_t) pi]; const int len = pat.lines; const double linc = laneInc (t); const bool run = playing;
    const bool over = run && patternRecord.phase == 2 && ((patternRecord.notes >> t) & 1) != 0 && ! patternRecord.keep; /* being written anew, so what was there is silent */ const bool heard = run && ! over && song->plays (t, Song::notes, pi); ts.numEvents = 0; if (ts.partTurn) { ts.partTurn = false; for (int c = 0; c < kCols; ++c) addEvent (t, { 0, 1, c, 0, -1, 0, 0, 0, false }); }
    const auto* next = partOf (t, ts.partSoon); if (notesFromPart (t)) collectPart (t, linc, n); else if (heard) { double end = endsAt >= 0 && tr.sync ? ts.local + linc * endsAt : ts.local + linc * n; if (next != nullptr && ! next->sound) end = std::min (end, ts.local + ts.partEnd - ts.run - 1.0e-9); collect (t, pat.tracks[(size_t) t], len, end, linc, n); } // a clip of notes has the channel's columns to itself while it plays
    if (const bool on = ! run || heard; on != ts.gridOn) { ts.gridOn = on; if (! on) for (int c = 0; c < kCols; ++c) addEvent (t, { 0, 1, c, 0, -1, 0, 0, 0, false }); } // muted: the notes that sound are let go
    for (int i = 0; i < numLive; ++i)
    {
        const auto& m = live_[(size_t) i]; const bool mine = m.track == t; if (m.on && ! mine) continue; // releases go to every track, in case another was selected while the key was down
        addEvent (t, { m.offset, m.on ? 0 : 1, -1, m.note, m.inst, m.velocity, 0, 0, false });
        if (const int into = partRec; into >= 0 && ! m.made && mine && into / kClips == t)
        {
            const auto* c = partOf (t, into % kClips); const double at = ts.run - ts.part.start + linc * m.offset; if (! run || c == nullptr || c->sound || ts.part.row != into % kClips || at < 0 || (c->once && at >= c->lines)) continue; NoteEvent ne { t, into % kClips, 0, 0, m.note, m.velocity, m.on, false, m.inst }; ne.kind = NoteEvent::intoClip; const long now = (long) std::floor (at); long k = now;
            if (quantise && m.on) k = (long) std::floor (at + 0.5); else ne.delay = (int) ((at - (double) now) * 256.0); if (k > now) { if (ts.partSkip != k) ts.partSkips.reset(); ts.partSkip = k; ts.partSkips[(size_t) m.note] = true; } ne.line = (int) (k % c->lines); say (ne); continue;
        }
        if (m.made || ! recording || ! mine) continue;
        int to = t; if (const auto* r = m.inst >= 0 && m.inst < (int) song->instruments.size() && song->instruments[(size_t) m.inst] ? song->instruments[(size_t) m.inst]->rack.get() : nullptr) if (const int pad = r->padFor (m.note); pad >= 0 && song->has (r->pads[(size_t) pad].out)) to = r->pads[(size_t) pad].out; // a pad with a track of its own is written there
        if (armed[(size_t) to]) continue; auto& home = tracks[(size_t) to];
        NoteEvent ne { to, pi, 0, 0, m.note, m.velocity, m.on, ! run, m.inst };
        if (run)
        {
            const double at = home.local + laneInc (to) * m.offset; const long now = (long) std::floor (at); long k = now;
            if (quantise && m.on) k = (long) std::floor (at + 0.5); else ne.delay = (int) ((at - (double) now) * 256.0);
            if (k > now) { if (home.skipLine != k) home.skipNotes.reset(); home.skipLine = k; home.skipNotes[(size_t) ne.note] = true; } ne.line = (int) (k % len);
        }
        say (ne);
    }
    for (int k = 0; k < ts.numEvents; ++k) if (const auto& e = ts.events[(size_t) k]; e.type == 0 || e.type == 3) strikes[(size_t) t] = ((strikes[(size_t) t] >> 16) + 1) << 16 | (juce::uint32) (e.note & 127) << 8 | (juce::uint32) (e.vol < 0 ? 100 : std::min (127, e.vol)); // as in a MIDI file, a note without a volume is 100
    if (code) for (int i = 0; i < (int) song->layout.size() && own.taken > 0; ++i) if (song->layout[(size_t) i] == t && (own.hit[(size_t) i] >= 0 || own.note[(size_t) i] >= 0)) for (int k = 0; k < ts.numEvents; ++k) if (const auto& e = ts.events[(size_t) k]; e.type == 0 || e.type == 3) { const int at = std::min (CodeSource::kBlock - 1, codePos + e.offset); Signals::all().fire (own.note[(size_t) i], CodeSource::kBlock, at, (float) e.note, nullptr); Signals::all().fire (own.hit[(size_t) i], CodeSource::kBlock, at, (e.vol < 0 ? 100 : std::min (127, e.vol)) / 127.0f, nullptr); }
    for (int id = 0; code && id < PatternRack::kPats; ++id) if (const auto& how = patterns->set[(size_t) id]; how.wanted && how.bangFrom == t && how.to != t) for (int i = 0; i < ts.numEvents; ++i) if (const auto& e = ts.events[(size_t) i]; e.type == 0) { bool made = false; for (int k = 0; k < numLive; ++k) made |= e.col < 0 && live_[(size_t) k].made && live_[(size_t) k].note == e.note && live_[(size_t) k].offset == e.offset; if (! made) patterns->noteBang (id, std::min (CodeSource::kBlock - 1, codePos + e.offset)); } // a note here is a bang for that pattern, unless a pattern played it: two could set each other off for ever
}

void Engine::say (const NoteEvent& e) { const auto s = noteFifo.write (1); if (s.blockSize1 > 0) noteBuf[(size_t) s.startIndex1] = e; }
void Engine::beginPatternTake() { patternRecord.phase = 2; ++takeTurn; wiped.fill (-1); }
void Engine::endPatternTake()
{
    patternRecord.phase = 0; for (int id = 0; id < PatternRack::kPats; ++id) if ((patternRecord.ids >> id) & 1) patterns->set[(size_t) id].muted = true; // the grid takes over on this very sample
    patterns->letGo |= patternRecord.ids; patternRecord.done = true;
}
// What patterns play goes the same way as the notes of a keyboard. Here they also end when their time is over, and are written down.
void Engine::playPatterns (int n, double endsAt)
{
    auto& q = *patterns; const bool taking = playing && patternRecord.phase == 2; const int pi = currentPattern(), len = song->patterns[(size_t) pi]->lines; auto add = [&] (Live e) { if (numLive < (int) live_.size()) { e.made = true; live_[(size_t) numLive++] = e; } };
    if (taking && ! patternRecord.keep) for (int t : song->layout) if ((patternRecord.notes >> t) & 1) { const auto& tr = song->tracks[(size_t) t]; const long turn = (tr.sync || songMode ? takeTurn : 0) * 4096 + (long) std::floor (tracks[(size_t) t].local / len + 1.0e-6); if (turn != wiped[(size_t) t]) { wiped[(size_t) t] = turn; NoteEvent e { t, pi, 0, 0, 0, 0, false, false }; e.kind = NoteEvent::wipe; say (e); } }
    auto end = [&] (int i, int at)
    {
        auto& h = heldNotes[(size_t) i]; add ({ at, h.note, 0, h.track, h.inst, false }); if (h.line >= 0) { NoteEvent e { h.track, h.pattern, h.line, h.delay, h.note, 0, false, false, h.inst }; e.kind = NoteEvent::ends; e.len = (float) (h.lines + laneInc (h.track) * at); say (e); }
        h = heldNotes[(size_t) --numHeld];
    };
    if (const auto ids = q.letGo.exchange (0)) { for (int i = numHeld; --i >= 0;) if ((ids >> heldNotes[(size_t) i].id) & 1) end (i, 0); int kept = 0; for (int i = 0; i < q.numNotes; ++i) if (((ids >> q.notes[(size_t) i].id) & 1) == 0 || ! q.set[(size_t) q.notes[(size_t) i].id].muted) q.notes[(size_t) kept++] = q.notes[(size_t) i]; q.numNotes = kept; }
    for (int guard = 0; guard < 4096; ++guard)
    {
        int first = -1, over = -1; for (int i = 0; i < q.numNotes; ++i) if (first < 0 || q.notes[(size_t) i].offset < q.notes[(size_t) first].offset) first = i; for (int i = 0; i < numHeld; ++i) if (const auto& h = heldNotes[(size_t) i]; h.left >= 0 && h.left < n && (over < 0 || h.left < heldNotes[(size_t) over].left)) over = i;
        if (over >= 0 && (first < 0 || heldNotes[(size_t) over].left <= q.notes[(size_t) first].offset)) { end (over, (int) heldNotes[(size_t) over].left); continue; }
        if (first < 0 || q.notes[(size_t) first].offset >= n) break; const auto e = q.notes[(size_t) first]; const auto& how = q.set[(size_t) e.id]; if (playing && endsAt >= 0 && e.offset >= endsAt - 1 && e.offset > 0) { q.notes[(size_t) first].offset = n; continue; } // a hair before the pattern of the song ends: it belongs to the next one
        for (int i = first; i + 1 < q.numNotes; ++i) q.notes[(size_t) i] = q.notes[(size_t) i + 1]; --q.numNotes; if (e.note < 0) { for (int i = numHeld; --i >= 0;) if (heldNotes[(size_t) i].id == e.id) end (i, e.offset); continue; }
        for (int i = numHeld; --i >= 0;) if (const auto& h = heldNotes[(size_t) i]; h.id == e.id && h.note == e.note && h.lane == e.lane) end (i, e.offset); if (e.vel <= 0 || how.muted) continue;
        const int inst = e.inst >= 0 ? e.inst : how.inst >= 0 ? how.inst.load() : currentInst.load(); int t = e.lane > 0 && e.lane <= (int) song->layout.size() ? song->layout[(size_t) e.lane - 1] : how.to.load(); if (! song->has (t)) t = midiTrack; if (inst >= (int) song->instruments.size() || ! song->instruments[(size_t) inst]) continue;
        add ({ e.offset, e.note, e.vel, routeOf (inst, t), inst, true }); HeldNote h { e.id, e.note, e.lane, routeOf (inst, t), inst, e.len < 0 ? -1.0 : e.offset + e.len };
        if (taking && ((patternRecord.midi >> e.id) & 1))
        {
            const double at = tracks[(size_t) t].local + laneInc (t) * e.offset; long ticks = (long) std::floor (at * 256 + 0.5); const long near = ((ticks + 128) >> 8) << 8; if (std::abs (ticks - near) <= 2) ticks = near; // within a hundredth of a step, it is on it
            NoteEvent ne { t, pi, (int) ((ticks >> 8) % len), (int) (ticks & 255), e.note, e.vel, true, false, inst }; ne.kind = NoteEvent::made; if (e.len >= 0) ne.len = (float) (e.len * laneInc (t)); else { h.track = routeOf (inst, t); h.pattern = pi; h.line = ne.line; h.delay = ne.delay; h.lines = -laneInc (t) * e.offset; } say (ne);
        }
        if (numHeld < (int) heldNotes.size()) heldNotes[(size_t) numHeld++] = h; else add ({ std::min (n - 1, e.offset + 1), e.note, 0, h.track, inst, false });
    }
    for (int i = 0; i < q.numNotes; ++i) q.notes[(size_t) i].offset -= n; for (int i = 0; i < numHeld; ++i) { auto& h = heldNotes[(size_t) i]; if (h.left >= 0) h.left = std::max (0.0, h.left - n); h.lines += laneInc (h.track) * n; }
}

int Engine::inOrder (std::array<int, kTracks>& order) const
{
    int count = 0; std::array<char, kTracks> seen {}; auto visit = [&] (auto&& self, int t) -> void
    {
        if (! song->has (t) || seen[(size_t) t]) return; seen[(size_t) t] = 1; // two that listen to each other: the second hears the block before
        auto before = [&] (int e) { if (e >= kEarPad) { for (int x : song->layout) { const auto& ts = tracks[(size_t) x]; for (int i = 0; i < ts.numEvents; ++i) if (const auto& v = ts.events[(size_t) i]; v.type == 3 && earPad (v.inst, v.note) == e) { self (self, x); break; } } /* struck in this block, maybe for the first time */ self (self, padOwner[(size_t) (e - kEarPad)] - 1); } else if (e >= kEarGroup) { for (int x : song->layout) if (song->tracks[(size_t) x].group == e - kEarGroup) self (self, x); } else self (self, e); };
        for (int e : graph->ears[(size_t) t]) before (e); for (size_t k = 0; k < graph->pads.size(); ++k) if (padOwner[(size_t) (graph->pads[k].slot * kPads + graph->pads[k].pad)] == t + 1) for (int e : graph->padEars[k]) before (e); order[(size_t) count++] = t;
    };
    for (int t : song->layout) visit (visit, t); return count;
}
void Engine::earOf (const FxSlot& s, int offset, Context& cx) const
{
    if (! hasEar (s.type)) return; cx.listen = listenTo == s.id; if (s.ear < 0) return; if (const int k = graph->tapOf (s.ear); k >= 0) for (int c = 0; c < 2; ++c) cx.ear[c] = tapWork.getReadPointer (k * 2 + c, offset);
}

void Engine::renderTrack (int t, juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, int pos, int n, double endsAt)
{
    auto& ts = tracks[(size_t) t];
    const auto& tr = song->tracks[(size_t) t];
    const int pi = currentPattern();
    const auto& pat = *song->patterns[(size_t) pi];
    const auto& pt = pat.tracks[(size_t) t];
    const int len = pat.lines;
    const double linc = laneInc (t);
    ts.linc = linc; const double twinc = tr.twinOwn ? twinInc (t) : linc; ts.twinc = twinc;
    const bool run = playing;
    const double localEnd = ts.local + linc * n;
    const double scanEnd = endsAt >= 0 && tr.sync ? ts.local + linc * endsAt : localEnd;

    auto& events = ts.events; const int numEvents = ts.numEvents;
    float* wl = work.getWritePointer (0);
    float* wr = work.getWritePointer (1);
    juce::FloatVectorOperations::clear (wl, n);
    juce::FloatVectorOperations::clear (wr, n);

    // Pads with effects of their own are put together apart from the track, and join it once they have been through them.
    if (! graph->pads.empty()) { if (padWork.getNumChannels() < (int) graph->pads.size() * 2 || padWork.getNumSamples() < n) padWork.setSize (kPadBuses * 2, std::max (n, 4096), false, false, true); for (int c = 0; c < (int) graph->pads.size() * 2; ++c) padWork.clear (c, 0, n); }
    auto busFor = [&] (const Voice& v) { if (v.pad < 0 || graph->pads.empty()) return -1; const int b = padBusOf (v.slot, v.pad); return b >= 0 && padOwner[(size_t) (v.slot * kPads + v.pad)] == t + 1 ? b : -1; };

    const float* il = in.getNumChannels() > 0 ? in.getReadPointer (0, pos) : nullptr;
    const float* ir = in.getNumChannels() > 1 ? in.getReadPointer (1, pos) : il;
    // Record before the filter and fader, so a take plays back through the same strip. The old audio is silent meanwhile.
    const bool taping = run && (tapesPattern (t) ? patternRecord.phase == 2 : recording && armed[(size_t) t] && (tr.recordCode ? code != nullptr : tr.recordOwnOutput || il != nullptr));
    // The guitar synth listens to the audio of the twinlane and to the input that is heard here, so both are needed before the notes.
    guitarAt = pos; guitarLive[0] = monitor[(size_t) t] ? il : nullptr; guitarLive[1] = monitor[(size_t) t] ? ir : nullptr; guitarInst = tr.synth.inst; guitarOn = tr.synth.on && guitarInst >= 0 && guitarInst < (int) graph->synths.size() && graph->synths[(size_t) guitarInst] != nullptr; float *gl = guitarIn.getWritePointer (0), *gr = guitarIn.getWritePointer (1); auto clean = [&] (float* a, float* b)
    {
        const bool heard = song->plays (t, Song::twin, pi); const float to = heard ? 1.0f : 0.0f; if (ts.twinAt != pi || ! run) { ts.twinAt = run ? pi : -1; ts.twinGain = to; } // a pattern begins with its switch where it stands; one that is pressed fades, so it does not click
        if (! run || taping || (! heard && ts.twinGain <= 0)) { ts.twinGain = to; renderTails (t, twinc, a, b, n); return; } if (ts.twinGain == to) { renderClips (t, pi, ts.twin, twinc, a, b, n); return; }
        float *c = twinFade.getWritePointer (0), *d = twinFade.getWritePointer (1); std::fill_n (c, n, 0.0f); std::fill_n (d, n, 0.0f); renderClips (t, pi, ts.twin, twinc, c, d, n); const float step = (heard ? 1.0f : -1.0f) / (0.004f * (float) rate); for (int i = 0; i < n; ++i) { ts.twinGain = juce::jlimit (0.0f, 1.0f, ts.twinGain + step); a[i] += c[i] * ts.twinGain; b[i] += d[i] * ts.twinGain; }
    };
    if (guitarOn) { std::fill_n (gl, n, 0.0f); std::fill_n (gr, n, 0.0f); clean (gl, gr); if (monitor[(size_t) t] && il != nullptr) { juce::FloatVectorOperations::add (gl, il, n); juce::FloatVectorOperations::add (gr, ir, n); } } else { ts.guitar.active = false; ts.wet = 0; ts.dry = 1; heard[(size_t) t] = 0; }

    // Automation is read every 32 samples; notes stay sample-accurate inside that.
    const double span = (double) len;
    auto paramsAt = [&] (int i, float* p)
    {
        const double l = run ? std::fmod (ts.local + linc * i, span) : 0;
        const int hand = touched[(size_t) t]; tick = i / 32;
        for (int k = 0; k < kParams; ++k)
        {
            const auto& c = pt.curves[k];
            p[k] = run && ! c.empty() && ! (hand & (1 << k)) ? evalCurve (c, l) : tr.params[(size_t) k];
        }
        applyLfo (t, 0, kParams, p);
    };

    float p[kParams]; const auto* own = notesFromPart (t) ? partOf (t, ts.part.row) : nullptr;
    int ev = 0;
    for (int i = 0; i < n;)
    {
        paramsAt (i, p); firePt = &pt; fireLine = run ? std::fmod (ts.local + linc * i, span) : -1.0; for (auto& v : ts.voices) if (v.active && v.points) placePoints (t, v, pt, fireLine, false);
        const int stopAt = std::min (n, i + 32);
        const double pitch = std::pow (2.0, (p[pPitch] - 0.5) * 4.0);
        while (i < stopAt)
        {
            while (ev < numEvents && events[(size_t) ev].offset <= i) { tick = i / 32; fire (ts, events[(size_t) ev++], p[pStart]); }
            const int to = ev < numEvents ? std::min (stopAt, events[(size_t) ev].offset) : stopAt;
            if (to > i) { if (own) moveMods (t, own->body, std::fmod (std::max (0.0, ts.run - ts.part.start + linc * i), (double) own->lines), linc * (to - i), kCols); else moveMods (t, pt, run ? std::fmod (ts.local + linc * i, span) : -1.0, linc * (to - i)); }
            for (auto& v : ts.voices)
            {
                if (! v.active) { v.tap.drop(); continue; } auto& sh = v.shape; const int m = to - i, own = busFor (v); float* vl = own >= 0 ? padWork.getWritePointer (own * 2, i) : wl + i; float* vr = own >= 0 ? padWork.getWritePointer (own * 2 + 1, i) : wr + i; if (! sh.on) { playVoice (v, vl, vr, m, pitch); continue; }
                float a[kChunk] {}, b[kChunk] {}; int at = 0;
                if (sh.life > 0) { const double left = sh.life / linc; if (left <= m) { at = std::min (m, (int) std::ceil (left)); if (at > 0) playVoice (v, a, b, at, pitch); v.stage = 3; sh.life = 0; } else sh.life -= linc * m; }
                if (at < m && v.active) playVoice (v, a + at, b + at, m - at, pitch);
                applyShape (sh, a, b, vl, vr, m);
            }
            if (hosting && to > i) renderLibs (t, pt, wl + i, wr + i, to - i, run ? std::fmod (ts.local + linc * i, span) : -1.0, linc);
            if (hosting && to > i) for (size_t k = 0; k < graph->pads.size(); ++k) if (const auto& b = graph->pads[k]; padOwner[(size_t) (b.slot * kPads + b.pad)] == t + 1) { const int c = (kTracks + (int) k) * 2, at = hostPos + i; if (at + to - i > SynthHost::kBlock) continue; if (at == 0) for (int q = 0; q < 2; ++q) if (! (hostOut.getMagnitude (c + q, 0, SynthHost::kBlock) < 12.0f)) hostOut.clear (c + q, 0, SynthHost::kBlock); padWork.addFrom ((int) k * 2, i, hostOut, c, at, to - i); padWork.addFrom ((int) k * 2 + 1, i, hostOut, c + 1, at, to - i); }
            if (to > i) renderSynths (t, pt, in, pos + i, wl + i, wr + i, to - i, run ? std::fmod (ts.local + linc * i, span) : -1.0, linc, (p[pPitch] - 0.5f) * 4);
            if (to > i && guitarOn) { const bool by = tr.synth.bypass; mixTo[0] = by ? 0.0f : std::min (1.0f, 2 * p[pGuitar]); mixTo[1] = by ? 1.0f : std::min (1.0f, 2 - 2 * p[pGuitar]); renderGuitar (t, pt, wl + i, wr + i, i, to - i, run ? std::fmod (ts.local + linc * i, span) : -1.0, linc, (p[pPitch] - 0.5f) * 4); }
            i = to;
        }
    }

    for (size_t k = 0; k < graph->pads.size(); ++k) if (const auto& b = graph->pads[k]; padOwner[(size_t) (b.slot * kPads + b.pad)] == t + 1)
    {
        float* x = padWork.getWritePointer ((int) k * 2); float* y = padWork.getWritePointer ((int) k * 2 + 1); if (const int q = graph->tapOf (earPad (b.slot, b.pad)); q >= 0) { const float g = tr.mute && ! (song->ghosts >> t & 1u) ? 0.0f : 1.0f; tapWork.copyFrom (q * 2, pos, x, n, g); tapWork.copyFrom (q * 2 + 1, pos, y, n, g); } for (int i = 0; i < n; i += kChunk) runBus (b.nodes, padChain (b.slot, b.pad), x + i, y + i, pos + i, i, std::min (kChunk, n - i), 1); juce::FloatVectorOperations::add (wl, x, n); juce::FloatVectorOperations::add (wr, y, n);
    }
    if (! guitarOn) clean (wl, wr); renderPart (t, linc, wl, wr, n);
    float tapeL[CodeSource::kBlock], tapeR[CodeSource::kBlock]; const bool codeOnly = taping && tr.recordCode && ! tapesPattern (t);
    if (codeOnly) { std::fill_n (tapeL, n, 0.0f); std::fill_n (tapeR, n, 0.0f); } // with code on, n is never more than a block
    if (code) mixCode (t, ts.codeGain, song->plays (t, Song::code, pi) ? (p[pCode] / 0.8f) * (p[pCode] / 0.8f) : 0.0f, wl, wr, n, codeOnly ? tapeL : nullptr, codeOnly ? tapeR : nullptr);
    ts.codeLines += linc * n; if (lead <= 0) ts.run += linc * n;
    if (codeOnly) record (t, tapeL, tapeR, n, len, twinc);
    else if (taping) { if (tr.recordOwnOutput || tapesPattern (t)) record (t, wl, wr, n, len, twinc); else record (t, il, ir, n, len, twinc); }
    else if (ts.recActive) { endTake (t); ts.recActive = false; ts.numSplits = 0; }
    if (guitarOn) { juce::FloatVectorOperations::add (wl, gl, n); juce::FloatVectorOperations::add (wr, gr, n); } // the clean guitar, as loud as the mix lets it be
    else if (monitor[(size_t) t] && il != nullptr && ! taken[(size_t) t])
    {
        juce::FloatVectorOperations::add (wl, il, n);
        juce::FloatVectorOperations::add (wr, ir, n);
    }

    if (auto* d = graph->lines[(size_t) t].get()) for (int i = 0; i < n; ++i) { std::swap (wl[i], d->l[(size_t) d->at]); std::swap (wr[i], d->r[(size_t) d->at]); if (++d->at >= (int) d->l.size()) d->at = 0; }
    ts.from = ts.local;
    const bool silent = song->silent (t);
    const bool multi = out.getNumChannels() >= 6; auto* bus = tr.group >= 0 ? &groupBus[tr.group] : nullptr; float rearL[kChunk], rearR[kChunk];
    const bool pictured = silent && tr.videoMuted && trackTap.load() != nullptr; const int tap = graph->tapOf (t), groupTap = tr.group >= 0 ? graph->tapOf (kEarGroup + tr.group) : -1; const float tapGain = tr.mute && ! (song->ghosts >> t & 1u) ? 0.0f : 1.0f; float peak = 0;
    for (int i = 0; i < n; i += 32)
    {
        const int m = std::min (32, n - i);
        paramsAt (i, p);
        ts.filter.process (wl + i, wr + i, m, p[pCutoff], p[pReso]);
        const float g = silent || p[pVolume] < 0.001f ? 0.0f : (p[pVolume] / 0.8f) * (p[pVolume] / 0.8f);
        if (ts.gL < 0) ts.sendGain = g;
        float backL[kChunk], backR[kChunk]; if (multi) { std::fill_n (backL, m, 0.0f); std::fill_n (backR, m, 0.0f); fxRear[0] = backL; fxRear[1] = backR; } fxRearUsed = false;
        runLane (t, pt, wl + i, wr + i, pos + i, m, run ? std::fmod (ts.local + linc * i, span) : -1.0, linc, ts.sendGain, g);
        ts.sendGain = g; fxRear[0] = fxRear[1] = nullptr; const bool fromFx = fxRearUsed;
        ts.space.process (wl + i, wr + i, multi ? rearL : nullptr, multi ? rearR : nullptr, m, p[pWidth], p[pSurround]);
        const bool rear = multi && (ts.space.awake || fromFx); if (rear) { if (! ts.space.awake) { std::fill_n (rearL, m, 0.0f); std::fill_n (rearR, m, 0.0f); } if (fromFx) for (int j = 0; j < m; ++j) { rearL[j] += backL[j]; rearR[j] += backR[j]; } }
        if (tap >= 0) { tapWork.copyFrom (tap * 2, pos + i, wl + i, m, tapGain); tapWork.copyFrom (tap * 2 + 1, pos + i, wr + i, m, tapGain); } // before the volume: a channel turned all the way down can still push others down
        if (groupTap >= 0) { const float q = tapGain * (p[pVolume] / 0.8f) * (p[pVolume] / 0.8f); tapWork.addFrom (groupTap * 2, pos + i, wl + i, m, q); tapWork.addFrom (groupTap * 2 + 1, pos + i, wr + i, m, q); }
        if (pictured) { const float q = (p[pVolume] / 0.8f) * (p[pVolume] / 0.8f); unheard.copyFrom (0, i, wl + i, m, q); unheard.copyFrom (1, i, wr + i, m, q); }
        const float tl_ = g * std::min (1.0f, 2.0f * (1.0f - p[pPan])), tr_ = g * std::min (1.0f, 2.0f * p[pPan]);
        if (ts.gL < 0) { ts.gL = tl_; ts.gR = tr_; }
        const float dL = (tl_ - ts.gL) / (float) m, dR = (tr_ - ts.gR) / (float) m;
        for (int j = 0; j < m; ++j)
        {
            ts.gL += dL; ts.gR += dR;
            wl[i + j] *= ts.gL; wr[i + j] *= ts.gR;
            if (rear) { const float a = rearL[j] * ts.gL, b = rearR[j] * ts.gR; if (bus) { bus->addSample (2, pos + i + j, a); bus->addSample (3, pos + i + j, b); } else { out.addSample (4, pos + i + j, a); out.addSample (5, pos + i + j, b); } peak = std::max ({ peak, std::abs (a), std::abs (b) }); }
            peak = std::max ({ peak, std::abs (wl[i + j]), std::abs (wr[i + j]) });
        }
        ts.gL = tl_; ts.gR = tr_;
    }
    for (int k = 0; k < kParams; ++k) live[(size_t) t][(size_t) k] = p[k];
    level[(size_t) t] = std::max (level[(size_t) t] * 0.92f, peak); shareLevel (t, level[(size_t) t]); if (auto* k = trackTap.load()) { if (pictured) k->put (t, unheard.getReadPointer (0), unheard.getReadPointer (1), n); else k->put (t, wl, wr, n); }

    bool apart = false; if (const int k = song->posOf (t); k >= 0 && k < kDirect && direct[(size_t) k][0] != nullptr) { apart = tr.direct; juce::FloatVectorOperations::add (direct[(size_t) k][0] + pos, wl, n); juce::FloatVectorOperations::add (direct[(size_t) k][1] + pos, wr, n); }
    if (apart) {} // it left by its own output only
    else if (bus) { bus->addFrom (0, pos, wl, n); bus->addFrom (1, pos, wr, n); }
    else { out.addFrom (0, pos, wl, n); if (out.getNumChannels() > 1) out.addFrom (1, pos, wr, n); }

    if (run) { ts.twin = tr.twinOwn ? ts.twin + twinc * n : localEnd; ts.local = localEnd; ts.scan = scanEnd; }
    trackBpm[(size_t) t] = linc * rate * 60.0 / song->lpb;
    trackLine[(size_t) t] = run ? std::fmod (ts.local, span) : 0.0; twinLine[(size_t) t] = run ? std::fmod (ts.twin, span) : 0.0;
}

void Engine::values (const FxSlot& x, const PatternTrack* pt, double line, float* v) const
{
    for (int k = 0; k < fxIds (x.type) * 8; ++k)
    {
        v[k] = x.v[(size_t) k];
        if (pt == nullptr || line < 0) continue;
        const int key = fxKey (x.id, k);
        if (const auto& c = pt->curves[key]; ! c.empty() && ! held (key)) v[k] = evalCurve (c, line);
    }
    applyLfo (-1, fxKey (x.id, 0), fxIds (x.type) * 8, v);
}

// A return has no lane of its own, so any lane may carry its automation, read on that lane's clock.
void Engine::returnValues (const Node& x, int offset, float* v) const
{
    std::copy (x.slot->v.begin(), x.slot->v.end(), v);
    if (playing)
    {
    const auto& pat = *song->patterns[(size_t) currentPattern()];
    for (size_t t = 0; t < kTracks; ++t)
        if (pat.tracks[t].curves.hasFx())
            for (int k = 0; k < fxIds (x.slot->type) * 8; ++k)
            {
                const int key = fxKey (x.slot->id, k);
                if (const auto& c = pat.tracks[t].curves[key]; ! c.empty() && ! held (key)) v[k] = evalCurve (c, std::fmod (tracks[t].from + tracks[t].linc * offset, (double) pat.lines));
            }
    }
    applyLfo (-1, fxKey (x.slot->id, 0), fxIds (x.slot->type) * 8, v);
}

void Engine::timeOf (int offset, Context& cx) const { const int in = offset - segAt; cx.now = clock + in; cx.beat = (absLines + (playing ? inc * in : 0)) / song->lpb; cx.bar = song->sheet.beats * 4.0 / std::max (1, song->sheet.unit); cx.sync = &loopSync; } // to the sample, for loops
static float ramp (float a, float b, int i, int n) { return a + (b - a) * (float) (i + 1) / (float) n; }

void Engine::runLane (int t, const PatternTrack& pt, float* l, float* r, int offset, int n, double line, double linc, float gainFrom, float gainTo)
{
    const auto& lane = graph->lanes[(size_t) t];
    if (lane[0].empty() && lane[1].empty() && lane[2].empty()) return;
    const PatternTrack* autom = pt.curves.hasFx() ? &pt : nullptr;
    float bus[kPaths][2][kChunk] {}; bool fed[kPaths] {}, done[kPaths] {};

    auto run = [&] (auto&& self, int path, float* x, float* y) -> void
    {
        for (auto& node : lane[(size_t) path])
        {
            float v[kFxKnobs]; values (node, autom, line, v); const auto& s = *node.slot;
            if (s.type == fxSend)
            {
                if (! s.on) continue;
                const int to = s.target;
                if (to >= kPaths) // a shared return: follows this lane's fader and mute
                {
                    auto& b = sends[to - kPaths];
                    for (int i = 0; i < n; ++i) { const float g = v[kMix] * ramp (gainFrom, gainTo, i, n); b.addSample (0, offset + i, x[i] * g); b.addSample (1, offset + i, y[i] * g); }
                }
                else if (to > path && ! done[to]) { fed[to] = true; for (int i = 0; i < n; ++i) { bus[to][0][i] += x[i] * v[kMix]; bus[to][1][i] += y[i] * v[kMix]; } }
                for (int i = 0; i < n; ++i) { x[i] *= v[0]; y[i] *= v[0]; }
            }
            else if (s.type == fxReturn)
            {
                const int c = s.target; if (c <= path || c >= kPaths || done[c]) continue;
                done[c] = true; self (self, c, bus[c][0], bus[c][1]);
                if (s.on) for (int i = 0; i < n; ++i) { x[i] += v[kMix] * bus[c][0][i]; y[i] += v[kMix] * bus[c][1][i]; }
            }
            else if (node.dev) { Context cx { linc, line, 0, 0, node.ir.get(), song->bpm, absLines / song->lpb, playing, { fxRear[0], fxRear[1] }, &fxRearUsed }; timeOf (offset, cx); earOf (s, offset, cx); runDevice (*node.dev, s.on, v, x, y, n, rate, cx); }
        }
    };
    run (run, 0, l, r);
    for (int c = 1; c < kPaths; ++c) // paths without a Return join back at the end
        if (! done[c] && (fed[c] || ! lane[(size_t) c].empty()))
        {
            done[c] = true; run (run, c, bus[c][0], bus[c][1]);
            for (int i = 0; i < n; ++i) { l[i] += bus[c][0][i]; r[i] += bus[c][1][i]; }
        }
}

void Engine::runBus (const std::vector<Node>& nodes, int chain, float* l, float* r, int offset, int i, int n, float sendGain)
{
    for (auto& node : nodes)
    {
        tick = i / 32; float v[kFxKnobs]; returnValues (node, i, v); const auto& s = *node.slot;
        if (s.type == fxSend)
        {
            const int to = s.target; if (! s.on) continue;
            // A return may only feed a later return, so there is no feedback loop. A group may feed any.
            if (to >= kPaths && to < kGroupChain && chain != kMasterChain && (chain >= kGroupChain || to > chain)) { sends[to - kPaths].addFrom (0, offset, l, n, v[kMix] * sendGain); sends[to - kPaths].addFrom (1, offset, r, n, v[kMix] * sendGain); }
            for (int j = 0; j < n; ++j) { l[j] *= v[0]; r[j] *= v[0]; }
        }
        else if (node.dev) { Context cx { inc, playing ? free + inc * i : -1.0, 0, 0, node.ir.get(), song->bpm, absLines / song->lpb, playing, { fxRear[0], fxRear[1] }, &fxRearUsed }; timeOf (offset, cx); earOf (s, offset, cx); runDevice (*node.dev, s.on, v, l, r, n, rate, cx); }
    }
}

// A fader that belongs to no lane: any lane may carry its automation, as with a return's effects.
float Engine::busLevel (int key, float v, int offset) const
{
    if (held (key)) return v;
    if (playing) { const auto& pat = *song->patterns[(size_t) currentPattern()]; for (int t : song->layout) if (const auto& c = std::as_const (pat.tracks[(size_t) t].curves)[key]; ! c.empty()) v = evalCurve (c, std::fmod (tracks[(size_t) t].from + tracks[(size_t) t].linc * offset, (double) pat.lines)); }
    applyLfo (-1, key, 1, &v); return v;
}

// ---- LFOs. They run whether or not the song does, so a sound played by hand moves too.
void Engine::placeLfos (bool started)
{
    for (size_t k = 0; k < song->lfos.size() && k < (size_t) kLfos; ++k)
    {
        const auto& l = song->lfos[k]; auto& s = lfoState[k]; const bool own = l.clock >= 0 && song->has (l.clock); if (started) s.fresh = true;
        auto seconds = [&] (double lines) { return l.free ? lines / inc / rate * l.hz * l.length : lines; };
        if (l.restart == lfoPattern) s.lines = seconds (own ? tracks[(size_t) l.clock].local : free);
        else if (started) s.lines = l.restart == lfoNote ? (l.once ? 1.0e12 : 0) : seconds (own ? absLines * song->tracks[(size_t) l.clock].ratio (master()) : absLines);
    }
}
void Engine::runLfos (int n, bool routes)
{
    lfoTicks = std::max (1, (n + 31) / 32);
    for (size_t k = 0; k < song->lfos.size() && k < (size_t) kLfos; ++k)
    {
        const auto& l = song->lfos[k]; if (std::any_of (l.to.begin(), l.to.end(), [] (auto& x) { return isRouteKey (x.key); }) != routes) continue; auto& s = lfoState[k]; const bool own = l.clock >= 0 && song->has (l.clock); const double len = std::max (0.01, l.length);
        const double step = l.free ? l.hz * len / rate : own ? laneInc (l.clock) : inc; const float ms = l.smoothMs(), c = ms <= 0 || routes ? 1.0f : 1 - std::exp (-32.0f / ((float) rate * 0.001f * ms));
        const int from = own ? l.clock : l.to.empty() ? -1 : l.to.front().track; const auto* notes = l.restart == lfoNote && from >= 0 && from < kTracks ? &tracks[(size_t) from] : nullptr; int ev = 0; double place = 0;
        for (int i = 0, w = 0; i < n && w < (int) s.now.size(); i += 32, ++w)
        {
            const int m = std::min (32, n - i); tick = w; const int own3 = lfoKey ((int) k, 0); const bool lit = busLevel (own3 + lfoOn, l.on ? 1.0f : 0.0f, i) >= 0.5f; if (lit && ! s.lit && l.restart != lfoPattern) s.lines = 0; s.lit = lit; // switched on in the middle of a song, it starts from its beginning
            s.depth[(size_t) w] = lit ? busLevel (own3 + lfoAmount, l.amount, i) : 0.0f; const float sp = busLevel (own3 + lfoSpeed, l.speed, i); const double fast = std::abs (sp - 0.5f) < 1.0e-4f ? 1.0 : (double) lfoTimes (sp);
            if (notes) for (; ev < notes->numEvents && notes->events[(size_t) ev].offset < i + m; ++ev) if (const int kind = notes->events[(size_t) ev].type; kind == 0 || kind == 3) s.lines = 0;
            place = s.lines / len; place = l.once ? std::min (1.0, place) : place - std::floor (place); double x = place; if (routes) { x = (s.lines + step * fast * m) / len; x = l.once ? std::min (1.0, x) : x - std::floor (x); } /* where notes go: no glide in between, and a note right on a step's edge takes the new step */ if (! l.once) { x += l.phase; x -= std::floor (x); }
            const float v = l.shape.at (x); s.value = s.fresh ? v : s.value + (v - s.value) * c; s.fresh = false; s.now[(size_t) w] = s.value; s.lines += step * fast * m;
        }
        lfoDepth[k] = s.depth[(size_t) std::min ((n + 31) / 32 - 1, (int) s.depth.size() - 1)]; lfoValue[k] = s.value; lfoPlace[k] = (float) place;
    }
}
void Engine::applyLfo (int t, int first, int count, float* v) const
{
    for (size_t k = 0; k < song->lfos.size() && k < (size_t) kLfos; ++k)
    {
        const auto& l = song->lfos[k]; const auto at = (size_t) std::min (tick, lfoTicks - 1); const float d = lfoState[k].depth[at]; if (d <= 0) continue;
        for (auto& x : l.to)
            if (x.on && x.key >= first && x.key < first + count && (x.key >= kParams || (x.track == t && ! (touched[(size_t) t] & (1 << x.key)))) && (x.key < kParams || ! held (x.key)))
                { auto& to = v[x.key - first]; to = juce::jlimit (0.0f, 1.0f, to + (x.from + (x.to - x.from) * lfoState[k].now[at] - to) * d); }
    }
}

void Engine::renderGroups (juce::AudioBuffer<float>& out, int pos, int n)
{
    for (int c = 0; c < kGroups; ++c)
    {
        const auto& grp = song->groups[(size_t) c]; if (! grp.used) { groupGain[(size_t) c] = -1; groupLevel[(size_t) c] = 0; continue; }
        auto faderAt = [&] (int i) { tick = i / 32; const float x = busLevel (kGroupVolKey + c, grp.level, i) / 0.8f; return grp.mute ? 0.0f : x * x; }; auto& bus = groupBus[c]; auto& g = groupGain[(size_t) c]; if (g < 0) g = faderAt (0); float peak = 0;
        for (int i = 0; i < n; i += kChunk)
        {
            const int m = std::min (kChunk, n - i); const float to = faderAt (i);
            if (out.getNumChannels() >= 6) for (int k = 0; k < 2; ++k) fxRear[k] = bus.getWritePointer (2 + k, pos + i);
            runBus (graph->groups[(size_t) c], kGroupChain + c, bus.getWritePointer (0, pos + i), bus.getWritePointer (1, pos + i), pos + i, i, m, to); fxRear[0] = fxRear[1] = nullptr;
            for (int k = 0; k < std::min (2, out.getNumChannels()); ++k) out.addFromWithRamp (k, pos + i, bus.getReadPointer (k, pos + i), m, g, to);
            if (out.getNumChannels() >= 6) for (int k = 0; k < 2; ++k) out.addFromWithRamp (4 + k, pos + i, bus.getReadPointer (2 + k, pos + i), m, g, to); // the rear pair skips the group's effects, which are stereo
            peak = std::max (peak, to * std::max (bus.getMagnitude (0, pos + i, m), bus.getMagnitude (1, pos + i, m))); g = to;
        }
        groupLevel[(size_t) c] = std::max (groupLevel[(size_t) c] * 0.92f, peak);
    }
}

void Engine::renderMaster (juce::AudioBuffer<float>& out, int pos, int n)
{
    const auto& m = song->master; auto faderAt = [&] (int i) { tick = i / 32; const float x = busLevel (kMasterVolKey, m.level, i) / 0.8f; return m.mute ? 0.0f : x * x; }; if (masterGain < 0) masterGain = faderAt (0);
    if (out.getNumChannels() >= 2)
    {
        float *l = out.getWritePointer (0, pos), *r = out.getWritePointer (1, pos);
        if (code) { tick = 0; const float x = busLevel (kMasterCodeKey, m.codeLevel, 0) / 0.8f; mixCode (kMaster, masterCode, x * x, l, r, n); }
        for (int i = 0; i < n; i += kChunk) { if (out.getNumChannels() >= 6) for (int k = 0; k < 2; ++k) fxRear[k] = out.getWritePointer (4 + k, pos + i); runBus (graph->master, kMasterChain, l + i, r + i, pos + i, i, std::min (kChunk, n - i), 1); } fxRear[0] = fxRear[1] = nullptr;
    }
    masterLines += inc * n;
    for (int i = 0; i < n; i += kChunk) // the rear pair of 5.1 skips the effects, which are stereo
    {
        const int k = std::min (kChunk, n - i); const float to = faderAt (i);
        if (masterGain != 1 || to != 1) for (int c = 0; c < out.getNumChannels(); ++c) out.applyGainRamp (c, pos + i, k, masterGain, to);
        masterGain = to;
    }
}

void Engine::renderReturns (juce::AudioBuffer<float>& out, int pos, int n)
{
    for (int c = 0; c < kReturns; ++c)
    {
        float peakBack = 0; const auto& ret = song->returns[(size_t) c]; auto faderAt = [&] (int i) { tick = i / 32; const float x = busLevel (kReturnVolKey + c, ret.level, i) / 0.8f; return ret.mute ? 0.0f : x * x; }; auto& g = returnGain[(size_t) c]; if (g < 0) g = faderAt (0);
        for (int i = 0; i < n; i += kChunk)
        {
            const int m = std::min (kChunk, n - i); const float to = faderAt (i);
            runBus (graph->returns[(size_t) c], kPaths + c, sends[c].getWritePointer (0, pos + i), sends[c].getWritePointer (1, pos + i), pos + i, i, m, 1);
            for (int k = 0; k < std::min (2, out.getNumChannels()); ++k) out.addFromWithRamp (k, pos + i, sends[c].getReadPointer (k, pos + i), m, g, to);
            peakBack = std::max (peakBack, std::max (g, to) * sends[c].getMagnitude (pos + i, m)); g = to;
        }
        backLevel[(size_t) c] = std::max (backLevel[(size_t) c] * 0.92f, peakBack);
    }
}

void Engine::beginTake (int t, const Split& s, double linc)
{
    endTake (t);
    for (auto& slot : takes)
    {
        auto* k = slot.load();
        if (k == nullptr || k->state != Take::idle) continue;
        k->track = t; k->pattern = s.pattern; k->startLine = s.line; k->samplesPerLine = 1.0 / linc; k->rate = rate;
        k->count = 0; k->lines = 0; k->moved = false; k->numWarp = 0;
        k->state = Take::writing;
        tracks[(size_t) t].take = k;
        return;
    }
}

void Engine::endTake (int t)
{
    auto& ts = tracks[(size_t) t];
    if (ts.take != nullptr)
    {
        auto& k = *ts.take;
        if (k.numWarp > 0 && k.count > k.warp[(size_t) k.numWarp - 1].frame) k.warp[(size_t) k.numWarp++] = { k.lines, (double) k.count };
        ts.take->state = Take::done; ts.take = nullptr; }
}

// Splits the recording at every loop, delayed by the audio latency so that what you
// played against a line is stored on that line.
void Engine::record (int t, const float* l, const float* r, int n, int len, double linc)
{
    auto& ts = tracks[(size_t) t];
    const int lat = ownTape (t) ? 0 : recordLatency.load();
    auto push = [&] (int off, double line)
    {
        if (ts.numSplits < (int) ts.splits.size()) ts.splits[(size_t) ts.numSplits++] = { clock + off + lat, line, currentPattern() };
    };
    if (! ts.recActive) { ts.recActive = true; push (0, std::fmod (ts.twin, (double) len)); }
    else if (std::fmod (ts.twin, (double) len) == 0.0 && ts.twin > 0) push (0, 0.0);
    for (double edge = (std::floor (ts.twin / len) + 1) * len; edge < ts.twin + linc * n; edge += len)
    {
        const int off = (int) std::ceil ((edge - ts.twin) / linc);
        if (off < n) push (off, 0.0);
    }

    int i = 0;
    auto write = [&] (int to)
    {
        if (ts.take != nullptr && to > i)
        {
            const int have = ts.take->count, m = std::min (to - i, ts.take->audio.getNumSamples() - have);
            if (m > 0)
            {
                auto& k = *ts.take;
                if (std::abs (linc * k.samplesPerLine - 1.0) > 1.0e-6) k.moved = true;
                if ((k.numWarp == 0 || have - k.warp[(size_t) k.numWarp - 1].frame >= 1024) && k.numWarp < (int) k.warp.size() - 1)
                    k.warp[(size_t) k.numWarp++] = { k.lines, (double) have };
                k.lines += linc * m;
                ts.take->audio.copyFrom (0, have, l + i, m);
                ts.take->audio.copyFrom (1, have, r + i, m);
                ts.take->count.store (have + m, std::memory_order_release);
            }
        }
        i = to;
    };
    while (ts.numSplits > 0 && ts.splits[0].time < clock + n)
    {
        const auto s = ts.splits[0];
        write (juce::jlimit (0, n, (int) (s.time - clock)));
        beginTake (t, s, linc);
        for (int k = 1; k < ts.numSplits; ++k) ts.splits[(size_t) k - 1] = ts.splits[(size_t) k];
        --ts.numSplits;
    }
    write (n);
}

double samplesPerLine (const Song& s, double rate) { return rate * 60.0 / (s.bpm * s.lpb); }
double songLines (const Song& s)
{
    double n = 0;
    for (int o : s.order) n += s.patterns[(size_t) o]->lines;
    return std::max (1.0, n);
}

bool usesPlugins (const Song& s) { bool any = false; for (auto& i : s.instruments) any |= i && i->plugin; s.eachChain ([&] (int, int, const FxChain& c) { for (auto& x : c) any |= x.plugin != nullptr; }); return any; }
bool usesTails (const Song& s)
{
    bool any = usesPlugins (s);
    s.eachChain ([&] (int, int, const FxChain& c) { for (auto& x : c) any |= x.on && (x.type == fxDelay || x.type == fxReverb || x.type == fxChorus || x.type == fxCab); });
    for (size_t t = 0; t < kTracks; ++t) if (s.tracks[t].overflow == ovSend && s.tracks[t].sendTo == 0) for (auto& p : s.patterns) for (auto& c : p->tracks[t].clips) any |= runsOver (c, p->lines);
    return any;
}

std::function<std::shared_ptr<PluginShelf> (const Song&, double)>& offlineShelf() { static std::function<std::shared_ptr<PluginShelf> (const Song&, double)> f; return f; }
juce::AudioBuffer<float> renderOffline (SongPtr s, double rate, bool songMode, int pattern, juce::int64 frames, juce::int64 tail, int channels, TrackTap* tap)
{
    std::shared_ptr<PluginShelf> shelf; if (usesPlugins (*s) && offlineShelf()) shelf = offlineShelf() (*s, rate);
    auto e = std::make_unique<Engine>();
    e->offline = true; e->setShelf (shelf.get()); e->prepare (rate, 512);
    e->setSong (s); if (usesLibrary (*s)) if (auto h = LibraryHost::create (rate)) { h->ensure (*s, true); e->setHost (h); }
    e->songMode = songMode; e->editPattern = pattern; e->ringOut = tail > 0;
    e->trackTap = tap; e->play();
    const int late = e->latencyOf (*s); frames += late; // plug-ins answer late, so render that much more and cut it off the front
    juce::AudioBuffer<float> out (channels, (int) (frames + tail)), in (0, 512);
    juce::MidiBuffer none;
    for (int pos = 0, n = 0; pos < out.getNumSamples(); pos += n)
    {
        n = std::min (512, (pos < (int) frames ? (int) frames : out.getNumSamples()) - pos);
        if (pos == (int) frames) e->stop(); // from here on only echoes and reverb are left
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), channels, pos, n);
        e->process (view, in, none, {}); if (tap) tap->settle (n, (pos + n - late) / samplesPerLine (*s, rate));
    }
    if (late > 0) { juce::AudioBuffer<float> cut (channels, out.getNumSamples() - late); for (int c = 0; c < channels; ++c) cut.copyFrom (c, 0, out, c, late, cut.getNumSamples()); return cut; }
    return out;
}

void stayHome (Song& s) { for (auto& i : s.instruments) if (i && i->out >= 0) { auto n = std::make_shared<Instrument> (*i); n->out = -1; i = n; } for (auto& l : s.lfos) std::erase_if (l.to, [] (auto& x) { return isRouteKey (x.key); }); for (auto& p : s.patterns) if (std::any_of (p->tracks.begin(), p->tracks.end(), [] (auto& t) { return std::any_of (t.curves.begin(), t.curves.end(), [] (auto& c) { return isRouteKey (c.first); }); })) { auto n = std::make_shared<Pattern> (*p); for (auto& t : n->tracks) std::erase_if (t.curves, [] (auto& c) { return isRouteKey (c.first); }); p = n; } }
Bounce bounceTriggers (const Song& s, int pattern, int track, double rate)
{
    auto copy = std::make_shared<Song> (s);
    for (int t = 0; t < kTracks; ++t) { copy->tracks[(size_t) t].mute = t != track; copy->tracks[(size_t) t].solo = false; copy->tracks[(size_t) t].group = -1; } copy->groups = {};
    stayHome (*copy); auto& tr = copy->tracks[(size_t) track];
    tr.audio = false; tr.sync = false;
    for (auto& i : copy->instruments) if (i && i->rack) { auto n = std::make_shared<Instrument> (*i); auto k = std::make_shared<Rack> (*i->rack); for (auto& x : k->pads) x.out = -1; n->rack = k; i = n; } // everything its notes play, wherever the pads go
    auto pat = std::make_shared<Pattern> (*s.patterns[(size_t) pattern]);
    // Pitch, start and tempo are part of the performance; the rest of the strip and the effects stay live.
    auto played = [&] (int p) { for (auto& x : tr.fx[kPaths]) if (x.owns (p)) return true; return p == pPitch || p == pStart || p == pTempo || isSynKey (p); };
    for (int p = 0; p < kParams; ++p) if (! played (p)) tr.params[(size_t) p] = paramDefault (p);
    std::erase_if (pat->tracks[(size_t) track].curves, [&] (auto& c) { return ! played (c.first); });
    for (int k = 0; k < kPaths; ++k) tr.fx[(size_t) k].clear();
    copy->patterns[(size_t) pattern] = pat;
    // Walk the lane's clock once around to learn how long it takes.
    Bounce b;
    const auto& curve = std::as_const (pat->tracks[(size_t) track]).curves[pTempo];
    const auto& lane = std::as_const (pat->tracks[(size_t) track]); const bool speedy = lane.hasSpeed();
    const double normal = tr.ratio (s.bpm) / samplesPerLine (s, rate);
    double line = 0, frame = 0;
    auto map = std::make_shared<std::vector<Clip::Warp>>();
    while (line < pat->lines)
    {
        map->push_back ({ line, frame }); const double base = normal * (speedy ? lane.speedAt ((int) (line + 1.0e-7)) : 1.0);
        const double li = base * tempoScale (curve.empty() ? tr.params[pTempo] : evalCurve (curve, line + base * tempoScale (evalCurve (curve, line)) * 16.0));
        double step = curve.empty() ? (pat->lines - line) / li : std::min (32.0, (pat->lines - line) / li);
        if (speedy) step = std::min (step, (std::floor (line + 1.0e-7) + 1 - line) / li);
        line += li * step; frame += step;
        if (step < 1.0e-6) break;
    }
    map->push_back ({ (double) pat->lines, frame });
    b.audio = renderOffline (copy, rate, false, pattern, std::llround (frame));
    if (! curve.empty() || speedy) b.warp = map;
    return b;
}
} // namespace tl
