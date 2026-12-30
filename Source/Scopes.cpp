#include "Editor.h"
#include <BinaryData.h>
#include <juce_dsp/juce_dsp.h>
using namespace tl; using juce::String; using juce::Rectangle; using juce::Colour;

// Reads the last n samples of the master channel.
static void latest (Engine& e, int n, std::vector<float>& l, std::vector<float>& r)
{
    l.resize ((size_t) n); r.resize ((size_t) n); const auto end = e.tapped.load (std::memory_order_acquire);
    for (int i = 0; i < n; ++i) { const auto k = (size_t) ((end - n + i) & (Engine::kTap - 1)); l[(size_t) i] = e.tap[0][k].load (std::memory_order_relaxed); r[(size_t) i] = e.tap[1][k].load (std::memory_order_relaxed); }
}
static float db (float v) { return juce::Decibels::gainToDecibels (v, -120.0f); }
static String hz (double f) { return f >= 1000 ? String (f / 1000, f >= 10000 ? 1 : 2) + " kHz" : String (f, f < 100 ? 1 : 0) + " Hz"; }

struct Live : juce::Component, juce::Timer
{
    explicit Live (Processor& q) : p (q) { setOpaque (true); startTimerHz (30); } Processor& p; std::vector<float> l, r; bool frozen = false; juce::Point<int> mouse { -1, -1 };
    void timerCallback() override { if (auto* peer = getPeer(); peer != nullptr && peer->isMinimised()) return; if (! frozen) { read(); } repaint(); } virtual void read() = 0;
    void mouseMove (const juce::MouseEvent& e) override { mouse = e.getPosition(); } void mouseExit (const juce::MouseEvent&) override { mouse = { -1, -1 }; } void mouseDown (const juce::MouseEvent&) override { frozen = ! frozen; }
    void note (juce::Graphics& g, const String& s) { g.setFont (sans (12)); g.setColour (frozen ? col::play : col::dim); g.drawText (frozen ? "Frozen. Click to go on" : s, getLocalBounds().reduced (8, 4), juce::Justification::bottomRight); }
};
struct Scope : Live
{
    using Live::Live; double ms = 20;
    void read() override { latest (p.engine, std::min (Engine::kTap - 4096, (int) (p.rate() * ms / 1000 * 2) + 64), l, r); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { ms = juce::jlimit (1.0, 500.0, ms * (w.deltaY > 0 ? 0.8 : 1.25)); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg); auto a = getLocalBounds().reduced (6).withTrimmedBottom (16); const int n = std::max (2, (int) (p.rate() * ms / 1000)); if ((int) l.size() < n + 2) return;
        int at = (int) l.size() - n - 1; for (int i = at, k = 0; i > 1 && k < n; --i, ++k) if (l[(size_t) i - 1] + r[(size_t) i - 1] < 0 && l[(size_t) i] + r[(size_t) i] >= 0) { at = i; break; } // starts each picture where the wave rises, so it stands still
        for (int c = 0; c < 2; ++c)
        {
            auto b = a.removeFromTop (c == 0 ? a.getHeight() / 2 : a.getHeight()).reduced (0, 3); const auto& d = c ? r : l; g.setColour (Colour (0xff101010)); g.fillRect (b); g.setColour (col::line); g.drawHorizontalLine (b.getCentreY(), (float) b.getX(), (float) b.getRight()); for (float q : { 0.5f, -0.5f }) { g.setColour (col::beat); g.drawHorizontalLine (b.getCentreY() - (int) (q * (float) b.getHeight() / 2), (float) b.getX(), (float) b.getRight()); }
            juce::Path w; for (int x = 0; x < b.getWidth(); ++x) { const double f = at + (double) x / b.getWidth() * n; const double g2 = (double) n / b.getWidth(); float lo = 1.0e9f, hi = -1.0e9f; if (g2 > 1.5) for (int k = (int) f; k <= (int) (f + g2) && k < (int) d.size(); ++k) { lo = std::min (lo, d[(size_t) k]); hi = std::max (hi, d[(size_t) k]); } else { const int k = std::min ((int) f, (int) d.size() - 2); lo = hi = d[(size_t) k] + (float) (f - k) * (d[(size_t) k + 1] - d[(size_t) k]); }
                auto y = [&] (float v) { return (float) b.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * (float) b.getHeight() / 2; }; if (x == 0) w.startNewSubPath ((float) b.getX(), y (hi)); w.lineTo ((float) (b.getX() + x), y (hi)); if (g2 > 1.5) w.lineTo ((float) (b.getX() + x), y (lo)); }
            g.setColour (c ? col::fx : col::inst); g.strokePath (w, juce::PathStrokeType (1.4f)); g.setFont (sans (12)); g.drawText (c ? "Right" : "Left", b.reduced (5, 2), juce::Justification::topLeft);
        }
        g.setFont (sans (13, true)); g.setColour (col::text); g.drawText (String (ms, ms < 10 ? 1 : 0) + " ms across", getLocalBounds().reduced (8, 4), juce::Justification::bottomLeft); note (g, "Scroll to zoom. Click to freeze");
    }
};
// A small one that takes the place of the logo. Quiet sounds are drawn larger, so that there is something to see.
struct LogoScope : juce::Component, juce::TooltipClient, juce::Timer
{
    explicit LogoScope (Processor& q) : p (q) { setMouseCursor (juce::MouseCursor::PointingHandCursor); startTimerHz (15); } String getTooltip() override { return "What is playing. Click for the large scope"; }
    void timerCallback() override { if (! isShowing()) return; latest (p.engine, std::min (Engine::kTap - 4096, (int) (p.rate() * 0.04) + 64), l, r); float top = 0; for (size_t i = 0; i < l.size(); ++i) top = std::max (top, 0.5f * std::abs (l[i] + r[i])); zoom += (std::min (6.0f, 0.9f / std::max (0.15f, top)) - zoom) * (top * zoom > 1 ? 1.0f : 0.05f); repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition())) openWindow (p, 0); }
    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat(); g.setColour (col::bg); g.fillRoundedRectangle (b, 2); const int n = (int) (p.rate() * 0.02), w = getWidth(); if ((int) l.size() < n + 2 || w < 4) return; int at = (int) l.size() - n - 1; for (int i = at, k = 0; i > 1 && k < n; --i, ++k) if (l[(size_t) i - 1] + r[(size_t) i - 1] < 0 && l[(size_t) i] + r[(size_t) i] >= 0) { at = i; break; } // it starts where the wave rises, so it stands still
        const float mid = b.getCentreY(), half = b.getHeight() / 2 - 2; g.setColour (col::line); g.fillRect (0.0f, mid, b.getWidth(), 1.0f); juce::Path path; for (int x = 0; x < w; ++x) { const int i0 = at + (int) ((juce::int64) x * n / w), i1 = std::min ((int) l.size(), std::max (i0 + 1, at + (int) ((juce::int64) (x + 1) * n / w))); float lo = 1.0e9f, hi = -1.0e9f; for (int i = i0; i < i1; ++i) { const float v = 0.5f * (l[(size_t) i] + r[(size_t) i]); lo = std::min (lo, v); hi = std::max (hi, v); } auto y = [&] (float v) { return mid - juce::jlimit (-1.0f, 1.0f, v * zoom) * half; }; if (x == 0) path.startNewSubPath (0, y (hi)); path.lineTo ((float) x, y (hi)); if (i1 - i0 > 1) path.lineTo ((float) x, y (lo)); }
        g.setColour (col::audio); g.strokePath (path, juce::PathStrokeType (1.3f));
    }
    Processor& p; std::vector<float> l, r; float zoom = 1;
};
std::unique_ptr<juce::Component> makeLogoScope (Processor& p) { return std::make_unique<LogoScope> (p); }
struct Analyser : Live
{
    static constexpr int order = 13, size = 1 << order; explicit Analyser (Processor& q) : Live (q), fft (order), window ((size_t) size, juce::dsp::WindowingFunction<float>::hann, false) {} juce::dsp::FFT fft; juce::dsp::WindowingFunction<float> window; std::vector<float> work, now, top;
    void read() override
    {
        latest (p.engine, size, l, r); work.assign ((size_t) size * 2, 0); now.resize ((size_t) size / 2); top.resize ((size_t) size / 2, -120);
        std::vector<float> power ((size_t) size / 2, 0.0f); for (auto* d : { &l, &r }) { std::copy (d->begin(), d->end(), work.begin()); std::fill (work.begin() + size, work.end(), 0.0f); window.multiplyWithWindowingTable (work.data(), (size_t) size); fft.performFrequencyOnlyForwardTransform (work.data(), true); for (size_t i = 0; i < power.size(); ++i) power[i] = std::max (power[i], work[i] * 4.0f / (float) size); } // a full-scale sine reads 0 dB
        for (size_t i = 0; i < now.size(); ++i) { const float v = db (power[i]); now[i] = v > now[i] ? v : now[i] + (v - now[i]) * 0.25f; top[i] = std::max (v, top[i] - 0.25f); }
    }
    double freqAt (double x) const { return 20 * std::pow (1000.0, x); }
    float level (const std::vector<float>& d, double f0, double f1) const { if (d.empty()) return -120; const double b = size / p.rate(), a = f0 * b, z = f1 * b; const auto last = (double) d.size() - 2; if (z - a < 1) { const double k = juce::jlimit (0.0, last, (a + z) / 2); const auto i = (size_t) k; return d[i] + (float) (k - (double) i) * (d[i + 1] - d[i]); } float m = -120; for (int i = (int) a; i <= (int) std::min (last, z); ++i) m = std::max (m, d[(size_t) i]); return m; }
};
struct Spectrum : Analyser
{
    using Analyser::Analyser;
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg); auto a = getLocalBounds().reduced (6).withTrimmedLeft (34).withTrimmedBottom (20).withTrimmedTop (24); g.setColour (Colour (0xff101010)); g.fillRect (a); const float hi = 0, lo = -90; auto yOf = [&] (float v) { return (float) a.getY() + (hi - juce::jlimit (lo, hi, v)) / (hi - lo) * (float) a.getHeight(); }; auto xOf = [&] (double f) { return a.getX() + (int) (std::log10 (f / 20) / 3 * a.getWidth()); };
        g.setFont (sans (11.5f)); for (int d = 0; d >= -90; d -= 10) { const int y = (int) yOf ((float) d); g.setColour (col::beat); g.drawHorizontalLine (y, (float) a.getX(), (float) a.getRight()); g.setColour (col::dim); g.drawText (String (d), a.getX() - 34, y - 7, 30, 14, juce::Justification::centredRight); }
        for (int f : { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 }) { const int x = xOf (f); g.setColour (col::beat); g.drawVerticalLine (x, (float) a.getY(), (float) a.getBottom()); g.setColour (col::dim); g.drawText (f >= 1000 ? String (f / 1000) + "k" : String (f), x - 20, a.getBottom() + 2, 40, 14, juce::Justification::centred); }
        const int w = a.getWidth(); juce::Path body, peak; int best = 0; float bestV = -200; for (int x = 0; x < w; ++x) { const double f0 = freqAt ((double) x / w), f1 = freqAt ((double) (x + 1) / w); const float v = level (now, f0, f1), t = level (top, f0, f1); if (v > bestV) { bestV = v; best = x; } if (x == 0) { body.startNewSubPath ((float) a.getX(), (float) a.getBottom()); peak.startNewSubPath ((float) a.getX(), yOf (t)); } body.lineTo ((float) (a.getX() + x), yOf (v)); peak.lineTo ((float) (a.getX() + x), yOf (t)); }
        body.lineTo ((float) a.getRight(), (float) a.getBottom()); body.closeSubPath(); g.setColour (col::inst.withAlpha (0.45f)); g.fillPath (body); g.setColour (col::play); g.strokePath (peak, juce::PathStrokeType (1));
        const bool over = a.contains (mouse); const double f = freqAt ((double) (over ? mouse.x - a.getX() : best) / w); const float v = over ? level (now, f, f * 1.01) : bestV; if (over) { g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawVerticalLine (mouse.x, (float) a.getY(), (float) a.getBottom()); }
        const double m = 69 + 12 * std::log2 (f / 440); const int k = juce::roundToInt (m); g.setFont (sans (15, true)); g.setColour (col::text); g.drawText (v < -89 && ! over ? String ("Silence") : (over ? "At the pointer:  " : "Loudest:  ") + hz (f) + "     " + String (v, 1) + " dB     " + noteName (juce::jlimit (0, 127, k)) + " " + (m >= k ? "+" : "") + String (juce::roundToInt ((m - k) * 100)) + " cents", getLocalBounds().reduced (10, 4).removeFromTop (22), juce::Justification::centredLeft);
        note (g, "Orange: recent peaks. Click to freeze");
    }
};
struct Spectrogram : Analyser
{
    using Analyser::Analyser; juce::Image pic;
    void read() override
    {
        Analyser::read(); const int w = std::max (10, getWidth() - 56), h = std::max (10, getHeight() - 30); if (! pic.isValid() || pic.getWidth() != w || pic.getHeight() != h) { pic = juce::Image (juce::Image::RGB, w, h, true); }
        pic.moveImageSection (0, 0, 2, 0, w - 2, h); juce::Image::BitmapData d (pic, juce::Image::BitmapData::readWrite); static const juce::ColourGradient heat = [] { juce::ColourGradient c (juce::Colours::black, 0, 0, juce::Colours::white, 1, 0, false); c.addColour (0.3, Colour (0xff12307e)); c.addColour (0.55, Colour (0xff1f9a4a)); c.addColour (0.78, Colour (0xffe8434c)); c.addColour (0.92, Colour (0xffffd9da)); return c; }();
        for (int y = 0; y < h; ++y) { const double f0 = freqAt (1.0 - (double) (y + 1) / h), f1 = freqAt (1.0 - (double) y / h); const auto c = heat.getColourAtPosition (juce::jlimit (0.0, 1.0, (level (now, f0, f1) + 90) / 90.0)); for (int x = w - 2; x < w; ++x) d.setPixelColour (x, y, c); }
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg); g.drawImageAt (pic, 48, 6); const int h = pic.getHeight(); g.setFont (sans (11.5f)); for (int f : { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 }) { const int y = 6 + (int) ((1 - std::log10 (f / 20.0) / 3) * h); g.setColour (col::dim); g.drawText (f >= 1000 ? String (f / 1000) + " kHz" : String (f) + " Hz", 0, y - 7, 44, 14, juce::Justification::centredRight); g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawHorizontalLine (y, 48, (float) (48 + pic.getWidth())); }
        if (mouse.x > 48 && mouse.y < h + 6 && mouse.y > 6) { g.setFont (sans (13, true)); g.setColour (juce::Colours::white); g.drawText (hz (freqAt (1.0 - (double) (mouse.y - 6) / h)), 52, getHeight() - 20, 120, 16, juce::Justification::centredLeft); } note (g, "Brighter is louder. Click to freeze");
    }
};
struct Stereo : Live
{
    using Live::Live; float peak[2] {}, rms[2] {}, most[2] { -120, -120 }, corr = 0;
    void read() override
    {
        latest (p.engine, (int) (p.rate() * 0.3), l, r); double a = 0, b = 0, c = 0; peak[0] = peak[1] = 0; for (size_t i = 0; i < l.size(); ++i) { a += l[i] * l[i]; b += r[i] * r[i]; c += l[i] * r[i]; peak[0] = std::max (peak[0], std::abs (l[i])); peak[1] = std::max (peak[1], std::abs (r[i])); }
        rms[0] = (float) std::sqrt (a / (double) l.size()); rms[1] = (float) std::sqrt (b / (double) l.size()); const float k = a * b > 1.0e-12 ? (float) (c / std::sqrt (a * b)) : 0; corr += (k - corr) * 0.25f; for (int i = 0; i < 2; ++i) most[i] = std::max (most[i], db (peak[i]));
    }
    void mouseDown (const juce::MouseEvent&) override { most[0] = most[1] = -120; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg); auto r2 = getLocalBounds().reduced (8); auto side = r2.removeFromRight (std::max (170, r2.getWidth() / 3)); auto foot = r2.removeFromBottom (40); const int s = std::min (r2.getWidth(), r2.getHeight()); auto a = r2.withSizeKeepingCentre (s, s); g.setColour (Colour (0xff101010)); g.fillRect (a); const auto c = a.toFloat().getCentre(); const float k = (float) s / 2 * 0.98f;
        g.setColour (col::beat.brighter (0.2f)); g.drawLine ((float) a.getX(), (float) a.getY(), (float) a.getRight(), (float) a.getBottom()); g.drawLine ((float) a.getRight(), (float) a.getY(), (float) a.getX(), (float) a.getBottom()); g.setFont (sans (12)); g.setColour (col::dim); g.drawText ("L", a.reduced (5), juce::Justification::topLeft); g.drawText ("R", a.reduced (5), juce::Justification::topRight); g.drawText ("mono", a.reduced (5), juce::Justification::centredTop);
        g.setColour (col::code.withAlpha (0.55f)); const size_t from = l.size() > 2600 ? l.size() - 2600 : 0; for (size_t i = from; i < l.size(); ++i) { const float x = juce::jlimit (-1.0f, 1.0f, (r[i] - l[i]) * 0.7071f), y = juce::jlimit (-1.0f, 1.0f, (r[i] + l[i]) * 0.7071f); g.fillRect (c.x + x * k, c.y - y * k, 1.5f, 1.5f); }
        auto bar = foot.removeFromBottom (12).reduced (4, 0); g.setColour (Colour (0xff101010)); g.fillRect (bar); g.setColour (corr < 0 ? col::rec : col::audio); const int mid = bar.getCentreX(), x = mid + (int) (corr * (float) bar.getWidth() / 2); g.fillRect (std::min (mid, x), bar.getY(), std::abs (x - mid) + 1, bar.getHeight()); g.setFont (sans (13)); g.setColour (col::text); g.drawText ("Stereo match " + String (corr, 2) + (corr < -0.05f ? "  loses sound in mono" : corr > 0.95f ? "  nearly mono" : "  fine in mono"), foot, juce::Justification::centred);
        const char* names[] = { "Left", "Right" }; for (int i = 0; i < 2; ++i) { auto q = side.removeFromTop (side.getHeight() / (2 - i)).reduced (10, 4); g.setFont (sans (14)); g.setColour (col::dim); g.drawText (names[i], q.removeFromTop (20), juce::Justification::centredLeft); auto line = [&] (const char* n, float v, bool big) { auto t = q.removeFromTop (big ? 34 : 24); g.setFont (sans (13)); g.setColour (col::dim); g.drawText (n, t, juce::Justification::centredLeft); g.setFont (sans (big ? 26 : 16, true)); g.setColour (v > -0.1f ? col::rec : col::text); g.drawText (v < -100 ? String ("-") : String (v, 1) + " dB", t, juce::Justification::centredRight); }; line ("Peak", db (peak[i]), true); line ("Average", db (rms[i]), false); line ("Highest", most[i], false); }
        note (g, "Click to reset Highest");
    }
};

