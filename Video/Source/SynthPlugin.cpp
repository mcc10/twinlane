#include "SynthPlugin.h"
namespace tv
{
struct KI { const char* id; const char* name; float lo, hi, def, skew; };
static const KI ks[SynthPlugin::kCount] = { { "shape", "Shape", 0, (float) kShapes - 1, sTunnel, 1 }, { "fx", "Shapes across", 0, 24, 3, 2 }, { "fy", "Shapes down", 0, 24, 3, 2 }, { "warp", "Warp", 0, 2, 0.5f, 1 }, { "hue", "Colour", 0, 1, 0.55f, 1 }, { "spread", "Colour spread", 0, 2, 0.4f, 1 }, { "rate", "Rate", -4, 4, 0.25f, 1 }, { "release", "Release", 0.02f, 8, 0.5f, 3 }, { "fold", "Fold", 1, 8, 1, 1 }, { "mirror", "Mirrors", 1, 12, 1, 1 }, { "pixel", "Pixels", 0, 1, 0, 1 }, { "sat", "Colour depth", 0, 1, 0.9f, 1 }, { "light", "Light", 0, 2, 1, 1 }, { "attack", "Attack", 0.001f, 4, 0.01f, 3 }, { "notes", "Notes play it", 0, 1, 1, 1 }, { "channel", "Channel", 1, 8, 1, 1 } };
String SynthPlugin::valueText (int k, float x)
{
    switch (k) { case kShape: return shapeNames[juce::jlimit (0, kShapes - 1, juce::roundToInt (x))]; case kMirrorK: case kChannelK: return String (juce::roundToInt (x)); case kNotesK: return x > 0.5f ? "On" : "Off, always on"; case kReleaseK: case kAttackK: return x < 1 ? String (juce::roundToInt (x * 1000)) + " ms" : String (x, 2) + " s"; case kRateK: return String (x, 2) + " a beat"; case kFoldK: return String (x, 2) + "x"; case kFx: case kFy: return String (x, 2); default: return String (juce::roundToInt (x * 100)) + "%"; }
}
SynthPlugin::SynthPlugin() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo()))
{
    for (int i = 0; i < kCount; ++i) { juce::NormalisableRange<float> r (ks[i].lo, ks[i].hi); if (ks[i].skew != 1) r.skew = 1 / ks[i].skew; if (i == kShape || i == kMirrorK || i == kChannelK || i == kNotesK) r.interval = 1; addParameter (knobs[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID { ks[i].id, 1 }, ks[i].name, r, ks[i].def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float x, int) { return valueText (i, x); }))); } for (auto& p : pitch) p = 60; startTimerHz (60);
}
void SynthPlugin::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m)
{
    const int n = b.getNumSamples(); b.clear(); keys.processNextMidiBuffer (m, 0, n, true);
    for (const auto e : m)
    {
        const auto x = e.getMessage(); if (x.isNoteOn()) { auto* o = &v[0]; for (auto& q : v) if (q.note == x.getNoteNumber()) { o = &q; break; } else if ((! q.held && o->held) || (q.held == o->held && (q.held ? q.age < o->age : q.env < o->env))) o = &q; *o = { x.getNoteNumber(), true, o->note == x.getNoteNumber() ? o->env : 0, x.getFloatVelocity(), ++count }; } else if (x.isNoteOff()) { for (auto& q : v) if (q.note == x.getNoteNumber()) q.held = false; } else if (x.isAllNotesOff() || x.isAllSoundOff()) for (auto& q : v) q.held = false;
    }
    double bpm = 120; if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto t = p->getBpm(); t && *t > 0) bpm = *t; phase = std::fmod (phase + n / rate * bpm / 60 * knobs[kRateK]->get(), 1000.0); const float up = (float) (n / rate) / knobs[kAttackK]->get(), down = std::exp (-(float) (n / rate) * 4 / knobs[kReleaseK]->get());
    for (size_t i = 0; i < 4; ++i) { auto& q = v[i]; if (q.held) q.env = std::min (1.0f, q.env + up); else q.env *= down; if (q.env < 0.002f && ! q.held) { q.env = 0; } level[i] = q.env * (0.25f + 0.75f * q.vel); if (q.note >= 0) pitch[i] = (float) q.note; } m.clear();
}
SynthState SynthPlugin::state() const
{
    SynthState s; auto k = [this] (int i) { return knobs[(size_t) i]->get(); }; s.shape = k (kShape); s.fx = k (kFx); s.fy = k (kFy); s.warp = k (kWarpK); s.phase = (float) phase.load(); s.hue = k (kHueK); s.spread = k (kSpreadK); s.sat = k (kSatK); s.fold = k (kFoldK); s.mirror = k (kMirrorK); s.pixel = k (kPixelK); s.light = k (kLightK); if (k (kNotesK) < 0.5f) return s;
    s.voices = 4; for (size_t i = 0; i < 4; ++i) { const float p = pitch[i] - 60; s.voice[i] = { level[i], std::exp2 (p / 24), p / 12 }; } return s; // an octave goes once around the colours; two octaves make the shapes twice as many
}
void SynthPlugin::timerCallback() { link.write (juce::roundToInt (knobs[kChannelK]->get()) - 1, state()); }

