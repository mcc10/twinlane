#include "Patterns.h"
namespace tl
{
PatternRack::PatternRack() { asked.reserve (256); doing.reserve (256); bin.reserve (1024); gone.reserve (1024); }
PatternRack::~PatternRack() = default;

// ---------------------------------------------------------------- message thread
void PatternRack::send (Command c) { const juce::SpinLock::ScopedLockType l (lock); if (asked.size() < 250) asked.push_back (std::move (c)); }
void PatternRack::launch (int id, std::shared_ptr<PatchCore> p, double bars, bool bangToo) { auto u = std::make_shared<Unit>(); u->core = std::move (p); u->bangToo = bangToo; send ({ Command::put, id, bars, u, nullptr }); }
void PatternRack::keepSpare (int id, std::shared_ptr<PatchCore> p) { auto u = std::make_shared<Unit>(); u->core = std::move (p); pats[(size_t) id].spared = true; send ({ Command::spare, id, 0, u, nullptr }); }
void PatternRack::stop (int id) { send ({ Command::halt, id, 0, nullptr, nullptr }); }
void PatternRack::bang (int id, float beats) { send ({ Command::strike, id, beats, nullptr, nullptr }); }
void PatternRack::poke (int id, std::vector<int> path, int box, bool b, float v) { send ({ Command::touch, id, 0, nullptr, std::make_shared<Poke> (Poke { std::move (path), box, b, v }) }); }
void PatternRack::tidy() { std::vector<std::shared_ptr<const void>> v; v.reserve (1024); { const juce::SpinLock::ScopedLockType l (lock); v.swap (bin); } } // engines are taken apart here, not where the sound is made

// ---------------------------------------------------------------- audio thread
void PatternRack::drop (std::shared_ptr<Unit>& u) { if (u && gone.size() < gone.capacity()) gone.push_back (std::move (u)); u = nullptr; }
void PatternRack::fade (std::shared_ptr<Unit>& u) { if (u) { u->to = 0; u->by = 1.0f / (0.02f * (float) rate); } }
void PatternRack::noteBang (int id, int offset) { auto& s = pats[(size_t) id]; if (s.live) s.soon = s.soon < 0 ? offset : std::min (s.soon, offset); else ++noteBangs[(size_t) id]; }
void PatternRack::play (int id, Unit& u, bool speaks, const CodeClock& k, const float* const* live, float* const* out)
{
    const auto& how = set[(size_t) id]; int src = how.clock; if (src < 0 || src >= kCodeChannels || ! k.used[(size_t) src]) src = kMaster; const double ratio = juce::jlimit (0.01, 100.0, (double) how.ratio);
    auto beatNow = [&] { return u.a + (k.beat[(size_t) u.src] - u.b) * u.ratio; };
    if (src != u.src || ratio != u.ratio) { const double now = beatNow(); u.a = now; u.src = src; u.ratio = ratio; u.b = k.beat[(size_t) src]; } // another speed goes on from where it is
    const double per = k.perSecond[(size_t) src] * ratio / rate, from = beatNow() + u.late * per; auto& s = pats[(size_t) id];
    u.core->time (per * rate * 60, from, true);
    if (speaks)
    {
        auto strike = [&] (int at) { u.core->bang (juce::jlimit (0, kBlock - 1, at)); ++bangs[(size_t) id]; }; if (std::exchange (u.bangToo, false) && how.bangEvery <= 0) strike (0); if (s.soon >= 0) { strike (s.soon); s.soon = -1; }
        if (s.waiting && s.wait <= 0) { s.waiting = false; strike (0); } auto next = [&] (double every) { return std::ceil (from / every - 1.0e-7) * every; };
        if (s.waiting) if (const double at = (next (s.wait) - from) / per; at < kBlock - 0.5) { s.waiting = false; strike ((int) std::lround (at)); }
        if (const double every = how.bangEvery; every > 0 && per > 0) for (double at = next (every); (at - from) / per < kBlock - 0.5; at += every) if (const long n = std::lround (at / every); n != u.last) { u.last = n; strike ((int) std::lround ((at - from) / per)); }
    }
    float x[2][kBlock]; std::copy_n (live[0], kBlock, x[0]); std::copy_n (live[1], kBlock, x[1]); u.core->ahead = kBlock + u.late; /* what it plays is heard a block later */ u.core->run (x[0], x[1], kBlock);
    if (speaks) for (int i = 0; i < u.core->numMade; ++i) { const auto& m = u.core->made[(size_t) i]; add ({ m.at + u.late, id, m.note, m.vel, m.lane, m.inst, m.seconds < 0 ? -1.0 : std::max (1.0, m.seconds * rate) }); } u.core->numMade = 0;
    // Its own sound, for patterns that make one too. The channel's notes are heard a block after they are played, so this waits as long.
    const int to = juce::jlimit (0, kCodeChannels - 1, how.to.load()); float* const* d = out + to * 2; const bool shut = how.muted;
    for (int n = 0; n < kBlock; ++n)
    {
        if (u.gain > u.to) u.gain = std::max (u.to, u.gain - u.by);
        for (int c = 0; c < 2; ++c) if (d[c] != nullptr && ! shut) d[c][n] += u.line[c][kBlock + n - u.late] * u.gain;
    }
    for (int c = 0; c < 2; ++c) { auto* line = u.line[c]; std::copy_n (line + kBlock, kBlock, line); for (int n = 0; n < kBlock; ++n) { const float v = x[c][n]; line[kBlock + n] = std::abs (v) < 1000 ? juce::jlimit (-2.0f, 2.0f, v) : 0.0f; } }
}
void PatternRack::begin (const CodeClock& k, const float* const* live, double sampleRate, float* const* out)
{
    rate = sampleRate; { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { std::swap (asked, doing); for (auto& u : gone) if (bin.size() < bin.capacity()) bin.push_back (std::move (u)); gone.clear(); } }
    auto source = [&] (int id) { const int c = set[(size_t) id].clock; return (size_t) (c >= 0 && c < kCodeChannels && k.used[(size_t) c] ? c : kMaster); };
    const bool turned = k.epoch != epoch, was = ran; if (turned) { epoch = k.epoch; ran = k.running; }
    if (turned && was && ! k.running) for (int id = 0; id < kPats; ++id) // the song stops, and they with it. What was asked for since then comes after
    {
        auto& s = pats[(size_t) id]; s.waiting = false; s.soon = -1; drop (s.next); fade (s.live); if (state[(size_t) id] == playing || state[(size_t) id] == queued) state[(size_t) id] = set[(size_t) id].wanted ? armed : stopped; if (s.live) letGo |= 1u << id;
    }
    for (auto& m : doing)
    {
        auto& s = pats[(size_t) m.id]; const auto c = source (m.id); switch (m.kind)
        {
            case Command::put: drop (s.next); s.next = m.unit; s.next->beat = m.bars <= 0 || ! k.running ? -1.0e18 : std::ceil ((k.beat[c] - 1.0e-6) / (m.bars * 4)) * m.bars * 4; state[(size_t) m.id] = queued; break;
            case Command::spare: drop (s.spare); s.spare = m.unit; s.spared = true; break;
            case Command::halt: drop (s.next); drop (s.spare); s.spared = false; fade (s.live); s.waiting = false; letGo |= 1u << m.id; state[(size_t) m.id] = stopped; break;
            case Command::strike: s.waiting = true; s.wait = (float) m.bars; break;
            case Command::touch: if (s.live) s.live->core->poke (m.poke->path, m.poke->box, m.poke->bang, m.poke->v); if (gone.size() < gone.capacity()) gone.push_back (std::move (m.poke)); break;
        }
    }
    doing.clear();
    if (turned && k.running) for (int id = 0; id < kPats; ++id) // it starts, and they start from its first beat. What was made ready for that may have come this very moment
    {
        auto& s = pats[(size_t) id]; const auto c = source (id); if ((was && k.start[c] <= k.beat[c] + 1.0e-9) || ! set[(size_t) id].wanted || ! s.spare) continue;
        s.waiting = false; s.soon = -1; drop (s.next); fade (s.live); letGo |= 1u << id; s.next = std::move (s.spare); s.spared = false; s.next->beat = k.start[c]; state[(size_t) id] = queued;
    }
    for (int id = 0; id < kPats; ++id)
    {
        auto& s = pats[(size_t) id]; const auto c = source (id); const double per = k.perSecond[c] / rate;
        if (s.next && s.next->beat < k.beat[c] + (kBlock - 0.5) * per)
        {
            auto& u = *s.next; const bool atOnce = u.beat < -1.0e17; u.late = atOnce || per <= 0 ? 0 : juce::jlimit (0, kBlock - 1, (int) std::lround ((u.beat - k.beat[c]) / per)); u.src = (int) c; u.ratio = juce::jlimit (0.01, 100.0, (double) set[(size_t) id].ratio);
            u.a = 0; u.b = k.beat[c] + u.late * per; if (s.live) { drop (s.old); s.old = std::move (s.live); fade (s.old); add ({ u.late, id, -1, 0, 0, -1, -1 }); } s.live = std::move (s.next); state[(size_t) id] = playing; // its own first beat is where it starts
        }
        if (s.old) { play (id, *s.old, false, k, live, out); if (s.old->gain <= 0) drop (s.old); }
        if (s.live) { play (id, *s.live, s.live->to > 0, k, live, out); if (s.live->to <= 0 && s.live->gain <= 0) drop (s.live); }
    }
}
} // namespace tl
