#include "Eyes.h"
#include <juce_dsp/juce_dsp.h>
using juce::String; using juce::Colour; using juce::PopupMenu; using tl::Engine; using tl::noteName;

// What the open eye shows. Layers of the sound one over another, drawn on a thread of their own.
namespace eyes
{
const char* const kindNames[kKinds] = { "Waveform", "Spectrogram", "Spectrum", "Stereo picture" };
struct ColourMap { const char* name; std::vector<std::pair<float, juce::uint32>> at; };
static const std::vector<ColourMap>& maps()
{
    static const std::vector<ColourMap> m { { "Twinlane", { { 0, 0xff000000 }, { 0.3f, 0xff12307e }, { 0.55f, 0xff1f9a4a }, { 0.78f, 0xffe8434c }, { 1, 0xffffe9d8 } } }, { "Sunset", { { 0, 0xff000000 }, { 0.3f, 0xff4a1260 }, { 0.55f, 0xffc0304a }, { 0.8f, 0xffff9a2e }, { 1, 0xfffff6c8 } } }, { "Green", { { 0, 0xff000000 }, { 0.5f, 0xff0c7a2c }, { 1, 0xffc8ffd0 } } }, { "Ice", { { 0, 0xff000000 }, { 0.4f, 0xff103a80 }, { 0.75f, 0xff40b8e8 }, { 1, 0xffffffff } } }, { "Cherry", { { 0, 0xff000000 }, { 0.5f, 0xffa01048 }, { 0.8f, 0xffff6a90 }, { 1, 0xffffffff } } },
        { "Magma", { { 0, 0xff000004 }, { 0.25f, 0xff51127c }, { 0.5f, 0xffb73779 }, { 0.75f, 0xfffc8961 }, { 1, 0xfffcfdbf } } }, { "Cividis", { { 0, 0xff00224e }, { 0.25f, 0xff35456c }, { 0.5f, 0xff7c7b78 }, { 0.75f, 0xffbcae6c }, { 1, 0xfffee838 } } }, { "Blue", { { 0, 0xff000000 }, { 0.6f, 0xff2050ff }, { 1, 0xffd0e0ff } } }, { "White", { { 0, 0xff000000 }, { 1, 0xffffffff } } }, { "Rainbow", { { 0, 0xff000000 }, { 0.15f, 0xff6010c0 }, { 0.35f, 0xff1060ff }, { 0.5f, 0xff10c060 }, { 0.7f, 0xffffe020 }, { 0.88f, 0xffff4020 }, { 1, 0xffffffff } } }, { "Wasp", { { 0, 0xff000000 }, { 0.5f, 0xff705800 }, { 0.8f, 0xffffd800 }, { 1, 0xfffffff0 } } }, { "Black on white", { { 0, 0xffffffff }, { 1, 0xff000000 } } } }; return m;
}
int colourCount() { return (int) maps().size(); } const char* colourName (int k) { return maps()[(size_t) juce::jlimit (0, colourCount() - 1, k)].name; }
Colour colourAt (int k, float v, float turn)
{
    const auto& a = maps()[(size_t) juce::jlimit (0, colourCount() - 1, k)].at; v = juce::jlimit (0.0f, 1.0f, v); size_t i = 1; while (i + 1 < a.size() && a[i].first < v) ++i; const float t = juce::jlimit (0.0f, 1.0f, (v - a[i - 1].first) / (a[i].first - a[i - 1].first)); const auto c = Colour (a[i - 1].second).interpolatedWith (Colour (a[i].second), t); return std::abs (turn) < 0.002f ? c : c.withRotatedHue (turn);
}
const juce::StringArray& presetNames() { static const juce::StringArray n { "Spectrogram", "Melodic range", "Peak frequencies", "Spectrum", "Waveform", "Stereo picture", "Pictures in the sound" }; return n; }
Layer preset (int k)
{
    Layer l; l.name = presetNames()[k]; switch (k)
    {
        case 1: l.window = 13; l.lo = 40; l.hi = 1500; l.scale = scaleLinear; l.gain = 14; l.colour = 1; l.ruler = rulerPiano; break;
        case 2: l.window = 12; l.lo = 40; l.hi = 2000; l.bins = exactPeaks; l.norm = normHybrid; l.colour = 1; l.ruler = rulerPiano; break;
        case 3: l.kind = spectrum; l.window = 12; l.hi = 20000; l.lo = 25; l.names = true; l.ruler = rulerHz; l.plot = plotBlocks; break;
        case 4: l.kind = wave; l.seconds = 4; l.scale = scaleLinear; l.colour = 3; l.sides = sidesButterfly; break;
        case 5: l.kind = stereo; l.scale = scaleLinear; l.colour = 4; break;
        case 6: l.window = 11; l.map = mapLinear; l.lo = 380; l.hi = 7100; l.seconds = 20; l.colour = 1; break;
        default: l.ruler = rulerHz; break;
    } return l;
}
static juce::CriticalSection& layerLock() { static juce::CriticalSection c; return c; } static std::vector<Layer>& kept() { static std::vector<Layer> v; return v; } static bool& read() { static bool b = false; return b; }
static void clean (Layer& l) { auto in = [] (int& v, int n) { v = juce::jlimit (0, n - 1, v); }; in (l.kind, kKinds); in (l.colour, colourCount()); l.window = juce::jlimit (8, 15, l.window); in (l.scale, kScales); in (l.bins, kBins); in (l.norm, kNorms); in (l.map, kMaps); in (l.source, kSources); in (l.plot, kPlots); in (l.ruler, kRulers); in (l.sides, kSides); in (l.pane, kPanes + 1); auto to = [] (float& v, float a, float b, float d) { v = std::isfinite (v) ? juce::jlimit (a, b, v) : d; }; to (l.opacity, 0, 1, 1); to (l.turn, 0, 1, 0); to (l.seconds, 0.5f, 60, 8); to (l.gain, -50, 50, 0); to (l.floor, -120, -20, -80); to (l.lo, 10, 10000, 40); to (l.hi, 100, 22000, 16000); if (l.hi < l.lo * 1.5f) l.hi = l.lo * 1.5f; }
#define EYE_INTS(X) X (kind) X (colour) X (window) X (scale) X (bins) X (norm) X (map) X (source) X (plot) X (ruler) X (sides) X (pane)
#define EYE_FLOATS(X) X (opacity) X (turn) X (seconds) X (gain) X (floor) X (lo) X (hi)
std::vector<Layer> layers()
{
    const juce::ScopedLock sl (layerLock()); if (! read())
    {
        read() = true; if (const auto x = juce::parseXML (settings().getValue ("eyeLayers"))) { for (auto* e : x->getChildIterator()) { Layer l; l.name = e->getStringAttribute ("name").substring (0, 60); l.on = e->getBoolAttribute ("on", true); l.names = e->getBoolAttribute ("names"); l.solid = e->getBoolAttribute ("solid");
           #define X(n) l.n = e->getIntAttribute (#n, l.n);
            EYE_INTS (X)
           #undef X
           #define X(n) l.n = (float) e->getDoubleAttribute (#n, l.n);
            EYE_FLOATS (X)
           #undef X
            clean (l); if (kept().size() < (size_t) kMostLayers) kept().push_back (l); } } else { kept() = { preset (0), preset (3) }; kept()[0].pane = 1; kept()[1].pane = 2; }
    } return kept();
}
void setLayers (std::vector<Layer> v)
{
    juce::XmlElement x ("EYE"); for (auto& l : v) { clean (l); auto* e = x.createNewChildElement ("LAYER"); e->setAttribute ("name", l.name); e->setAttribute ("on", l.on); e->setAttribute ("names", l.names); e->setAttribute ("solid", l.solid);
       #define X(n) e->setAttribute (#n, l.n);
        EYE_INTS (X)
       #undef X
       #define X(n) e->setAttribute (#n, (double) l.n);
        EYE_FLOATS (X)
       #undef X
    }
    { const juce::ScopedLock sl (layerLock()); read() = true; kept() = std::move (v); } settings().setValue ("eyeLayers", x.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()));
}

