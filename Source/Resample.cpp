#include "Resample.h"
#include "ProjectIO.h"
#include "ClipEdit.h"

namespace tl
{
SamplePtr renderPattern (const Song& s, int pattern, int track, double rate, const juce::String& name, float* level)
{
    if (pattern < 0 || pattern >= (int) s.patterns.size()) return {}; auto m = std::make_shared<Song> (s); m->order = { pattern, pattern }; m->master.fx.clear(); m->master.level = 0.8f; m->master.mute = false; m->bpm = s.bpm;
    if (track >= 0)
    {
        stayHome (*m);
        for (int t = 0; t < kTracks; ++t) { m->tracks[(size_t) t].solo = false; if (t != track) m->tracks[(size_t) t].mute = true; } for (auto& g : m->groups) { g.solo = false; g.mute = false; }
        auto& tr = m->tracks[(size_t) track]; tr.mute = false; tr.group = -1; const auto& own = s.patterns[(size_t) pattern]->tracks[(size_t) track].curves; for (int k : { (int) pVolume, (int) pPan }) if (own[k].empty()) tr.params[(size_t) k] = paramDefault (k); // it goes through a fader again
        for (auto& i : m->instruments) if (i && i->rack) { auto n = std::make_shared<Instrument> (*i); auto k = std::make_shared<Rack> (*i->rack); for (auto& x : k->pads) x.out = -1; n->rack = k; i = n; } // all that its notes play, wherever the pads go
    }
    const auto frames = (juce::int64) std::llround (s.patterns[(size_t) pattern]->lines * samplesPerLine (s, rate)); if (frames < 64 || frames > (juce::int64) (rate * 600)) return {};
    const auto two = renderOffline (m, rate, true, 0, frames * 2); auto d = std::make_shared<SampleData>(); d->rate = rate; d->name = name; d->audio.setSize (2, (int) frames); for (int c = 0; c < 2; ++c) d->audio.copyFrom (c, 0, two, std::min (c, two.getNumChannels() - 1), (int) frames, (int) frames);
    const float most = d->audio.getMagnitude (0, (int) frames); if (level != nullptr) *level = 1; if (most > 0.98f && level != nullptr) { *level = most / 0.98f; d->audio.applyGain (1 / *level); } bool one = true; const float *l = d->audio.getReadPointer (0), *r = d->audio.getReadPointer (1); for (int i = 0; i < (int) frames && one; ++i) one = std::abs (l[i] - r[i]) < 1.0e-6f; if (one) d->audio.setSize (1, (int) frames, true); d->buildPeaks(); return d;
}
Clip patternClip (const Song& s, SamplePtr d, int track, float level) { Clip c; c.gain = level; c.sample = d; c.length = d->length(); c.samplesPerLine = samplesPerLine (s, d->rate) / s.tracks[(size_t) track].twinRatio (s.bpm); c.id = newClipId(); return c; }
InstPtr patternInstrument (SamplePtr d, float level) { auto i = std::make_shared<Instrument> (*makeInstrument (d)); i->root = 60; i->gain = std::min (2.0f, level); i->oneShot = false; i->loop = loopOff; i->release = 0.02f; return i; }

bool padCanHold (const Instrument& i) { return (i.sample != nullptr && ! i.synth && ! i.zones && ! i.rack) || i.lib != nullptr || i.plugin != nullptr; }
Pad padFrom (const Instrument& i, int slot)
{
    Pad p; p.name = i.name; p.level = juce::jlimit (0.0f, 1.0f, i.gain * 0.8f); if (i.plugin) { p.plays = padSynth; p.via = slot; p.mode = padGate; return p; } if (i.lib) { p.plays = padSynth; p.lib = i.lib; p.mode = padGate; return p; }
    p.sample = i.sample; p.start = i.start; p.end = i.end; p.reverse = i.reverse; p.pitch = i.fine / 100; p.attack = i.attack; p.release = i.release; if (i.loop != loopOff && i.slices.empty()) { p.loop = true; p.start = i.loopStart; p.end = i.loopEnd; } p.mode = i.oneShot && ! p.loop ? padOneShot : padGate; return p;
}
InstPtr instrumentFrom (const Pad& p)
{
    if (p.sampleOn()) { auto i = std::make_shared<Instrument> (*makeInstrument (p.sample)); if (p.name.isNotEmpty()) i->name = p.name; const int semis = juce::roundToInt (p.pitch); i->root = juce::jlimit (0, 127, 60 - semis); i->fine = (p.pitch - (float) semis) * 100; i->gain = p.level / 0.8f; i->start = p.start; i->end = p.end; i->reverse = p.reverse; i->attack = p.attack; i->release = std::max (0.005f, p.release); i->oneShot = p.mode == padOneShot; if (p.loop) { i->loop = loopForward; i->loopStart = p.start; i->loopEnd = p.end; } return i; }
    if (p.lib && ! p.useCode && p.via < 0) { auto i = std::make_shared<Instrument>(); i->name = p.name.isNotEmpty() ? p.name : p.lib->name; i->lib = p.lib; i->oneShot = false; return i; } return {};
}
}
