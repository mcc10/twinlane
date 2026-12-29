#include "ProjectIO.h"

// A picture as a sound: seen in a spectrogram, the sound shows the picture. Time runs from left to right, high notes are at the top, and bright means loud.
namespace tl
{
const char* const kPictures = "*.png;*.jpg;*.jpeg";
bool isPicture (const juce::File& f) { return f.hasFileExtension ("png;jpg;jpeg"); }

SamplePtr soundFromPicture (const juce::Image& picture, const juce::String& name)
{
    if (! picture.isValid() || picture.getWidth() < 2 || picture.getHeight() < 2) return nullptr;
    constexpr double sr = 48000, low = 440, high = 6900, base = 36.708, pi2 = 6.283185307179586; constexpr int hop = 240; // every tone is a harmonic of a low D, so whatever is drawn stays in tune
    const double secs = juce::jlimit (1.0, 60.0, 2.29 * picture.getWidth() / picture.getHeight()); const int n = (int) (secs * sr), cols = n / hop + 2, first = (int) std::ceil (low / base), last = (int) (high / base), rows = last - first + 1;
    // how bright every tone is at every moment: the mean of the part of the picture it stands for
    const auto im = picture.convertedToFormat (juce::Image::ARGB); const int w = im.getWidth(), h = im.getHeight(); std::vector<float> grey ((size_t) w * (size_t) h); { const juce::Image::BitmapData d (im, juce::Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const auto c = d.getPixelColour (x, y); grey[(size_t) y * (size_t) w + (size_t) x] = c.getPerceivedBrightness() * c.getFloatAlpha(); } }
    double edge = 0; for (int x = 0; x < w; ++x) edge += grey[(size_t) x] + grey[(size_t) (h - 1) * (size_t) w + (size_t) x]; for (int y = 0; y < h; ++y) edge += grey[(size_t) y * (size_t) w] + grey[(size_t) y * (size_t) w + (size_t) w - 1];
    if (edge / (2.0 * (w + h)) > 0.6) for (auto& g : grey) g = 1 - g; // drawn on white paper: the ink is what sounds
    const auto across = [&] (int y0, int y1, int x0, int x1) { float s = 0; for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) s += grey[(size_t) y * (size_t) w + (size_t) x]; return s / (float) ((y1 - y0) * (x1 - x0)); };
    auto s = std::make_shared<SampleData>(); s->rate = sr; s->name = name; s->audio.setSize (2, n); s->audio.clear(); juce::Random dice (5); auto *l = s->audio.getWritePointer (0), *r = s->audio.getWritePointer (1); std::vector<float> e ((size_t) cols);
    for (int k = 0; k < rows; ++k)
    {
        const double hz = (first + k) * base; const int y0 = juce::jlimit (0, h - 1, (int) ((rows - 1 - k) * (double) h / rows)), y1 = juce::jlimit (y0 + 1, h, (int) ((rows - k) * (double) h / rows)); float most = 0;
        for (int c = 0; c < cols; ++c) { const int x0 = juce::jlimit (0, w - 1, (int) (c * (double) w / cols)), x1 = juce::jlimit (x0 + 1, w, (int) ((c + 1) * (double) w / cols)); e[(size_t) c] = std::pow (across (y0, y1, x0, x1), 1.7f); most = std::max (most, e[(size_t) c]); }
        const float loud = (float) std::sqrt (low / hz) * ((first + k) % 2 == 0 ? 1.5f : 1.0f), pan = dice.nextFloat() * 1.6f - 0.8f, gl = loud * std::sqrt (0.5f - pan / 2), gr = loud * std::sqrt (0.5f + pan / 2); const double from = dice.nextDouble() * pi2; if (most < 1.0e-4f) continue;
        for (int c = 0; c * hop < n; ++c)
        {
            const float a = e[(size_t) c], b = e[(size_t) std::min (c + 1, cols - 1)]; if (a < 1.0e-5f && b < 1.0e-5f) continue; const int to = std::min (hop, n - c * hop); const double p = from + pi2 * std::fmod (hz * c * hop / sr, 1.0); double si = std::sin (p), co = std::cos (p); const double ds = std::sin (pi2 * hz / sr), dc = std::cos (pi2 * hz / sr);
            for (int i = 0; i < to; ++i) { const float v = (a + (b - a) * (float) i / hop) * (float) si; l[c * hop + i] += v * gl; r[c * hop + i] += v * gr; const double z = si * dc + co * ds; co = co * dc - si * ds; si = z; }
        }
    }
    const float top = s->audio.getMagnitude (0, n); if (top < 1.0e-6f) return nullptr; s->audio.applyGain (0.8f / top); const int fade = std::min (480, n / 4); s->audio.applyGainRamp (0, fade, 0, 1); s->audio.applyGainRamp (n - fade, fade, 1, 0); return s;
}
} // namespace tl
