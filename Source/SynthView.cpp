#include "Editor.h"
#include "SynthText.h"
using namespace tl; using juce::String; using juce::PopupMenu; using Pt = juce::Point<int>;

static juce::Colour colourOf (int type)
{
    switch (type)
    {
        case mKeys: case mOut: return col::play;                       case mOsc: case mNoise: case mAudioIn: case mString: case mPll: return col::inst;
        case mEnv: return col::vol;                                    case mLfo: return col::curve;
        default: return col::fx;
    }
}
constexpr int cardH = 180, jackW = 34;

SynthView::SynthView (Processor& pr, std::function<void (int)> a) : p (pr), automate (std::move (a))
{
    for (auto* b : { &add, &presets, &size, &boxB, &cableB, &textB }) addAndMakeVisible (b);
    boxB.setTooltip ("Type what feeds each input, such as env2 25% + lfo 5%"); cableB.setTooltip ("Patch with cables"); textB.setTooltip ("The whole patch as text, to edit, copy or paste");
    boxB.onClick = [this] { setView (asBoxes); }; cableB.onClick = [this] { setView (asCables); }; textB.onClick = [this] { setView (asText); };
    addChildComponent (code); code.setMultiLine (true, true); code.setReturnKeyStartsNewLine (true); code.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::plain))); code.setColour (juce::TextEditor::outlineColourId, col::line);
    code.onTextChange = [this] { applyText(); }; code.onEscapeKey = [this] { giveFocusBack(); };
    add.onClick = [this] { addMenu(); }; presets.onClick = [this] { presetMenu (presets, p.ui.inst); }; size.onClick = [this] { PopupMenu m; m.addItem ("Show the Cables view", true, cablesOn, [this] { cablesOn = ! cablesOn; settings().setValue ("cables", cablesOn); if (! cablesOn && view == asCables) setView (asText); resized(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (size)); };
    size.setTooltip ("Options"); cablesOn = settings().getBoolValue ("cables", false);
    view = juce::jlimit (0, 2, settings().getIntValue ("synthView7", asText)); if (view == asCables && ! cablesOn) view = asText; (view == asBoxes ? boxB : view == asCables ? cableB : textB).setToggleState (true, juce::dontSendNotification); code.setVisible (view == asText);
    addAndMakeVisible (port); port.setVisible (view != asText); port.setViewedComponent (&canvas, false); port.setScrollBarThickness (9);
}
const SynthPatch* SynthView::patch() const { const auto& v = p.song().instruments; return p.ui.inst < (int) v.size() && v[(size_t) p.ui.inst] ? v[(size_t) p.ui.inst]->synth.get() : nullptr; }
SynthView::Card* SynthView::card (int id) const { for (auto& c : cards) if (c->id == id) return c.get(); return nullptr; }
void SynthView::giveFocusBack() { if (auto* e = findParentComponentOfClass<juce::AudioProcessorEditor>()) e->grabKeyboardFocus(); }
void SynthView::setView (int v)
{
    view = v; settings().setValue ("synthView7", v); boxB.setToggleState (v == asBoxes, juce::dontSendNotification); cableB.setToggleState (v == asCables, juce::dontSendNotification); textB.setToggleState (v == asText, juce::dontSendNotification);
    port.setVisible (v != asText); code.setVisible (v == asText); built.clear(); note.clear(); typed = false; refresh(); resized(); repaint(); giveFocusBack();
}
void SynthView::showText() { if (const auto* q = patch()) { const auto t = patchText (*q); if (t != code.getText()) code.setText (t, false); note = "Edits play as you type. Click a setting to see its range. # starts a note to yourself"; noteBad = past = false; typed = false; repaint(); } }
void SynthView::applyText()
{
    const auto* q = patch(); if (q == nullptr || view != asText) return; SynthPatch made; String why;
    String beyond; caretWas = -1; if (! patchFromText (*q, code.getText(), made, why, &beyond)) { note = why; noteBad = true; repaint(); return; } // the last good patch keeps playing
    note = beyond.isNotEmpty() ? beyond : String(); past = beyond.isNotEmpty(); noteBad = false; const bool first = ! std::exchange (typed, true); // one undo step for a whole visit
    std::vector<int> gone; for (auto& m : q->modules) if (made.find (m.id) == nullptr) gone.push_back (m.id);
    p.editSynth (p.ui.inst, [&] (SynthPatch& x) { x = made; }, first); juce::ignoreUnused (gone); repaint();
}
void SynthView::paint (juce::Graphics& g)
{
    g.fillAll (col::panel); g.setColour (view != asCables && noteBad ? col::rec : view == asText && past ? col::fx : view == asText && code.hasKeyboardFocus (true) ? col::text : col::dim); g.setFont (sans (12.5f));
    g.drawFittedText (view == asText ? note : view == asBoxes ? noteBad ? note : String ("Type what feeds an input, then Enter:  env2 25% + lfo 5%") : String ("Drag between sockets, or click one for a list. The bar under an input sets how much."), 2, 28, getWidth() - 4, 30, juce::Justification::centredLeft, 2, 0.8f);
}
void SynthView::resized()
{
    auto top = getLocalBounds().removeFromTop (25); textB.setBounds (top.removeFromLeft (48)); top.removeFromLeft (3); boxB.setBounds (top.removeFromLeft (54)); top.removeFromLeft (3); cableB.setVisible (cablesOn); if (cablesOn) { cableB.setBounds (top.removeFromLeft (58)); top.removeFromLeft (3); }
    size.setBounds (top.removeFromRight (28)); top.removeFromRight (3); presets.setBounds (top.removeFromRight (66)); top.removeFromRight (3); add.setBounds (top.removeFromRight (76));
    code.setBounds (getLocalBounds().withTrimmedTop (60).withTrimmedBottom (2)); port.setBounds (getLocalBounds().withTrimmedTop (60)); layout();
}
void SynthView::layout()
{
    int x = 2, y = 2, w = 0; const int room = port.getWidth() - 12;
    for (auto& c : cards)
    {
        if (view == asBoxes) { const int h = c->height(); c->setBounds (0, y, room, h); y += h + 5; w = room; continue; }
        const int cw = c->width(); if (x > 2 && x + cw > room) { x = 2; y += cardH + 5; }
        c->setBounds (x, y, cw, cardH); x += cw + 4; w = std::max (w, x);
    }
    canvas.setSize (std::max (w, 10), view == asBoxes ? y : y + cardH + 2);
}
int SynthView::Card::height() const { return v.view != asBoxes ? cardH : 22 + (int) boxes.size() * 26 + (int) knobs.size() * kRow + (modSpec (type).outs.size() > 1 ? 18 : 0) + 4; }
void SynthView::refresh()
{
    const auto* q = patch(); if (q == nullptr) return;
    if (view == asText && code.isVisible() && code.hasKeyboardFocus (true) && ! noteBad && ! past) if (const int at = code.getCaretPosition(); at != caretWas) { caretWas = at; if (const auto s = settingInfo (code.getText(), at); s.isNotEmpty() && s != note) { note = s; repaint(); } }
    if (view == asText) { String is (p.ui.inst); is << "text"; if (is != built || ! code.hasKeyboardFocus (true)) { const bool other = is != built; built = is; if (other || (! noteBad && patchText (*q) != code.getText() && ! typed)) showText(); if (typed && ! noteBad && ! code.hasKeyboardFocus (true)) showText(); } return; }
    String now (p.ui.inst); now << ":" << view << ":"; for (auto& m : q->modules) now << m.id << "." << m.type << " ";
    if (now != built) { built = now; loose.on = false; cards.clear(); for (auto& m : q->modules) { cards.push_back (std::make_unique<Card> (*this, m.id, m.type)); canvas.addAndMakeVisible (*cards.back()); } layout(); canvas.repaint(); }
    for (auto& c : cards) c->update();
}
void SynthView::connect (int from, int out, int to, int in)
{
    p.editSynth (p.ui.inst, [=] (SynthPatch& q)
    {
        int n = 0; for (auto& c : q.cables) if (c.to == to && c.in == in) { ++n; if (c.from == from && c.out == out) return; } if (n >= 4) return; // several cables add up
        // Sounds go in at full strength. Modulation starts gentler, except where full is the point.
        const auto* a = q.find (from); const auto* b = q.find (to); if (a == nullptr || b == nullptr) return;
        const String name (modSpec (b->type).ins[(size_t) in]); const bool mod = a->type == mLfo || (a->type == mEnv && b->type != mVca), full = b->type == mVca || name == "Gate" || a->type == mKeys;
        q.cables.push_back ({ from, out, to, in, full ? 1.0f : name == "Pitch" && mod ? (a->type == mLfo ? 0.02f : 0.25f) : name == "FM" ? 0.25f : mod ? 0.35f : 1.0f });
    });
    canvas.repaint();
}
int SynthView::slotAt (Pt at) const { int i = 0; for (auto& c : cards) { const auto b = c->getBounds(); if (at.y < b.getY() || (at.y < b.getBottom() + 5 && (view == asBoxes ? at.y < b.getCentreY() : at.x < b.getCentreX()))) break; ++i; } return i; }

void SynthView::Canvas::paintOverChildren (juce::Graphics& g)
{
    const auto* q = v.patch(); if (q == nullptr) return;
    if (v.view == asBoxes) { if (v.dropAt >= 0 && ! v.cards.empty()) { const bool end = v.dropAt >= (int) v.cards.size(); const auto b = v.cards[(size_t) (end ? (int) v.cards.size() - 1 : v.dropAt)]->getBounds(); g.setColour (col::play); g.fillRect (b.getX(), end ? b.getBottom() + 1 : b.getY() - 4, b.getWidth(), 3); } return; }
    auto draw = [&] (Pt a, Pt b, juce::Colour c, float alpha)
    {
        juce::Path path; const float sag = 14.0f + 0.06f * (float) std::abs (a.x - b.x); path.startNewSubPath (a.toFloat()); path.cubicTo ((float) a.x, (float) a.y - sag, (float) b.x, (float) b.y - sag, (float) b.x, (float) b.y);
        g.setColour (juce::Colours::black.withAlpha (0.5f * alpha)); g.strokePath (path, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (alpha)); g.strokePath (path, juce::PathStrokeType (3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    for (auto& c : q->cables)
    {
        auto *a = v.card (c.from), *b = v.card (c.to); if (a == nullptr || b == nullptr) continue;
        draw (a->getPosition() + a->jack (true, c.out), b->getPosition() + b->jack (false, c.in), colourOf (a->type), v.loose.on ? 0.3f : 0.7f);
    }
    if (v.loose.on) if (auto* a = v.card (v.loose.mod)) draw (a->getPosition() + a->jack (v.loose.fromOut, v.loose.port), v.loose.at, colourOf (a->type), 1);
    if (v.dropAt >= 0 && ! v.cards.empty()) { const bool end = v.dropAt >= (int) v.cards.size(); const auto b = v.cards[(size_t) (end ? (int) v.cards.size() - 1 : v.dropAt)]->getBounds(); g.setColour (col::play); g.fillRect (end ? b.getRight() + 1 : b.getX() - 3, b.getY(), 3, b.getHeight()); }
}

SynthView::Card::Card (SynthView& s, int i, int t) : v (s), id (i), type (t)
{
    const auto& sp = modSpec (type); auto& p = v.p; const int inst = p.ui.inst;
    for (size_t k = 0; k < sp.knobs.size(); ++k)
    {
        auto n = std::make_unique<Knob>(); const int key = synKey (inst, id, (int) k); n->name = sp.knobs[k].name; n->reset = sp.knobs[k].def; n->colour = colourOf (type); n->text = sp.knobs[k].text; n->dial = v.view == asCables; n->steps = sp.knobs[k].steps;
        n->onTouch = [&p, key] (bool d) { p.touch (p.ui.track, key, d); }; n->onChange = [&p, key] (float x) { p.setParam (p.ui.track, key, x); }; n->onMenu = [this, key] { v.automate (key); };
        addAndMakeVisible (*n); knobs.push_back (std::move (n));
    }
    if (v.view != asBoxes) return;
    for (int k = 0; k < (int) sp.ins.size(); ++k)
    {
        Box b; b.text = std::make_unique<juce::TextEditor>(); b.list = std::make_unique<Btn> (String::charToString (0x25be)); auto& t2 = *b.text;
        t2.setFont (sans (12.5f)); t2.setIndents (4, 3); t2.setColour (juce::TextEditor::outlineColourId, col::line); t2.setColour (juce::TextEditor::focusedOutlineColourId, col::play); t2.setSelectAllWhenFocused (true); t2.setTextToShowWhenEmpty (String (sp.ins[(size_t) k]) == "Gate" ? "keys" : "-", col::dim.withAlpha (0.7f));
        t2.onReturnKey = [this, k] { applyBox (k); if (! boxes[(size_t) k].bad) v.giveFocusBack(); }; t2.onFocusLost = [this, k] { applyBox (k); };
        t2.onEscapeKey = [this, k] { if (const auto* q = v.patch()) boxes[(size_t) k].text->setText (sourcesText (*q, id, k), false); v.giveFocusBack(); };
        b.list->onClick = [this, k] { v.jackMenu (id, false, k); }; addAndMakeVisible (t2); addAndMakeVisible (*b.list); boxes.push_back (std::move (b));
    }
}
void SynthView::Card::applyBox (int k)
{
    auto& p = v.p; auto& b = boxes[(size_t) k]; const auto* q = v.patch(); if (q == nullptr || q->find (id) == nullptr) return; const auto typed = b.text->getText().trim(); if (typed == sourcesText (*q, id, k)) { if (b.bad) { v.noteBad = false; v.repaint(); } b.bad = false; b.text->setColour (juce::TextEditor::outlineColourId, col::line); b.text->setColour (juce::TextEditor::focusedOutlineColourId, col::play); b.text->setTooltip ({}); repaint(); return; }
    auto trial = *q; String why; b.bad = ! setSources (trial, id, k, typed, why); b.text->setTooltip (why); b.text->setColour (juce::TextEditor::outlineColourId, b.bad ? col::rec : col::line); b.text->setColour (juce::TextEditor::focusedOutlineColourId, b.bad ? col::rec : col::play); b.text->repaint();
    v.noteBad = b.bad; v.note = b.bad ? modSpec (type).ins[(size_t) k] + String (": ") + why : String(); v.repaint(); if (b.bad) return;
    p.editSynth (p.ui.inst, [&] (SynthPatch& x) { x = trial; });
}
int SynthView::Card::width() const { const auto& sp = modSpec (type); const int cols = knobs.size() <= 2 ? 1 : ((int) knobs.size() + 1) / 2; return std::max ({ 58, cols * 52, (int) (sp.ins.size() + sp.outs.size()) * jackW }) + 8; }
Pt SynthView::Card::jack (bool out, int k) const { const int outs = (int) modSpec (type).outs.size(); return { out ? getWidth() - 4 - (outs - k) * jackW + jackW / 2 : 4 + k * jackW + jackW / 2, cardH - 18 }; }
int SynthView::Card::jackAt (Pt q, bool& out) const
{
    const auto& sp = modSpec (type); if (v.view == asBoxes || q.y < cardH - 38) return -1;
    for (int o = 0; o < 2; ++o) for (int k = 0; k < (int) (o ? sp.outs : sp.ins).size(); ++k) if (std::abs (q.x - jack (o == 1, k).x) <= jackW / 2) { out = o == 1; return k; }
    return -1;
}
void SynthView::Card::resized()
{
    if (v.view == asBoxes)
    {
        auto r = getLocalBounds().withTrimmedTop (22).reduced (6, 0); for (auto& b : boxes) { auto q = r.removeFromTop (26).withTrimmedTop (2).withTrimmedLeft (74); b.list->setBounds (q.removeFromRight (24)); q.removeFromRight (2); b.text->setBounds (q); }
        for (auto& k : knobs) k->setBounds (r.removeFromTop (kRow).withTrimmedBottom (2)); return;
    }
    const int cols = knobs.size() <= 2 ? 1 : ((int) knobs.size() + 1) / 2, w = (getWidth() - 8) / cols;
    for (size_t i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (4 + (int) (i % (size_t) cols) * w, 19 + (int) (i / (size_t) cols) * 61, w, 61);
}
void SynthView::Card::update()
{
    auto& p = v.p; const auto* q = v.patch(); const auto* m = q ? q->find (id) : nullptr; if (m == nullptr) return; const auto t = (size_t) p.ui.track;
    for (int k = 0; k < (int) boxes.size(); ++k) if (auto& b = boxes[(size_t) k]; ! b.bad && ! b.text->hasKeyboardFocus (true)) if (const auto now = sourcesText (*q, id, k); now != b.text->getText()) { b.text->setText (now, false); b.text->setCaretPosition (0); }
    for (size_t k = 0; k < knobs.size(); ++k)
    {
        if (knobs[k]->held) continue; float x = m->v[k]; const auto& c = p.pattern().tracks[t].curves[synKey (p.ui.inst, id, (int) k)];
        if (! c.empty() && p.engine.playing) x = evalCurve (c, p.engine.trackLine[t]); const bool moved = p.lfoAt (-1, synKey (p.ui.inst, id, (int) k), x); knobs[k]->set (x, moved || ! c.empty());
    }
}
void SynthView::Card::paint (juce::Graphics& g)
{
    const auto& sp = modSpec (type); const auto c = colourOf (type);
    g.setColour (hold == 1 ? col::raised.brighter (0.15f) : col::raised); g.fillRoundedRectangle (getLocalBounds().toFloat(), 1.5f); g.setColour (c); g.fillRoundedRectangle (getLocalBounds().removeFromTop (18).toFloat(), 1.5f);
    g.setColour (col::bg); g.setFont (sans (12, true)); g.drawText (v.patch() ? moduleName (*v.patch(), id) : String (sp.name), 6, 0, getWidth() - 24, 18, juce::Justification::centredLeft);
    if (type != mOut) { const float x = (float) getWidth() - 11; g.drawLine (x - 3, 6, x + 3, 12, 2); g.drawLine (x - 3, 12, x + 3, 6, 2); }
    const auto* q = v.patch(); if (q == nullptr) return;
    if (v.view == asBoxes)
    {
        g.setFont (sans (13)); g.setColour (col::text.withAlpha (0.85f)); for (int k = 0; k < (int) boxes.size(); ++k) g.drawFittedText (sp.ins[(size_t) k], 6, 24 + k * 26, 66, 24, juce::Justification::centredLeft, 1, 0.7f);
        if (sp.outs.size() > 1) { String t ("gives  "); for (auto& o : sp.outs) t << moduleName (*q, id) << "." << portSlug (o) << "   "; g.setFont (sans (12)); g.setColour (c); g.drawFittedText (t, 6, getHeight() - 20, getWidth() - 12, 16, juce::Justification::centredLeft, 1, 0.6f); }
        return;
    }
    g.setFont (sans (10.5f));
    for (int o = 0; o < 2; ++o)
        for (int k = 0; k < (int) (o ? sp.outs : sp.ins).size(); ++k)
        {
            const auto j = jack (o == 1, k); if (o) { g.setColour (col::bg.withAlpha (0.55f)); g.fillRoundedRectangle ((float) j.x - jackW / 2 + 1, cardH - 38, jackW - 2, 35, 1.5f); }
            g.setColour (col::text.withAlpha (0.85f)); g.drawFittedText ((o ? sp.outs : sp.ins)[(size_t) k], j.x - jackW / 2, cardH - 38, jackW, 12, juce::Justification::centred, 1, 0.6f);
            const SynthCable* wire = nullptr; bool used = false; int many = 0; for (auto& w : q->cables) { if (! o && w.to == id && w.in == k) { wire = &w; ++many; } used |= o && w.from == id && w.out == k; }
            g.setColour (col::bg); g.fillEllipse ((float) j.x - 6, (float) j.y - 6, 12, 12); g.setColour (wire || used ? c : col::dim); g.drawEllipse ((float) j.x - 6, (float) j.y - 6, 12, 12, 2);
            if (many > 1) { g.setColour (col::text); g.drawText ("x" + String (many), j.x - 14, cardH - 12, 28, 11, juce::Justification::centred); }
            else if (wire)
            {
                g.setColour (col::bg); g.fillRect (j.x - 14, cardH - 9, 28, 6); g.setColour (col::text); const float w = 14 * std::sqrt (std::abs (wire->amount)); g.fillRect ((float) j.x - (wire->amount < 0 ? w : 0), (float) cardH - 9, std::max (1.0f, w), 6.0f);
            }
        }
}
void SynthView::Card::mouseMove (const juce::MouseEvent& e) { bool out = false; setMouseCursor (jackAt (e.getPosition(), out) < 0 ? juce::MouseCursor::NormalCursor : ! out && e.y > cardH - 11 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); }
void SynthView::Card::mouseDown (const juce::MouseEvent& e)
{
    hold = 0; bool out = false; port = jackAt (e.getPosition(), out); auto& p = v.p;
    if (port >= 0)
    {
        if (e.mods.isPopupMenu()) return v.jackMenu (id, out, port);
        const auto* q = v.patch(); const SynthCable* w = nullptr; int many = 0; for (auto& c : q->cables) if (! out && c.to == id && c.in == port) { w = &c; ++many; }
        if (w && many == 1 && e.y > cardH - 11) { hold = 3; amountFrom = w->amount; p.pushUndo(); return; }
        hold = 2; v.loose = { false, out, id, port, e.getEventRelativeTo (&v.canvas).getPosition() }; return;
    }
    if (e.y >= 18) return;
    if (e.mods.isPopupMenu()) return menu();
    if (e.x > getWidth() - 20 && type != mOut) { juce::MessageManager::callAsync ([w = juce::Component::SafePointer<SynthView> (&v), i = id, inst = p.ui.inst] { if (w) w->p.removeModule (inst, i); }); return; } // after this click: the card goes away
    hold = 1;
}
void SynthView::Card::mouseDrag (const juce::MouseEvent& e)
{
    auto& p = v.p; const auto at = e.getEventRelativeTo (&v.canvas).getPosition();
    if (hold == 3)
    {
        // Finer near zero, where vibrato and gentle filter moves live.
        auto bend = [] (float a) { return a < 0 ? -std::sqrt (-a) : std::sqrt (a); }; float x = juce::jlimit (-1.0f, 1.0f, bend (amountFrom) + (float) e.getDistanceFromDragStartX() / (e.mods.isShiftDown() ? 700.0f : 120.0f)); if (std::abs (x) < 0.03f && ! e.mods.isShiftDown()) x = 0; if (std::abs (x) > 0.98f) x = x > 0 ? 1.0f : -1.0f;
        p.editSynth (p.ui.inst, [&] (SynthPatch& q) { for (auto& c : q.cables) if (c.to == id && c.in == port) c.amount = x * std::abs (x); }, false); repaint();
    }
    else if (hold == 2 && (v.loose.on || e.getDistanceFromDragStart() > 5))
    {
        if (! v.loose.on)
        {
            v.loose.on = true;
            if (! v.loose.fromOut) // pulling a plugged cable takes hold of that end
            {
                SynthCable w; bool found = false; for (auto& c : v.patch()->cables) if (c.to == id && c.in == port) { w = c; found = true; }
                if (found) { p.editSynth (p.ui.inst, [&] (SynthPatch& q) { std::erase_if (q.cables, [&] (auto& c) { return c.to == id && c.in == port && c.from == w.from && c.out == w.out; }); }); v.loose.fromOut = true; v.loose.mod = w.from; v.loose.port = w.out; }
            }
        }
        v.loose.at = at; v.canvas.repaint();
    }
    else if (hold == 1 && e.getDistanceFromDragStart() > 6) { v.dropAt = v.slotAt (at); v.canvas.repaint(); }
}
void SynthView::Card::mouseUp (const juce::MouseEvent& e)
{
    const int was = std::exchange (hold, 0); auto& p = v.p; const auto at = e.getEventRelativeTo (&v.canvas).getPosition();
    if (was == 2)
    {
        const auto h = v.loose; v.loose.on = false; v.canvas.repaint();
        if (! h.on) return v.jackMenu (h.mod, h.fromOut, h.port);
        for (auto& c : v.cards)
        {
            bool out = false; const int k = c->jackAt (at - c->getPosition(), out); if (k < 0 || ! c->getBounds().contains (at) || out == h.fromOut) continue;
            if (h.fromOut) v.connect (h.mod, h.port, c->id, k); else v.connect (c->id, k, h.mod, h.port); return;
        }
    }
    else if (was == 1 && v.dropAt >= 0)
    {
        const int to = std::exchange (v.dropAt, -1); v.canvas.repaint();
        juce::MessageManager::callAsync ([w = juce::Component::SafePointer<SynthView> (&v), to, i = id, inst = p.ui.inst]
        {
            if (w) w->p.editSynth (inst, [=] (SynthPatch& q) { auto a = std::find_if (q.modules.begin(), q.modules.end(), [=] (auto& m) { return m.id == i; }); if (a == q.modules.end()) return; const int from = (int) (a - q.modules.begin()); const auto m = *a; q.modules.erase (a); q.modules.insert (q.modules.begin() + (to > from ? to - 1 : to), m); });
        });
    }
}
void SynthView::Card::mouseDoubleClick (const juce::MouseEvent& e)
{
    bool out = false; const int k = jackAt (e.getPosition(), out); if (k < 0 || out || e.y <= cardH - 11) return;
    v.p.editSynth (v.p.ui.inst, [&] (SynthPatch& q) { for (auto& c : q.cables) if (c.to == id && c.in == k) c.amount = 1; }); repaint();
}
void SynthView::Card::menu()
{
    PopupMenu m; auto* p = &v.p; const int i = id, inst = p->ui.inst; m.addSectionHeader (modSpec (type).hint);
    m.addItem ("Duplicate", type != mOut && v.patch()->freeId() >= 0, false, [=] { p->editSynth (inst, [=] (SynthPatch& q) { const auto* a = q.find (i); const int n = q.freeId(); if (a == nullptr || n < 0) return; auto x = *a; x.id = n; x.num = 0; const auto at = std::find_if (q.modules.begin(), q.modules.end(), [=] (auto& y) { return y.id == i; }); q.modules.insert (at + 1, x); }); });
    m.addItem ("Unplug everything", [=] { p->editSynth (inst, [=] (SynthPatch& q) { std::erase_if (q.cables, [=] (auto& c) { return c.from == i || c.to == i; }); }); });
    m.addItem ("Remove", type != mOut, false, [=] { p->removeModule (inst, i); }); m.showMenuAsync (PopupMenu::Options());
}
void SynthView::jackMenu (int mod, bool out, int port)
{
    const auto* q = patch(); const auto* me = q ? q->find (mod) : nullptr; if (me == nullptr) return; PopupMenu m, amount; const int inst = p.ui.inst;
    m.addSectionHeader (moduleName (*q, mod) + (out ? " feeds" : "." + portSlug (modSpec (me->type).ins[(size_t) port]) + " is fed by"));
    for (auto& x : q->modules)
    {
        const auto& sp = modSpec (x.type); if (x.id == mod) continue; PopupMenu sub; const auto& ports = out ? sp.ins : sp.outs;
        for (int k = 0; k < (int) ports.size(); ++k)
        {
            bool on = false; for (auto& c : q->cables) on |= out ? c.from == mod && c.out == port && c.to == x.id && c.in == k : c.to == mod && c.in == port && c.from == x.id && c.out == k;
            auto pick = [this, out, mod, port, id = x.id, k, on, inst] { const int from = out ? mod : id, fo = out ? port : k, to = out ? id : mod, ti = out ? k : port; if (on) p.editSynth (inst, [=] (SynthPatch& z) { std::erase_if (z.cables, [=] (auto& c) { return c.from == from && c.out == fo && c.to == to && c.in == ti; }); }); else connect (from, fo, to, ti); };
            if (ports.size() == 1) m.addItem (moduleName (*q, x.id), true, on, pick); else sub.addItem (ports[(size_t) k], true, on, pick);
        }
        if (ports.size() > 1) m.addSubMenu (moduleName (*q, x.id), sub);
    }
    m.addSeparator();
    bool any = false; for (auto& c : q->cables) any |= out ? c.from == mod && c.out == port : c.to == mod && c.in == port;
    m.addItem ("Unplug", any, false, [this, inst, out, mod, port] { p.editSynth (inst, [=] (SynthPatch& z) { std::erase_if (z.cables, [=] (auto& c) { return out ? c.from == mod && c.out == port : c.to == mod && c.in == port; }); }); });
    if (! out && any) { for (int a : { 100, 50, 25, 10, 5, 2, -10, -50, -100 }) amount.addItem (String (a) + "%", [this, inst, mod, port, a] { p.editSynth (inst, [=] (SynthPatch& z) { for (auto& c : z.cables) if (c.to == mod && c.in == port) c.amount = (float) a / 100; }); }); m.addSubMenu ("Amount", amount); }
    m.showMenuAsync (PopupMenu::Options());
}
void SynthView::addMenu()
{
    const auto* q = patch(); if (q == nullptr) return; const int id = q->freeId(), inst = p.ui.inst; PopupMenu m;
    if (id < 0) return tell ("The patch is full", "A synth holds up to " + String (kMaxModules) + " modules.");
    auto item = [&] (int type) { m.addItem (String (modSpec (type).name) + "   " + modSpec (type).hint, [this, type, id, inst] { p.editSynth (inst, [=] (SynthPatch& z) { auto at = std::find_if (z.modules.begin(), z.modules.end(), [] (auto& x) { return x.type == mOut; }); z.modules.insert (at, makeModule (type, id)); }); if (auto* c = card (id)) port.setViewPosition (std::max (0, c->getX() - 60), c->getY()); }); };
    m.addSectionHeader ("Sound"); for (int t : { (int) mOsc, (int) mNoise, (int) mString, (int) mAudioIn, (int) mPll }) item (t);
    m.addSectionHeader ("Shape"); for (int t : { (int) mFilter, (int) mVca, (int) mMixer, (int) mShaper, (int) mRing }) item (t);
    m.addSectionHeader ("Move"); for (int t : { (int) mEnv, (int) mLfo }) item (t);
    bool keys = false; for (auto& x : q->modules) keys |= x.type == mKeys; if (! keys) item (mKeys);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (add));
}
void SynthView::presetMenu (juce::Component& at, int slot) { presetList (slot).showMenuAsync (PopupMenu::Options().withTargetComponent (at)); }
PopupMenu SynthView::presetList (int slot)
{
    PopupMenu m; const auto& n = synthPresetNames();
    for (int i = 0; i < n.size(); ++i)
    {
        if (i == 1 || i == 8 || i == 11 || i == 13 || i == 14) m.addSeparator();
        m.addItem (n[i] + (i == 11 || i == 12 ? "   plays your audio input while a note is held" : i == 14 ? "   locks on to your guitar (PLL)" : i == 15 ? "   one and two octaves below it (PLL)" : i == 16 ? "   with a fifth and an octave (PLL)" : i == 17 ? "   a slow, loose PLL that slips and growls" : i >= 18 ? "   takes its notes from your guitar" : ""), [this, i, slot]
        {
            p.edit ([&] (Song& s) { if (slot >= (int) s.instruments.size()) s.instruments.resize ((size_t) slot + 1); s.instruments[(size_t) slot] = makeSynth (i); }); p.selectInstrument (slot);
        });
    }
    return m;
}
