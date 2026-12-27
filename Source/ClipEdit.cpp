#include "ClipEdit.h"

namespace tl
{
static void even (Clip& c) { if (! c.warp) return; const double lines = std::max (1.0e-6, c.endLine() - c.startLine); c.samplesPerLine = std::max (1.0e-6, c.length / lines); c.warp = nullptr; c.origin = c.startLine; } // forget how the tempo moved while it was recorded
static void trimFades (Clip& c) { c.fadeIn = juce::jlimit (0, c.length, c.fadeIn); c.fadeOut = juce::jlimit (0, c.length - c.fadeIn, c.fadeOut); }

void cutStart (Clip& c, double line)
{
    const int end = c.offset + c.length, at = juce::jlimit (0, std::max (0, end - kLeastClip), (int) std::llround (c.frameAt (std::max (0.0, line)))); if (at == c.offset) return;
    const double begins = c.lineAt (at); if (begins < -1.0e-6) return; c.startLine = std::max (0.0, begins); c.offset = at; c.length = end - at; trimFades (c);
}
void cutEnd (Clip& c, double line) { const int most = c.sample->length() - c.offset; c.length = juce::jlimit (std::min (kLeastClip, most), most, (int) std::llround (c.frameAt (line)) - c.offset); trimFades (c); }
bool splitClip (const Clip& c, double line, Clip& a, Clip& b)
{
    if (line <= c.startLine || line >= c.endLine()) return false; const int cut = (int) std::llround (c.frameAt (line)) - c.offset; if (cut < kLeastClip || c.length - cut < kLeastClip) return false;
    a = b = c; a.length = cut; a.fadeOut = 0; b.offset += cut; b.length -= cut; b.startLine = line; b.fadeIn = 0; b.id = 0; trimFades (a); trimFades (b); return true;
}
bool joinClips (Clip& a, const Clip& b)
{
    if (a.sample != b.sample || a.warp != b.warp || std::abs (a.offset + a.length - b.offset) > 2 || std::abs (a.endLine() - b.startLine) > 0.01 || std::abs (a.samplesPerLine / b.samplesPerLine - 1) > 1.0e-6 || a.pitch != b.pitch) return false;
    a.length = b.offset + b.length - a.offset; a.fadeOut = b.fadeOut; return true;
}
void moveClip (Clip& c, double line) { c.origin += line - c.startLine; c.startLine = line; }
void stretchClip (Clip& c, double end)
{
    even (c); const double was = c.samplesPerLine; c.samplesPerLine = juce::jlimit (was / 64, was * 64, c.length / std::max (0.05, end - c.startLine)); if (c.speed > 0) c.speed *= c.samplesPerLine / was;
}
void turnClip (Clip& c)
{
    even (c); auto d = std::make_shared<SampleData> (*c.sample); for (int ch = 0; ch < d->audio.getNumChannels(); ++ch) d->audio.reverse (ch, 0, d->length()); d->buildPeaks();
    d->name = d->name.endsWith (" backwards") ? d->name.dropLastCharacters (10) : d->name + " backwards"; c.offset = d->length() - c.offset - c.length; c.sample = d; std::swap (c.fadeIn, c.fadeOut);
}
void levelClip (Clip& c, float peak) { const int n = std::min (c.length, c.sample->length() - c.offset); if (n <= 0) return; if (const float m = c.sample->audio.getMagnitude (c.offset, n); m > 1.0e-5f) c.gain = juce::jlimit (0.0f, 16.0f, peak / m); }

static double linesPerSecond (const Song& s, int t) { return s.bpm * s.lpb / 60.0 * s.tracks[(size_t) t].twinRatio (s.bpm); }
double clipSpeed (const Clip& c, const Song& s, int t) { const double spl = c.warp ? c.length / std::max (1.0e-6, c.endLine() - c.startLine) : c.samplesPerLine; return spl * linesPerSecond (s, t) / c.sample->rate; }
void setClipSpeed (Clip& c, const Song& s, int t, double v) { even (c); v = juce::jlimit (0.05, 8.0, v); c.samplesPerLine = v * c.sample->rate / linesPerSecond (s, t); if (c.speed > 0) c.speed = v / s.tracks[(size_t) t].twinPart(); }
void clipToTrack (Clip& c, const Song& s, int from, int to)
{
    if (from == to) return; const double v = clipSpeed (c, s, from), a = linesPerSecond (s, from), b = linesPerSecond (s, to); if (std::abs (a / b - 1) > 1.0e-9) { even (c); c.samplesPerLine = v * c.sample->rate / b; } c.speed = 0; // counted again where it lands
}
SamplePtr clipSample (const Clip& c)
{
    auto d = std::make_shared<SampleData>(); d->rate = c.sample->rate; d->name = c.sample->name; const int n = std::max (0, std::min (c.length, c.sample->length() - c.offset)); d->audio.setSize (c.sample->audio.getNumChannels(), n);
    Clip whole = c; whole.offset = 0; for (int ch = 0; ch < d->audio.getNumChannels(); ++ch) { auto* to = d->audio.getWritePointer (ch); const auto* from = c.sample->audio.getReadPointer (ch, c.offset); for (int i = 0; i < n; ++i) to[i] = from[i] * clipGain (whole, i); }
    d->buildPeaks(); return d;
}
void changeClips (Pattern& p, const std::set<int>& ids, const std::function<void (Clip&, int)>& f) { for (int t = 0; t < kTracks; ++t) for (auto& c : p.tracks[(size_t) t].clips) if (ids.count (c.id)) { f (c, t); trimFades (c); } }
void takeClips (Pattern& p, const std::set<int>& ids) { for (auto& t : p.tracks) std::erase_if (t.clips, [&] (const Clip& c) { return ids.count (c.id) > 0; }); }
}
