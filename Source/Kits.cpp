#include "Kits.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <BinaryData.h>

namespace tl
{
juce::String padName (int pad) { return juce::String::charToString ((juce::juce_wchar) ('A' + pad / 16)) + juce::String (pad % 16 + 1); }

// Salamander Grand Piano by Alexander Holm, CC BY 3.0: see LICENSES.txt.
static std::shared_ptr<const std::vector<Zone>> pianoZones()
{
    static const auto zones = []
    {
        auto z = std::make_shared<std::vector<Zone>>(); juce::OggVorbisAudioFormat ogg;
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            const juce::String file (BinaryData::originalFilenames[i]); if (! file.startsWith ("piano")) continue;
            int size = 0; const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); if (data == nullptr) continue;
            std::unique_ptr<juce::AudioFormatReader> r (ogg.createReaderFor (new juce::MemoryInputStream (data, (size_t) size, false), true)); if (! r || r->lengthInSamples < 2) continue;
            auto s = std::make_shared<SampleData>(); s->rate = r->sampleRate; s->name = file.upToFirstOccurrenceOf (".", false, false); s->audio.setSize (std::min (2, (int) r->numChannels), (int) r->lengthInSamples); r->read (&s->audio, 0, (int) r->lengthInSamples, 0, true, true); s->buildPeaks();
            Zone k; k.root = file.substring (5, 8).getIntValue(); k.sample = s; z->push_back (k);
        }
        std::sort (z->begin(), z->end(), [] (auto& a, auto& b) { return a.root < b.root; });
        for (size_t i = 0; i < z->size(); ++i) { (*z)[i].lo = i == 0 ? 0 : (*z)[i - 1].hi + 1; (*z)[i].hi = i + 1 < z->size() ? ((*z)[i].root + (*z)[i + 1].root) / 2 : 127; }
        return std::shared_ptr<const std::vector<Zone>> (z);
    }();
    return zones;
}
InstPtr makePiano()
{
    auto i = std::make_shared<Instrument>(); i->name = "Piano"; i->piano = true; i->zones = pianoZones(); i->oneShot = false; i->release = 0.25f; i->gain = 0.8f; return i;
}

// ---------------------------------------------------------------- starter kit
static const char* const drumNames[16] = { "Kick", "Snare", "Clap", "Rim", "Closed hat", "Pedal hat", "Open hat", "Shaker", "Low tom", "Mid tom", "High tom", "Cowbell", "Crash", "Ride", "Sub kick", "Zap" };
SamplePtr drumSound (int pad)
{
    static std::array<SamplePtr, 16> made; auto& have = made[(size_t) juce::jlimit (0, 15, pad)]; if (have) return have;
    constexpr double sr = 48000, tau = juce::MathConstants<double>::twoPi; static const double secs[16] = { 0.45, 0.35, 0.35, 0.08, 0.09, 0.14, 0.6, 0.12, 0.6, 0.5, 0.42, 0.4, 2.2, 1.6, 1.0, 0.3 };
    const int n = (int) (secs[pad] * sr); auto s = std::make_shared<SampleData>(); s->rate = sr; s->name = drumNames[pad]; s->audio.setSize (1, n); auto* d = s->audio.getWritePointer (0); juce::Random rnd (1000 + pad);
    double ph = 0, h1 = 0, h2 = 0, last = 0, last2 = 0; std::array<double, 6> metal {}; static const double ratios[6] { 2.0, 3.0, 4.16, 5.43, 6.79, 8.21 };
    auto fall = [] (double t, double time) { return std::exp (-t / time); };
    auto high = [&] (double x, double k) { h1 += k * (x - h1); const double a = x - h1; h2 += k * (a - h2); return a - h2; };
    auto tone = [&] (double hz) { ph += hz / sr; return std::sin (tau * ph); };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr, w = rnd.nextDouble() * 2 - 1; double x = 0, m = 0; for (size_t k = 0; k < 6; ++k) { metal[k] += 205.3 * ratios[k] / sr; m += std::fmod (metal[k], 1.0) < 0.5 ? 1.0 / 6 : -1.0 / 6; }
        switch (pad)
        {
            case 0: x = std::tanh (1.6 * tone (48 + 190 * fall (t, 0.022)) * fall (t, 0.14)) + 0.25 * w * fall (t, 0.003); break;
            case 1: x = 0.55 * tone (185 + 90 * fall (t, 0.01)) * fall (t, 0.07) + 0.7 * high (w, 0.12) * fall (t, 0.085); break;
            case 2: { double e = 0; for (double at : { 0.0, 0.011, 0.023 }) if (t >= at) e = std::max (e, fall (t - at, at > 0.02 ? 0.09 : 0.006)); const double b = high (w, 0.1); last += 0.35 * (b - last); x = 1.7 * last * e; break; }
            case 3: x = 0.6 * tone (1720) * fall (t, 0.012) + 0.4 * std::sin (tau * 620 * t) * fall (t, 0.008) + 0.2 * w * fall (t, 0.002); break;
            case 4: x = high (0.7 * m + 0.5 * w, 0.62) * fall (t, 0.022) * 1.8; break;
            case 5: x = high (0.7 * m + 0.5 * w, 0.55) * fall (t, 0.035) * 1.4; break;
            case 6: x = high (0.7 * m + 0.5 * w, 0.58) * fall (t, 0.19) * 1.6; break;
            case 7: x = high (w, 0.5) * std::min (1.0, t / 0.02) * fall (t, 0.035) * 1.2; break;
            case 8: case 9: case 10: { const double hz = pad == 8 ? 82 : pad == 9 ? 124 : 178; x = std::tanh (1.3 * tone (hz * (1 + 0.7 * fall (t, 0.03))) * fall (t, 0.17)) + 0.12 * w * fall (t, 0.008); break; }
            case 11: { const double a = std::fmod (t * 562, 1.0) < 0.5 ? 1 : -1, b = std::fmod (t * 845, 1.0) < 0.5 ? 1 : -1; const double y = 0.35 * (a + b); last += 0.3 * (y - last); last2 += 0.04 * (last - last2); x = (last - last2) * (0.6 * fall (t, 0.015) + 0.5 * fall (t, 0.11)); break; }
            case 12: x = high (0.35 * m + 0.8 * w, 0.4) * (0.4 * fall (t, 0.05) + 0.8 * fall (t, 0.55)); break;
            case 13: x = high (0.9 * m + 0.12 * w, 0.45) * (0.7 * fall (t, 0.02) + 0.5 * fall (t, 0.5)) + 0.12 * std::sin (tau * 2930 * t) * fall (t, 0.25); break;
            case 14: x = tone (41 + 60 * fall (t, 0.03)) * fall (t, 0.4); break;
            default: x = tone (90 + 3600 * fall (t, 0.03)) * fall (t, 0.08); break;
        }
        d[i] = (float) (x * std::min (1.0, (n - i) / (0.01 * sr)));
    }
    const float peak = s->audio.getMagnitude (0, n); if (peak > 0) s->audio.applyGain ((pad >= 3 && pad != 8 && pad != 9 && pad != 10 && pad != 14 ? 0.6f : 0.9f) / peak); s->buildPeaks(); have = s; return s;
}
InstPtr makeRack (bool withKit)
{
    auto k = std::make_shared<Rack>(); if (withKit) for (int i = 0; i < 16; ++i) { auto& p = k->pads[(size_t) i]; p.name = drumNames[i]; p.sample = drumSound (i); if (i >= 4 && i <= 6) p.choke = 1; }
    auto i = std::make_shared<Instrument>(); i->name = "Drum rack"; i->rack = k; return i;
}
} // namespace tl
