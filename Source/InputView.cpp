#include "Editor.h"
#include "Generators.h"
#include <juce_audio_plugin_client/juce_audio_plugin_client.h>
#if JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif
using namespace tl; using juce::String; using juce::StringArray; using juce::Rectangle; using juce::PopupMenu;

// Which of the device's inputs the guitar is on. An interface may have many, an Elektron in Overbridge mode a dozen, and the program listens to two.
int loudestInput (const std::vector<float>& levels) // the input that is clearly the loudest, or -1 when nothing comes in. Among equals the last: a synth's own mix comes first, its inputs after it
{
    float most = 0; for (float v : levels) most = std::max (most, v); if (most < 0.002f) return -1; int at = -1; for (size_t i = 0; i < levels.size(); ++i) if (levels[i] > most * 0.6f) at = (int) i;
    if (at % 2 == 1 && levels[(size_t) at - 1] > most * 0.6f) --at; return at; // both sides of a pair: its first
}

struct InputView : juce::Component, private juce::Timer, private juce::AudioIODeviceCallback
{
    explicit InputView (Processor& q) : p (q)
    {
        for (auto* b : { &device, &find, &hear, &more }) addAndMakeVisible (b); device.setTooltip ("Where the sound comes in"); find.setTooltip ("Play for three seconds. It listens on every input and takes the one with your guitar"); hear.setTooltip ("The same as hear in on the channel. Headphones, if you use a microphone"); more.setTooltip ("Speed, buffer and output");
        device.onClick = [this] { deviceMenu(); }; find.onClick = [this] { if (narrow) { const auto was = chosen; open(); chosen = was; } std::fill (peak.begin(), peak.end(), 0.0f); looking = 90; said = "Play now..."; repaint(); }; hear.onClick = [this] { auto& m = p.engine.monitor[(size_t) p.ui.track]; m = ! m; p.sendChangeMessage(); };
        more.onClick = [this] {
           #if JucePlugin_Build_Standalone
            if (auto* h = holder()) h->showAudioSettingsDialog();
           #endif
        };
        open(); setSize (560, 470); startTimerHz (30);
    }
    ~InputView() override { stopTimer(); close(); }
   #if JucePlugin_Build_Standalone
    juce::StandalonePluginHolder* holder() const { return p.wrapperType == juce::AudioProcessor::wrapperType_Standalone ? juce::StandalonePluginHolder::getInstance() : nullptr; }
    juce::AudioDeviceManager* manager() const { auto* h = holder(); return h ? &h->deviceManager : nullptr; }
   #else
    juce::AudioDeviceManager* manager() const { return nullptr; }
   #endif
    void open() // all the inputs at once, only while this window is there
    {
        auto* m = manager(); if (m == nullptr) return; auto s = m->getAudioDeviceSetup(); narrow = false; offset = 0; if (auto* d = m->getCurrentAudioDevice()) { names = d->getInputChannelNames(); chosen = d->getActiveInputChannels(); } else { names.clear(); chosen.clear(); }
        if (chosen.isZero() && ! names.isEmpty()) chosen.setRange (0, std::min (2, names.size()), true);
        if (names.size() > 2) { s.useDefaultInputChannels = false; s.inputChannels.clear(); s.inputChannels.setRange (0, names.size(), true); const auto e = m->setAudioDeviceSetup (s, false); if (e.isNotEmpty()) said = e; } levels.assign ((size_t) names.size(), 0); peak = levels; for (auto& x : in) x = 0; if (! listening) { m->addAudioCallback (this); listening = true; }
    }
    void close() { auto* m = manager(); if (m == nullptr) return; if (listening) m->removeAudioCallback (this); listening = false; if (names.size() > 2 && ! narrow && ! chosen.isZero()) { auto s = m->getAudioDeviceSetup(); s.useDefaultInputChannels = false; s.inputChannels = chosen; m->setAudioDeviceSetup (s, true); } }
    void take (int k)
    {
        if (k < 0 || k >= names.size()) return; const int a = k / 2 * 2, b = std::min (a + 1, names.size() - 1); chosen.clear(); chosen.setBit (a); chosen.setBit (b); const bool lone = b != a && peak[(size_t) (k == a ? b : a)] < peak[(size_t) k] * 0.3f; p.inputMode = b == a ? 0 : lone ? (k == a ? 1 : 2) : 0; settings().setValue ("inputMode", p.inputMode.load());
        if (! p.ui.master) p.engine.monitor[(size_t) p.ui.track] = true; said = names[k] + " it is" + (p.ui.master ? String() : ", and you hear it on " + p.song().tracks[(size_t) p.ui.track].name) + ". It is kept when you close this window"; if (names.size() > 2) { auto* m = manager(); if (m != nullptr) { m->removeAudioCallback (this); offset = a; auto s = m->getAudioDeviceSetup(); s.useDefaultInputChannels = false; s.inputChannels = chosen; m->setAudioDeviceSetup (s, true); m->addAudioCallback (this); } narrow = true; } p.sendChangeMessage(); repaint();
    }
    void deviceMenu()
    {
        auto* m = manager(); PopupMenu menu; if (m == nullptr) return; const auto now = m->getAudioDeviceSetup().inputDeviceName; for (auto* t : m->getAvailableDeviceTypes()) { t->scanForDevices(); PopupMenu sub; const auto type = t->getTypeName(); for (auto& n : t->getDeviceNames (true)) sub.addItem (n, true, n == now && type == m->getCurrentAudioDeviceType(), [this, n, type] { change (type, n); }); menu.addSubMenu (type, sub, sub.getNumItems() > 0); } menu.showMenuAsync (PopupMenu::Options().withTargetComponent (device));
    }
    void change (const String& type, const String& name)
    {
        auto* m = manager(); if (m == nullptr) return; if (listening) m->removeAudioCallback (this); listening = false; if (m->getCurrentAudioDeviceType() != type) m->setCurrentAudioDeviceType (type, true); auto s = m->getAudioDeviceSetup(); s.inputDeviceName = name; if (m->getCurrentDeviceTypeObject() != nullptr && ! m->getCurrentDeviceTypeObject()->hasSeparateInputsAndOutputs()) s.outputDeviceName = name; s.useDefaultInputChannels = true; const auto e = m->setAudioDeviceSetup (s, true); said = e.isNotEmpty() ? name + " would not open: " + e + ". Close other programs that use it, SuperCollider and a DAW too" : String(); open(); repaint();
    }
    void audioDeviceIOCallbackWithContext (const float* const* x, int n, float* const* out, int outs, int count, const juce::AudioIODeviceCallbackContext&) override
    {
        for (int c = 0; c < std::min (n, (int) in.size()); ++c) if (x[c] != nullptr) if (const size_t k = (size_t) (c + offset); k < in.size()) { const auto r = juce::FloatVectorOperations::findMinAndMax (x[c], count); const float v = std::max (std::abs (r.getStart()), std::abs (r.getEnd())); if (v > in[k].load()) in[k] = v; } for (int c = 0; c < outs; ++c) if (out[c] != nullptr) std::fill_n (out[c], count, 0.0f);
    }
    void audioDeviceAboutToStart (juce::AudioIODevice*) override {} void audioDeviceStopped() override {}
    void timerCallback() override
    {
        for (size_t i = 0; i < levels.size() && i < in.size(); ++i) { const float v = in[i].exchange (0); levels[i] = std::max (v, levels[i] * 0.85f); peak[i] = std::max (peak[i], v); }
        if (looking > 0 && --looking == 0) { const int k = loudestInput (peak); if (k < 0) said = "Nothing came in on any input. Is the guitar turned up, is a pedal muted, bypassed or without power, is the cable in, and is the device's input level up? On a Digitone, also look at the external input in its mixer. Windows can block it too: Settings > Privacy & security > Microphone > desktop apps"; else take (k); }
        auto* m = manager(); auto* d = m ? m->getCurrentAudioDevice() : nullptr; device.setButtonText (m == nullptr ? String ("Your DAW brings the input") : d == nullptr ? String ("No device: choose one") : m->getAudioDeviceSetup().inputDeviceName.isEmpty() ? String ("No input: choose one") : m->getAudioDeviceSetup().inputDeviceName); device.setEnabled (m != nullptr); find.setEnabled (m != nullptr && names.size() > 0 && looking == 0); find.setButtonText (looking > 0 ? "Listening... " + String (looking / 30 + 1) : "Find my guitar"); more.setEnabled (m != nullptr); hear.setEnabled (! p.ui.master); hear.setToggleState (! p.ui.master && p.engine.monitor[(size_t) p.ui.track], juce::dontSendNotification); repaint();
    }
    Rectangle<int> rowAt (int i) const { const int h = juce::jlimit (12, 26, list.getHeight() / std::max (1, names.size())); return { list.getX(), list.getY() + i * h, list.getWidth(), h - 2 }; }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < names.size(); ++i) if (rowAt (i).contains (e.getPosition())) return take (i); }
    void resized() override { auto r = getLocalBounds().reduced (12, 10); auto a = r.removeFromTop (30); more.setBounds (a.removeFromRight (110)); a.removeFromRight (5); device.setBounds (a); r.removeFromTop (6); a = r.removeFromTop (34); find.setBounds (a.removeFromLeft (190)); a.removeFromLeft (6); hear.setBounds (a.removeFromLeft (190)); r.removeFromTop (6); note = r.removeFromTop (58); foot = r.removeFromBottom (22); list = r.reduced (0, 4); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::panel); g.setFont (sans (14)); g.setColour (col::text); String t = said; if (t.isEmpty()) t = manager() == nullptr ? "Inside a DAW, Twinlane hears what the DAW sends it. Put your guitar on this track's input there, or on the sidechain, and turn on hear in here." : names.isEmpty() ? "This device has no inputs. Choose another above." : "Press Find my guitar and play. Or click an input below when you see it move."; g.drawFittedText (t, note, juce::Justification::centredLeft, 3, 0.85f);
        for (int i = 0; i < names.size() && i < (int) levels.size(); ++i) { auto r = rowAt (i); g.setColour (col::bg); g.fillRect (r); if (chosen[i]) { g.setColour (col::play); g.fillRect (r.removeFromLeft (4)); } auto bar = r.withTrimmedLeft (190).reduced (4, 3); const float db = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (levels[(size_t) i], -60.0f) + 60) / 60); g.setColour (levels[(size_t) i] > 0.98f ? col::rec : col::audio); g.fillRect (bar.withWidth ((int) (db * (float) bar.getWidth()))); g.setColour (chosen[i] ? juce::Colours::white : col::text); g.setFont (sans (13, chosen[i])); g.drawText (String (i + 1) + "  " + names[i], r.withWidth (190).withTrimmedLeft (8), juce::Justification::centredLeft); }
        if (names.size() > 0) { g.setFont (sans (13)); g.setColour (col::dim); g.drawText (narrow ? "Twinlane listens to the marked pair. Press Find my guitar to look at all of them again" : names.size() > 2 ? "The marked pair is what Twinlane listens to. It hears the first two while you look at all of them" : "", foot, juce::Justification::centredLeft); }
    }
    Processor& p; Btn device { "" }, find { "Find my guitar", col::rec }, hear { "Hear it on this channel" }, more { "Settings..." }; Rectangle<int> note, list, foot; StringArray names; juce::BigInteger chosen; std::vector<float> levels, peak; std::array<std::atomic<float>, 64> in {}; String said; std::atomic<int> offset { 0 }; int looking = 0; bool listening = false, narrow = false; /* narrow: only the chosen pair is open */
};
juce::Component* makeInputView (Processor& p) { return new InputView (p); }

