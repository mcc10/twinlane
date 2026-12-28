#include "SynthPlugin.h"
namespace tv
{
struct KI { const char* id; const char* name; float lo, hi, def, skew; const char* help; };
static const KI ks[SynthPlugin::kCount] = { { "shape", "Shape", 0, (float) kShapes - 1, sTunnel, 1, "The kind of picture." }, { "fx", "Shapes across", 0, 24, 3, 2, "How many shapes fit across." }, { "fy", "Shapes down", 0, 24, 3, 2, "How many shapes fit down, or how many spokes there are around the middle." }, { "warp", "Warp", 0, 2, 0.5f, 1, "Bends the shapes." }, { "hue", "Colour", 0, 1, 0.55f, 1, "The colour it starts from. Higher notes move on from here: an octave goes once around the colours." }, { "spread", "Colour spread", 0, 2, 0.4f, 1, "How many different colours it has." }, { "rate", "Rate", -4, 4, 0.25f, 1, "How fast it moves, in turns a beat. Below 0 it goes the other way." }, { "release", "Release", 0.02f, 8, 0.5f, 3, "How long a note's picture takes to go dark." }, { "fold", "Fold", 1, 8, 1, 1, "Folds the shapes over themselves, for more and finer lines." }, { "mirror", "Mirrors", 1, 12, 1, 1, "Copies it around the middle, as a kaleidoscope does." }, { "pixel", "Pixels", 0, 1, 0, 1, "Turns it into big blocks." }, { "sat", "Colour depth", 0, 1, 0.9f, 1, "How strong the colours are. 0% is black and white." }, { "light", "Light", 0, 2, 1, 1, "How bright it is." }, { "attack", "Attack", 0.001f, 4, 0.01f, 3, "How long a note's picture takes to appear." }, { "notes", "Notes play it", 0, 1, 1, 1, "On: only notes show the picture. Off: it is always there." }, { "channel", "Channel", 1, 8, 1, 1, "A Synth clip in Twinlane Video shows this picture when its Played by is set to the same channel." } };
static const int kTargets[] = { -1, SynthPlugin::kShape, SynthPlugin::kFx, SynthPlugin::kFy, SynthPlugin::kWarpK, SynthPlugin::kHueK, SynthPlugin::kSpreadK, SynthPlugin::kRateK, SynthPlugin::kFoldK, SynthPlugin::kMirrorK, SynthPlugin::kPixelK, SynthPlugin::kSatK, SynthPlugin::kLightK, SynthPlugin::amountOf (0), SynthPlugin::speedOf (0), SynthPlugin::amountOf (1), SynthPlugin::speedOf (1), SynthPlugin::amountOf (2), SynthPlugin::speedOf (2), SynthPlugin::amountOf (3), SynthPlugin::speedOf (3) };
constexpr int kHowMany = (int) (sizeof kTargets / sizeof kTargets[0]); int SynthPlugin::target (float v) { return kTargets[juce::jlimit (0, kHowMany - 1, juce::roundToInt (v))]; }
static const KI lk[SynthPlugin::kLfoKnobs] = { { "target", "Moves", 0, kHowMany - 1, 0, 1, "What this one moves. Off: nothing." }, { "wave", "With", 0, kSources - 1, wSine, 1, "An LFO's wave, or a track that Twinlane Video Follow is on: how loud it is, or which note it plays." }, { "every", "Every", 0, kLfoTimes - 1, 7, 1, "How long one turn of the wave takes. Tracks do not use this." }, { "amount", "Amount", -1, 1, 0.5f, 1, "How far it moves the setting. Below 0 it goes the other way." }, { "phase", "Starts at", 0, 1, 0, 1, "Where in the wave the song's first beat is. Tracks do not use this." } };
String SynthPlugin::valueText (int k, float x)
{
    if (k >= kCount) switch ((k - kCount) % kLfoKnobs) { case 0: { const int t = target (x); return t < 0 ? String ("Off") : t >= kAll ? "LFO " + String ((t - kAll) / 2 + 1) + ((t - kAll) & 1 ? " speed" : " amount") : String (ks[t].name); } case 1: return sourceName (juce::roundToInt (x)); case 2: return beatsText (lfoTimes[juce::jlimit (0, kLfoTimes - 1, juce::roundToInt (x))]); default: return String (juce::roundToInt (x * 100)) + "%"; }
    switch (k) { case kShape: return shapeNames[juce::jlimit (0, kShapes - 1, juce::roundToInt (x))]; case kMirrorK: case kChannelK: return String (juce::roundToInt (x)); case kNotesK: return x > 0.5f ? "On" : "Off, always on"; case kReleaseK: case kAttackK: return x < 1 ? String (juce::roundToInt (x * 1000)) + " ms" : String (x, 2) + " s"; case kRateK: return String (x, 2) + " a beat"; case kFoldK: return String (x, 2) + "x"; case kFx: case kFy: return String (x, 2); default: return String (juce::roundToInt (x * 100)) + "%"; }
}
SynthPlugin::SynthPlugin() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo()))
{
    for (int i = 0; i < kCount; ++i) { juce::NormalisableRange<float> r (ks[i].lo, ks[i].hi); if (ks[i].skew != 1) r.skew = 1 / ks[i].skew; if (i == kShape || i == kMirrorK || i == kChannelK || i == kNotesK) r.interval = 1; addParameter (knobs[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID { ks[i].id, 1 }, ks[i].name, r, ks[i].def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float x, int) { return valueText (i, x); }))); }
    for (int l = 0; l < kLfos; ++l) for (int i = 0; i < kLfoKnobs; ++i) { const int k = kCount + l * kLfoKnobs + i; juce::NormalisableRange<float> r (lk[i].lo, lk[i].hi); if (i < 3) r.interval = 1; addParameter (knobs[(size_t) k] = new juce::AudioParameterFloat (juce::ParameterID { "lfo" + String (l + 1) + lk[i].id, 1 }, "LFO " + String (l + 1) + " " + String (lk[i].name).toLowerCase(), r, lk[i].def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([k] (float x, int) { return valueText (k, x); }))); }
    for (auto& p : pitch) p = 60; startTimerHz (60);
}
float SynthPlugin::lfoValue (int l, unsigned busy) const
{
    auto g = [&] (int i) { return knobs[(size_t) (kCount + l * kLfoKnobs + i)]->get(); }; busy |= 1u << l; const float a = juce::jlimit (-1.0f, 1.0f, g (3) + lfoOn (amountOf (l), busy)); const int w = juce::roundToInt (g (1)); return a * (w >= kWaves ? follow[(size_t) (w - kWaves)] * 2 : waveAt (w, beat / lfoTimes[juce::jlimit (0, kLfoTimes - 1, juce::roundToInt (g (2)))] + ahead[(size_t) l] + g (4), l));
}
float SynthPlugin::lfoOn (int t, unsigned busy) const { float v = 0; for (int l = 0; l < kLfos; ++l) if (! (busy >> l & 1u) && target (knobs[(size_t) (kCount + l * kLfoKnobs)]->get()) == t) v += lfoValue (l, busy); return v; } // busy: those being worked out, so that a ring of LFOs ends
float SynthPlugin::value (int k) const { const float v = knobs[(size_t) k]->get(), m = lfoOn (k, 0); return m == 0 ? v : k == kHueK ? v + m * 0.5f - std::floor (v + m * 0.5f) : juce::jlimit (ks[k].lo, ks[k].hi, v + m * (ks[k].hi - ks[k].lo) * 0.5f); }
void SynthPlugin::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m)
{
    const int n = b.getNumSamples(); b.clear(); keys.processNextMidiBuffer (m, 0, n, true);
    for (const auto e : m)
    {
        const auto x = e.getMessage(); if (x.isNoteOn()) { auto* o = &v[0]; for (auto& q : v) if (q.note == x.getNoteNumber()) { o = &q; break; } else if ((! q.held && o->held) || (q.held == o->held && (q.held ? q.age < o->age : q.env < o->env))) o = &q; *o = { x.getNoteNumber(), true, o->note == x.getNoteNumber() ? o->env : 0, x.getFloatVelocity(), ++count }; } else if (x.isNoteOff()) { for (auto& q : v) if (q.note == x.getNoteNumber()) q.held = false; } else if (x.isAllNotesOff() || x.isAllSoundOff()) for (auto& q : v) q.held = false;
    }
    double bpm = 120; bool placed = false; if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) { if (const auto t = p->getBpm(); t && *t > 0) bpm = *t; if (const auto q = p->getPpqPosition(); q && p->getIsPlaying()) { beat = *q; placed = true; } } if (! placed) beat = beat + n / rate * bpm / 60; for (int l = 0; l < kLfos; ++l) { bool bent = false; for (int j = 0; j < kLfos; ++j) bent |= target (knobs[(size_t) (kCount + j * kLfoKnobs)]->get()) == speedOf (l); if (! bent) ahead[(size_t) l] = 0; else ahead[(size_t) l] = std::fmod (ahead[(size_t) l] + n / rate * bpm / 60 / lfoTimes[juce::jlimit (0, kLfoTimes - 1, juce::roundToInt (knobs[(size_t) (kCount + l * kLfoKnobs + 2)]->get()))] * (std::exp2 (3 * juce::jlimit (-2.0f, 2.0f, lfoOn (speedOf (l), 0))) - 1), 100000.0); }
    phase = std::fmod (phase + n / rate * bpm / 60 * value (kRateK), 1000.0); const float up = (float) (n / rate) / knobs[kAttackK]->get(), down = std::exp (-(float) (n / rate) * 4 / knobs[kReleaseK]->get());
    for (size_t i = 0; i < 4; ++i) { auto& q = v[i]; if (q.held) q.env = std::min (1.0f, q.env + up); else q.env *= down; if (q.env < 0.002f && ! q.held) { q.env = 0; } level[i] = q.env * (0.25f + 0.75f * q.vel); if (q.note >= 0) pitch[i] = (float) q.note; } m.clear();
}
SynthState SynthPlugin::state() const
{
    SynthState s; auto k = [this] (int i) { return i <= kLightK && i != kReleaseK ? value (i) : knobs[(size_t) i]->get(); }; s.shape = k (kShape); s.fx = k (kFx); s.fy = k (kFy); s.warp = k (kWarpK); s.phase = (float) phase.load(); s.hue = k (kHueK); s.spread = k (kSpreadK); s.sat = k (kSatK); s.fold = k (kFoldK); s.mirror = k (kMirrorK); s.pixel = k (kPixelK); s.light = k (kLightK); if (k (kNotesK) < 0.5f) return s;
    s.voices = 4; for (size_t i = 0; i < 4; ++i) { const float p = pitch[i] - 60; s.voice[i] = { level[i], std::exp2 (p / 24), p / 12 }; } return s; // an octave goes once around the colours; two octaves make the shapes twice as many
}
void SynthPlugin::timerCallback() { followLink.read (heard); for (size_t i = 0; i < follow.size(); ++i) follow[i] = heard.v[i]; link.write (juce::roundToInt (knobs[kChannelK]->get()) - 1, state()); }

