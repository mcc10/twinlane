#include "Blocks.h"
namespace tl
{
BlockRack::BlockRack() { for (int c = 0; c < kCodeChannels; ++c) { routes[(size_t) c] = c; orders[(size_t) c] = 0xffffffffu; befores[(size_t) c] = 0; } asked.reserve (512); doing.reserve (512); bin.reserve (1024); gone.reserve (1024); }

// ---------------------------------------------------------------- message thread
void BlockRack::send (Command c) { const juce::SpinLock::ScopedLockType l (lock); if (asked.size() < 500) asked.push_back (std::move (c)); }
void BlockRack::launch (int c, int r, std::shared_ptr<PatchCore> p, int bars) { auto u = std::make_shared<Unit>(); u->core = std::move (p); send ({ Command::put, c, r, bars, 0, u }); }
void BlockRack::launchAt (int c, int r, double beat) { send ({ Command::cue, c, r, 0, beat, nullptr }); }
void BlockRack::keepSpare (int c, int r, std::shared_ptr<PatchCore> p) { auto u = std::make_shared<Unit>(); u->core = std::move (p); slots[(size_t) at (c, r)].spared = true; send ({ Command::spare, c, r, 0, 0, u }); }
void BlockRack::stop (int c, int r, double beat) { send ({ Command::halt, c, r, 0, beat, nullptr }); }
void BlockRack::stopClips (int c, int bars) { send ({ Command::haltClips, c, 0, bars, 0, nullptr }); }
void BlockRack::launchTerm (int i, int c, std::shared_ptr<PatchCore> p) { auto u = std::make_shared<Unit>(); u->core = std::move (p); terms[(size_t) i].state = playing; send ({ Command::term, c, i, 0, 0, u }); }
void BlockRack::stopTerm (int i) { terms[(size_t) i].state = stopped; send ({ Command::termHalt, 0, i, 0, 0, nullptr }); }
void BlockRack::clear() { send ({ Command::wipe, 0, 0, 0, 0, nullptr }); }
void BlockRack::order (int c, const std::vector<int>& fx, int before) { juce::uint32 v = 0xffffffffu; for (int i = (int) fx.size(); --i >= 0;) v = (v << 4) | (juce::uint32) (fx[(size_t) i] - kFxRow); orders[(size_t) c] = v; befores[(size_t) c] = before; }
void BlockRack::tidy() { std::vector<std::shared_ptr<Unit>> v; v.reserve (1024); { const juce::SpinLock::ScopedLockType l (lock); v.swap (bin); } } // engines are taken apart here, not where the sound is made

// ---------------------------------------------------------------- audio thread
void BlockRack::drop (std::shared_ptr<Unit>& u) { if (u && gone.size() < gone.capacity()) gone.push_back (std::move (u)); u = nullptr; }
void BlockRack::fade (std::shared_ptr<Unit>& u, float secs) { if (u) { u->to = 0; u->by = 1.0f / std::max (1.0f, secs * (float) rate); } }
double BlockRack::nextBar (const CodeClock& k, int c, int bars) const { const double b = k.beat[(size_t) c]; return bars <= 0 || ! k.running ? -1.0e18 : std::ceil ((b - 1.0e-6) / (bars * 4.0)) * bars * 4.0; }
void BlockRack::obey (const Command& m, const CodeClock& k)
{
    if (m.kind == Command::term) { auto& x = terms[(size_t) m.r]; drop (x.old); x.old = std::move (x.live); fade (x.old, 0.03f); x.live = m.unit; x.state = playing; termTo[(size_t) m.r] = m.c; return; } if (m.kind == Command::termHalt) { fade (terms[(size_t) m.r].live, 0.03f); return; }
    auto& s = slots[(size_t) at (m.c, m.r)]; switch (m.kind)
    {
        case Command::put: drop (s.next); s.next = m.unit; s.next->beat = nextBar (k, m.c, isFxRow (m.r) ? 0 : m.bars); s.off = 1.0e18; if (s.live == nullptr || ! isFxRow (m.r)) s.state = queued; return;
        case Command::cue: if (s.spare) { drop (s.next); s.next = std::move (s.spare); s.next->beat = m.beat; s.spared = false; } else if (s.live) { s.live->to = 1; } return;
        case Command::spare: drop (s.spare); s.spare = m.unit; s.spared = true; return;
        case Command::halt: if (m.beat < -1.0e17) { drop (s.next); fade (s.live, isFxRow (m.r) ? 0.05f : 0.012f); s.state = stopped; } else s.off = m.beat; return;
        case Command::haltClips: for (int r = 0; r < kClips; ++r) { auto& x = slots[(size_t) at (m.c, r)]; if (x.live || x.next) x.off = nextBar (k, m.c, m.bars); } return;
        case Command::wipe: for (auto& x : slots) { drop (x.live); drop (x.next); drop (x.old); drop (x.spare); x.spared = false; x.state = stopped; x.off = 1.0e18; } for (auto& x : terms) { drop (x.live); drop (x.old); x.state = stopped; } return;
        default: return;
    }
}
void BlockRack::play (Unit& u, const float* l, const float* r, float* a, float* b, const CodeClock& k, int c)
{
    float x[2][kBlock]; std::copy_n (l, kBlock, x[0]); std::copy_n (r, kBlock, x[1]); const auto i = (size_t) c; u.core->time (k.perSecond[i] * 60, k.beat[i] + (u.late - kBlock) * k.perSecond[i] / rate, true); /* a block that runs is playing, also when the song stands still: its beat goes on */ u.core->ahead = u.late; u.core->run (x[0], x[1], kBlock);
    for (int ch = 0; ch < 2; ++ch) for (int n = 0; n < kBlock; ++n) if (const float v = std::abs (x[ch][n]); ! (v <= 2)) x[ch][n] = ! (v < 1000) ? 0.0f : std::copysign (2 + 2 * std::tanh ((v - 2) / 2), x[ch][n]);
    if (u.late > 0) for (int ch = 0; ch < 2; ++ch) { float y[kBlock]; for (int n = 0; n < kBlock; ++n) y[n] = n < u.late ? u.stash[ch][kBlock - u.late + n] : x[ch][n - u.late]; std::copy_n (x[ch], kBlock, u.stash[ch]); std::copy_n (y, kBlock, x[ch]); }
    std::copy_n (x[0], kBlock, a); std::copy_n (x[1], kBlock, b);
}
void BlockRack::begin (const CodeClock& k, const float** in, const float* const* live, double sampleRate)
{
    rate = sampleRate; now = &k; { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { std::swap (asked, doing); for (auto& u : gone) if (bin.size() < bin.capacity()) bin.push_back (std::move (u)); gone.clear(); } }
    if (k.epoch != epoch)
    {
        epoch = k.epoch; for (int c = 0; c < kCodeChannels; ++c) for (int r = 0; r < kClips; ++r) { auto& s = slots[(size_t) at (c, r)]; if (k.running) { if (s.wanted && s.spare) { drop (s.next); s.next = std::move (s.spare); s.spared = false; s.next->beat = k.start[(size_t) c]; } } else { drop (s.next); fade (s.live, 0.012f); s.off = 1.0e18; if (s.state == playing || s.state == queued) s.state = s.wanted ? armed : stopped; } }
    }
    for (auto& m : doing) obey (m, k); doing.clear();
    hush += juce::jlimit (-0.1f, 0.1f, (hushed ? 0.0f : 1.0f) - hush); for (int c = 0; c < kCodeChannels; ++c) if (sounds[(size_t) c]) { for (auto& x : sum[(size_t) c]) x.fill (0); sounds[(size_t) c] = false; } busy.fill (false);
    for (int c = 0; c < kCodeChannels; ++c)
    {
        if (! k.used[(size_t) c]) continue; const double per = k.perSecond[(size_t) c] / rate, end = k.beat[(size_t) c], b = end - per * kBlock; /* a block behind, because the channel's own sound is too while it passes through its code */ int started = -1; const double soon = end + 3 * kBlock * per; // what stops on a beat is gone by then: its own next hit would fall on that very sample
        for (int r = 0; r < kClips; ++r) if (const auto& s = slots[(size_t) at (c, r)]; s.next && s.next->beat > -1.0e17 && s.next->beat < soon) for (int q = 0; q < kClips; ++q) if (auto& x = slots[(size_t) at (c, q)]; x.live && x.live->to > 0 && s.next->beat >= end) fade (x.live, 0.0026f);
        for (int r = 0; r < kClips; ++r) if (auto& s = slots[(size_t) at (c, r)]; s.next && s.next->beat < end) { const int late = s.next->beat <= b || per <= 0 ? 0 : juce::jlimit (0, kBlock - 1, (int) std::lround ((s.next->beat - b) / per)); drop (s.old); s.old = std::move (s.live); fade (s.old, 0.012f); s.live = std::move (s.next); s.live->late = late; s.live->gain = s.live->to = 1; s.state = playing; s.off = 1.0e18; started = r; }
        for (int r = 0; r < kClips; ++r) { auto& s = slots[(size_t) at (c, r)]; if (started >= 0 && r != started && s.live) { fade (s.live, 0.012f); s.state = stopped; s.off = 1.0e18; } if (s.off < soon) { fade (s.live, 0.0026f); drop (s.next); s.state = s.wanted && ! k.running ? armed : stopped; s.off = 1.0e18; } } // one instrument at a time, as in SuperCollider
        for (int r = 0; r < kClips; ++r) { auto& s = slots[(size_t) at (c, r)]; for (auto* u : { &s.live, &s.old }) if (*u) { auto& v = **u; const int to = juce::jlimit (0, kCodeChannels - 1, routes[(size_t) c].load()); float x[kBlock], y[kBlock]; play (v, live[0], live[1], x, y, k, c); auto& d = sum[(size_t) to]; for (int n = 0; n < kBlock; ++n) { if (v.gain > v.to) v.gain = std::max (v.to, v.gain - v.by); const float g = v.gain * hush; d[0][(size_t) n] += x[n] * g; d[1][(size_t) n] += y[n] * g; } sounds[(size_t) to] = true; if (v.to <= 0 && v.gain <= 0) drop (*u); } }
    }
    termHush += juce::jlimit (-0.1f, 0.1f, (termsHushed ? 0.0f : 1.0f) - termHush); for (size_t i = 0; i < terms.size(); ++i) for (auto* u : { &terms[i].live, &terms[i].old }) if (*u) { auto& v = **u; const int c = k.used[(size_t) termTo[i]] ? termTo[i] : kMaster; float x[kBlock], y[kBlock]; play (v, live[0], live[1], x, y, k, c); auto& d = sum[(size_t) c]; for (int n = 0; n < kBlock; ++n) { if (v.gain > v.to) v.gain = std::max (v.to, v.gain - v.by); const float g = v.gain * termHush; d[0][(size_t) n] += x[n] * g; d[1][(size_t) n] += y[n] * g; } sounds[(size_t) c] = true; if (v.to <= 0 && v.gain <= 0) drop (*u); }
    for (int c = 0; c < kCodeChannels; ++c)
    {
        bool fx = false; for (int r = kFxRow; r < kCodeRows; ++r) { auto& s = slots[(size_t) at (c, r)]; if (s.next) { drop (s.old); s.old = std::move (s.live); fade (s.old, 0.05f); s.live = std::move (s.next); s.live->gain = 0; s.live->to = 1; s.live->by = 1.0f / (0.05f * (float) rate); s.state = playing; } fx |= s.live || s.old; }
        if (! k.used[(size_t) c] || (! fx && ! sounds[(size_t) c]) || in[c * 2] == nullptr) continue; busy[(size_t) c] = true; auto& w = wet[(size_t) c]; for (int ch = 0; ch < 2; ++ch) for (int n = 0; n < kBlock; ++n) w[(size_t) ch][(size_t) n] = in[c * 2 + ch][n] + (sounds[(size_t) c] ? sum[(size_t) c][(size_t) ch][(size_t) n] : 0.0f);
        effects (c, true, w[0].data(), w[1].data()); in[c * 2] = w[0].data(); in[c * 2 + 1] = w[1].data();
    }
}
void BlockRack::effects (int c, bool before, float* l, float* r)
{
    auto v = orders[(size_t) c].load(); const int n = befores[(size_t) c]; for (int i = 0; i < kFxBlocks; ++i, v >>= 4)
    {
        const auto q = (int) (v & 15); if (q >= kFxBlocks) break; if ((i < n) != before) continue; auto& s = slots[(size_t) at (c, kFxRow + q)]; if (! s.live && ! s.old) continue; float x[2][kBlock], y[2][kBlock];
        std::array<float, kBlock> dl, dr; std::copy_n (l, kBlock, dl.data()); std::copy_n (r, kBlock, dr.data()); if (s.live) play (*s.live, dl.data(), dr.data(), x[0], x[1], *now, c); if (s.old) play (*s.old, dl.data(), dr.data(), y[0], y[1], *now, c);
        for (int k = 0; k < kBlock; ++k) { float a = dl[(size_t) k], b = dr[(size_t) k], ga = 0, gb = 0; auto step = [] (Unit& u) { if (u.gain < u.to) u.gain = std::min (u.to, u.gain + u.by); else if (u.gain > u.to) u.gain = std::max (u.to, u.gain - u.by); return u.gain; }; if (s.live) ga = step (*s.live) * hush; if (s.old) gb = step (*s.old) * hush; const float d = std::max (0.0f, 1 - ga - gb); a *= d; b *= d; if (s.live) { a += x[0][k] * ga; b += x[1][k] * ga; } if (s.old) { a += y[0][k] * gb; b += y[1][k] * gb; } l[k] = a; r[k] = b; }
        for (auto* u : { &s.live, &s.old }) if (*u && (*u)->to <= 0 && (*u)->gain <= 0) drop (*u);
    }
}
void BlockRack::finish (const float* const* dry, float* const* out) // out: what is to be added to the channel as it was
{
    for (int c = 0; c < kCodeChannels; ++c) if (busy[(size_t) c] && out[c * 2] != nullptr) { auto& w = wet[(size_t) c]; for (int ch = 0; ch < 2; ++ch) for (int n = 0; n < kBlock; ++n) { const float x = out[c * 2 + ch][n]; w[(size_t) ch][(size_t) n] += std::abs (x) < 16 ? x : 0.0f; } effects (c, false, w[0].data(), w[1].data()); for (int ch = 0; ch < 2; ++ch) for (int n = 0; n < kBlock; ++n) out[c * 2 + ch][n] = w[(size_t) ch][(size_t) n] - dry[c * 2 + ch][n]; }
}
} // namespace tl