// ---------------------------------------------------------------- numbers
static double mel (double hz) { return 2595 * std::log10 (1 + hz / 700); } static double unmel (double m) { return 700 * (std::pow (10, m / 2595) - 1); }
double placeOf (const Layer& l, double f) { if (l.map == mapLog) return std::log (std::max (1.0, f) / l.lo) / std::log ((double) l.hi / l.lo); if (l.map == mapMel) return (mel (f) - mel (l.lo)) / (mel (l.hi) - mel (l.lo)); return (f - l.lo) / (l.hi - l.lo); }
double hzAt (const Layer& l, double x) { if (l.map == mapLog) return l.lo * std::pow ((double) l.hi / l.lo, x); if (l.map == mapMel) return unmel (mel (l.lo) + x * (mel (l.hi) - mel (l.lo))); return l.lo + x * (l.hi - l.lo); }
float strength (const Layer& l, float m)
{
    const float d = juce::Decibels::gainToDecibels (m, -200.0f) + l.gain; if (d <= l.floor) return 0; if (l.scale == scaleDb || l.scale == scaleDbSq) { const float v = juce::jlimit (0.0f, 1.0f, (d - l.floor) / -l.floor); return l.scale == scaleDb ? v : v * v; }
    const float g = juce::jlimit (0.0f, 1.0f, juce::Decibels::decibelsToGain (d)); return l.scale == scaleMeter ? std::pow (g, 0.35f) : g;
}
void Picture::column (const Layer& l, const std::vector<float>& mags, double rate, int fft, std::vector<float>& out)
{
    const int h = (int) out.size(), n = (int) mags.size(); std::fill (out.begin(), out.end(), 0.0f); if (h < 2 || n < 4) return; const double bin = rate / fft; const int a = juce::jlimit (1, n - 2, (int) (l.lo / bin)), b = juce::jlimit (a, n - 2, (int) std::ceil (l.hi / bin)); float most = 0; for (int i = a; i <= b; ++i) most = std::max (most, mags[(size_t) i]); float by = 1, times = 1; if (l.norm != normNone) { if (most < 1.0e-6f) return; by = 1 / most; if (l.norm == normHybrid) times = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (most, -200.0f) - l.floor) / -l.floor); }
    auto value = [&] (float m) { return times * strength (l, m * by); };
    if (l.bins == allBins)
    {
        for (int y = 0; y < h; ++y) { const double f0 = hzAt (l, 1 - (double) (y + 1) / h) / bin, f1 = hzAt (l, 1 - (double) y / h) / bin; if (f1 >= n - 1) continue; float m = 0; if (f1 - f0 <= 1) { const double k = (f0 + f1) / 2; const auto i = (size_t) k; m = mags[i] + (float) (k - (double) i) * (mags[i + 1] - mags[i]); } else for (int i = std::max (0, (int) std::ceil (f0)); i <= (int) f1; ++i) m = std::max (m, mags[(size_t) i]); out[(size_t) y] = value (m); } return;
    }
    for (int i = a; i <= b; ++i)
    {
        const float m = mags[(size_t) i], p = mags[(size_t) i - 1], q = mags[(size_t) i + 1]; if (m < p || m <= q) continue; const float v = value (m); if (v <= 0) continue; int y0, y1; if (l.bins == peakBins) { y0 = (int) ((1 - placeOf (l, (i + 0.5) * bin)) * h); y1 = std::max (y0, (int) ((1 - placeOf (l, (i - 0.5) * bin)) * h)); }
        else { const float x = std::log (p + 1.0e-12f), y = std::log (m + 1.0e-12f), z = std::log (q + 1.0e-12f), c = x - 2 * y + z; const double at = i + (std::abs (c) > 1.0e-9f ? 0.5 * (x - z) / c : 0.0); y0 = (int) ((1 - placeOf (l, at * bin)) * h); y1 = y0 + std::max (0, h / 540); } // between the bins, where the tone really is
        for (int y = std::max (0, y0); y <= std::min (h - 1, y1); ++y) out[(size_t) y] = std::max (out[(size_t) y], v);
    }
}

