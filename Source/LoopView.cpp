#include "Editor.h"
using namespace tl; using juce::String; using juce::Rectangle; using juce::PopupMenu;

// The Loopers window: every looper of the song, one under the other, with buttons that are big enough to hit while you play.
juce::Colour loopColour (int s) { return s == loop::recording || s == loop::ending ? col::rec : s == loop::over ? juce::Colour (0xffffb03a) : s == loop::playing ? col::audio : s == loop::waiting || s == loop::starting ? col::blue : juce::Colour (0xff585858); }
static String keyText (const LoopKey& k) { return k.kind ? "key " + juce::MidiMessage::getMidiNoteName (k.number, true, true, 4) : "CC " + String (k.number); }

struct LoopView : juce::Component, private juce::Timer
{
    struct Push : Btn // counts from the moment it goes down, and says when it is let go
    {
        Push (LoopView& q, int l, int a) : Btn (loop::actName (a), col::play), v (q), looper (l), act (a) { setTooltip (String (loop::actName (a)) + ". " + loop::actAbout (a) + ". Right-click: let a pedal or a key do it"); }
        void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return v.keysMenu (looper, act, *this); Btn::mouseDown (e); v.tell (looper, act); }
        void mouseUp (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; Btn::mouseUp (e); if (act == loop::play) v.tell (looper, loop::playUp); }
        LoopView& v; int looper, act;
    };
    struct Row : juce::Component
    {
        Row (LoopView& q, int k) : v (q), index (k)
        {
            for (int a : { (int) loop::play, (int) loop::stop, (int) loop::undo, (int) loop::redo, (int) loop::reverse, (int) loop::half, (int) loop::twice, (int) loop::once, (int) loop::clear }) { pushes.push_back (std::make_unique<Push> (v, k, a)); addAndMakeVisible (*pushes.back()); }
            for (auto* b : { &timing, &bars, &then, &into }) addAndMakeVisible (b); timing.setTooltip ("What the loop keeps to: the bars of the song, the first looper, or nothing at all"); bars.setTooltip ("As played: you end the loop. Or it ends by itself after so many bars"); then.setTooltip ("What the big button goes on to when the loop is full"); into.setTooltip ("Takes the loop out as audio");
            timing.onClick = [this] { choose (timing, loop::kTiming, 3); }; bars.onClick = [this] { choose (bars, loop::kBars, 7); }; then.onClick = [this] { choose (then, loop::kThen, 2); }; into.onClick = [this] { v.outMenu (index, into); };
            level.name = "Level"; level.text = [] (float x) { return String (juce::roundToInt (x * 100)) + "%"; }; level.reset = 1; level.nameW = 40; level.valueW = 48; for (auto* b : { &timing, &bars, &then, &into }) b->setColour (Btn::buttonColourId, juce::Colour (0xff4a4c52)); level.onChange = [this] (float x) { v.p.setParam (std::max (0, v.p.ui.track), fxKey (v.slots[(size_t) index], kMix), x); }; addAndMakeVisible (level);
        }
        void choose (Btn& b, int k, int n) { const int id = v.slots[(size_t) index]; const auto* s = v.p.song().slot (id); if (! s) return; PopupMenu m; for (int i = 0; i < n; ++i) { const float x = (float) i / (float) (n - 1); m.addItem (fxSpec (fxLooper).knobs[(size_t) k].text (x), true, stepOf (s->v[(size_t) k], n) == i, [this, id, k, x] { v.p.setParam (std::max (0, v.p.ui.track), fxKey (id, k), x); }); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (b)); }
        void update()
        {
            const auto id = v.slots[(size_t) index]; const auto* s = v.p.song().slot (id); Looper* d = nullptr; for (auto& l : v.now) if (l.slot == id) d = l.dev.get(); if (s == nullptr || d == nullptr) return; state = d->state; const int len = d->length; const double rate = d->rateNow();
            auto name = [&] (int k) { return fxSpec (fxLooper).knobs[(size_t) k].text (s->v[(size_t) k]); }; timing.setButtonText (name (loop::kTiming)); bars.setButtonText (name (loop::kBars)); then.setButtonText ("Then: " + name (loop::kThen).toLowerCase()); level.set (s->v[(size_t) kMix], false);
            for (auto& b : pushes)
            {
                String t = b->act == loop::play ? String (loop::pressName (state)) : b->act == loop::undo && d->undos > 0 ? "Undo (" + String (d->undos.load()) + ")" : b->act == loop::redo && d->redos > 0 ? "Redo (" + String (d->redos.load()) + ")" : String (loop::actName (b->act)); for (auto& k : v.p.engine.loopKeys) if (k.act == b->act && (k.which < 0 || k.which == index)) { t << "\n" << keyText (k); break; } b->setButtonText (t);
                const bool lit = (b->act == loop::reverse && d->backwards) || (b->act == loop::half && d->speedNow == 1) || (b->act == loop::twice && d->speedNow == 4) || (b->act == loop::once && d->oneShot); b->setColour (Btn::buttonColourId, b->act == loop::play ? loopColour (state) : lit ? col::play : juce::Colour (0xff4a4c52)); const bool dark = b->act == loop::play && state != loop::empty && state != loop::stopped; b->setColour (Btn::textColourOffId, dark ? col::bg : col::text);
            }
            const bool rec = state == loop::recording || state == loop::ending; at = len > 0 ? (float) d->head / (float) len : 0; if (const int c = d->changes + (rec ? d->head / 9600 : 0); c != seen || len != seenLen) { seen = c; seenLen = len; wave = d->outline (400); } String where = v.placeOf (id); const double sec = (rec ? d->head.load() : len) / rate; info = String (loop::stateName (state)) + (sec > 0 ? "     " + String (sec, 1) + " s" : String()) + (d->full ? "     Out of memory" : "") + (s->on ? "" : "     Bypassed"); title = String (index + 1) + "   " + where; repaint();
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced (8, 6); r.removeFromTop (22); auto right = r.removeFromRight (160); for (auto* b : { &timing, &bars, &then }) { b->setBounds (right.removeFromTop (26)); right.removeFromTop (4); } level.setBounds (right.removeFromTop (26)); right.removeFromTop (4); into.setBounds (right.removeFromTop (26)); r.removeFromRight (8);
            auto b = r.removeFromBottom (54); r.removeFromBottom (6); waveAt = r; const int big = std::max (120, b.getWidth() / 5); pushes[0]->setBounds (b.removeFromLeft (big)); const int n = (int) pushes.size() - 1; for (int i = 0; i < n; ++i) { b.removeFromLeft (4); pushes[(size_t) i + 1]->setBounds (b.removeFromLeft (b.getWidth() / (n - i) - (i + 1 < n ? 3 : 0))); }
        }
        void paint (juce::Graphics& g) override
        {
            g.setColour (col::raised); g.fillRoundedRectangle (getLocalBounds().reduced (3, 2).toFloat(), 3); auto top = getLocalBounds().reduced (10, 6).removeFromTop (20); g.setFont (sans (15, true)); g.setColour (col::text); g.drawText (title, top, juce::Justification::centredLeft); g.setColour (state == loop::empty || state == loop::stopped ? col::dim.brighter (0.3f) : loopColour (state)); g.drawText (info, top.withTrimmedRight (170), juce::Justification::centredRight);
            g.setColour (col::bg); g.fillRect (waveAt); const auto c = loopColour (state); g.setColour (state == loop::stopped ? col::dim : c); const float mid = (float) waveAt.getCentreY(), h = (float) waveAt.getHeight() * 0.48f; if (! wave.empty()) for (int x = 0; x < waveAt.getWidth(); ++x) { const float a = std::min (1.0f, wave[(size_t) (x * (int) wave.size() / std::max (1, waveAt.getWidth()))]) * h; g.fillRect ((float) (waveAt.getX() + x), mid - a, 1.0f, a * 2 + 1); }
            if (state == loop::playing || state == loop::over || state == loop::stopped) { g.setColour (juce::Colours::white); g.fillRect (waveAt.getX() + juce::roundToInt (at * (float) (waveAt.getWidth() - 2)), waveAt.getY(), 2, waveAt.getHeight()); }
        }
        LoopView& v; int index, state = 0, seen = -1, seenLen = -1; float at = 0; std::vector<std::unique_ptr<Push>> pushes; Btn timing { "" }, bars { "" }, then { "" }, into { "Take it out..." }; Knob level; Rectangle<int> waveAt; std::vector<float> wave; String title, info;
    };

    explicit LoopView (Processor& q) : p (q)
    {
        port.setViewedComponent (&page, false); port.setScrollBarsShown (true, false); for (auto* c : { (juce::Component*) &port, (juce::Component*) &add, (juce::Component*) &all, (juce::Component*) &keys }) addAndMakeVisible (c);
        add.setTooltip ("Puts a looper at the end of the chosen channel's effects. The Effects tab can put one anywhere"); add.onClick = [this] { p.addEffect (p.ui.master ? -1 : p.ui.track, p.ui.master ? kMasterChain : 0, fxLooper); }; all.setTooltip ("Stops every looper that sounds, or starts them all"); all.onClick = [this] { bool sounds = false; for (auto& l : now) sounds |= l.dev->state != loop::empty && l.dev->state != loop::stopped; for (auto& l : now) if ((l.dev->state != loop::empty && l.dev->state != loop::stopped) == sounds && l.dev->state != loop::empty) l.dev->tell (loop::stop); };
        keys.setTooltip ("The pedals and keys that work the loopers"); keys.onClick = [this] { listMenu(); }; setSize (900, 480); startTimerHz (30); timerCallback();
    }
    ~LoopView() override { p.engine.pedalLearn = false; }
    String placeOf (int id) const { String r; const auto& s = p.song(); s.eachChain ([&] (int t, int c, const FxChain& x) { for (auto& f : x) if (f.id == id) r = t >= 0 ? s.tracks[(size_t) t].name + (c > 0 ? ", " + chainName (c) : String()) : c >= kGroupChain && c < kGroupChain + kGroups ? s.groups[(size_t) (c - kGroupChain)].name : chainName (c); }); return r; }
    void tell (int k, int act) { if (k < (int) now.size()) now[(size_t) k].dev->tell (act); }
    void learn (int which, int act, bool every) { wanted = { 0, 0, which, act, every }; learning = true; p.engine.pedalHeard = -1; p.engine.pedalLearn = true; }
    void keysMenu (int k, int act, juce::Component& at)
    {
        PopupMenu m; m.addSectionHeader (loop::actName (act)); m.addItem ("Learn a pedal or key, for this looper", [this, k, act] { learn (k, act, false); }); m.addItem ("Learn a pedal or key, for all loopers", [this, act] { learn (-1, act, false); }); m.addItem ("Learn a pedal that sends on and off in turn", [this, k, act] { learn (k, act, true); }); bool any = false;
        for (auto& x : p.engine.loopKeys) if (x.act == act && (x.which < 0 || x.which == k)) { if (! any) m.addSeparator(); any = true; m.addItem ("Forget " + keyText (x), [this, x] { forget (x); }); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (at));
    }
    void forget (LoopKey x) { auto v = p.engine.loopKeys; std::erase (v, x); p.setLoopKeys (v); }
    void listMenu()
    {
        PopupMenu m; if (p.engine.loopKeys.empty()) m.addItem ("None yet. Right-click a button below", false, false, [] {}); for (auto& x : p.engine.loopKeys) m.addItem ("Forget " + keyText (x) + ":  " + loop::actName (x.act) + (x.which < 0 ? String (", all loopers") : ", looper " + String (x.which + 1)), [this, x] { forget (x); }); if (! p.engine.loopKeys.empty()) { m.addSeparator(); m.addItem ("Forget all of them", [this] { p.setLoopKeys ({}); }); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (keys));
    }
    void outMenu (int k, juce::Component& at)
    {
        if (k >= (int) slots.size()) return; const int id = slots[(size_t) k]; const bool there = k < (int) now.size() && now[(size_t) k].dev->holds(); PopupMenu m;
        m.addItem ("Onto a new channel's twinlane", there, false, [this, id] { const bool done = p.loopToTwinlane (id); for (auto& l : p.engine.loopers()) if (done && l.slot == id && (l.dev->state == loop::playing || l.dev->state == loop::over)) l.dev->tell (loop::stop); said = done ? "It is on a new channel, in this pattern. The looper has stopped, and still has it" : "No room for another channel"; }); m.addItem ("As an instrument", there, false, [this, id] { const int n = p.loopToInstrument (id); said = n >= 0 ? "It is instrument " + String (n).paddedLeft ('0', 2) : "No empty slot"; }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (at));
    }
    void timerCallback() override
    {
        now = p.engine.loopers(); std::vector<int> ids; for (auto& l : now) ids.push_back (l.slot); if (ids != slots) { slots = ids; rows.clear(); for (int i = 0; i < (int) slots.size(); ++i) { rows.push_back (std::make_unique<Row> (*this, i)); page.addAndMakeVisible (*rows.back()); } resized(); repaint(); }
        if (learning) { if (const int h = p.engine.pedalHeard.exchange (-1); h >= 0) { learning = false; wanted.kind = h / 128; wanted.number = h % 128; auto v = p.engine.loopKeys; std::erase_if (v, [&] (auto& x) { return x.kind == wanted.kind && x.number == wanted.number && (x.which == wanted.which || x.which < 0 || wanted.which < 0); }); v.push_back (wanted); p.setLoopKeys (v); said = keyText (wanted) + " now does: " + loop::actName (wanted.act); } }
        for (auto& r : rows) r->update(); const String t = learning ? "Press the pedal or the key now" : said.isNotEmpty() ? said : rows.empty() ? String() : "Big button: tap it twice to stop, hold it to undo, hold it while stopped to clear. Right-click any button for a pedal or key"; if (t != note) { note = t; repaint(); } add.setButtonText ("Add a looper to " + (p.ui.master ? String ("Master") : p.song().tracks[(size_t) p.ui.track].name)); all.setEnabled (! rows.empty());
    }
    void resized() override { auto r = getLocalBounds().reduced (6); auto a = r.removeFromTop (30); add.setBounds (a.removeFromLeft (240)); a.removeFromLeft (6); all.setBounds (a.removeFromLeft (130)); a.removeFromLeft (6); keys.setBounds (a.removeFromLeft (150)); foot = r.removeFromBottom (24); r.removeFromTop (4); port.setBounds (r); const int h = juce::jlimit (184, 300, rows.empty() ? 184 : r.getHeight() / (int) rows.size()); page.setSize (r.getWidth() - (h * (int) rows.size() > r.getHeight() ? 12 : 0), h * (int) rows.size()); int y = 0; for (auto& x : rows) { x->setBounds (0, y, page.getWidth(), h); y += h; } }
    void paint (juce::Graphics& g) override { g.fillAll (col::panel); g.setColour (learning ? col::rec : col::text); g.setFont (sans (14)); g.drawFittedText (note, foot, juce::Justification::centredLeft, 1, 0.8f); if (rows.empty()) g.drawFittedText ("No looper in this song yet.\nChoose the channel your guitar comes in on, turn on hear in, and press the button above.", port.getBounds().reduced (30), juce::Justification::centred, 3); }
    Processor& p; juce::Viewport port; juce::Component page; std::vector<std::unique_ptr<Row>> rows; std::vector<int> slots; std::vector<tl::Graph::Loop> now; Btn add { "" }, all { "Stop / start all" }, keys { "Pedals and keys" }; Rectangle<int> foot; String note, said; LoopKey wanted; bool learning = false;
};
juce::Component* makeLoopView (Processor& p) { return new LoopView (p); }
