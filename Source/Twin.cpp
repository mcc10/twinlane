// Audio on the twinlanes that has to play at another speed than it was recorded at.
//
// There are four ways to read a clip:
//   straight   the line says which frame. At the recorded tempo that is the recording itself; at another one it is a tape machine.
//   steady     one frame after another at a fixed speed, whatever the line does. For lanes that stay the same.
//   smooth     Signalsmith Stretch: the speed follows the line and the pitch stays.
//   drums      cut at the hits. Every hit plays as it was recorded, and begins when the line says so.
#include "Engine.h"
#include "Stack.h"
#include <set>
#include "ClipEdit.h"
#if defined (_MSC_VER)
 #pragma warning (push, 0)
#elif defined (__GNUC__)
 #pragma GCC diagnostic push
 #pragma GCC diagnostic ignored "-Wall"
 #pragma GCC diagnostic ignored "-Wextra"
 #pragma GCC diagnostic ignored "-Wconversion"
 #pragma GCC diagnostic ignored "-Wsign-conversion"
 #pragma GCC diagnostic ignored "-Wshadow"
 #pragma GCC diagnostic ignored "-Wfloat-conversion"
#endif
#include "signalsmith-stretch.h"
#if defined (_MSC_VER)
 #pragma warning (pop)
#elif defined (__GNUC__)
 #pragma GCC diagnostic pop
#endif

namespace tl
{
static float readAt (const float* d, int len, double pos)
{
    const double whole = std::floor (pos); if (whole < -2 || whole > len + 2) return 0;
    const int i = (int) whole; const float f = (float) (pos - whole); auto at = [&] (int k) { return k < 0 || k >= len ? 0.0f : d[k]; };
    const float a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2), c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c);
    return ((c3 * f + c2) * f + c1) * f + b;
}

// The level of a clip at one place: its gain, its fades, and at a cut a very short one so that it does not click.
float clipGain (const Clip& c, double p)
{
    double g = std::min ({ 1.0, c.offset > 0 ? (p + 1) / 96.0 : 1.0, (c.length - p) / 96.0 });
    auto curve = [] (double x) { return x >= 1 ? 1.0 : x <= 0 ? 0.0 : std::sin (x * juce::MathConstants<double>::halfPi); };
    if (c.fadeIn > 0) g *= curve (p / c.fadeIn); if (c.fadeOut > 0) g *= curve ((c.length - p) / c.fadeOut);
    return c.gain * (float) std::max (0.0, g);
}

struct TwinPool
{
    using Stretch = signalsmith::stretch::SignalsmithStretch<float>;
    static constexpr double fastest = 8;
    struct Voice
    {
        enum { idle, steady, smooth, drums };
        int kind = idle, track = -1, offset = 0; const SampleData* sample = nullptr; double start = 0, line = 0; juce::int64 used = -(1 << 30);
        double at = 0;                    // the frame it has come to
        int stretcher = -1; double fed = 0;
        int hit = 0; double gone = 0, old = 0; int blend = 0;
    };
    std::array<Voice, 64> voices; struct Machine { Stretch s { 1 }; int voice = -1; }; std::vector<std::unique_ptr<Machine>> machines; std::vector<float> l, r; int before = 0, after = 0, resting = 1024; // samples after which nobody is using a voice any more

    explicit TwinPool (double rate)
    {
        for (int i = 0; i < 16; ++i) { machines.push_back (std::make_unique<Machine>()); machines.back()->s.presetDefault (2, (float) rate, true); }
        before = machines[0]->s.inputLatency(); after = machines[0]->s.outputLatency(); l.resize ((size_t) (before + fastest * after) + 4096); r = l;
    }
    double lead (double speed) const { return before + speed * after; } // how far ahead of what is heard it has to be fed

    Voice* find (int t, const Clip& c, double line, double near)
    {
        for (auto& v : voices) if (v.kind != Voice::idle && v.track == t && v.sample == c.sample.get() && v.offset == c.offset && v.start == c.startLine && std::abs (v.line - line) < near) return &v;
        return nullptr;
    }
    Voice* take (int t, const Clip& c, juce::int64 now)
    {
        Voice* v = &voices[0]; for (auto& x : voices) if (x.used < v->used) v = &x;
        if (now - v->used < resting) return nullptr; drop (*v); *v = {}; v->track = t; v->sample = c.sample.get(); v->offset = c.offset; v->start = c.startLine; return v;
    }
    void drop (Voice& v) { if (v.stretcher >= 0) machines[(size_t) v.stretcher]->voice = -1; v.stretcher = -1; v.kind = Voice::idle; }
    bool machine (Voice& v, juce::int64 now)
    {
        const int me = (int) (&v - voices.data());
        for (int i = 0; i < (int) machines.size(); ++i)
        {
            auto& m = *machines[(size_t) i]; if (m.voice >= 0) { auto& o = voices[(size_t) m.voice]; if (now - o.used < resting) continue; drop (o); }
            m.voice = me; v.stretcher = i; return true;
        }
        return false;
    }
};
std::shared_ptr<TwinPool> makeTwinPool (double rate) { return std::make_shared<TwinPool> (rate); }