// ---------------------------------------------------------------- drawing
struct Picture::Run // what one layer remembers
{
    Layer l; juce::Image strip; int at = 0, w = 0, h = 0; juce::int64 last = -1; double left = 0; std::unique_ptr<juce::dsp::FFT> fft; std::vector<float> hann, work, mags, col, slow; double rate = 0; std::array<juce::PixelARGB, 256> lut;
    void set (const Layer& n, int nw, int nh, double r, juce::int64 now)
    {
        auto a = l, b = n; a.name = b.name; a.on = b.on; a.opacity = b.opacity; a.names = b.names; a.ruler = b.ruler; const bool same = a == b && nw == w && nh == h && r == rate; l = n; if (same) return; w = nw; h = nh; rate = r; const int size = 1 << l.window; if (! fft || fft->getSize() != size) { fft = std::make_unique<juce::dsp::FFT> (l.window); hann.resize ((size_t) size); double sum = 0; for (int i = 0; i < size; ++i) sum += hann[(size_t) i] = 0.5f - 0.5f * (float) std::cos (juce::MathConstants<double>::twoPi * i / size); for (auto& x : hann) x *= (float) (2 / sum); }
        for (int i = 0; i < 256; ++i) { const float v = (float) i / 255; const float alpha = l.solid ? 1.0f : std::min (1.0f, v * 2.4f); lut[(size_t) i] = colourAt (l.colour, v, l.turn).withAlpha (alpha).getPixelARGB(); } if (l.kind == wave || l.kind == spectrogram) strip = juce::Image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); else strip = {}; at = 0; last = now; left = 0; slow.clear(); if (strip.isValid() && l.solid) strip.clear (strip.getBounds(), colourAt (l.colour, 0, l.turn));
    }
    static float sample (Engine& e, juce::int64 k, int source) { const auto i = (size_t) (k & (Engine::kTap - 1)); const float a = e.tap[0][i].load (std::memory_order_relaxed), b = e.tap[1][i].load (std::memory_order_relaxed); return source == srcLeft ? a : source == srcRight ? b : source == srcSide ? 0.5f * (a - b) : 0.5f * (a + b); }
    void analyse (Engine& e, juce::int64 end) { const int size = fft->getSize(); work.assign ((size_t) size * 2, 0); for (int i = 0; i < size; ++i) work[(size_t) i] = sample (e, end - size + i, l.source) * hann[(size_t) i]; fft->performFrequencyOnlyForwardTransform (work.data(), true); mags.assign (work.begin(), work.begin() + size / 2); }
    void advance (Engine& e, juce::int64 now)
    {
        if (l.kind != wave && l.kind != spectrogram) return; const double hop = std::max (1.0, l.seconds * rate / w); if (now - last > Engine::kTap / 2) { last = now - Engine::kTap / 4; } juce::Image::BitmapData d (strip, juce::Image::BitmapData::readWrite); int most = 200;
        while (last + left + hop <= now && --most > 0)
        {
            const auto from = last + (juce::int64) left; left += hop; const auto to = last + (juce::int64) left; auto put = [&] (int y, juce::PixelARGB c) { *(juce::PixelARGB*) d.getPixelPointer (at, y) = c; };
            if (l.kind == spectrogram) { analyse (e, to); col.resize ((size_t) h); column (l, mags, rate, fft->getSize(), col); for (int y = 0; y < h; ++y) put (y, lut[(size_t) juce::jlimit (0, 255, (int) (col[(size_t) y] * 255 + 0.5f))]); }
            else
            {
                const auto none = l.solid ? lut[0] : juce::PixelARGB (0, 0, 0, 0); for (int y = 0; y < h; ++y) put (y, none); const int parts = l.sides == sidesApart ? 2 : 1; auto reach = [&] (float v) { return v < 0 ? -strength (l, -v) : strength (l, v); };
                auto line = [&] (int part, float lo, float hi, float loud) { const float high = (float) h / parts, mid = high * ((float) part + 0.5f); const int y0 = (int) (mid - reach (hi) * high * 0.48f), y1 = (int) (mid - reach (lo) * high * 0.48f); const auto c = lut[(size_t) juce::jlimit (0, 255, (int) (255 * (0.45f + 0.55f * loud)))]; for (int y = std::max (0, y0); y <= std::min (h - 1, std::max (y0, y1)); ++y) put (y, c); };
                float lo[2] { 9, 9 }, hi[2] { -9, -9 }; for (auto k = from; k < std::max (from + 1, to); ++k) for (int c = 0; c < 2; ++c) { const float v = sample (e, k, l.sides == sidesMixed ? l.source : c == 0 ? srcLeft : srcRight); lo[c] = std::min (lo[c], v); hi[c] = std::max (hi[c], v); } auto loud = [&] (int c) { return strength (l, std::max (std::abs (lo[c]), std::abs (hi[c]))); };
                if (l.sides == sidesMixed) line (0, lo[0], hi[0], loud (0)); else if (l.sides == sidesApart) { line (0, lo[0], hi[0], loud (0)); line (1, lo[1], hi[1], loud (1)); } else line (0, -std::max (std::abs (lo[1]), std::abs (hi[1])), std::max (std::abs (lo[0]), std::abs (hi[0])), std::max (loud (0), loud (1))); // butterfly: left goes up, right goes down
            }
            at = (at + 1) % w;
        } last += (juce::int64) left; left -= std::floor (left); if (most <= 0) last = now;
    }
    void draw (juce::Graphics& g, juce::Rectangle<int> r, Engine& e, juce::int64 now)
    {
        const float o = l.opacity; if (o <= 0) return; const float text = std::max (11.0f, (float) h / 46); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (r); g.setOrigin (r.getPosition());
        if (l.kind == wave || l.kind == spectrogram) { g.setOpacity (o); g.drawImage (strip, 0, 0, w - at, h, at, 0, w - at, h); if (at > 0) g.drawImage (strip, w - at, 0, at, h, 0, 0, at, h); }
        else if (l.kind == spectrum) drawSpectrum (g, e, now, o, text); else drawStereo (g, e, now, o);
        if (l.kind == spectrogram || l.kind == spectrum) rulers (g, o, text);
    }
    void drawSpectrum (juce::Graphics& g, Engine& e, juce::int64 now, float o, float text)
    {
        analyse (e, now); if (slow.size() != mags.size()) slow = mags; else for (size_t i = 0; i < mags.size(); ++i) slow[i] = mags[i] > slow[i] ? mags[i] : slow[i] + (mags[i] - slow[i]) * 0.3f; Layer flat = l; flat.bins = allBins; col.resize ((size_t) w); column (flat, slow, rate, fft->getSize(), col); /* it lists from the highest */ if (l.solid) { g.setColour (colourAt (l.colour, 0, l.turn).withAlpha (o)); g.fillRect (0, 0, w, h); } auto at2 = [&] (int x) { return col[(size_t) (w - 1 - x)]; }; auto yOf = [&] (float v) { return (float) h * (1 - 0.96f * v); };
        if (l.plot == plotColours) { for (int x = 0; x < w; ++x) { const float v = at2 (x); if (v > 0) { g.setColour (colourAt (l.colour, v, l.turn).withAlpha (o * std::min (1.0f, 0.25f + v))); g.fillRect ((float) x, yOf (v), 1.0f, (float) h); } } }
        else if (l.plot == plotBlocks) { const int step = std::max (4, w / 96); for (int x = 0; x < w; x += step) { float v = 0; for (int k = x; k < std::min (w, x + step); ++k) v = std::max (v, at2 (k)); if (v > 0) { g.setColour (colourAt (l.colour, 0.35f + 0.65f * v, l.turn).withAlpha (o * 0.85f)); g.fillRect ((float) x, yOf (v), (float) step - 1.5f, (float) h); } } }
        else { juce::Path p; for (int x = 0; x < w; ++x) { const float y = yOf (at2 (x)); if (x == 0) p.startNewSubPath (0, y); else { if (l.plot == plotSteps) p.lineTo ((float) x, p.getCurrentPosition().y); p.lineTo ((float) x, y); } } g.setColour (colourAt (l.colour, 0.8f, l.turn).withAlpha (o)); g.strokePath (p, juce::PathStrokeType (std::max (1.2f, (float) h / 480))); }
        if (! l.names) return; std::vector<std::pair<float, double>> peaks; const double bin = rate / fft->getSize(); for (size_t i = 2; i + 2 < slow.size(); ++i) if (slow[i] > slow[i - 1] && slow[i] >= slow[i + 1] && slow[i] > slow[i - 2] && slow[i] > slow[i + 2]) { const float x = std::log (slow[i - 1] + 1.0e-12f), y = std::log (slow[i] + 1.0e-12f), z = std::log (slow[i + 1] + 1.0e-12f), c = x - 2 * y + z; const double f = ((double) i + (std::abs (c) > 1.0e-9f ? 0.5 * (x - z) / c : 0.0)) * bin; if (f >= l.lo && f <= l.hi && strength (l, slow[i]) > 0.3f) peaks.push_back ({ slow[i], f }); } std::sort (peaks.rbegin(), peaks.rend());
        std::vector<float> used; g.setFont (sans (text, true)); for (auto& [m, f] : peaks) { const float x = (float) (placeOf (l, f) * w); if (std::any_of (used.begin(), used.end(), [&] (float u) { return std::abs (u - x) < text * 5; })) continue; used.push_back (x); const double note = 69 + 12 * std::log2 (f / 440); const int k = juce::roundToInt (note), ct = juce::roundToInt ((note - k) * 100); const float y = juce::jlimit (text * 1.4f, (float) h, yOf (strength (l, m))); g.setColour (juce::Colours::white.withAlpha (o)); g.drawText (noteName (juce::jlimit (0, 127, k)) + (ct == 0 ? String() : (ct > 0 ? " +" : " ") + String (ct)), juce::Rectangle<float> (x - text * 3, y - text * 1.4f, text * 6, text * 1.3f), juce::Justification::centred, false); if (used.size() >= 8) break; }
    }
    void drawStereo (juce::Graphics& g, Engine& e, juce::int64 now, float o)
    {
        const int n = 2400; const float r = 0.48f * (float) std::min (w, h), cx = (float) w / 2, cy = (float) h / 2; g.setColour (juce::Colours::white.withAlpha (0.12f * o)); g.drawLine (cx, cy - r, cx, cy + r); g.drawLine (cx - r, cy, cx + r, cy); const float dot = std::max (1.5f, (float) h / 400); const float by = juce::Decibels::decibelsToGain (l.gain);
        for (int i = 0; i < n; ++i) { const float a = sample (e, now - n + i, srcLeft) * by, b = sample (e, now - n + i, srcRight) * by, m = (a + b) * 0.7071f, s = (b - a) * 0.7071f, q = std::sqrt (m * m + s * s); if (q < 1.0e-5f) continue; const float to = strength (l, juce::jmin (1.0f, q) / by) / q; const float age = (float) i / n; g.setColour (colourAt (l.colour, 0.4f + 0.6f * age, l.turn).withAlpha (o * (0.15f + 0.75f * age))); g.fillRect (cx + s * to * r, cy - m * to * r, dot, dot); }
    }
    void rulers (juce::Graphics& g, float o, float text)
    {
        if (l.ruler == rulerNone) return; const bool across = l.kind == spectrum; auto place = [&] (double f) { const double x = placeOf (l, f); return across ? (float) (x * w) : (float) ((1 - x) * h); };
        if (l.ruler == rulerHz) { g.setFont (sans (text)); float before = -1000; for (double f : { 20, 30, 50, 100, 200, 300, 500, 1000, 2000, 3000, 5000, 10000, 15000, 20000 }) { if (f < l.lo || f > l.hi) continue; const float q = place (f); g.setColour (juce::Colours::white.withAlpha (0.12f * o)); if (across) g.fillRect (q, 0.0f, 1.0f, (float) h); else g.fillRect (0.0f, q, (float) w, 1.0f); if (std::abs (q - before) < text * (across ? 3.2f : 1.3f)) continue; before = q; g.setColour (juce::Colours::white.withAlpha (0.7f * o)); const auto t = f >= 1000 ? String (f / 1000) + " kHz" : String (f) + " Hz"; if (across) g.drawText (t, juce::Rectangle<float> (q + 3, 2, text * 5, text * 1.2f), juce::Justification::centredLeft, false); else g.drawText (t, juce::Rectangle<float> (4, q - text * 1.2f, text * 5, text * 1.2f), juce::Justification::centredLeft, false); } return; }
        const float deep = text * 2.4f; for (int k = 0; k < 128; ++k) { const double f = 440 * std::pow (2.0, (k - 69) / 12.0); if (f < l.lo || f > l.hi) continue; const float a = place (f * 0.9715), b = place (f * 1.0293); const bool black = juce::MidiMessage::isMidiNoteBlack (k); const auto r = across ? juce::Rectangle<float> (std::min (a, b), (float) h - deep, std::abs (b - a), black ? deep * 0.62f : deep) : juce::Rectangle<float> (0, std::min (a, b), black ? deep * 0.62f : deep, std::abs (b - a)); g.setColour ((black ? juce::Colours::black : juce::Colours::white).withAlpha (0.75f * o)); g.fillRect (r.reduced (across ? 0.4f : 0.0f, across ? 0.0f : 0.4f)); if (k % 12 == 0) { g.setFont (sans (text * 0.9f, true)); g.setColour (juce::Colours::white.withAlpha (0.8f * o)); if (across) g.drawText (noteName (k), juce::Rectangle<float> (r.getCentreX() - text * 2, (float) h - deep - text * 1.2f, text * 4, text * 1.1f), juce::Justification::centred, false); else g.drawText (noteName (k), juce::Rectangle<float> (deep + 3, r.getCentreY() - text * 0.6f, text * 4, text * 1.2f), juce::Justification::centredLeft, false); } }
    }
};
Picture::Picture (Processor& q) : juce::Thread ("open eye"), p (q) { startThread (Priority::low); }
Picture::~Picture() { stopThread (4000); }
juce::Image Picture::get() { const juce::ScopedLock l (lock); return image; }
std::shared_ptr<Picture> Picture::shared (Processor& p) { static std::weak_ptr<Picture> w; static Processor* of = nullptr; auto s = w.lock(); if (! s || of != &p) { s = std::make_shared<Picture> (p); w = s; of = &p; } return s; }
void Picture::run()
{
    while (! threadShouldExit())
    {
        const double t0 = juce::Time::getMillisecondCounterHiRes(); const auto now = p.engine.tapped.load (std::memory_order_acquire); const int w = wantW, h = wantH; const auto all = layers(); const double rate = std::max (8000.0, p.rate()); juce::Image i (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); while (runs.size() < all.size()) runs.push_back (std::make_unique<Run>()); runs.resize (all.size()); int panes = 0; for (auto& l : all) if (l.on) panes = std::max (panes, l.pane);
        { juce::Graphics g (i); for (size_t k = 0; k < all.size() && ! threadShouldExit(); ++k) { const auto& l = all[k]; if (! l.on) { runs[k]->w = 0; continue; } const auto r = l.pane == 0 ? juce::Rectangle<int> (0, 0, w, h) : juce::Rectangle<int> (0, h * (l.pane - 1) / panes, w, h * l.pane / panes - h * (l.pane - 1) / panes); if (r.getHeight() < 8) continue; runs[k]->set (l, r.getWidth(), r.getHeight(), rate, now); runs[k]->advance (p.engine, now); runs[k]->draw (g, r, p.engine, now); } }
        { const juce::ScopedLock l (lock); image = i; } ++count; wait (std::max (2, (int) (33 - (juce::Time::getMillisecondCounterHiRes() - t0))));
    }
}