PopupMenu guitarRulesMenu (Processor& p) // for the notes that are found in a guitar
{
    PopupMenu m, keys, scales; const auto r = p.guitarRules(); auto* q = &p; auto set = [q] (std::function<void (GuitarRules&)> f) { return [q, f] { auto x = q->guitarRules(); f (x); q->setGuitarRules (x); }; };
    m.addItem ("Leave out what no hand can play", true, r.hand, set ([] (GuitarRules& x) { x.hand = ! x.hand; })); m.addSeparator(); keys.addItem ("No key: every note stays", true, r.key < 0, set ([] (GuitarRules& x) { x.key = -1; })); keys.addSeparator(); const StringArray n { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; for (int i = 0; i < 12; ++i) keys.addItem (n[i], true, r.key == i, set ([i] (GuitarRules& x) { x.key = i; })); m.addSubMenu (r.key < 0 ? String ("Key: none") : "Key: " + n[r.key], keys);
    const auto s = genScales(); for (int i = 0; i < s.size(); ++i) scales.addItem (s[i], true, r.scale == i, set ([i] (GuitarRules& x) { x.scale = i; })); m.addSubMenu ("Scale: " + s[juce::jlimit (0, s.size() - 1, r.scale)], scales, r.key >= 0); m.addItem ("Notes outside the key: leave them out", r.key >= 0, ! r.move, set ([] (GuitarRules& x) { x.move = false; })); m.addItem ("Notes outside the key: move to the nearest", r.key >= 0, r.move, set ([] (GuitarRules& x) { x.move = true; })); return m;
}
