#include "SampleEdit.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace tl::wave
{
using Buf = juce::AudioBuffer<float>;
static std::shared_ptr<SampleData> like (const SampleData& s, int length) { auto d = std::make_shared<SampleData>(); d->name = s.name; d->rate = s.rate; d->audio.setSize (s.audio.getNumChannels(), length); d->audio.clear(); return d; }
static SamplePtr done (std::shared_ptr<SampleData> d) { d->buildPeaks(); return d; }
static void order (const SampleData& s, int& a, int& b) { if (a > b) std::swap (a, b); a = juce::jlimit (0, s.length(), a); b = juce::jlimit (0, s.length(), b); }

// Changes the level inside a..b. Where the part begins or ends in the middle of the sound the change is eased in, so it does not click.
template <typename F> static Edit shape (const SampleData& s, int a, int b, bool ease, F f)
{
    order (s, a, b); auto d = std::make_shared<SampleData> (s); const int n = b - a, e = std::min (64, n / 4);
    for (int c = 0; c < d->audio.getNumChannels(); ++c)
    {
        auto* x = d->audio.getWritePointer (c, 0) + a;
        for (int i = 0; i < n; ++i)
        {
            float w = 1; if (ease && e > 0) { if (a > 0 && i < e) w = (float) i / (float) e; if (b < s.length() && n - 1 - i < e) w = std::min (w, (float) (n - 1 - i) / (float) e); }
            x[i] *= 1 + w * (f (i, n) - 1);
        }
    }
    return { done (d) };
}

SamplePtr copy (const SampleData& s, int a, int b)
{
    order (s, a, b); auto d = like (s, b - a); for (int c = 0; c < d->audio.getNumChannels(); ++c) d->audio.copyFrom (c, 0, s.audio, c, a, b - a); return done (d);
}
Edit trim (const SampleData& s, int a, int b) { order (s, a, b); if (b - a < kShortest) return {}; return { copy (s, a, b), 0, a, 0 }; }
Edit cut (const SampleData& s, int a, int b)
{
    order (s, a, b); const int n = s.length() - (b - a); if (n < kShortest || b <= a) return {};
    auto d = like (s, n); const int e = b < s.length() ? std::min ({ 96, a, b - a }) : 0;
    for (int c = 0; c < d->audio.getNumChannels(); ++c)
    {
        d->audio.copyFrom (c, 0, s.audio, c, 0, a); if (n > a) d->audio.copyFrom (c, a, s.audio, c, b, n - a);
        auto* x = d->audio.getWritePointer (c); auto* o = s.audio.getReadPointer (c);
        for (int i = 0; i < e; ++i) { const float w = (float) (i + 1) / (float) (e + 1); x[a - e + i] = o[a - e + i] * (1 - w) + o[b - e + i] * w; }
    }
    return { done (d), a, b - a, 0 };
}
Edit paste (const SampleData& s, int a, int b, const SampleData& what)
{
    order (s, a, b); if (what.length() < 1) return {};
    const int from = what.audio.getNumChannels(), to = s.audio.getNumChannels(); const double step = what.rate / s.rate; const int n = std::max (1, (int) (what.length() / step));
    Buf in (to, n); in.clear();
    for (int c = 0; c < to; ++c)
    {
        juce::AudioBuffer<float> one (1, what.length() + 8); one.clear();
        if (from > to) for (int k = 0; k < from; ++k) one.addFrom (0, 0, what.audio, k, 0, what.length(), 1.0f / (float) from); else one.copyFrom (0, 0, what.audio, std::min (c, from - 1), 0, what.length());
        if (std::abs (step - 1) < 1.0e-9) in.copyFrom (c, 0, one, 0, 0, n);
        else
        {
            auto* o = one.getReadPointer (0); auto at = [&] (int i) { return i < 0 ? 0.0f : o[i]; }; // the array runs 8 past the end
            for (int i = 0; i < n; ++i)
            {
                const double x = i * step; const int k = (int) x; const float t = (float) (x - k), p0 = at (k - 1), p1 = at (k), p2 = at (k + 1), p3 = at (k + 2);
                in.setSample (c, i, p1 + 0.5f * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0))));
            }
        }
    }
    auto d = like (s, s.length() - (b - a) + n);
    for (int c = 0; c < to; ++c) { if (a > 0) d->audio.copyFrom (c, 0, s.audio, c, 0, a); d->audio.copyFrom (c, a, in, c, 0, n); if (s.length() > b) d->audio.copyFrom (c, a + n, s.audio, c, b, s.length() - b); }
    return { done (d), a, b - a, n };
}
Edit gain (const SampleData& s, int a, int b, float by) { return shape (s, a, b, true, [by] (int, int) { return by; }); }
Edit silence (const SampleData& s, int a, int b) { return gain (s, a, b, 0); }
Edit fade (const SampleData& s, int a, int b, bool in) { return shape (s, a, b, false, [in] (int i, int n) { const float w = n > 1 ? (float) i / (float) (n - 1) : 1.0f; return in ? w : 1 - w; }); }
Edit normalise (const SampleData& s, int a, int b)
{
    order (s, a, b); const float top = s.audio.getMagnitude (a, b - a); if (top < 1.0e-6f) return {}; return gain (s, a, b, 0.989f / top);
}
Edit reverse (const SampleData& s, int a, int b)
{
    order (s, a, b); auto d = std::make_shared<SampleData> (s); d->audio.reverse (a, b - a); return { done (d) };
}
Edit mono (const SampleData& s, int which)
{
    auto d = std::make_shared<SampleData>(); d->name = s.name; d->rate = s.rate; d->audio.setSize (1, s.length()); d->audio.clear(); const int ch = s.audio.getNumChannels();
    if (which == 0) for (int c = 0; c < ch; ++c) d->audio.addFrom (0, 0, s.audio, c, 0, s.length(), 1.0f / (float) ch); else d->audio.copyFrom (0, 0, s.audio, std::min (which - 1, ch - 1), 0, s.length());
    return { done (d) };
}
juce::AudioBuffer<float> toRate (const juce::AudioBuffer<float>& in, double from, double to, bool rough)
{
    const double step = from / to; const int len = in.getNumSamples(), n = std::max (1, (int) std::llround (len / step)); juce::AudioBuffer<float> o (in.getNumChannels(), n); if (std::abs (step - 1) < 1.0e-9) { o.makeCopyOf (in); return o; }
    if (rough) { for (int c = 0; c < o.getNumChannels(); ++c) for (int i = 0; i < n; ++i) o.setSample (c, i, in.getSample (c, std::min (len - 1, (int) (i * step)))); return o; }
    const double cut = std::min (1.0, 1 / step) * 0.96, half = 24 / cut; constexpr int fine = 512; std::vector<float> table ((size_t) (24 * fine) + 2); for (size_t i = 0; i < table.size(); ++i) { const double x = (double) i / fine, w = x >= 24 ? 0 : 0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * x / 24) + 0.08 * std::cos (2 * juce::MathConstants<double>::pi * x / 24); table[i] = (float) (w * (i == 0 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x))); } // a windowed sinc
    for (int i = 0; i < n; ++i)
    {
        const double at = i * step; const int a = std::max (0, (int) std::ceil (at - half)), b = std::min (len - 1, (int) std::floor (at + half)); float sum = 0; std::array<float, 8> v {}; const int ch = std::min (8, o.getNumChannels()); for (int k = a; k <= b; ++k) { const double x = std::abs (k - at) * cut * fine; const auto j = (size_t) x; if (j + 1 >= table.size()) continue; const float f = (float) (x - (double) j), w = table[j] + (table[j + 1] - table[j]) * f; sum += w; for (int c = 0; c < ch; ++c) v[(size_t) c] += w * in.getReadPointer (c)[k]; }
        const bool edge = at < half || at > len - 1 - half; const float g = edge && sum > 0.3f ? 1 / std::max (sum, (float) (0.5 / cut)) : (float) cut; for (int c = 0; c < ch; ++c) o.getWritePointer (c)[i] = v[(size_t) c] * g;
    } return o;
}
Edit atRate (const SampleData& s, double rate, bool rough)
{
    if (rate <= 0 || std::abs (rate - s.rate) < 0.5 || (double) s.length() * rate / s.rate < kShortest) return {}; auto d = std::make_shared<SampleData>(); d->name = s.name; d->rate = rate; d->audio = toRate (s.audio, s.rate, rate, rough); Edit e; e.sample = done (d); e.scale = rate / s.rate; return e;
}
Edit smoothLoop (const SampleData& s, int a, int b, double seconds)
{
    order (s, a, b); const int n = std::min ({ (int) (seconds * s.rate), a, (b - a) / 2 }); if (n < 16) return {};
    auto d = std::make_shared<SampleData> (s);
    for (int c = 0; c < d->audio.getNumChannels(); ++c)
    {
        auto* x = d->audio.getWritePointer (c); auto* o = s.audio.getReadPointer (c);
        for (int i = 0; i < n; ++i) { const float w = (float) (i + 1) / (float) n; x[b - n + i] = o[b - n + i] * std::sqrt (1 - w) + o[a - n + i] * std::sqrt (w); }
    }
    return { done (d) };
}
int nearZero (const SampleData& s, int at)
{
    const int n = s.length(), reach = (int) (s.rate * 0.01), ch = s.audio.getNumChannels(); if (at <= 0 || at >= n) return juce::jlimit (0, n, at);
    auto v = [&] (int i) { float x = 0; for (int c = 0; c < ch; ++c) x += s.audio.getSample (c, i); return x; };
    auto crosses = [&] (int i) { if (i < 1 || i >= n) return false; const float x = v (i - 1), y = v (i); return (x <= 0 && y > 0) || (x >= 0 && y < 0) || (x == 0 && y == 0); };
    for (int k = 0; k <= reach; ++k) { if (crosses (at + k)) return at + k; if (crosses (at - k)) return at - k; } return at;
}