// ---------------------------------------------------------------- choosing it
struct Pick : juce::Component, juce::SettableTooltipClient { String name, value; std::function<void (PopupMenu&)> fill; void paint (juce::Graphics& g) override { auto r = getLocalBounds().reduced (0, 2); g.setColour (isMouseOver() ? col::raised.brighter (0.1f) : col::raised); g.fillRect (r); r.reduce (8, 0); g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.8f)); g.drawText (name, r, juce::Justification::centredLeft); g.setColour (col::text); g.setFont (sans (13, true)); g.drawText (value + "  " + String::charToString (0x25be), r, juce::Justification::centredRight); } void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); } void mouseDown (const juce::MouseEvent&) override { PopupMenu m; if (fill) fill (m); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this)); } };
struct Panel : juce::Component, juce::Timer
{
    explicit Panel (Processor& q) : p (q), picture (Picture::shared (q))
    {
        for (int w : { (int) shut, (int) open }) { auto& e = eye[(size_t) w]; for (auto* c : std::initializer_list<juce::Component*> { &e.show, &e.lock, &e.opacity }) addAndMakeVisible (c); e.show.setButtonText (w == open ? "Open eye" : "Closed eye"); e.lock.setButtonText ("Lock"); e.lock.setTooltip ("Locked, it stays and you can work through it. Not locked, moving the mouse or a key ends it"); e.show.onClick = [this, w] { if (auto* b = back.getComponent()) toggle (w, p, *b); }; e.lock.onClick = [w] { setLocked (w, ! locked (w)); }; e.opacity.name = "Opacity"; e.opacity.text = [] (float v) { return String (juce::roundToInt (v * 100)) + "%"; }; e.opacity.reset = w == open ? 0.8f : 1.0f; e.opacity.onChange = [w] (float v) { setOpacity (w, v); }; }
        for (auto* c : std::initializer_list<juce::Component*> { &addB, &upB, &downB, &removeB, &where, &detail, &tone, &port }) addAndMakeVisible (c); port.setViewedComponent (&inner, false); port.setScrollBarsShown (true, false); addB.onClick = [this] { PopupMenu m; for (int k = 0; k < presetNames().size(); ++k) m.addItem (presetNames()[k], [this, k] { auto v = layers(); if ((int) v.size() >= kMostLayers) return; v.push_back (preset (k)); sel = (int) v.size() - 1; put (std::move (v)); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (addB)); };
        auto move = [this] (int by) { auto v = layers(); const int to = sel + by; if (sel < 0 || sel >= (int) v.size() || to < 0 || to >= (int) v.size()) return; std::swap (v[(size_t) sel], v[(size_t) to]); sel = to; put (std::move (v)); }; upB.onClick = [move] { move (1); }; downB.onClick = [move] { move (-1); }; upB.setTooltip ("In front of the next one"); downB.setTooltip ("Behind the one before"); removeB.onClick = [this] { auto v = layers(); if (sel >= 0 && sel < (int) v.size()) { v.erase (v.begin() + sel); sel = std::max (0, sel - 1); put (std::move (v)); } };
        where.name = "Open eye on"; where.fill = [this] (PopupMenu& m) { for (bool all : { false, true }) m.addItem (all ? "Every screen" : "Twinlane's screen", true, settings().getBoolValue ("eyeEveryScreen", false) == all, [this, all] { settings().setValue ("eyeEveryScreen", all); again(); }); }; detail.name = "Detail"; detail.fill = [this] (PopupMenu& m) { for (int h : { 360, 540, 720, 1080 }) m.addItem (String (h) + (h == 360 ? "   (lightest)" : h == 1080 ? "   (sharpest, more work)" : ""), true, settings().getIntValue ("eyeDetail", 720) == h, [this, h] { settings().setValue ("eyeDetail", h); again(); }); }; tone.name = "Tint of the closed eye"; tone.fill = [] (PopupMenu& m) { tintMenu (m); }; build(); setSize (860, 660); startTimerHz (25);
    }
    void again() { if (on (open)) if (auto* b = back.getComponent()) { toggle (open, p, *b); toggle (open, p, *b); } }
    void put (std::vector<Layer> v) { setLayers (std::move (v)); build(); repaint(); }
    void change (std::function<void (Layer&)> f, bool again2 = true) { auto v = layers(); if (sel < 0 || sel >= (int) v.size()) return; f (v[(size_t) sel]); setLayers (std::move (v)); if (again2) refresh(); }
    Layer now() const { const auto v = layers(); return sel >= 0 && sel < (int) v.size() ? v[(size_t) sel] : Layer(); }
    void pick (const String& name, int Layer::* m, std::vector<std::pair<int, String>> all, const String& tip = {}) { auto* c = new Pick(); rows.add (c); inner.addAndMakeVisible (c); c->name = name; c->setTooltip (tip); updates.push_back ([c, m, all, this] { const auto l = now(); String t; for (auto& [k, n] : all) if (k == l.*m) t = n.upToFirstOccurrenceOf ("   ", false, false); if (t != c->value) { c->value = t; c->repaint(); } }); c->fill = [this, m, all] (PopupMenu& q) { const auto l = now(); for (auto& [k, n] : all) q.addItem (n, true, l.*m == k, [this, m, k = k] { change ([m, k] (Layer& x) { x.*m = k; }); }); }; }
    void flag (const String& name, bool Layer::* m, const String& tip) { auto* c = new Pick(); rows.add (c); inner.addAndMakeVisible (c); c->name = name; c->setTooltip (tip); updates.push_back ([c, m, this] { c->value = now().*m ? "On" : "Off"; c->repaint(); }); c->fill = [this, m] (PopupMenu& q) { for (bool b : { true, false }) q.addItem (b ? "On" : "Off", true, now().*m == b, [this, m, b] { change ([m, b] (Layer& x) { x.*m = b; }); }); }; }
    void dial (const String& name, float Layer::* m, float lo, float hi, bool curved, std::function<String (float)> text, const String& tip = {}) { auto* k = new Knob(); rows.add (k); inner.addAndMakeVisible (k); k->name = name; k->nameW = 120; k->valueW = 96; k->setTooltip (tip); auto to = [lo, hi, curved] (float v) { return curved ? lo * std::pow (hi / lo, v) : lo + v * (hi - lo); }; auto of = [lo, hi, curved] (float x) { return juce::jlimit (0.0f, 1.0f, curved ? std::log (x / lo) / std::log (hi / lo) : (x - lo) / (hi - lo)); }; k->text = [text, to] (float v) { return text (to (v)); }; Layer fresh = preset (std::max (0, presetNames().indexOf (now().name))); k->reset = of (fresh.*m); k->onChange = [this, m, to] (float v) { change ([m, x = to (v)] (Layer& l) { l.*m = x; }, false); }; updates.push_back ([this, k, m, of] { k->set (of (now().*m)); }); }
    void build()
    {
        rows.clear(); updates.clear(); const auto v = layers(); sel = juce::jlimit (0, std::max (0, (int) v.size() - 1), sel); for (auto* b : { &upB, &downB, &removeB }) b->setEnabled (! v.empty()); shown = v.empty() ? -1 : v[(size_t) sel].kind; if (v.empty()) { resized(); return; } const int kind = v[(size_t) sel].kind; auto pc = [] (float x) { return String (juce::roundToInt (x * 100)) + "%"; }; auto hz = [] (float x) { return x >= 1000 ? String (x / 1000, 1) + " kHz" : String (juce::roundToInt (x)) + " Hz"; }; auto db = [] (float x) { return (x > 0.05f ? "+" : "") + String (x, 1) + " dB"; };
        dial ("Opacity", &Layer::opacity, 0, 1, false, pc); { std::vector<std::pair<int, String>> c; for (int k = 0; k < colourCount(); ++k) c.push_back ({ k, colourName (k) }); pick ("Colours", &Layer::colour, c); } dial ("Turn the colours", &Layer::turn, 0, 1, false, [] (float x) { return String (juce::roundToInt (x * 360)) + String::charToString (0xb0); }); pick ("Place", &Layer::pane, { { 0, "The whole screen" }, { 1, "Strip 1 (top)" }, { 2, "Strip 2" }, { 3, "Strip 3" }, { 4, "Strip 4" } }, "Layers in the same place lie over each other. Strips share the height"); flag ("Background", &Layer::solid, "On, its darkest colour covers what is below. Off, silence is see-through");
        if (kind != stereo) pick ("Listens to", &Layer::source, { { srcBoth, "Both sides" }, { srcLeft, "Left" }, { srcRight, "Right" }, { srcSide, "What differs (sides)" } }); if (kind == wave || kind == spectrogram) dial ("Time across", &Layer::seconds, 0.5f, 60, true, [] (float x) { return String (x, x < 10 ? 1 : 0) + " s"; }, "How much time fits in the picture: shorter moves faster");
        pick ("Scale", &Layer::scale, { { scaleDb, "Decibels" }, { scaleDbSq, "Decibels, squared   (darker quiet parts)" }, { scaleMeter, "Meter" }, { scaleLinear, "Linear   (only the loud parts)" } }, "How loudness becomes brightness or height"); dial ("Gain", &Layer::gain, -50, 50, false, db); dial ("Threshold", &Layer::floor, -120, -20, false, [] (float x) { return String (juce::roundToInt (x)) + " dB"; }, "Anything quieter is not shown");
        if (kind == wave) pick ("Channels", &Layer::sides, { { sidesMixed, "Mixed" }, { sidesApart, "Left over right" }, { sidesButterfly, "Butterfly   (left up, right down)" } });
        if (kind == spectrogram || kind == spectrum) { std::vector<std::pair<int, String>> w; for (int k = 8; k <= 15; ++k) w.push_back ({ k, String (1 << k) + (k == 8 ? "   (sharp in time)" : k == 15 ? "   (sharp in pitch)" : "") }); pick ("Window", &Layer::window, w, "How much sound each look takes in. Large tells notes apart, small shows when they begin"); pick ("Frequencies", &Layer::map, { { mapLog, "Logarithmic   (as a keyboard)" }, { mapMel, "Mel   (as the ear hears)" }, { mapLinear, "Linear" } }); dial ("Lowest", &Layer::lo, 10, 10000, true, hz); dial ("Highest", &Layer::hi, 100, 22000, true, hz); pick ("Ruler", &Layer::ruler, { { rulerNone, "None" }, { rulerHz, "Hz" }, { rulerPiano, "Piano keys" } }); pick ("Normalise", &Layer::norm, { { normNone, "No" }, { normColumn, "Each moment   (quiet parts as bright as loud)" }, { normHybrid, "Each moment, a little" } }); }
        if (kind == spectrogram) pick ("Shows", &Layer::bins, { { allBins, "Everything" }, { peakBins, "Peaks only" }, { exactPeaks, "Exact pitch of the peaks" } }); if (kind == spectrum) { pick ("Drawn as", &Layer::plot, { { plotLines, "A line" }, { plotSteps, "Steps" }, { plotBlocks, "Blocks" }, { plotColours, "Colours" } }); flag ("Note names", &Layer::names, "Names the loudest peaks, with how far off they are"); } refresh(); resized();
    }
    void refresh() { for (auto& u : updates) u(); repaint(); }
    void timerCallback() override { auto set = [] (juce::Button& b, bool v) { if (b.getToggleState() != v) b.setToggleState (v, juce::dontSendNotification); }; for (int w : { 0, 1 }) { auto& e = eye[(size_t) w]; set (e.show, on (w)); set (e.lock, locked (w)); e.opacity.set (opacity (w)); } const auto n = settings().getBoolValue ("eyeEveryScreen", false) ? "Every screen" : "Twinlane's screen"; if (where.value != n) { where.value = n; where.repaint(); } const auto d = String (settings().getIntValue ("eyeDetail", 720)); if (detail.value != d) { detail.value = d; detail.repaint(); } if (const auto t = tintName(); tone.value != t) { tone.value = t; tone.repaint(); } if (! on (open)) picture->size (840, 472); repaint (view); }
    void mouseDown (const juce::MouseEvent& e) override { if (! list.contains (e.getPosition())) return; const int k = (e.y - list.getY()) / 30; auto v = layers(); k_ = (int) v.size() - 1 - k; if (k_ < 0 || k_ >= (int) v.size()) return; if (e.x < list.getX() + 30) { v[(size_t) k_].on = ! v[(size_t) k_].on; setLayers (std::move (v)); repaint(); return; } sel = k_; build(); repaint(); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12); auto top = r.removeFromTop (30); auto half = [&] (int w, juce::Rectangle<int> q) { auto& e = eye[(size_t) w]; e.show.setBounds (q.removeFromLeft (100)); q.removeFromLeft (4); e.lock.setBounds (q.removeFromLeft (54)); q.removeFromLeft (8); e.opacity.nameW = 56; e.opacity.setBounds (q); }; half (shut, top.removeFromLeft (top.getWidth() / 2 - 8)); top.removeFromLeft (16); half (open, top); r.removeFromTop (10); auto left = r.removeFromLeft (r.getWidth() / 2 + 20); r.removeFromLeft (12);
        view = left.removeFromTop (left.getWidth() * 9 / 16); left.removeFromTop (8); auto b = left.removeFromTop (26); addB.setBounds (b.removeFromLeft (84)); b.removeFromLeft (4); upB.setBounds (b.removeFromLeft (84)); b.removeFromLeft (4); downB.setBounds (b.removeFromLeft (84)); b.removeFromLeft (4); removeB.setBounds (b.removeFromLeft (84)); tone.setBounds (left.removeFromBottom (30)); auto foot = left.removeFromBottom (30); where.setBounds (foot.removeFromLeft (foot.getWidth() * 3 / 5 - 4)); foot.removeFromLeft (8); detail.setBounds (foot); left.removeFromTop (6); left.removeFromBottom (6); list = left;
        r.removeFromTop (22); port.setBounds (r); int y = 0; for (auto* c : rows) { const bool knob = dynamic_cast<Knob*> (c) != nullptr; const int h = knob ? kRow : 30; c->setBounds (0, y, r.getWidth() - 12, h - 2); y += h; } inner.setSize (r.getWidth() - 12, std::max (1, y));
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); g.setColour (juce::Colours::black); g.fillRect (view); if (const auto i = picture->get(); i.isValid()) { const auto a = view.toFloat(); const float k = std::min (a.getWidth() / (float) i.getWidth(), a.getHeight() / (float) i.getHeight()); g.setOpacity (1); g.drawImage (i, a.withSizeKeepingCentre ((float) i.getWidth() * k, (float) i.getHeight() * k)); }
        const auto v = layers(); g.setColour (col::bg); g.fillRect (list); for (int k = 0; k < (int) v.size(); ++k) { const auto& l = v[(size_t) ((int) v.size() - 1 - k)]; auto r = juce::Rectangle<int> (list.getX(), list.getY() + k * 30, list.getWidth(), 30).getIntersection (list); if (r.isEmpty()) break; const bool me = (int) v.size() - 1 - k == sel; if (me) { g.setColour (col::play); g.fillRect (r); } auto box = r.removeFromLeft (30).withSizeKeepingCentre (14, 14); g.setColour (me ? juce::Colours::black : col::text); g.drawRect (box); if (l.on) g.fillRect (box.reduced (3)); g.setFont (sans (14)); g.drawText (l.name + (l.name == kindNames[l.kind] ? String() : "  (" + String (kindNames[l.kind]).toLowerCase() + ")"), r, juce::Justification::centredLeft); g.setFont (sans (12)); g.drawText ((l.pane > 0 ? "strip " + String (l.pane) + "   " : String()) + String (juce::roundToInt (l.opacity * 100)) + "%", r.reduced (8, 0), juce::Justification::centredRight); }
        if (v.empty()) { g.setColour (col::dim); g.setFont (sans (14)); g.drawText ("Nothing to see yet. Press + Layer", list, juce::Justification::centred); } else { g.setColour (col::text); g.setFont (sans (15, true)); g.drawText (v[(size_t) sel].name, port.getX(), port.getY() - 22, port.getWidth(), 20, juce::Justification::centredLeft); }
    }
    Processor& p; std::shared_ptr<Picture> picture; struct Eye { Btn show { "", col::play }, lock { "", col::play }; Knob opacity; }; std::array<Eye, 2> eye; Btn addB { "+ Layer" }, upB { "Forward" }, downB { "Back" }, removeB { "Remove" }; Pick where, detail, tone; juce::Viewport port; juce::Component inner; juce::OwnedArray<juce::Component> rows; std::vector<std::function<void()>> updates; juce::Rectangle<int> view, list; int sel = 0, k_ = 0, shown = -1; juce::Component::SafePointer<juce::Component> back; juce::TooltipWindow tips { this, 600 };
};
static std::unique_ptr<juce::DocumentWindow>& window() { static std::unique_ptr<juce::DocumentWindow> w; return w; }
void closeSettings() { window().reset(); }
void showSettings (Processor& p)
{
    struct Win : juce::DocumentWindow { explicit Win (Processor& q) : juce::DocumentWindow ("Eyes", col::panel, closeButton) { setUsingNativeTitleBar (true); auto* c = new Panel (q); c->back = dynamic_cast<juce::Component*> (q.getActiveEditor()); setContentOwned (c, true); setResizable (true, false); setResizeLimits (700, 520, 2400, 1800); centreWithSize (getWidth(), getHeight()); setVisible (true); toFront (true); } void closeButtonPressed() override { setVisible (false); juce::MessageManager::callAsync ([] { closeSettings(); }); } };
    if (window()) { window()->toFront (true); return; } window() = std::make_unique<Win> (p);
}
}
