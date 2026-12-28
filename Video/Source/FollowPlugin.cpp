#include "FollowPlugin.h"
namespace tv
{
void PitchFinder::prepare (double r) { down = std::max (1, juce::roundToInt (r / 12000)); rate = r / down; k = 1 - std::exp (-6.2832f * 1800 / (float) r); a = b = sum = 0; step = 0; }
void PitchFinder::put (const float* l, const float* r, int n)
{
    int p = at.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i) { float x = (l[i] + r[i]) * 0.5f; if (! std::isfinite (x)) x = 0; a += k * (x - a); b += k * (a - b); sum += b; if (++step >= down) { ring[(size_t) p].store (sum / (float) down, std::memory_order_relaxed); p = (p + 1) & (kRing - 1); sum = 0; step = 0; } } at.store (p, std::memory_order_release);
}
float PitchFinder::find (float& sure) // how little the sound differs from itself a moment earlier: least after one full wave (the YIN way)
{
    float x[kWindow + kLag], d[kLag + 1]; const int end = at.load (std::memory_order_acquire); float power = 0; for (int i = 0; i < kWindow + kLag; ++i) { x[i] = ring[(size_t) ((end - kWindow - kLag + i) & (kRing - 1))].load (std::memory_order_relaxed); power += x[i] * x[i]; } sure = 0; if (power < 1.0e-4f) return -1;
    float total = 0; d[0] = 1; for (int g = 1; g <= kLag; ++g) { float s = 0; const float *u = x + kLag, *v = x + kLag - g; for (int i = 0; i < kWindow; ++i) { const float e = u[i] - v[i]; s += e * e; } total += s; d[g] = total > 0 ? s * (float) g / total : 1; }
    int best = -1; for (int g = 7; g < kLag; ++g) if (d[g] < 0.15f) { while (g + 1 < kLag && d[g + 1] < d[g]) ++g; best = g; break; } if (best < 0) return -1; const float l = d[best - 1], m = d[best], h = d[best + 1], q = l - 2 * m + h, lag = (float) best + (std::abs (q) > 1.0e-9f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (l - h) / q) : 0); sure = 1 - m; return 69 + 12 * std::log2 ((float) rate.load() / lag / 440);
}
struct FollowInfo { const char* id; const char* name; float lo, hi, def, skew; const char* help; };
static const FollowInfo ks[FollowPlugin::kCount] = { { "track", "Send as", 0, kTracks - 1, 0, 1, "The letter this track has in the video synth. Give each track its own." }, { "gain", "Sensitivity", -24, 36, 6, 1, "Turn it up until the loud parts reach the top of the meter." }, { "attack", "Attack", 0.001f, 1, 0.005f, 3, "How fast loudness rises." }, { "release", "Release", 0.01f, 4, 0.2f, 3, "How fast loudness falls again." }, { "low", "Lowest note", 12, 108, 40, 1, "This note, and lower ones, are pitch 0%." }, { "high", "Highest note", 12, 108, 88, 1, "This note, and higher ones, are pitch 100%." }, { "glide", "Glide", 0, 2, 0.03f, 3, "How slowly pitch moves from one note to the next." } };
String FollowPlugin::valueText (int k, float v) { switch (k) { case kTrack: return "Track " + String::charToString ('A' + juce::roundToInt (v)); case kGain: return (v > 0 ? "+" : "") + String (v, 1) + " dB"; case kLow: case kHigh: return juce::MidiMessage::getMidiNoteName (juce::roundToInt (v), true, true, 4); default: return v < 1 ? String (juce::roundToInt (v * 1000)) + " ms" : String (v, 2) + " s"; } }
FollowPlugin::FollowPlugin() : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo()).withOutput ("Output", juce::AudioChannelSet::stereo())), juce::Thread ("track follower")
{
    for (int i = 0; i < kCount; ++i) { juce::NormalisableRange<float> r (ks[i].lo, ks[i].hi); if (ks[i].skew != 1) r.skew = 1 / ks[i].skew; if (i == kTrack || i == kLow || i == kHigh) r.interval = 1; addParameter (knobs[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID { ks[i].id, 1 }, ks[i].name, r, ks[i].def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float x, int) { return valueText (i, x); }))); } startThread();
}
void FollowPlugin::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    const int n = b.getNumSamples(); if (n < 1 || b.getNumChannels() < 1) return; const auto *l = b.getReadPointer (0), *r = b.getReadPointer (b.getNumChannels() > 1 ? 1 : 0); finder.put (l, r, n); const float up = 1 - std::exp (-1 / ((float) rate * knobs[kAttack]->get())), down = 1 - std::exp (-1 / ((float) rate * knobs[kRelease]->get())), g = juce::Decibels::decibelsToGain (knobs[kGain]->get());
    for (int i = 0; i < n; ++i) { const float x = std::max (std::abs (l[i]), std::abs (r[i])) * g; env += (x > env ? up : down) * ((std::isfinite (x) ? x : 0) - env); } if (env < 1.0e-6f) env = 0; loud = std::min (1.0f, env);
}
void FollowPlugin::run()
{
    float now = 0; int turn = 0; while (! threadShouldExit()) { if (turn++ % 2 == 0) { float sure = 0; const float n = loud > 0.01f ? finder.find (sure) : -1; note = n; } const float n = note; if (n >= 0) { const float lo = knobs[kLow]->get(), hi = std::max (lo + 1, knobs[kHigh]->get()), want = juce::jlimit (0.0f, 1.0f, (n - lo) / (hi - lo)), t = knobs[kGlide]->get(); now += (want - now) * (t < 0.002f ? 1 : 1 - std::exp (-0.01f / t * 2)); } pitch = now; link.write (juce::roundToInt (knobs[kTrack]->get()), loud, now); wait (10); } // between notes the pitch stays where it was
}
struct FollowEditor : juce::AudioProcessorEditor, juce::Timer
{
    FollowEditor (FollowPlugin& q) : AudioProcessorEditor (q), p (q) { setLookAndFeel (&look); for (int i = 0; i < FollowPlugin::kCount; ++i) { auto& d = dials[(size_t) i]; const auto& k = ks[i]; d.name = k.name; d.lo = k.lo; d.hi = k.hi; d.def = k.def; d.skew = k.skew; d.setTooltip (k.help); d.text = [i] (float v) { return FollowPlugin::valueText (i, v); }; d.onChange = [this, i] (float v, bool) { auto* a = p.knob (i); a->beginChangeGesture(); *a = v; a->endChangeGesture(); }; addAndMakeVisible (d); } setSize (380, 352); startTimerHz (30); }
    ~FollowEditor() override { setLookAndFeel (nullptr); } void resized() override { auto r = getLocalBounds().reduced (12); r.removeFromTop (134); for (auto& d : dials) d.setBounds (r.removeFromTop (27).withTrimmedBottom (2)); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); auto r = getLocalBounds().reduced (12); g.setColour (col::text); g.setFont (sans (15, true)); g.drawText ("Track " + String::charToString ('A' + juce::roundToInt (p.knob (0)->get())) + " moves the video synth", r.removeFromTop (22), juce::Justification::centredLeft); g.setColour (col::dim); g.setFont (sans (13)); g.drawFittedText ("The sound goes through unchanged. In the video synth, choose this track where you would choose an LFO's wave.", r.removeFromTop (38), juce::Justification::topLeft, 2, 1);
        auto bar = [&] (const String& n, float v, const String& t) { auto b = r.removeFromTop (26).withTrimmedBottom (5); g.setColour (col::text); g.setFont (sans (13)); g.drawText (n, b.removeFromLeft (70), juce::Justification::centredLeft); g.drawText (t, b.removeFromRight (50), juce::Justification::centredRight); b.removeFromRight (6); g.setColour (col::bg); g.fillRect (b); g.setColour (col::play); g.fillRect (b.withWidth ((int) ((float) b.getWidth() * v))); }; r.removeFromTop (6); bar ("Loudness", p.loud, String (juce::roundToInt (p.loud * 100)) + "%"); const float n = p.note; bar ("Pitch", p.pitch, n < 0 ? String ("-") : juce::MidiMessage::getMidiNoteName (juce::roundToInt (n), true, true, 4));
    }
    void timerCallback() override { plainDrawing (*this); for (int i = 0; i < FollowPlugin::kCount; ++i) if (const float v = p.knob (i)->get(); v != dials[(size_t) i].value) { dials[(size_t) i].value = v; dials[(size_t) i].repaint(); } repaint (0, 0, getWidth(), 146); }
    FollowPlugin& p; Look look; std::array<Dial, FollowPlugin::kCount> dials; juce::TooltipWindow tips { this, 600 };
};
juce::AudioProcessorEditor* FollowPlugin::createEditor() { return new FollowEditor (*this); }
} // namespace tv
