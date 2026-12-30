#include "Editor.h"
#include "Controllers.h"
using juce::String; using juce::PopupMenu; using juce::Rectangle; using juce::Colour;

namespace tl
{
const char* const* ccKindNames() { static const char* const n[CcMap::kCcKinds] = { "Knob or fader", "Wheel, around 64", "Wheel, 1 and 127", "Wheel, 1 and 65", "Fine fader, 14 bits", "Pitch wheel or strip" }; return n; }
bool ccTurns (int k) { return k == CcMap::around64 || k == CcMap::twos || k == CcMap::sign; }
int ccSteps (int k, int v) { return k == CcMap::around64 ? v - 64 : k == CcMap::twos ? (v < 64 ? v : v - 128) : k == CcMap::sign ? (v > 64 ? 64 - v : v & 63) : 0; }
CcGuess guessController (const std::vector<CcEvent>& all)
{
    // what sent the most is what was moved. Touching a wheel sends notes, which do not come here
    CcGuess g; size_t most = 0; for (auto& e : all) { size_t n = 0; for (auto& x : all) n += x.cc == e.cc && x.channel == e.channel; if (n > most) { most = n; g.cc = e.cc; g.channel = e.channel; } } if (g.cc < 0) return g;
    if (g.cc == 128) { g.kind = CcMap::bend; return g; }
    auto count = [&] (int cc) { size_t n = 0; for (auto& x : all) n += x.cc == cc && x.channel == g.channel; return n; };
    if (g.cc < 64) { const int high = g.cc & 31, low = high + 32; const size_t h = count (high), l = count (low); if (h >= 3 && l >= 3 && std::max (h, l) <= std::min (h, l) * 4) { int turns = 0; for (size_t i = 1; i < all.size(); ++i) turns += all[i].channel == g.channel && all[i - 1].channel == g.channel && all[i].cc == low && all[i - 1].cc == high; if (turns * 2 >= (int) h) { g.cc = high; g.kind = CcMap::fine; return g; } } } // the rough half, then the fine half
    std::vector<int> v; for (auto& x : all) if (x.cc == g.cc && x.channel == g.channel) v.push_back (x.value); if (v.size() < 3) return g; // a button, or a knob that was hardly moved
    int same = 0, leaps = 0, mid = 0, up1 = 0, up65 = 0, up127 = 0; for (size_t i = 0; i < v.size(); ++i) { if (i > 0) { same += v[i] == v[i - 1]; leaps += std::abs (v[i] - v[i - 1]) > 50; } mid += v[i] >= 40 && v[i] <= 88; up1 += v[i] >= 1 && v[i] < 40; up65 += v[i] > 64 && v[i] <= 88; up127 += v[i] > 88; }
    const int n = (int) v.size(); if (same * 3 < n - 1 && leaps * 4 < n - 1) return g; // a knob never says the same place twice, and gets everywhere step by step
    if (up1 > 0 && up65 > 0 && up127 == 0) g.kind = CcMap::sign; else if (mid == n) g.kind = CcMap::around64; else if (mid == 0 && (up1 > 0 || up127 > 0) && std::none_of (v.begin(), v.end(), [] (int x) { return x == 0; })) g.kind = CcMap::twos; return g;
}
} // namespace tl
using namespace tl;