// ---------------------------------------------------------------- the windows themselves
const juce::StringArray& windowNames() { static const juce::StringArray n { "Scope", "Spectrum", "Spectrogram", "Stereo and levels", "Code terminal", "Code help", "Sheet music", "Sample editor", "Keys", "Sample commands", "Guitar synth", "Pattern text", "Generate notes", "Guitar input", "Check for updates", "Patterns", "Loopers", "Piano roll", "Add-ons: more sounds", "MIDI mappings" }; return n; }
using Key = std::pair<Processor*, int>; static std::map<Key, std::unique_ptr<juce::DocumentWindow>> windowsOpen;
struct Pop : juce::DocumentWindow
{
    Pop (Processor& q, int i, juce::Component* c, int w, int h) : juce::DocumentWindow (windowNames()[i] + (i < 4 ? "  -  master" : ""), col::panel, closeButton | minimiseButton), key { &q, i } { setUsingNativeTitleBar (true); setContentOwned (c, false); setResizable (true, false); setResizeLimits (300, 200, 4000, 3000); const auto was = settings().getValue (keyOf (i)); if (was.isEmpty() || ! restoreWindowStateFromString (was)) { centreWithSize (w, h); if (i < 4) setTopLeftPosition (getX() - 160 + i * 80, std::max (40, getY() - 160 + i * 70)); else if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) setBounds (getBounds().constrainedWithin (d->userArea.reduced (10, 40))); } if (i < 4) setAlwaysOnTop (true); setVisible (true); }
    static String keyOf (int i) { return "window" + String (i) + (i == scoreWindow ? "b" : ""); } // the sheet music window grew when the pages came into it
    ~Pop() override { settings().setValue (keyOf (key.second), getWindowStateAsString()); }
    void closeButtonPressed() override { juce::MessageManager::callAsync ([k = key] { windowsOpen.erase (k); }); } Key key;
};
bool windowIsOpen (Processor& p, int i) { return windowsOpen.count ({ &p, i }) > 0; }
void closeWindows (Processor& p) { exportWindow().reset(); std::erase_if (windowsOpen, [&] (auto& x) { return x.first.first == &p; }); }
juce::DocumentWindow* openWindow (Processor& p, int i)
{
    auto& w = windowsOpen[{ &p, i }]; if (w) { w->toFront (true); return w.get(); }
    switch (i) { case 0: w = std::make_unique<Pop> (p, i, new Scope (p), 640, 380); break; case 1: w = std::make_unique<Pop> (p, i, new Spectrum (p), 820, 420); break; case 2: w = std::make_unique<Pop> (p, i, new Spectrogram (p), 820, 420); break; case 3: w = std::make_unique<Pop> (p, i, new Stereo (p), 640, 420); break; case helpWindow: w = std::make_unique<Pop> (p, i, makeHelpView (p), 1000, 700); break; case scoreWindow: w = std::make_unique<Pop> (p, i, makeScoreView (p), 1240, 800); break; case keysWindow: w = std::make_unique<Pop> (p, i, makeKeysView(), 620, 760); break; case commandWindow: w = std::make_unique<Pop> (p, i, makeCommandsView (p), 760, 640); break; case guitarWindow: w = std::make_unique<Pop> (p, i, makeGuitarView (p), 900, 800); break; case textWindow: w = std::make_unique<Pop> (p, i, makePatternTextView (p), 820, 560); break; case inputWindow: w = std::make_unique<Pop> (p, i, makeInputView (p), 560, 470); break; case patternWindow: w = std::make_unique<Pop> (p, i, makePatterns (p), 940, 700); break; case rollWindow: w = std::make_unique<Pop> (p, i, makeRollView (p), 1000, 620); break; case looperWindow: w = std::make_unique<Pop> (p, i, makeLoopView (p), 900, 480); break; case updateWindow: w = std::make_unique<Pop> (p, i, makeUpdateView(), 720, 470); break; case mappingWindow: w = std::make_unique<Pop> (p, i, makeMappingView (p), 720, 460); break; case addOnWindow: w = std::make_unique<Pop> (p, i, makeAddOnView(), 760, 720); break; case generateWindow: w = std::make_unique<Pop> (p, i, makeGeneratorView (p), 860, 640); break; case sampleWindow: w = std::make_unique<Pop> (p, i, makeSampleView (p), 900, 520); break; default: w = std::make_unique<Pop> (p, i, makeTerminal (p), 900, 680); break; }
    return w.get();
}