struct SynthEditor : juce::AudioProcessorEditor, juce::Timer
{
    struct Pic : juce::Component { juce::Image i; void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); if (i.isValid()) g.drawImage (i, getLocalBounds().toFloat()); } };
    SynthEditor (SynthPlugin& q) : AudioProcessorEditor (q), p (q), piano (q.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&look); addAndMakeVisible (pic); for (int i = 0; i < SynthPlugin::kAll; ++i)
        {
            const bool lfo = i >= SynthPlugin::kCount; const auto& k = lfo ? lk[(i - SynthPlugin::kCount) % SynthPlugin::kLfoKnobs] : ks[i]; auto change = [this, i] (float v) { auto* a = p.knob (i); a->beginChangeGesture(); *a = v; a->endChangeGesture(); };
            if (lfo && (i - SynthPlugin::kCount) % SynthPlugin::kLfoKnobs < 3) { auto c = std::make_unique<Choice>(); c->name = k.name; c->setTooltip (k.help); const int part = (i - SynthPlugin::kCount) % SynthPlugin::kLfoKnobs; c->fill = [this, i, part, change, k] (juce::PopupMenu& m) { const int now = juce::roundToInt (p.knob (i)->get()); Follow f; followLink.read (f); for (int v = 0; v <= (int) k.hi; ++v) { if (part == 1 && v == kWaves) { m.addSeparator(); m.addSectionHeader ("Tracks with Twinlane Video Follow"); } String t = SynthPlugin::valueText (i, (float) v); if (part == 1 && v >= kWaves && (f.here >> ((v - kWaves) / 2) & 1u)) t << "   (on now)"; const bool self = part == 0 && SynthPlugin::target ((float) v) >= SynthPlugin::kAll && (SynthPlugin::target ((float) v) - SynthPlugin::kAll) / 2 == (i - SynthPlugin::kCount) / SynthPlugin::kLfoKnobs; m.addItem (t, ! self, v == now, [change, v] { change ((float) v); }); } }; addAndMakeVisible (*c); all.push_back (std::move (c)); continue; }
            auto d = std::make_unique<Dial>(); d->name = k.name; d->lo = k.lo; d->hi = k.hi; d->def = k.def; d->skew = k.skew; d->setTooltip (k.help); d->text = [i] (float v) { return SynthPlugin::valueText (i, v); }; d->onChange = [change] (float v, bool) { change (v); }; addAndMakeVisible (*d); all.push_back (std::move (d));
        }
        addAndMakeVisible (helpB); helpB.onClick = [this] { openHelp (help, "The Video Synth plug-in"); }; addAndMakeVisible (piano); piano.setAvailableRange (36, 96); piano.setOctaveForMiddleC (4); setResizable (true, true); setResizeLimits (900, 560, 2400, 1600); setSize (1120, 620); startTimerHz (30);
    }
    ~SynthEditor() override { help.reset(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); g.setFont (sans (13, true)); for (int l = 0; l < SynthPlugin::kLfos; ++l) { const bool on = SynthPlugin::target (p.knob (SynthPlugin::kCount + l * SynthPlugin::kLfoKnobs)->get()) >= 0; g.setColour (on ? col::blue : col::dim); g.drawText ("LFO " + String (l + 1), heads[(size_t) l], juce::Justification::centredLeft); } }
    void resized() override
    {
        auto r = getLocalBounds(); auto bottom = r.removeFromBottom (64); piano.setBounds (bottom.reduced (6, 4)); piano.setKeyWidth ((float) piano.getWidth() / 36.0f); auto m = r.removeFromRight (262).reduced (6, 6), k = r.removeFromRight (262).reduced (6, 6); helpB.setBounds (k.removeFromBottom (26)); k.removeFromBottom (4); const int h = std::min (30, k.getHeight() / SynthPlugin::kCount), g = std::min (30, m.getHeight() / (SynthPlugin::kLfos * (SynthPlugin::kLfoKnobs + 1)));
        for (int i = 0; i < SynthPlugin::kCount; ++i) all[(size_t) i]->setBounds (k.removeFromTop (h).withTrimmedBottom (2)); for (int l = 0; l < SynthPlugin::kLfos; ++l) { heads[(size_t) l] = m.removeFromTop (g); for (int i = 0; i < SynthPlugin::kLfoKnobs; ++i) all[(size_t) (SynthPlugin::kCount + l * SynthPlugin::kLfoKnobs + i)]->setBounds (m.removeFromTop (g).withTrimmedBottom (2)); } pic.setBounds (r.reduced (6));
    }
    void timerCallback() override
    {
        plainDrawing (*this); Frame f (std::max (16, std::min (640, pic.getWidth())), std::max (16, std::min (640, pic.getWidth()) * std::max (1, pic.getHeight()) / std::max (1, pic.getWidth()))); drawSynth (f, p.state(), {}, *pool); pic.i = toImage (f); pic.repaint();
        for (int i = 0; i < SynthPlugin::kAll; ++i) { const float v = p.knob (i)->get(); if (auto* d = dynamic_cast<Dial*> (all[(size_t) i].get())) { const int part = (i - SynthPlugin::kCount) % SynthPlugin::kLfoKnobs, l = (i - SynthPlugin::kCount) / SynthPlugin::kLfoKnobs; const float q = i < SynthPlugin::kCount ? p.value (i) : part == 3 ? juce::jlimit (-1.0f, 1.0f, v + p.lfoOn (SynthPlugin::amountOf (l), 1u << l)) : v; if (v != d->value || q != d->live) { d->value = v; d->live = q; d->repaint(); } } else if (auto* c = dynamic_cast<Choice*> (all[(size_t) i].get())) if (const auto t = SynthPlugin::valueText (i, v); t != c->value) { c->value = t; c->repaint(); for (auto& h : heads) repaint (h); } }
    }
    SynthPlugin& p; Look look; Pic pic; std::vector<std::unique_ptr<juce::Component>> all; std::array<juce::Rectangle<int>, SynthPlugin::kLfos> heads; Btn helpB { "Help" }; std::unique_ptr<HelpWindow> help; FollowLink followLink; juce::MidiKeyboardComponent piano; juce::SharedResourcePointer<Pool> pool; juce::TooltipWindow tips { this, 600 };
};
juce::AudioProcessorEditor* SynthPlugin::createEditor() { return new SynthEditor (*this); }
} // namespace tv