struct SynthEditor : juce::AudioProcessorEditor, juce::Timer
{
    struct Pic : juce::Component { juce::Image i; void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); if (i.isValid()) g.drawImage (i, getLocalBounds().toFloat()); } };
    SynthEditor (SynthPlugin& q) : AudioProcessorEditor (q), p (q), piano (q.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&look); addAndMakeVisible (pic); for (int i = 0; i < SynthPlugin::kCount; ++i) { auto& d = dials[(size_t) i]; const auto& k = ks[i]; d.name = k.name; d.lo = k.lo; d.hi = k.hi; d.def = k.def; d.skew = k.skew; d.text = [i] (float v) { return SynthPlugin::valueText (i, v); }; d.onChange = [this, i] (float v, bool) { auto* a = p.knob (i); a->beginChangeGesture(); *a = v; a->endChangeGesture(); }; addAndMakeVisible (d); } addAndMakeVisible (piano); piano.setAvailableRange (36, 96); setResizable (true, true); setResizeLimits (640, 420, 2400, 1600); setSize (860, 520); startTimerHz (30);
    }
    ~SynthEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics& g) override { g.fillAll (col::panel); }
    void resized() override { auto r = getLocalBounds(); auto bottom = r.removeFromBottom (64); piano.setBounds (bottom.reduced (6, 4)); piano.setKeyWidth ((float) piano.getWidth() / 36.0f); auto k = r.removeFromRight (290).reduced (8, 6); const int h = std::min (28, k.getHeight() / SynthPlugin::kCount); for (auto& d : dials) d.setBounds (k.removeFromTop (h).withTrimmedBottom (2)); pic.setBounds (r.reduced (6)); }
    void timerCallback() override { plainDrawing (*this); Frame f (std::max (16, std::min (640, pic.getWidth())), std::max (16, std::min (640, pic.getWidth()) * std::max (1, pic.getHeight()) / std::max (1, pic.getWidth()))); drawSynth (f, p.state(), {}, *pool); pic.i = toImage (f); pic.repaint(); for (int i = 0; i < SynthPlugin::kCount; ++i) if (const float v = p.knob (i)->get(); v != dials[(size_t) i].value) { dials[(size_t) i].value = v; dials[(size_t) i].repaint(); } }
    SynthPlugin& p; Look look; Pic pic; std::array<Dial, SynthPlugin::kCount> dials; juce::MidiKeyboardComponent piano; juce::SharedResourcePointer<Pool> pool;
};
juce::AudioProcessorEditor* SynthPlugin::createEditor() { return new SynthEditor (*this); }
} // namespace tv