void Engine::readClip (int t, const Clip& c, double line, double linc, float* l, float* r, double* pos, int n)
{
    using Voice = TwinPool::Voice; auto* pool = graph->twins.get(); if (pool != nullptr) pool->resting = 2 * work.getNumSamples() + 64; const auto& tr = song->tracks[(size_t) t]; const auto& a = c.sample->audio; const int len = c.sample->length();
    const float* dl = a.getReadPointer (0); const float* dr = a.getReadPointer (a.getNumChannels() > 1 ? 1 : 0);
    const double natural = c.sample->rate / rate, from = c.frameAt (line), step = (c.frameAt (line + linc * n) - from) / n;
    const bool stay = tr.twinStay && c.speed > 0; const double speed = juce::jlimit (0.02, TwinPool::fastest, stay ? c.speed * tr.twinPart() : step / natural);
    const bool plain = std::abs (speed - 1) < 0.001 && c.pitch == 0;
    int want = tr.stretch == stTape && c.pitch == 0 ? (stay ? (int) Voice::steady : (int) Voice::idle) : plain ? (stay ? (int) Voice::steady : (int) Voice::idle) : tr.stretch == stDrums ? (int) Voice::drums : (int) Voice::smooth;
    const std::vector<int>* hits = nullptr; if (want == Voice::drums) { if (const auto h = graph->hits.find (c.sample.get()); h != graph->hits.end() && ! h->second->empty()) hits = h->second.get(); else want = Voice::smooth; }

    auto* v = pool != nullptr ? pool->find (t, c, line, linc * 0.75 + 1.0e-6) : nullptr;
    if (v != nullptr && v->kind == Voice::smooth && want == Voice::idle) want = Voice::smooth; // the tempo came back to where it was: no need for a seam
    if (v != nullptr && v->kind != want) { const double was = v->at; pool->drop (*v); if (want == Voice::idle) v = nullptr; else { v->kind = want; v->at = stay ? was : from; v->hit = -1; } }
    else if (v == nullptr && want != Voice::idle && pool != nullptr && (v = pool->take (t, c, clock)) != nullptr) { v->kind = want; v->at = from; v->hit = -1; }
    if (v != nullptr && v->kind == Voice::smooth && v->stretcher < 0)
    {
        if (! pool->machine (*v, clock)) { pool->drop (*v); v = nullptr; }
        else
        {
            auto& s = pool->machines[(size_t) v->stretcher]->s; s.setTransposeFactor (1.0f); const int ahead = std::min ((int) pool->l.size(), s.outputSeekLength ((float) speed));
            for (int i = 0; i < ahead; ++i) { pool->l[(size_t) i] = readAt (dl, len, v->at + i * natural); pool->r[(size_t) i] = readAt (dr, len, v->at + i * natural); }
            const float* in[] { pool->l.data(), pool->r.data() }; const double turn = std::pow (2.0, c.pitch / 12.0) * (tr.stretch == stTape ? speed : 1.0); s.setTransposeFactor ((float) turn, (float) (8000.0 / rate));
            s.outputSeek (in, ahead); v->fed = v->at + ahead * natural;
        }
    }
    if (v == nullptr) // straight from the recording, or there are more clips at once than can be stretched
    {
        for (int i = 0; i < n; ++i) { const double f = c.frameAt (line + linc * i); pos[i] = f - c.offset; l[i] = readAt (dl, len, f); r[i] = readAt (dr, len, f); }
        return;
    }
    v->used = clock; v->line = line + linc * n; const double pace = stay ? speed * natural : step, start = stay ? v->at : from; v->at = start + pace * n;
    for (int i = 0; i < n; ++i) pos[i] = start + pace * i - c.offset;

    if (v->kind == Voice::steady) { for (int i = 0; i < n; ++i) { l[i] = readAt (dl, len, start + pace * i); r[i] = readAt (dr, len, start + pace * i); } return; }
    if (v->kind == Voice::smooth)
    {
        auto& s = pool->machines[(size_t) v->stretcher]->s; s.setTransposeFactor ((float) (std::pow (2.0, c.pitch / 12.0) * (tr.stretch == stTape ? speed : 1.0)), (float) (8000.0 / rate));
        const double need = n * speed, off = (v->at - v->fed) / natural + pool->lead (speed) - need; // off: how far the feeding is behind; it is made up for gently
        const int k = juce::jlimit (0, (int) pool->l.size(), (int) std::floor (need + juce::jlimit (-0.25 * need, 0.25 * need + 1, off) + 0.5));
        for (int i = 0; i < k; ++i) { pool->l[(size_t) i] = readAt (dl, len, v->fed + i * natural); pool->r[(size_t) i] = readAt (dr, len, v->fed + i * natural); }
        v->fed += k * natural; const float* in[] { pool->l.data(), pool->r.data() }; float* out[] { l, r }; s.process (in, k, out, n); return;
    }
    // Drums
    const auto& h = *hits; const double own = natural * std::pow (2.0, c.pitch / 12.0); constexpr int seam = 96;
    auto place = [&] (double gone, float& level) // where in the file, so long after the hit
    {
        const double b = h[(size_t) v->hit], e = v->hit + 1 < (int) h.size() ? h[(size_t) v->hit + 1] : len, room = std::max (1.0, e - b); level = 1; if (gone < room) return b + gone;
        // The next hit is not due yet: its tail goes back and forth, dying away.
        const double part = std::min (room * 0.5, 0.08 * c.sample->rate), x = gone - room, y = std::fmod (x, part * 2); level = (float) std::exp (-x / (0.3 * c.sample->rate)); return e - (y < part ? y : part * 2 - y);
    };
    for (int i = 0; i < n; ++i)
    {
        const double f = start + pace * i; const bool first = v->hit < 0;
        if (first || f < h[(size_t) v->hit] || (v->hit + 1 < (int) h.size() && f >= h[(size_t) v->hit + 1]))
        {
            float g = 1; if (! first) { v->old = place (v->gone, g); v->blend = seam; }
            v->hit = std::max (0, (int) (std::upper_bound (h.begin(), h.end(), f) - h.begin()) - 1); v->gone = std::max (0.0, f - h[(size_t) v->hit]) / std::max (1.0e-9, pace) * own;
        }
        float g = 1; const double p = place (v->gone, g); l[i] = g * readAt (dl, len, p); r[i] = g * readAt (dr, len, p); v->gone += own;
        if (v->blend > 0) { const float w = (float) v->blend-- / seam; l[i] = l[i] * (1 - w) + w * readAt (dl, len, v->old); r[i] = r[i] * (1 - w) + w * readAt (dr, len, v->old); v->old += own; }
    }
}