int slicesToPads (const Instrument& in, Rack& r)
{
    if (! in.sample || in.slices.empty()) return 0; const int n = std::min (kPads, (int) in.slices.size());
    for (int k = 0; k < n; ++k)
    {
        const int a = in.slices[(size_t) k], b = k + 1 < (int) in.slices.size() ? in.slices[(size_t) k + 1] : in.sample->length(); auto d = std::make_shared<SampleData> (*copy (*in.sample, a, b)); d->name = in.name + " " + juce::String (k + 1);
        auto& p = r.pads[(size_t) k]; const bool fresh = ! p.sounds(); p.sample = d; p.name = d->name; p.start = 0; p.end = 1; p.more.clear(); if (fresh) { p.reverse = in.reverse; p.level = juce::jlimit (0.0f, 1.0f, 0.8f * in.gain); p.pitch = in.fine / 100; }
    }
    return n;
}

static double moved (const Edit& e, double x, int was, int now)
{ if (e.scale > 0) return juce::jlimit (0.0, (double) now, x * e.scale);
    if (x >= was - 0.5) return now; // the very end stays the very end
    if (x > e.at || (e.removed > 0 && x == e.at)) x = x >= e.at + e.removed ? x - e.removed + e.added : e.at;
    return juce::jlimit (0.0, (double) now, x);
}
static void range (const Edit& e, double& a, double& b, int was, int now)
{
    a = moved (e, a * was, was, now) / now; b = moved (e, b * was, was, now) / now; if ((b - a) * now < 32) { a = 0; b = 1; }
}
void apply (Instrument& i, const Edit& e)
{
    if (! e.sample || ! i.sample) return; const int was = i.sample->length(), now = e.sample->length();
    range (e, i.start, i.end, was, now); range (e, i.loopStart, i.loopEnd, was, now);
    if (! i.slices.empty()) { std::vector<int> s { 0 }; for (int x : i.slices) if (const int y = (int) moved (e, x, was, now); y >= s.back() + 64 && y <= now - 64) s.push_back (y); i.slices = s; }
    i.sample = e.sample;
}
void apply (Pad& p, const Edit& e, int layer)
{
    if (! e.sample) return; if (layer > 0) { if (layer <= (int) p.more.size()) p.more[(size_t) layer - 1].sample = e.sample; return; }
    if (! p.sample) return; range (e, p.start, p.end, p.sample->length(), e.sample->length()); p.sample = e.sample;
}
}
