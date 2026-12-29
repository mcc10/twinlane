#include "Looper.h"

namespace tl
{
using namespace loop; using juce::int64;
const char* loop::actName (int a) { return std::array { "Record / play / overdub", "", "Stop", "Undo", "Redo", "Clear", "Reverse", "Half speed", "Double speed", "Once" }[(size_t) juce::jlimit (0, kActs - 1, a)]; }
const char* loop::actAbout (int a) { return std::array { "The big button. Empty: records. Then plays, then overdubs, then plays. Twice quickly: stops. Held: takes the last layer back; held while stopped: clears", "", "Stops, with the fade you set. Again, it starts from the top", "Takes the last layer back, up to eight", "Brings back what undo took away", "Empties the loop", "Plays it backwards. What you overdub then runs forwards when you turn it back", "An octave down, half as fast", "An octave up, twice as fast", "Plays to its end one time, then stops" }[(size_t) juce::jlimit (0, kActs - 1, a)]; }
const char* loop::stateName (int s) { return std::array { "Empty", "Waits for the bar", "Recording", "Recording to the bar's end", "Playing", "Overdubbing", "Stopped", "Starts on the bar" }[(size_t) juce::jlimit (0, 7, s)]; }

const char* loop::pressName (int s) { return std::array { "Record", "Waits for the bar", "End the loop", "To the bar's end", "Overdub", "Stop overdubbing", "Play", "Starts on the bar" }[(size_t) juce::jlimit (0, 7, s)]; }

Looper::Looper() : stock (4096), returned (1 << 15), ring ((size_t) kBack * 2) { for (auto& l : layers) l = std::make_unique<Layer>(); for (int i = 0; i < kLayers; ++i) order[(size_t) i] = i; }
Looper::~Looper()
{
    for (auto& p : now) delete[] p.load(); for (auto& l : layers) for (auto* p : l->was) delete[] p;
    for (int i = stockOut; i != stockIn; ++i) delete[] stock[(size_t) i & (stock.size() - 1)].load(); for (int i = backOut; i != backIn; ++i) delete[] returned[(size_t) i & (returned.size() - 1)].load();
}
void Looper::prepare (double r) { if (std::abs (r - rate) > 1 && len > 0) { const auto s = copy ({}); wipe(); rate = r; if (s) load (*s); } rate = r; tend(); }
void Looper::tend()
{
    const std::lock_guard<std::mutex> hold (hands);
    const bool busy = state == recording || state == ending || state == over || state == waiting; const int want = busy ? 48 : 24; // a third of a second each
    while (stockIn - stockOut < want) { float* p = nullptr; if (backOut != backIn.load (std::memory_order_acquire)) { p = returned[(size_t) backOut & (returned.size() - 1)].load(); backOut = backOut + 1; std::fill (p, p + kPiece * 2, 0.0f); } else p = new float[(size_t) kPiece * 2] {}; stock[(size_t) stockIn & (stock.size() - 1)].store (p, std::memory_order_relaxed); stockIn.store (stockIn + 1, std::memory_order_release); }
    while (backOut != backIn.load (std::memory_order_acquire)) { delete[] returned[(size_t) backOut & (returned.size() - 1)].load(); backOut = backOut + 1; }
}
float* Looper::take() { if (stockOut == stockIn.load (std::memory_order_acquire)) return nullptr; auto* p = stock[(size_t) stockOut & (stock.size() - 1)].load(); stockOut.store (stockOut + 1, std::memory_order_release); return p; }
void Looper::give (float* p) { if (p == nullptr) return; returned[(size_t) backIn & (returned.size() - 1)].store (p, std::memory_order_relaxed); backIn.store (backIn + 1, std::memory_order_release); }

SamplePtr Looper::copy (const juce::String& name) const
{
    const std::lock_guard<std::mutex> hold (hands); const int n = length; if (n < 2) return nullptr; auto s = std::make_shared<SampleData>(); s->rate = rate; s->name = name; s->audio.setSize (2, n);
    for (int i = 0; i < n; i += kPiece) { const auto* p = now[(size_t) (i / kPiece)].load(); for (int c = 0; c < 2; ++c) { auto* d = s->audio.getWritePointer (c, i); for (int k = 0; k < std::min (kPiece, n - i); ++k) d[k] = p ? p[k * 2 + c] : 0; } } return s;
}
void Looper::load (const SampleData& s)
{
    const double step = s.rate / rate; const int n = (int) std::min ((double) kPiece * kPieces, std::round (s.length() / step)); if (n < 64) return; const int chans = s.audio.getNumChannels();
    for (int i = 0; i < n; ++i) { auto& p = now[(size_t) (i / kPiece)]; if (p.load() == nullptr) p = new float[(size_t) kPiece * 2] {}; const double at = i * step; const int a = std::min ((int) at, s.length() - 1), b = std::min (a + 1, s.length() - 1); const float f = (float) (at - a); for (int c = 0; c < 2; ++c) { const auto* x = s.audio.getReadPointer (std::min (c, chans - 1)); p.load()[(i % kPiece) * 2 + c] = x[a] + (x[b] - x[a]) * f; } }
    len = n; st = stopped; state = st; length = len; changes = changes + 1;
}
std::vector<float> Looper::outline (int columns) const
{
    const std::lock_guard<std::mutex> hold (hands);
    std::vector<float> v ((size_t) std::max (1, columns), 0.0f); const int n = std::max (length.load(), state == recording || state == ending ? head.load() : 0); if (n < 1) return v; const int step = std::max (1, n / columns / 24);
    for (int k = 0; k < columns; ++k) { const int a = (int) ((int64) n * k / columns), b = (int) ((int64) n * (k + 1) / columns); float top = 0; for (int i = a; i < b; i += step) if (const auto* p = now[(size_t) (i / kPiece)].load()) top = std::max ({ top, std::abs (p[(i % kPiece) * 2]), std::abs (p[(i % kPiece) * 2 + 1]) }); v[(size_t) k] = top; } return v;
}

void Looper::reset() { if (st == recording || st == ending || st == waiting) { if (len == 0) wipe(); } if (st == playing || st == over || st == starting) st = stopped; if (len == 0 && st != empty) st = empty; gain = dub = 0; dues = 0; holding = false; tail = 0; state = st; heardAt = toldAt; }
void Looper::press (int a, int64 at) { if (dues < (int) due.size()) due[(size_t) dues++] = { at, a }; }

float Looper::read (double p, int c) const
{
    const int a = (int) p; const float f = (float) (p - a); auto at = [&] (int i) { const auto* x = now[(size_t) (i / kPiece)].load (std::memory_order_relaxed); return x ? x[(i % kPiece) * 2 + c] : 0.0f; }; const float x = at (a); return f < 1.0e-6f ? x : x + (at (a + 1 >= len ? 0 : a + 1) - x) * f;
}
float* Looper::slot (int k) { if (k < 0 || k >= kPieces) return nullptr; auto* p = now[(size_t) k].load (std::memory_order_relaxed); if (p == nullptr) { p = take(); if (p) now[(size_t) k].store (p, std::memory_order_relaxed); } return p; }
bool Looper::own (int k) // before the first change to a piece: keep it as it was
{
    auto& l = *layers[(size_t) order[(size_t) (depth - 1)]]; if (l.was[(size_t) k] != nullptr) return true; auto* p = take(); if (p == nullptr) { full = true; return false; } auto* x = now[(size_t) k].load(); if (x) std::copy (x, x + kPiece * 2, p); else { std::fill (p, p + kPiece * 2, 0.0f); if (slot (k) == nullptr) { give (p); return false; } } l.was[(size_t) k] = p; l.used = std::max (l.used, k + 1); return true;
}
void Looper::put (int i, float l, float r, float keep) { if (! own (i / kPiece)) return; auto* p = now[(size_t) (i / kPiece)].load (std::memory_order_relaxed) + (i % kPiece) * 2; p[0] = p[0] * keep + l; p[1] = p[1] * keep + r; }

void Looper::swap (int layer) { auto& l = *layers[(size_t) order[(size_t) layer]]; for (int k = 0; k < l.used; ++k) if (l.was[(size_t) k]) { auto* x = now[(size_t) k].load(); now[(size_t) k].store (l.was[(size_t) k]); l.was[(size_t) k] = x; } click(); changes = changes + 1; }
void Looper::forgetRedo() { for (int k = 0; k < redoable; ++k) { auto& l = *layers[(size_t) order[(size_t) (depth + k)]]; for (int q = 0; q < l.used; ++q) { give (l.was[(size_t) q]); l.was[(size_t) q] = nullptr; } l.used = 0; } redoable = 0; }
void Looper::takeBack() { if (st == over) endOver(); dub = 0; if (depth > 0) { --depth; swap (depth); ++redoable; } }
void Looper::bringBack() { if (redoable > 0) { if (st == over) endOver(); dub = 0; if (redoable == 0) return; swap (depth); ++depth; --redoable; } }
void Looper::startOver()
{
    forgetRedo(); full = false; if (depth == kLayers) { auto& l = *layers[(size_t) order[0]]; for (int q = 0; q < l.used; ++q) { give (l.was[(size_t) q]); l.was[(size_t) q] = nullptr; } l.used = 0; std::rotate (order.begin(), order.begin() + 1, order.end()); --depth; } // the oldest can no longer be undone
    ++depth; st = over;
}
void Looper::endOver() { st = playing; changes = changes + 1; }
void Looper::wipe() { for (auto& p : now) { give (p.load()); p.store (nullptr); } for (auto& l : layers) { for (int q = 0; q < l->used; ++q) { give (l->was[(size_t) q]); l->was[(size_t) q] = nullptr; } l->used = 0; } depth = redoable = 0; len = count = 0; pos = 0; tail = 0; st = empty; back = false; speed = 2; single = false; full = false; click(); changes = changes + 1; }

// The lines a loop may begin and end on. False: there are none, so at once.
bool Looper::grid (int64 t, int64& line, double& size) const
{
    if (timing() == byBars) { const double perBeat = rate * 60 / std::max (1.0, cx->bpm), bar = cx->bar > 0 ? cx->bar : 4; size = bar * perBeat; if (! cx->playing) return false; const double beat = cx->beat + atSample / perBeat; line = t - (int64) std::llround ((beat / bar - std::floor (beat / bar + 1.0e-9)) * size); return true; }
    if (timing() == byFirst && ! leader && cx->sync != nullptr && cx->sync->len > 0) { size = cx->sync->len; line = t - (t - cx->sync->start) % cx->sync->len; return true; } return false;
}
void Looper::record (int64 t) { int64 line = 0; double size = 0; if (! grid (t, line, size)) return begin (t, t); if (t - line <= std::min (0.25 * rate, size / 4)) return begin (line, t); waitFor = line + (int64) std::llround (size); st = waiting; } // a little late still counts
void Looper::begin (int64 start, int64 t)
{
    from = start; count = 0; len = 0; pos = 0; st = recording; target = 0; stopAfter = false; full = false; const int late = (int) std::min<int64> (t - start, kBack - 1); for (int k = 0; k < late; ++k) { const auto q = (size_t) ((start + k) & (kBack - 1)) * 2; if (auto* p = slot (count / kPiece)) { p[(count % kPiece) * 2] = ring[q]; p[(count % kPiece) * 2 + 1] = ring[q + 1]; } ++count; }
    const int bars = std::array { 0, 1, 2, 4, 8, 16, 32 }[(size_t) stepOf (knobs[kBars], 7)]; int64 line; double size = 0; grid (t, line, size); if (bars > 0 && size > 0) { target = (int) std::min ((double) kPiece * (kPieces - 1), std::round (bars * size)); st = ending; overWhenDone = stepOf (knobs[kThen], 2) == 1; }
}
void Looper::finish (int64 t)
{
    int64 line; double size = 0; grid (t, line, size); overWhenDone = stepOf (knobs[kThen], 2) == 1; if (size <= 0) { target = count; return done (0, t); }
    const double n = std::max (1.0, std::round (count / size)); target = (int) std::min ((double) kPiece * (kPieces - 1), std::round (n * size)); if (count >= target) done (count - target, t); else st = ending;
}
void Looper::done (int more, int64) // more: how much was recorded past the end. It fades out over the beginning, so that the seam is not heard
{
    if (target < 256) return wipe(); len = target; tail = std::min ((int) (rate * 0.01), len / 4); const int have = std::min (more, tail), size = tail;
    for (int k = 0; k < have; ++k) if (auto* a = now[(size_t) (k / kPiece)].load()) if (const auto* b = now[(size_t) ((len + k) / kPiece)].load()) for (int c = 0; c < 2; ++c) { const float w = (float) k / (float) size; auto& x = a[(k % kPiece) * 2 + c]; x = x * w + b[((len + k) % kPiece) * 2 + c] * (1 - w); }
    if (more >= tail) tail = 0; pos = more % len; gain = 1; dub = 0; st = playing; if (leader && cx->sync) *cx->sync = { from, len }; if (stopAfter) { stopAfter = false; st = stopped; } else if (overWhenDone) startOver(); changes = changes + 1;
}
void Looper::startPlay (int64 t)
{
    int64 line = 0; double size = 0; pos = back ? len - 1 : 0; if (! grid (t, line, size)) { from = t; gain = 0; st = playing; if (leader && cx->sync) *cx->sync = { from, len }; return; }
    if (t - line <= std::min (0.12 * rate, size / 8)) { const int late = (int) (t - line) % len; pos = back ? len - 1 - late : late; from = line; gain = 0; st = playing; if (leader && cx->sync) *cx->sync = { from, len }; return; } waitFor = line + (int64) std::llround (size); st = starting;
}
void Looper::tap (int64 t)
{
    if (t - lastTap < (int64) (rate * 0.35)) { lastTap = t - (int64) rate; holding = false; if (tapped == over && st == over) { takeBack(); forgetRedo(); } if (len == 0) return cut (t); if (st == starting || st == playing || st == over) st = stopped; return; } // twice quickly
    lastTap = t; before = st; holding = st != empty && st != waiting && st != recording && st != ending; holdAt = t + (int64) (rate * 0.8);
    switch (st) { case empty: record (t); break; case waiting: st = len > 0 ? stopped : empty; break; case recording: finish (t); break; case ending: finish (t); break; case playing: startOver(); break; case over: endOver(); break; case stopped: startPlay (t); break; case starting: st = stopped; break; default: break; } tapped = st;
}
void Looper::cut (int64 t) { if (st != recording && st != ending) return wipe(); if (count < rate * 0.5) return wipe(); finish (t); if (st == ending) stopAfter = true; else if (len > 0) { if (st == over) { takeBack(); forgetRedo(); } st = stopped; } } // stop, while recording: the loop is kept
void Looper::held() { holding = false; if (before == stopped) return wipe(); if (tapped == over) { takeBack(); forgetRedo(); } takeBack(); if (st != stopped && len > 0) st = playing; } // the tap that began it is taken back too
void Looper::act (int a, int64 t)
{
    switch (a)
    {
        case loop::play: tap (t); break; case playUp: holding = false; break;
        case loop::stop: if (st == waiting || st == recording || st == ending) cut (t); else if (st == stopped) startPlay (t); else if (st != empty) { if (st == over) endOver(); st = stopped; } break;
        case loop::undo: if (st == recording || st == ending || st == waiting) wipe(); else takeBack(); break; case loop::redo: bringBack(); break; case loop::clear: wipe(); break;
        case loop::reverse: back = ! back; pos = std::floor (pos); break; case loop::half: speed = speed == 1 ? 2 : 1; pos = std::floor (pos); break; case loop::twice: speed = speed == 4 ? 2 : 4; pos = std::floor (pos); break; case loop::once: single = ! single; break; default: break;
    }
}
void Looper::process (float* l, float* r, int n, const float* v, const Context& c)
{
    knobs = v; cx = &c; for (; heardAt != toldAt.load (std::memory_order_acquire); ++heardAt) press (told[(size_t) (heardAt & 31)], 0);
    const float dry = v[kDry], keep = v[kKeep], up = 1 / (float) (rate * 0.004), down = 1 / (float) (rate * (0.005 + 10 * v[kFade] * v[kFade])), dubStep = 1 / (float) (rate * 0.005), fall = (float) std::exp (-1 / (rate * 0.0015)); float top = 0;
    if (c.playing && ! ran && timing() == byBars && len > 0 && (st == playing || st == over)) { int64 line = 0; double size = 0; atSample = 0; if (grid (c.now, line, size)) { pos = (double) ((c.now - line) % len); if (back) pos = len - 1 - pos; from = line; click(); if (leader && c.sync) *c.sync = { from, len }; } } ran = c.playing; // the song starts: from the top, together
    for (int i = 0; i < n; ++i)
    {
        const int64 t = c.now + i; atSample = i; for (int k = 0; k < dues;) if (due[(size_t) k].at <= t) { const int a = due[(size_t) k].act; std::copy (due.begin() + k + 1, due.begin() + dues, due.begin() + k); --dues; act (a, t); } else ++k;
        if (holding && t >= holdAt) held(); if (st == waiting && t >= waitFor) begin (waitFor, t); else if (st == starting && t >= waitFor) { from = waitFor; gain = 0; pos = back ? len - 1 : 0; st = playing; if (leader && c.sync) *c.sync = { from, len }; }
        const float in[2] { l[i], r[i] }; { const auto q = (size_t) (t & (kBack - 1)) * 2; ring[q] = in[0]; ring[q + 1] = in[1]; }
        float out[2] {};
        if (st == recording || st == ending)
        {
            auto* p = slot (count / kPiece); if (p == nullptr) { full = true; if (len == 0 && count > 256) { target = count; done (0, t); } else wipe(); } // no more room: what there is becomes the loop
            else { const float fade = std::min (1.0f, (float) count / (float) (rate * 0.003)); p[(count % kPiece) * 2] = in[0] * (timing() == isFree || count > 0 ? fade : 0); p[(count % kPiece) * 2 + 1] = in[1] * fade; ++count; if (st == ending && count >= target) done (0, t); }
        }
        else if (len > 0 && (st == playing || st == over || gain > 0))
        {
            const bool on = st == playing || st == over; gain = on ? std::min (1.0f, gain + up) : std::max (0.0f, gain - down); dub = juce::jlimit (0.0f, 1.0f, dub + (st == over ? dubStep : -dubStep)); const int at = (int) pos;
            for (int k = 0; k < 2; ++k) out[k] = read (pos, k) * gain;
            if (tail > 0) { const int size = std::min ((int) (rate * 0.01), len / 4), q = size - tail; if (! back && speed == 2 && q < len) { if (auto* p = now[(size_t) (q / kPiece)].load()) for (int k = 0; k < 2; ++k) { const float w = (float) q / (float) size; auto& x = p[(q % kPiece) * 2 + k]; x = x * w + in[k] * (1 - w); if (q == at) out[k] = x * gain; } } --tail; }
            if (dub > 0 && depth > 0) { const float k = 1 - (1 - keep) * dub; if (speed == 1) put (at, in[0] * dub * 0.5f, in[1] * dub * 0.5f, std::sqrt (k)); else { put (at, in[0] * dub, in[1] * dub, k); if (speed == 4) { const int b = back ? (at > 0 ? at - 1 : len - 1) : (at + 1 < len ? at + 1 : 0); put (b, in[0] * dub, in[1] * dub, k); } } }
            pos += (back ? -0.5 : 0.5) * speed; bool lap = false; if (pos >= len) { pos -= len; lap = true; } else if (pos < 0) { pos += len; lap = true; } if (lap && single && on) { if (st == over) endOver(); st = stopped; pos = 0; gain = 0; }
        }
        else dub = 0;
        if (jumped) { for (int k = 0; k < 2; ++k) jump[k] = last[k] - out[k]; jumped = false; } for (int k = 0; k < 2; ++k) { out[k] += jump[k]; jump[k] *= fall; last[k] = out[k]; top = std::max (top, std::abs (out[k])); }
        const float level = c.sendFrom + (c.sendTo - c.sendFrom) * (float) (i + 1) / (float) n; l[i] = in[0] * dry + out[0] * level; r[i] = in[1] * dry + out[1] * level;
    }
    state.store (st, std::memory_order_relaxed); length = len; head = st == recording || st == ending ? count : (int) pos; undos = depth; redos = redoable; backwards = back; oneShot = single; speedNow = speed; loud = std::max (top, loud.load() * 0.94f);
}
}
