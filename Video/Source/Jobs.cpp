#include "Jobs.h"
namespace tv
{
// ---------------------------------------------------------------- hearing
void Ears::prepare (double r) { sr = r; up = 1 - std::exp (-1 / (float) (0.004 * r)); down = 1 - std::exp (-1 / (float) (0.16 * r)); lo = lo2 = hi = 0; env.fill (0); }
void Ears::feed (const float* l, const float* r, int n)
{
    const float a = 1 - std::exp (-6.2832f * 150 / (float) sr), b = 1 - std::exp (-6.2832f * 3000 / (float) sr); const int every = std::max (1, (int) (sr / 24000));
    for (int i = 0; i < n; ++i)
    {
        float x = (l[i] + r[i]) * 0.5f; if (! std::isfinite (x)) x = 0; lo += a * (x - lo); lo2 += a * (lo - lo2); hi += b * (x - hi); const float parts[4] = { x, lo2 * 1.6f, (hi - lo) * 1.4f, (x - hi) * 2.5f };
        for (size_t k = 0; k < 4; ++k) { const float v = std::abs (parts[k]); env[k] += (v > env[k] ? up : down) * (v - env[k]); } if (++skip >= every) { skip = 0; const int p = at.load (std::memory_order_relaxed); ring[(size_t) p].store (x, std::memory_order_relaxed); at.store ((p + 1) & 1023, std::memory_order_release); }
    }
    for (size_t k = 0; k < 4; ++k) { if (env[k] < 1.0e-9f) env[k] = 0; out[k].store (std::min (1.0f, env[k] * 1.6f), std::memory_order_relaxed); }
}
Hearing Ears::hear() const
{
    Hearing h; for (size_t k = 0; k < 4; ++k) h.band[k] = out[k]; const int end = at.load (std::memory_order_acquire); int from = end - 1024 + 100; // starts where the wave goes up through zero, so that it stands still
    auto get = [this] (int i) { return ring[(size_t) (i & 1023)].load (std::memory_order_relaxed); }; for (int k = 0; k < 400; ++k) if (get (from + k) <= 0 && get (from + k + 1) > 0) { from += k; break; } for (int k = 0; k < 512; ++k) h.wave[(size_t) k] = get (from + k); return h;
}

std::shared_ptr<const Mix> Mix::make (ProjectPtr p, const std::map<String, SoundPtr>& have)
{
    auto m = std::make_shared<Mix>(); for (auto& t : p->tracks) if (p->shown (t)) for (auto& c : t.clips) if (c.sounds()) if (const auto i = have.find (c.file); i != have.end() && i->second) m->items.push_back ({ i->second, c, t.opacity > 0 || ! t.moves.lfos.empty() ? 1.0f : 0.0f }); m->p = std::move (p); return m;
}
void Mix::add (double b0, double b1, float* l, float* r, int n, double, bool guides) const
{
    if (n <= 0 || b1 <= b0) return; const double secs = (p->secAt (b1) - p->secAt (b0)) / n, per = (b1 - b0) / n;
    for (auto& i : items)
    {
        const auto& c = i.c; if (b1 <= c.start || b0 >= c.end() || (c.guide && ! guides)) continue; const int from = b0 < c.start ? std::min (n, (int) std::ceil ((c.start - b0) / per)) : 0, to = b1 > c.end() ? std::max (from, (int) std::ceil ((c.end() - b0) / per)) : n; if (from >= n) continue;
        const double ba = b0 + from * per, bb = std::min (b1, c.end()); const float g0 = c.at (pSound, ba) * c.fade (ba) * i.gain, g1 = c.at (pSound, bb) * c.fade (bb) * i.gain; if (g0 <= 0 && g1 <= 0) continue; double t = p->source (c, ba); if (t < 0) continue; t *= i.s->rate;
        const double step = (c.follow ? per * c.spb : secs) * c.speed * i.s->rate, size = c.loop && c.media > 0 ? std::min ((double) i.s->size(), c.media * i.s->rate) : (double) i.s->size(); const float dg = to > from ? (g1 - g0) / (float) (to - from) : 0; float g = g0;
        for (int k = from; k < std::min (n, to); ++k, t += step, g += dg) { if (c.loop) { if (t >= size) t -= size; else if (t < 0) t += size; } if (t < 0 || t >= size - 1) { if (c.loop) continue; if (t < 0 == step < 0) break; continue; } const auto a = (size_t) t; const float f = (float) (t - (double) a); const auto *x = i.s->x[0].data() + a, *y = i.s->x[1].data() + a; l[k] += g * ((float) x[0] + (float) (x[1] - x[0]) * f) / 32768; r[k] += g * ((float) y[0] + (float) (y[1] - y[0]) * f) / 32768; }
    }
}
void recall (const Project& p, double beat, Live& l)
{
    if (const auto* h = p.take ? p.take->heardAt (beat) : nullptr) l.follow.v = h->v;
    if (const auto* k = p.take ? p.take->knobsAt (beat) : nullptr) { const auto& v = *k; l.fade = v[0]; for (size_t i = 0; i < 8; ++i) l.layer[i] = v[1 + i]; l.hue = v[9]; l.sat = v[10]; l.synthWarp = v[11]; l.synthHue = v[12]; }
}

// ---------------------------------------------------------------- export
Exporter::Exporter (ProjectPtr q, std::shared_ptr<const Mix> m, ExportSettings s) : juce::Thread ("video export", 8 << 20), set (std::move (s)), p (std::move (q)), mix (std::move (m)) { startThread (juce::Thread::Priority::low); }
// A film that does not fit in memory ends with a message, and not with the whole program.
template <typename F> static void safely (String& error, F&& f) { try { f(); } catch (const std::bad_alloc&) { error = "The computer ran out of memory"; } catch (const std::exception& e) { error = String ("It stopped: ") + e.what(); } }
void Exporter::run() { safely (error, [this] { make(); }); if (! done) { set.file.getSiblingFile (set.file.getFileNameWithoutExtension() + " (unfinished).mp4").deleteFile(); done = true; } }
void Exporter::make()
{
    ComThread com; const double t0 = p->secAt (set.from), t1 = p->secAt (set.to); const auto frames = (juce::int64) std::ceil ((t1 - t0) * set.fps - 1.0e-6); auto part = set.file.getSiblingFile (set.file.getFileNameWithoutExtension() + " (unfinished).mp4");
    {
        auto w = MovieWriter::create (part, set.w, set.h, set.fps, set.sound, set.quality, error); if (! w) { done = true; return; } std::unique_ptr<MovieWriter> w2; if (set.matte != File()) { set.matte.deleteFile(); w2 = MovieWriter::create (set.matte, set.w, set.h, set.fps, false, set.quality, error); if (! w2) { w.reset(); part.deleteFile(); done = true; return; } } Renderer r; Ears ears; ears.prepare (48000); juce::int64 played = 0; std::vector<float> a, b;
        for (juce::int64 f = 0; f < frames && error.isEmpty(); ++f)
        {
            if (threadShouldExit()) { error = "Stopped"; break; } const auto until = (f + 1) * 48000 / set.fps; const int n = (int) (until - played); a.assign ((size_t) n, 0); b.assign ((size_t) n, 0);
            for (int i = 0; i < n; i += 128) { const int k = std::min (128, n - i); mix->add (p->beatAt (t0 + (double) (played + i) / 48000), p->beatAt (t0 + (double) (played + i + k) / 48000), a.data() + i, b.data() + i, k, 48000, true); } played = until;
            for (auto* v : { &a, &b }) for (auto& x : *v) x = juce::jlimit (-1.0f, 1.0f, x); ears.feed (a.data(), b.data(), n); if (set.only) { std::fill (a.begin(), a.end(), 0.0f); std::fill (b.begin(), b.end(), 0.0f); for (int i = 0; i < n; i += 128) { const int k = std::min (128, n - i); set.only->add (p->beatAt (t0 + (double) (until - n + i) / 48000), p->beatAt (t0 + (double) (until - n + i + k) / 48000), a.data() + i, b.data() + i, k, 48000, false); } } if (set.sound && ! w->sound (a.data(), b.data(), n)) error = w->error;
            const double beat = p->beatAt (t0 + (double) f / set.fps); Live live; live.cameras = false; live.exact = true; recall (*p, beat, live); if (w2) { live.fade = live.hue = 0; live.sat = 1; } const auto hear = ears.hear(); const auto pic = r.render (*p, beat, set.w, set.h, hear, live); if (error.isEmpty() && ! w->picture (*pic)) error = w->error.isEmpty() ? String ("Writing stopped") : w->error;
            if (w2 && error.isEmpty()) { live.ground = 255; const auto white = r.render (*p, beat, set.w, set.h, hear, live); Frame m (set.w, set.h); for (size_t i = 0; i < m.px.size(); i += 4) { for (size_t c = 0; c < 3; ++c) m.px[i + c] = (juce::uint8) juce::jlimit (0, 255, 255 - (white->px[i + c] - pic->px[i + c])); m.px[i + 3] = 255; } if (! w2->picture (m)) error = w2->error.isEmpty() ? String ("Writing stopped") : w2->error; } // over black and over white: the difference is what shows through
            progress = (float) (f + 1) / (float) std::max<juce::int64> (1, frames);
        }
        if (w2 && error.isEmpty() && ! w2->finish()) error = w2->error; if (error.isEmpty() && ! w->finish()) error = w->error.isEmpty() ? String ("The file could not be finished") : w->error;
    }
    if (error.isEmpty() && ! part.moveFileTo (set.file)) error = "The file is open in another program, so it was saved as " + part.getFileName(); else if (error.isNotEmpty()) part.deleteFile(); if (error.isNotEmpty() && set.matte != File()) set.matte.deleteFile(); done = true;
}

// ---------------------------------------------------------------- recording the screen
ScreenRecorder::ScreenRecorder (Source s, int f, File out, std::vector<std::shared_ptr<SoundTap>> t, std::shared_ptr<Together> to) : juce::Thread ("screen recorder", 8 << 20), file (std::move (out)), source (std::move (s)), fps (f), taps (std::move (t)), with (std::move (to)) { startThread (juce::Thread::Priority::high); }
void ScreenRecorder::run() { safely (error, [this] { record(); }); if (! done) done = true; }
void ScreenRecorder::record()
{
    struct Ready { std::shared_ptr<Together> t; void now() { if (auto x = std::exchange (t, nullptr)) --x->waiting; } ~Ready() { now(); } } ready { with }; ComThread com; auto g = source (error); auto first = g ? g->grab() : nullptr; if (! first) { if (error.isEmpty()) error = "There is no picture to record"; done = true; return; } auto w = MovieWriter::create (file, first->w, first->h, fps, ! taps.empty(), 1.2, error); if (! w) { done = true; return; }
    ready.now(); if (with) { for (int i = 0; i < 1500 && with->waiting > 0 && ! threadShouldExit(); ++i) wait (5); double none = -1; const double b2 = with->beat ? with->beat() : 0; if (with->from.compare_exchange_strong (none, b2)) with->t0 = juce::Time::getMillisecondCounterHiRes(); }
    for (auto& t : taps) { std::vector<float> a (48000 * 6), b (48000 * 6); t->take (a.data(), b.data(), (int) a.size()); } const double t0 = juce::Time::getMillisecondCounterHiRes(); juce::int64 frames = 0, sent = 0; begun = true; float a[480], b[480]; auto elapsed = [t0] { return (juce::Time::getMillisecondCounterHiRes() - t0) / 1000; };
    auto listen = [&] (juce::int64 until) { while (! taps.empty() && sent + 480 <= until && error.isEmpty()) { std::fill_n (a, 480, 0.0f); std::fill_n (b, 480, 0.0f); for (auto& t : taps) t->take (a, b, 480); for (int i = 0; i < 480; ++i) { a[i] = juce::jlimit (-1.0f, 1.0f, a[i]); b[i] = juce::jlimit (-1.0f, 1.0f, b[i]); } if (! w->sound (a, b, 480)) error = w->error; sent += 480; } };
    while (! threadShouldExit() && error.isEmpty())
    {
        const double t = elapsed(); seconds = t; const auto due = (juce::int64) std::floor (t * fps); if (frames > due) { listen ((juce::int64) ((t - 0.12) * 48000)); wait (std::max (1, (int) (((double) frames / fps - t) * 1000))); continue; }
        auto f = g->grab(); if (! f) { if (frames == 0) { error = "The screen could not be read"; break; } wait (15); continue; } // the lock screen, for one, cannot be read
        const auto now = std::min<juce::int64> ((juce::int64) std::floor (elapsed() * fps), due + fps * 5); if (frames > 0) late += (int) (std::max (due, now) - frames); for (auto k = frames; k <= std::max (due, now) && error.isEmpty(); ++k) { if (! w->picture (*f)) error = w->error; ++frames; } listen ((juce::int64) ((elapsed() - 0.12) * 48000));
    }
    if (error.isEmpty()) { listen (frames * 48000 / fps); if (! w->finish()) error = w->error; } seconds = (double) frames / fps; w.reset(); if (error.isNotEmpty()) file.deleteFile(); done = true;
}
Microphone::Microphone() { error = m.initialise (2, 0, nullptr, true); if (error.isEmpty() && m.getCurrentAudioDevice() == nullptr) error = "No microphone was found"; m.addAudioCallback (this); }
Microphone::~Microphone() { m.removeAudioCallback (this); m.closeAudioDevice(); }
void Microphone::audioDeviceIOCallbackWithContext (const float* const* in, int ins, float* const* out, int outs, int n, const juce::AudioIODeviceCallbackContext&) { if (ins > 0 && in[0]) put (in[0], ins > 1 && in[1] ? in[1] : in[0], n, rate); for (int c = 0; c < outs; ++c) if (out[c]) std::fill_n (out[c], n, 0.0f); }
} // namespace tv