// What was heard while learning becomes a mapping. It works from the first message on; a second later it is known for sure what it is.
void Processor::learnTick()
{
    if (learned.empty() || juce::Time::getMillisecondCounter() - learnedAt < 900) return; const auto g = guessController (learned); learned.clear(); if (g.cc < 0) return; CcMap m { g.cc, learnTo.first, learnTo.second }; m.kind = g.kind; m.channel = g.channel;
    edit ([&] (Song& s) { std::erase_if (s.ccMap, [&] (auto& x) { return x.hears (m) || (x.track == m.track && x.param == m.param); }); s.ccMap.push_back (m); }, false);
    if (ccTurns (m.kind)) { const int t = m.track < 0 ? ui.track : m.track; setParam (t, m.param, learnWas); } // the first turns had been taken for places
    earSays = m.name() + " now moves " + keyInfo (std::max (0, m.track), m.param).name + ": " + juce::String (ccKindNames()[m.kind]).toLowerCase() + ". Right-click the control, or Windows > MIDI mappings, to change that"; earSaid = juce::Time::getMillisecondCounter(); sendChangeMessage();
}
void Processor::hearController (const CcEvent& c)
{
    const auto ms = juce::Time::getMillisecondCounter(); ccHeard = c; ccHeardAt = ms;
    if (learnTrack != -2)
    {
        const CcMap m = [&] { CcMap x { c.cc, learnTrack, learnParam }; x.channel = c.channel; x.kind = c.cc == 128 ? CcMap::bend : CcMap::absolute; return x; }(); learnTo = { learnTrack, learnParam }; learnWas = getParam (learnTrack < 0 ? ui.track : learnTrack, learnParam); learnTrack = -2; learned.clear(); learnedAt = ms;
        edit ([&] (Song& s) { std::erase_if (s.ccMap, [&] (auto& x) { return x.hears (m) || (x.track == m.track && x.param == m.param); }); s.ccMap.push_back (m); });
    }
    if (learnedAt != 0 && ms - learnedAt < 900 && learned.size() < 600) learned.push_back (c);
    for (auto& m : std::vector<CcMap> (model.ccMap))
    {
        const bool low = m.kind == CcMap::fine && c.cc == m.cc + 32; if ((m.cc != c.cc && ! low) || (m.channel > 0 && m.channel != c.channel)) continue; const int t = m.track < 0 ? ui.track : m.track; if (! keyInfo (t, m.param).exists) continue;
        auto& r = ccState[{ m.cc, m.channel, t, m.param }]; const float now = getParam (t, m.param); float v = 0;
        if (ccTurns (m.kind))
        {
            const int d = ccSteps (m.kind, c.value) * (m.turned ? -1 : 1); if (d == 0) continue; if (ms - r.at > 600 || std::abs (r.set - now) > 0.02f) r.place = now; // it goes on from where the control is. Small steps add up, also on a control that only has a few places
            v = r.place = juce::jlimit (0.0f, 1.0f, r.place + (float) d * m.speed / 400);
        }
        else
        {
            if (low) { if (r.high < 0) continue; v = (float) (r.high * 128 + c.value) / 16383; } else if (m.kind == CcMap::fine) { r.high = c.value; v = (float) (c.value * 128) / 16383; if (c.value == 127) v = 1; } else v = (float) c.value / (m.kind == CcMap::bend ? 16383.0f : 127.0f); if (m.turned) v = 1 - v;
            if (m.pickup) { if (std::abs (r.set - now) > 0.02f) r.caught = false; if (! r.caught) { r.caught = std::abs (v - now) < 0.04f || (r.last >= 0 && (r.last - now) * (v - now) <= 0); r.last = v; if (! r.caught) continue; } r.last = v; }
        }
        touch (t, m.param, true); touches[{ t, m.param }].ccUntil = ms + 400; // a controller has no "let go", so time out
        setParam (t, m.param, v); r.set = getParam (t, m.param); r.at = ms;
    }
}

