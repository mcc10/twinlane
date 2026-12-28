#include "MixerView.h"
namespace tv
{
using juce::String;
std::vector<Desk::StripPtr> MixerView::shown() const { auto v = desk.strips(); auto order = [] (const String& i) { return i == "internal" ? 0 : i.startsWith ("phone:") ? 1 : i == "mic" ? 2 : 3; }; std::stable_sort (v.begin(), v.end(), [&] (auto& a, auto& b) { return order (a->id) < order (b->id); }); v.erase (std::remove_if (v.begin(), v.end(), [] (auto& s) { return s->id.startsWith ("phone:") && s->tap() == nullptr; }), v.end()); v.push_back (desk.out); return v; }
juce::Rectangle<int> MixerView::cell (int i, int n) const { const int w = std::min (270, (getWidth() - 12) / std::max (1, n)); return { i == n - 1 ? getWidth() - 6 - w : 6 + i * w, 3, w - 6, getHeight() - 6 }; }
juce::Rectangle<int> MixerView::muteBox (juce::Rectangle<int> c) const { return c.withHeight (19).removeFromRight (24); } juce::Rectangle<int> MixerView::meterBox (juce::Rectangle<int> c) const { return c.withTrimmedTop (23); }
void MixerView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); const auto v = shown(); const int n = (int) v.size(); bool whole = false; for (auto& s : v) whole |= s->id == "computer" && ! s->mute && s->tap() != nullptr;
    for (int i = 0; i < n; ++i)
    {
        auto& s = *v[(size_t) i]; const auto c = cell (i, n), mb = muteBox (c), b = meterBox (c); const bool mute = s.mute, idle = &s != desk.out.get() && ! mute && ! s.here, inside = whole && s.id == "internal"; const float gain = s.gain, level = s.level; auto head = c.withHeight (19).withTrimmedRight (30);
        const String db = gain <= 0.0011f ? String ("-inf") : String (juce::Decibels::gainToDecibels (gain), 1) + " dB"; g.setColour (col::dim); g.setFont (sans (12.5f)); g.drawText (inside ? String ("in Computer") : db, head.removeFromRight (74), juce::Justification::centredRight); g.setColour (mute || inside ? col::dim : col::text); g.setFont (sans (13, true)); g.drawText (s.name + (idle && s.id.startsWith ("phone:") ? ": mic off" : ""), head, juce::Justification::centredLeft);
        g.setColour (mute ? col::rec : col::raised); g.fillRoundedRectangle (mb.toFloat(), 1.5f); g.setColour (mute ? col::bg : col::text); g.setFont (sans (12, true)); g.drawText ("M", mb, juce::Justification::centred);
        g.setColour (col::bg); g.fillRect (b); auto in = b.reduced (1).withTrimmedRight (8).toFloat(); const float w = in.getWidth(), at = Desk::place (level), zero = Desk::place (1), warm = Desk::place (juce::Decibels::decibelsToGain (-12.0f)); auto part = [&] (float a, float z, juce::Colour k) { const float e = std::min (at, z); if (e > a) { g.setColour (mute || inside ? k.withMultipliedSaturation (0.15f).withMultipliedBrightness (0.6f) : k); g.fillRect (in.getX() + w * a, in.getY(), w * (e - a), in.getHeight()); } }; part (0, warm, col::play); part (warm, zero, juce::Colour (0xffd8c64a)); part (zero, 1, col::rec);
        g.setColour (col::line); for (float d : { -48.0f, -36.0f, -24.0f, -12.0f, 0.0f }) g.fillRect (in.getX() + w * Desk::place (juce::Decibels::decibelsToGain (d)), in.getBottom() - 5, 1.0f, 5.0f); g.setColour (juce::Colours::white); g.fillRect (in.getX() + w * Desk::place (gain) - 1.5f, in.getY(), 3.0f, in.getHeight()); g.setColour (s.over ? col::rec : col::raised); g.fillRect (b.withTrimmedLeft (b.getWidth() - 7).reduced (0, 1));
    }
}
void MixerView::mouseDown (const juce::MouseEvent& e)
{
    held = nullptr; const auto v = shown(); const int n = (int) v.size(); for (int i = 0; i < n; ++i) { const auto c = cell (i, n); auto& s = v[(size_t) i]; if (muteBox (c).contains (e.getPosition())) { s->mute = ! s->mute; repaint(); return; } if (const auto b = meterBox (c); b.contains (e.getPosition())) { if (e.x > b.getRight() - 8) { s->over = false; repaint(); return; } held = s; bar = b.reduced (1).withTrimmedRight (8); if (! e.mods.isPopupMenu() && e.getNumberOfClicks() < 2) mouseDrag (e); return; } }
}
void MixerView::mouseDrag (const juce::MouseEvent& e) { if (! held) return; float g = Desk::gainAt ((float) (e.x - bar.getX()) / (float) std::max (1, bar.getWidth())); if (std::abs (juce::Decibels::gainToDecibels (g)) < 0.7f) g = 1; held->gain = g; repaint(); }
void MixerView::mouseDoubleClick (const juce::MouseEvent& e) { const auto v = shown(); const int n = (int) v.size(); for (int i = 0; i < n; ++i) if (meterBox (cell (i, n)).contains (e.getPosition())) { v[(size_t) i]->gain = 1; held = nullptr; repaint(); } }
String MixerView::getTooltip()
{
    const auto m = getMouseXYRelative(); const auto v = shown(); const int n = (int) v.size(); for (int i = 0; i < n; ++i) if (const auto c = cell (i, n); c.contains (m)) { if (muteBox (c).contains (m)) return "Mute: leaves this out of recordings and OBS"; const auto& id = v[(size_t) i]->id; return id == "internal" ? "What this plays or passes on. Only for recordings and OBS: the speakers do not change" : id == "mix" ? "Everything together, as it is recorded and sent to OBS" : id == "computer" ? "Everything the computer plays, other programs too" : id == "mic" ? "The computer's microphone. It is closed while it is muted" : "The phone's microphone"; } return {};
}
} // namespace tv