// Clips are kept in lines. On a lane that stays the same they have to be counted out again whenever the tempo is another one.
static std::atomic<int> lastId { 0 }; int newClipId() { return ++lastId; }
void settleTwins (Song& s)
{
    std::vector<std::set<int>> seen (s.patterns.size()); // the numbers in use in each pattern, so that a copied track gets others
    for (int t : s.layout)
    {
        const auto& tr = s.tracks[(size_t) t]; const double lines = s.bpm * s.lpb / 60.0 * tr.twinRatio (s.bpm); // in a second
        auto perLine = [&] (const Clip& c) { return c.speed * tr.twinPart() * c.sample->rate / lines; };
        auto wrong = [&] (const Clip& c) { return c.sample && (tr.twinStay ? c.speed <= 0 || c.warp || std::abs (perLine (c) / c.samplesPerLine - 1) > 1.0e-9 : c.speed != 0); };
        for (size_t k = 0; k < s.patterns.size(); ++k)
        {
            auto& ref = s.patterns[k]; const auto& clips = ref->tracks[(size_t) t].clips; if (clips.empty()) continue; std::set<int> mine; auto taken = [&] (const Clip& c) { return c.id <= 0 || seen[k].count (c.id) > 0 || ! mine.insert (c.id).second; };
            bool twice = false; for (auto& c : clips) { twice |= taken (c); lastId = std::max (lastId.load(), c.id); }
            if (! twice && std::none_of (clips.begin(), clips.end(), wrong)) { seen[k].insert (mine.begin(), mine.end()); continue; }
            auto q = std::make_shared<Pattern> (*ref); mine.clear(); for (auto& c : q->tracks[(size_t) t].clips) { if (taken (c)) c.id = newClipId(); seen[k].insert (c.id); }
            for (auto& c : q->tracks[(size_t) t].clips)
                if (! wrong (c)) continue;
                else if (! tr.twinStay) c.speed = 0;
                else { if (c.speed <= 0) c.speed = (c.warp ? 1.0 : c.samplesPerLine * lines / c.sample->rate) / tr.twinPart(); c.warp = nullptr; c.samplesPerLine = std::max (1.0e-6, perLine (c)); if (std::abs (c.speed - 1) < 1.0e-6) c.speed = 1; }
            ref = q;
        }
    }
    stack::settle (s);
}
} // namespace tl