// ---- everything that is learned, in one window
struct MappingView : juce::Component, private juce::Timer
{
    explicit MappingView (Processor& q) : p (q) { addAndMakeVisible (port); port.setViewedComponent (&list, false); addAndMakeVisible (clear); clear.onClick = [this] { ask(); }; clear.setTooltip ("Asks first. Undo brings them back"); setSize (720, 460); list.v = this; startTimerHz (15); timerCallback(); }
    struct Row { String what, from; int kind = 0; CcMap cc { 0, 0, 0 }; LaunchKey key; }; // kind 0: a control, 1: a clip, Stop or scene, 2: stop all sound
    std::vector<Row> rows() const
    {
        std::vector<Row> v; const auto& s = p.song(); for (auto& m : s.ccMap) { const bool own = m.param < kParams; const auto i = p.keyInfo (std::max (0, m.track), m.param); v.push_back ({ (own ? (m.track < 0 ? String ("Selected track") : s.has (m.track) ? s.tracks[(size_t) m.track].name : String ("?")) + ": " : String()) + (i.exists ? i.name : String ("a control that is gone")), m.name(), 0, m, {} }); }
        for (auto& k : s.launches) { const auto ch = k.channel == kMaster ? String ("Master") : s.has (k.channel) ? s.tracks[(size_t) k.channel].name : String ("?"); v.push_back ({ k.does == LaunchKey::scene ? "Start scene " + String (k.row + 1) : k.does == LaunchKey::stop ? ch + ": stop its clips" : ch + ": start " + s.codeOf (k.channel).name (k.row), k.name() + ", channel " + String (k.key / 256), 1, { 0, 0, 0 }, k }); }
        if (const int k = p.engine.silenceKey; k >= 0) v.push_back ({ "Stop all sound  (every song)", k >= 128 ? juce::MidiMessage::getMidiNoteName (k - 128, true, true, 4) : "CC " + String (k), 2, { 0, 0, 0 }, {} }); return v;
    }
    struct List : juce::Component
    {
        MappingView* v = nullptr; static constexpr int high = 32;
        Rectangle<int> row (int i) const { return { 0, i * high, getWidth(), high - 2 }; } Rectangle<int> how (int i) const { return row (i).withTrimmedRight (52).removeFromRight (230).reduced (2, 3); } Rectangle<int> away (int i) const { return row (i).removeFromRight (30).withSizeKeepingCentre (22, 22); }
        void paint (juce::Graphics& g) override
        {
            const auto r = v->shown; if (r.empty()) { g.setColour (col::dim); g.setFont (sans (15)); g.drawFittedText ("Nothing is learned yet. Right-click a slider, a clip, a channel's Stop or a scene, choose MIDI learn, and move something on your controller.\n\nA controller that sends no MIDI, as some DJ decks do without their own program, cannot be heard.", getLocalBounds().reduced (40).withHeight (130), juce::Justification::centred, 6); return; }
            for (int i = 0; i < (int) r.size(); ++i)
            {
                const auto& x = r[(size_t) i]; auto a = row (i); g.setColour (col::raised.withAlpha (0.5f)); g.fillRect (a); if (v->lit (x)) { g.setColour (col::play); g.fillRect (a.withWidth (4)); } a.removeFromLeft (12); g.setColour (juce::Colours::white); g.setFont (sans (14)); g.drawFittedText (x.what, a.removeFromLeft (getWidth() * 4 / 10 - 20), juce::Justification::centredLeft, 1, 0.75f); g.setColour (col::dim.brighter (0.3f)); g.setFont (sans (13)); g.drawFittedText (x.from, a.withRight (how (i).getX() - 6), juce::Justification::centredLeft, 1, 0.75f);
                if (x.kind == 0) { g.setColour (col::raised); g.fillRect (how (i)); g.setColour (col::text); String t (ccKindNames()[x.cc.kind]); if (x.cc.turned) t << ", turned round"; if (x.cc.pickup) t << ", picks up"; if (ccTurns (x.cc.kind) && x.cc.speed != 1) t << (x.cc.speed < 1 ? ", slow" : ", fast"); g.drawFittedText (t, how (i).reduced (6, 0), juce::Justification::centredLeft, 1, 0.7f); }
                const auto z = away (i).toFloat().withSizeKeepingCentre (9, 9); g.setColour (col::text.withAlpha (0.8f)); g.drawLine ({ z.getTopLeft(), z.getBottomRight() }, 1.5f); g.drawLine ({ z.getTopRight(), z.getBottomLeft() }, 1.5f);
            }
        }
        void mouseUp (const juce::MouseEvent& e) override { for (int i = 0; i < (int) v->shown.size(); ++i) { const auto x = v->shown[(size_t) i]; if (away (i).contains (e.getPosition()) && away (i).contains (e.getMouseDownPosition())) return v->remove (x); if (x.kind == 0 && how (i).contains (e.getPosition())) { PopupMenu m; mappingMenu (v->p, x.cc, m); return m.showMenuAsync (PopupMenu::Options()); } } }
    };
    bool lit (const Row& x) const { const auto now = juce::Time::getMillisecondCounter(); return x.kind == 0 && p.ccHeardAt != 0 && now - p.ccHeardAt < 500 && (p.ccHeard.cc == x.cc.cc || (x.cc.kind == CcMap::fine && p.ccHeard.cc == x.cc.cc + 32)) && (x.cc.channel == 0 || x.cc.channel == p.ccHeard.channel); }
    void remove (const Row& x) { if (x.kind == 2) { p.engine.silenceKey = -1; settings().setValue ("silenceKey", -1); } else if (x.kind == 1) p.forgetLaunch (x.key.does, x.key.channel, x.key.row); else p.edit ([m = x.cc] (Song& s) { std::erase_if (s.ccMap, [&] (auto& q) { return q.cc == m.cc && q.channel == m.channel && q.param == m.param && q.track == m.track; }); }); timerCallback(); }
    void ask() { PopupMenu m; const int n = (int) (p.song().ccMap.size() + p.song().launches.size()); m.addSectionHeader ("Clear all " + String (n) + (n == 1 ? " mapping" : " mappings") + " of this song?"); m.addItem ("Keep them", [] {}); m.addSeparator(); m.addItem ("Yes, clear them all", [this] { p.clearMappings(); timerCallback(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (clear)); }
    void timerCallback() override { shown = rows(); clear.setEnabled (! p.song().ccMap.empty() || ! p.song().launches.empty()); list.setSize (std::max (200, port.getMaximumVisibleWidth()), std::max (port.getMaximumVisibleHeight(), (int) shown.size() * List::high)); list.repaint(); }
    void resized() override { auto r = getLocalBounds().reduced (10); auto f = r.removeFromBottom (40); clear.setBounds (f.removeFromRight (190).withTrimmedTop (12)); port.setBounds (r); timerCallback(); }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); if (! shown.empty()) { g.setColour (col::dim); g.setFont (sans (12)); g.drawFittedText ("Move something on your controller: what it belongs to lights up", getLocalBounds().reduced (12).removeFromBottom (26).withTrimmedRight (200), juce::Justification::centredLeft, 1, 0.8f); } }
    Processor& p; juce::Viewport port; List list; Btn clear { "Clear all mappings..." }; std::vector<Row> shown;
};
juce::Component* makeMappingView (Processor& p) { return new MappingView (p); }
void Processor::clearMappings() { edit ([] (Song& s) { s.ccMap.clear(); s.launches.clear(); }); }
// How one of them is read: when the guess was wrong, or to taste
void mappingMenu (Processor& p, const CcMap& was, PopupMenu& m)
{
    auto set = [&p, was] (std::function<void (CcMap&)> f) { return [&p, was, f] { p.edit ([&] (Song& s) { for (auto& x : s.ccMap) if (x.cc == was.cc && x.channel == was.channel && x.track == was.track && x.param == was.param) f (x); }); }; };
    m.addSectionHeader (was.name()); if (was.kind != CcMap::bend) for (int k = 0; k < CcMap::bend; ++k) if (k != CcMap::fine || was.cc < 32) m.addItem (ccKindNames()[k], true, was.kind == k, set ([k] (CcMap& x) { x.kind = k; })); m.addSeparator(); m.addItem ("Turn it round", true, was.turned, set ([] (CcMap& x) { x.turned = ! x.turned; }));
    if (ccTurns (was.kind)) for (auto [n, v] : { std::pair<const char*, float> { "Slow, for fine work", 0.25f }, { "Normal", 1.0f }, { "Fast", 4.0f } }) m.addItem (n, true, was.speed == v, set ([v = v] (CcMap& x) { x.speed = v; })); else m.addItem ("Pick up: wait until it reaches the setting, so that nothing jumps", true, was.pickup, set ([] (CcMap& x) { x.pickup = ! x.pickup; }));
    m.addItem ("Any MIDI channel", true, was.channel == 0, [&p, was, c = std::max (1, p.ccHeard.channel)] { p.edit ([&] (Song& s) { for (auto& x : s.ccMap) if (x.cc == was.cc && x.channel == was.channel && x.track == was.track && x.param == was.param) x.channel = was.channel == 0 ? c : 0; }); });
}
