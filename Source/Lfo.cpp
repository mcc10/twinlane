#include "Lfo.h"
namespace tl
{
static LfoShape gate (const char* name, const char* s, float open = 1, float fall = 0, float swing = 0)
{
    LfoShape x; x.name = name; x.step.clear(); for (; *s; ++s) if (*s != ' ') x.step.push_back (*s == '.' ? 0.0f : *s == 'x' ? 1.0f : (float) (*s - '0') / 9.0f); x.gate = open; x.fall = fall; x.swing = swing; return x;
}
static LfoShape curve (const char* name, std::vector<LfoPoint> p) { LfoShape x; x.name = name; x.steps = false; x.point = std::move (p); return x; }

const std::vector<std::pair<juce::String, std::vector<LfoShape>>>& lfoPresets()
{
    static const auto all = []
    {
        std::vector<std::pair<juce::String, std::vector<LfoShape>>> r;
        r.push_back ({ "Trance gates", {
            gate ("Straight sixteenths", "xxxx xxxx xxxx xxxx", 0.5f), gate ("Off-beat", "..x. ..x. ..x. ..x."), gate ("Eighths", "x.x. x.x. x.x. x.x."), gate ("Classic", "x.xx .xx. x.xx .xx.", 0.75f),
            gate ("Gallop", "x.xx x.xx x.xx x.xx", 0.6f), gate ("Three over four", "x..x ..x. .x.. x..x", 0.9f), gate ("Rolling", "x.x. xx.x .x.x x.xx", 0.7f), gate ("Anthem", "xxx. xx.x x.xx .xxx", 0.8f),
            gate ("Stutter end", "x.x. x.x. x.x. xxxx", 0.5f), gate ("Call and answer", "x.x. xx.. .x.x x.x.", 0.7f), gate ("Accents", "x363 x363 x363 x3x6", 0.6f), gate ("Dying hits", "x.xx .xx. x.xx .xx.", 1, 0.85f),
            gate ("Swung sixteenths", "xxxx xxxx xxxx xxxx", 0.6f, 0, 0.4f), gate ("Two-bar build", "x...x... x...x... x.x.x.x. xxxxxxxx", 0.6f) } });
        r.push_back ({ "Pumping", {
            curve ("Pump on the beat", { { 0, 0, -0.35f }, { 0.65f, 1, 0 }, { 1, 1, 0 } }), curve ("Hard pump", { { 0, 0, 0 }, { 0.2f, 0, -0.5f }, { 0.8f, 1, 0 }, { 1, 1, 0 } }), curve ("Soft duck", { { 0, 0.4f, -0.3f }, { 0.7f, 1, 0 }, { 1, 1, 0 } }) } });
        r.push_back ({ "Plain waves", {
            [] { std::vector<LfoPoint> p; for (int i = 0; i <= 16; ++i) p.push_back ({ (float) i / 16, 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / 16), 0 }); return curve ("Sine", p); }(),
            curve ("Triangle", { { 0, 0 }, { 0.5f, 1 }, { 1, 0 } }), curve ("Ramp up", { { 0, 0 }, { 1, 1 } }), curve ("Ramp down", { { 0, 1 }, { 1, 0 } }), curve ("Square", { { 0, 1 }, { 0.5f, 1 }, { 0.5f, 0 }, { 1, 0 } }) } });
        r.push_back ({ "Wobbles", {
            curve ("Growl", { { 0, 0, 0.3f }, { 0.25f, 1, -0.3f }, { 1, 0, 0 } }), curve ("Double wob", { { 0, 0 }, { 0.17f, 1 }, { 0.33f, 0.1f }, { 0.55f, 1 }, { 1, 0 } }), curve ("Triplet wob", { { 0, 1, 0 }, { 0.33f, 0 }, { 0.334f, 1 }, { 0.66f, 0 }, { 0.667f, 1 }, { 1, 0 } }),
            curve ("Yoi", { { 0, 0.1f, 0.5f }, { 0.4f, 1, -0.6f }, { 0.7f, 0.25f, 0 }, { 1, 0.1f, 0 } }), curve ("Speeding up", { { 0, 0 }, { 0.2f, 1 }, { 0.4f, 0 }, { 0.53f, 1 }, { 0.66f, 0 }, { 0.75f, 1 }, { 0.84f, 0 }, { 0.92f, 1 }, { 1, 0 } }) } });
        r.push_back ({ "Risers and falls", {
            curve ("Slow riser", { { 0, 0, 0.5f }, { 1, 1 } }), curve ("Rise, then drop", { { 0, 0, 0.4f }, { 0.94f, 1 }, { 0.94f, 0 }, { 1, 0 } }), curve ("Pluck", { { 0, 1, -0.7f }, { 1, 0 } }), curve ("Swell", { { 0, 0, 0.4f }, { 0.75f, 1, 0 }, { 1, 0 } }) } });
        r.push_back ({ "Stairs", { gate ("Up four", "0369"), gate ("Down eight", "9764 3210"), gate ("Scatter", "2850 7193 6048 3527"), gate ("Up and down", "0246 8642") } });
        for (auto& s : r.back().second) s.name = s.name; return r;
    }();
    return all;
}
juce::String lfoShapeText (const LfoShape& s)
{
    juce::StringArray a; a.add (s.steps ? "steps" : "line"); a.add (juce::String (s.gate, 4)); a.add (juce::String (s.fall, 4)); a.add (juce::String (s.swing, 4));
    juce::StringArray b, c; for (float v : s.step) b.add (juce::String (v, 4)); for (auto& p : s.point) c.add (juce::String (p.x, 5) + "," + juce::String (p.y, 4) + "," + juce::String (p.bend, 3));
    return a.joinIntoString (" ") + "|" + b.joinIntoString (" ") + "|" + c.joinIntoString (" ");
}
bool readLfoShape (const juce::String& text, LfoShape& s)
{
    const auto part = juce::StringArray::fromTokens (text, "|", ""); if (part.size() != 3) return false; const auto a = juce::StringArray::fromTokens (part[0], " ", ""); if (a.size() < 4) return false;
    auto unit = [] (const juce::String& t) { const float v = t.getFloatValue(); return std::isfinite (v) ? juce::jlimit (0.0f, 1.0f, v) : 0.0f; };
    LfoShape n; n.name = s.name; n.steps = a[0] == "steps"; n.gate = unit (a[1]); n.fall = unit (a[2]); n.swing = unit (a[3]); n.step.clear(); n.point.clear();
    for (auto& t : juce::StringArray::fromTokens (part[1], " ", "")) if (n.step.size() < 64) n.step.push_back (unit (t));
    for (auto& t : juce::StringArray::fromTokens (part[2], " ", "")) { const auto q = juce::StringArray::fromTokens (t, ",", ""); if (q.size() == 3 && n.point.size() < 256) n.point.push_back ({ std::max (n.point.empty() ? 0.0f : n.point.back().x, unit (q[0])), unit (q[1]), juce::jlimit (-1.0f, 1.0f, q[2].getFloatValue()) }); }
    if (n.step.empty() || n.point.size() < 2) return false; s = n; return true;
}
} // namespace tl
