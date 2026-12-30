#pragma once
#include "Stack.h"
// What stands in the lower half of the Code page for a clip of notes (a piano roll) or of sound (its wave). Included by CodeView.cpp alone.
struct StackPane : juce::Component, private juce::Timer
{
    explicit StackPane (Processor& q) : p (q), roll (makeClipRoll (q, [this] { return std::pair<int, int> (c, r); }))
    {
        for (auto* x : { (juce::Component*) &steps, (juce::Component*) &half, (juce::Component*) &twice, (juce::Component*) &once, (juce::Component*) &toB, (juce::Component*) &fromB, (juce::Component*) &rec, (juce::Component*) &loadB, (juce::Component*) &fit, (juce::Component*) &gain, (juce::Component*) &pitch, roll.get() }) addAndMakeVisible (x);
        steps.setTooltip ("How many steps this clip is long. It goes round by itself, so 7 or 11 against a pattern of 16 is fine"); steps.onChange = [this] (double v) { p.editPart (c, r, [v] (const StackClip& x) { return stack::resized (x, (int) v); }); };
        half.setTooltip ("Half as long"); half.onClick = [this] { p.editPart (c, r, [] (const StackClip& x) { return stack::resized (x, std::max (1, x.lines / 2)); }); }; twice.setTooltip ("Twice as long, with the same notes again"); twice.onClick = [this] { p.editPart (c, r, [] (const StackClip& x) { return stack::doubled (x); }); };
        once.setTooltip ("Round and round, or once"); once.onClick = [this] { p.editPart (c, r, [] (const StackClip& x) { auto n = std::make_shared<StackClip> (x); n->once = ! n->once; return n; }); };
        toB.onClick = [this] { PopupMenu m; const auto* x = clip(); if (! x) return; const int line = std::min (p.ui.line, p.pattern().lines - 1); const String at = "Once, from step " + String (line); m.addSectionHeader ("Over what is there in this pattern"); m.addItem (at, [this, line] { put (line, false); }); m.addItem ("Again and again, from the first step to the end", [this] { put (0, true); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (toB)); };
        fromB.onClick = [this] { const auto* x = clip(); if (! x) return; StackClipPtr n; if (! x->sound) n = stack::notesFrom (p.song(), { p.patternIndex(), c }, 0, p.pattern().lines - 1); else { const Clip* k = nullptr; for (auto& q : p.pattern().tracks[(size_t) c].clips) if (q.sample && (! k || q.startLine < k->startLine)) k = &q; if (k) n = stack::soundFrom (p.song(), c, *k); } if (! n) return tell ("Nothing there", x->sound ? "This pattern has no audio on this channel's twinlane." : "This pattern has no notes on this channel."); p.editPart (c, r, [n] (const StackClip& was) { auto y = std::make_shared<StackClip> (*n); y->once = was.once; return y; }); };
        rec.setTooltip ("Records the input into this clip. While the song plays it begins on the next beat, and the clip becomes as many beats long as you play"); rec.onClick = [this] { if (p.rec.state == Processor::recIdle) if (const auto why = p.inputProblem(); why.isNotEmpty() && p.engine.captureSource == Engine::fromInput) return tell ("Nothing to record from", why); p.recordToClip (c, r); };
        loadB.onClick = [this] { if (load) load (c, r); }; fit.setTooltip ("Makes the sound faster or slower, so that it fills the clip"); fit.onClick = [this] { p.editPart (c, r, [] (const StackClip& x) { auto n = std::make_shared<StackClip> (x); stack::fitSound (*n); return n; }); };
        gain.onChange = [this] (double v) { sound ([v] (Clip& k) { k.gain = (float) juce::Decibels::decibelsToGain (v); }); }; pitch.onChange = [this] (double v) { sound ([v] (Clip& k) { k.pitch = (float) v; }); }; gain.setTooltip ("How loud, in dB"); pitch.setTooltip ("Semitones up or down. The speed stays the same"); startTimerHz (30);
    }
    void show (int channel, int row) { c = channel; r = row; roll->sendLookAndFeelChange(); resized(); tick(); }
    std::function<void (int, int)> load;
private:
    const StackClip* clip() const { return c >= 0 && c < kTracks && p.song().has (c) ? p.song().tracks[(size_t) c].code.part (r) : nullptr; }
    void sound (const std::function<void (Clip&)>& f) { p.editPart (c, r, [&] (const StackClip& x) -> StackClipPtr { if (! x.audio()) return nullptr; auto n = std::make_shared<StackClip> (x); f (n->body.clips[0]); return n; }); }
    void put (int line, bool repeat) { const auto k = p.song().tracks[(size_t) c].code.parts[(size_t) r]; if (! k) return; p.edit ([&] (Song& s) { if (k->sound) stack::toTwinlane (s, { p.patternIndex(), c }, line, *k, repeat); else stack::toGrid (s, { p.patternIndex(), c }, line, *k, repeat); }); }
    void tick()
    {
        const auto* x = clip(); if (! x) return; steps.set (x->lines); once.setButtonText (x->once ? "Plays once" : "Loops"); toB.setButtonText (x->sound ? "To the twinlane" : "To the grid"); fromB.setButtonText (x->sound ? "From the twinlane" : "From the grid"); const bool on = p.rec.state != Processor::recIdle && p.rec.goTo == Processor::toClip; rec.setButtonText (on ? "Stop " + String (p.recordedSeconds(), 1) : String ("Record")); rec.setToggleState (on, juce::dontSendNotification);
        if (const auto* k = x->audio()) { gain.set (juce::roundToInt (juce::Decibels::gainToDecibels (k->gain) * 10) / 10.0); pitch.set (k->pitch); } if (x->sound != sounds) { sounds = x->sound; resized(); } const double at = p.engine.partRow[(size_t) c] == r ? p.engine.partPos[(size_t) c].load() : -1; if (x->sound && (at != head || x != seen)) { head = at; seen = x; repaint(); }
    }
    void timerCallback() override { if (isVisible()) tick(); }
    void resized() override
    {
        const auto* x = clip(); const bool s = x && x->sound; auto a = getLocalBounds(); auto b = a.removeFromTop (30).withTrimmedBottom (4); auto place = [&] (juce::Component& q, int w, bool on = true) { q.setVisible (on); if (! on) return; q.setBounds (b.removeFromLeft (w)); b.removeFromLeft (4); };
        place (steps, 110); place (half, 40); place (twice, 40, ! s); place (once, 92); place (toB, 118); place (fromB, 128); place (loadB, 92, s); place (rec, 92, s); place (fit, 92, s); place (gain, 100, s); place (pitch, 110, s); roll->setVisible (! s); roll->setBounds (a); wave = a;
    }
    void paint (juce::Graphics& g) override
    {
        const auto* x = clip(); if (! x || ! x->sound) return; g.setColour (Colour (0xff101113)); g.fillRect (wave); const float px = (float) wave.getWidth() / (float) x->lines; const int beat = std::max (1, p.song().lpb); for (int l = 0; l < x->lines; ++l) { g.setColour (juce::Colours::white.withAlpha (l % (beat * 4) == 0 ? 0.3f : l % beat == 0 ? 0.14f : 0.05f)); if (px > 3 || l % beat == 0) g.fillRect ((float) wave.getX() + (float) l * px, (float) wave.getY(), 1.0f, (float) wave.getHeight()); }
        const auto* k = x->audio(); if (! k) { g.setColour (col::dim); g.setFont (sans (15)); g.drawText ("Drop a sound here, load one, or press Record", wave, juce::Justification::centred); return; }
        g.setColour (col::audio); const auto& a = k->sample->audio; const float mid = (float) wave.getCentreY(), high = (float) wave.getHeight() * 0.46f; for (int i = 0; i < wave.getWidth(); ++i) { const double l0 = i / (double) px, l1 = (i + 1) / (double) px; const int f0 = (int) k->frameAt (l0), f1 = std::max (f0 + 1, (int) k->frameAt (l1)); if (f0 >= k->offset + k->length || f0 >= a.getNumSamples()) break; const int step = std::max (1, (f1 - f0) / 40); float lo = 0, hi = 0; for (int f = std::max (0, f0); f < std::min (f1, a.getNumSamples()); f += step) { const float v = a.getSample (0, f) * k->gain; lo = std::min (lo, v); hi = std::max (hi, v); } g.drawVerticalLine (wave.getX() + i, mid - std::min (1.0f, hi) * high - 0.5f, mid - std::max (-1.0f, lo) * high + 0.5f); }
        if (head >= 0) { g.setColour (juce::Colours::white); g.fillRect ((float) wave.getX() + (float) head * px, (float) wave.getY(), 2.0f, (float) wave.getHeight()); }
    }
    Processor& p; int c = -1, r = -1; std::unique_ptr<juce::Component> roll; NumberBox steps { "Steps", 1, 512, 1, 0 }, gain { "Level", -60, 24, 0.5, 1 }, pitch { "Pitch", -24, 24, 1, 0 }; Btn half { "/2" }, twice { "x2" }, once { "Loops" }, toB { "To the grid" }, fromB { "From the grid" }, rec { "Record", col::rec }, loadB { "Load..." }, fit { "Fit" }; Rectangle<int> wave; double head = -1; const StackClip* seen = nullptr; bool sounds = false;
};
