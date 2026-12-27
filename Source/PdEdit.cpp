#include "Editor.h"
#include "Manual.h"
#include "PdEdit.h"
using namespace tl; using juce::String; using juce::Colour; using juce::Rectangle; using juce::PopupMenu; using P = juce::Point<float>;

// The boxes and cords of a Pd patch, to look at and to change. Every change goes to the engine at once; moving a box only changes the file.
namespace
{
juce::Font pdFont (float h = 12.5f) { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain)); }
struct Names : juce::Component // what the name being typed could become
{
    std::vector<std::pair<String, String>> v; int sel = 0; std::function<void (int)> onPick;
    void look (const String& typed)
    {
        v.clear(); sel = 0; if (typed.isNotEmpty() && ! typed.containsChar (' '))
        {
            static const std::pair<const char*, const char*> own[] = { { "tl-knob", "a knob: name lowest highest start log Hz" }, { "tl-knob~", "the same as a smooth signal" }, { "tl-env~", "envelope: attack decay sustain release" }, { "tl-shift~", "pitch shift: semitones, window ms" }, { "tl-clock", "counts the song's sixteenths" } };
            for (auto& o : own) if (String (o.first).startsWithIgnoreCase (typed)) v.push_back ({ o.first, o.second }); const auto& m = Manual::pd(); for (auto& [n, p] : m.pages) if (n.startsWithIgnoreCase (typed) && v.size() < 9) v.push_back ({ n, p.about.upToFirstOccurrenceOf (".", false, false) }); if (typed.length() > 1) for (auto& [n, p] : m.pages) if (v.size() < 9 && ! n.startsWithIgnoreCase (typed) && (n.containsIgnoreCase (typed) || p.about.containsIgnoreCase (typed))) v.push_back ({ n, p.about.upToFirstOccurrenceOf (".", false, false) });
        }
        if (v.size() == 1 && v[0].first == typed) v.clear(); setSize (430, (int) v.size() * 22); setVisible (! v.empty()); repaint();
    }
    void paint (juce::Graphics& g) override { g.fillAll (Colour (0xff202226)); for (int i = 0; i < (int) v.size(); ++i) { if (i == sel) { g.setColour (col::cursor); g.fillRect (0, i * 22, getWidth(), 22); } g.setColour (col::text); g.setFont (pdFont (14)); g.drawText (v[(size_t) i].first, 8, i * 22, 120, 22, juce::Justification::centredLeft); g.setColour (col::text.withAlpha (0.6f)); g.setFont (sans (12)); g.drawText (v[(size_t) i].second, 132, i * 22, getWidth() - 138, 22, juce::Justification::centredLeft); } g.setColour (col::play); g.drawRect (getLocalBounds()); }
    void mouseDown (const juce::MouseEvent& e) override { if (onPick) onPick (e.y / 22); }
};
}

struct PdPane::Sheet : juce::Component, juce::KeyListener
{
    explicit Sheet (PdPane& p) : pane (p) { setWantsKeyboardFocus (true); addChildComponent (names); names.onPick = [this] (int i) { take (i); }; }
    PdPane& pane; std::shared_ptr<PdCanvas> top = std::make_shared<PdCanvas>(); std::vector<int> path; std::vector<PatchCore::Ports> io; std::set<int> sel; int cord = -1; float zoom = 1; P origin; std::map<int, String> value;
    std::unique_ptr<juce::TextEditor> box; int editing = -1; PdCanvas::Kind fresh = PdCanvas::object; P freshAt; int freshFrom = -1; Names names; enum Doing { nothing, moving, wiring, choosing, turning } doing = nothing; P from, now; std::vector<P> was; int wireBox = -1, wireOut = 0; bool changed = false; Rectangle<float> marquee; float turned = 0;
    static std::shared_ptr<PdCanvas>& clipboard() { static std::shared_ptr<PdCanvas> c; return c; }

    PdCanvas& here() { auto* c = top.get(); for (int k : path) if (k < (int) c->boxes.size() && c->boxes[(size_t) k].inside) c = c->boxes[(size_t) k].inside.get(); return *c; }
    String words (const PdCanvas::Box& b) const { if (b.kind == PdCanvas::number) return "0"; if (b.kind == PdCanvas::other) return "drawing"; auto t = PdCanvas::shown (b.text); if (b.kind == PdCanvas::sub) return t.isEmpty() ? String ("graph") : t; if (b.kind == PdCanvas::object) { const auto f = t.upToFirstOccurrenceOf (" ", false, false); for (auto* g : { "hsl", "vsl", "nbx", "tgl", "hradio", "vradio", "bng", "vu", "cnv" }) if (f == g) return f; } if (b.kind == PdCanvas::comment && t.startsWith ("tl-info")) t = t.fromFirstOccurrenceOf (" - ", false, false); return t; }
    Rectangle<float> area (int i) { const auto& b = here().boxes[(size_t) i]; const auto t = i == editing && box ? box->getText() : words (b); const float n = (float) t.length(); if (b.kind == PdCanvas::comment) return { b.x, b.y, std::min (460.0f, 7.6f * n + 8), n > 60 ? (float) (18 * (1 + (int) n / 60)) : 20.0f }; const int most = i < (int) io.size() ? std::max (io[(size_t) i].in, io[(size_t) i].out) : 1; return { b.x, b.y, std::max ({ 34.0f, 7.6f * n + 10, 14.0f * (float) most }), 21 }; }
    P port (int i, bool out, int k) { const auto r = area (i); const int n = i < (int) io.size() ? (out ? io[(size_t) i].out : io[(size_t) i].in) : 1; const float x = n < 2 ? r.getX() + 5 : r.getX() + 5 + (r.getWidth() - 10) * (float) k / (float) (n - 1); return { x, out ? r.getBottom() : r.getY() }; }
    P in (P screen) const { return screen / zoom + origin; } P out (P p) const { return (p - origin) * zoom; }
    void fit (bool again = true)
    {
        auto* v = findParentComponentOfClass<juce::Viewport>(); if (v == nullptr) return; Rectangle<float> all; for (int i = 0; i < (int) here().boxes.size(); ++i) all = i == 0 ? area (i) : all.getUnion (area (i)); all = all.expanded (30); const float w = (float) v->getWidth() - 2, h = (float) v->getHeight() - 2; if (again) zoom = here().boxes.empty() ? 1.2f : juce::jlimit (0.65f, 1.35f, std::min (w / all.getWidth(), h / all.getHeight()));
        if (doing == nothing) origin = { std::min (0.0f, all.getX()), std::min (0.0f, all.getY()) }; if (again && ! here().boxes.empty() && doing == nothing) origin = all.getTopLeft(); setSize (std::max ((int) w, (int) ((all.getRight() + 60 - origin.x) * zoom)), std::max ((int) h, (int) ((all.getBottom() + 60 - origin.y) * zoom))); repaint();
    }
    void openPath (std::vector<int> p) { finish (false); path = std::move (p); sel.clear(); cord = -1; pane.ask(); fit(); pane.refresh(); }

    // ---- drawing
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Colour (0xffe9e9e6)); g.addTransform (juce::AffineTransform::translation (-origin.x, -origin.y).scaled (zoom)); auto& c = here(); const int n = (int) c.boxes.size(); auto good = [&] (int i) { return i >= 0 && i < n; };
        if (n == 0) { g.setColour (Colour (0xff8a8d92)); g.setFont (sans (16)); g.drawText ("Double-click to put something here", Rectangle<float> (origin.x + 20, origin.y + 20, 400, 30), juce::Justification::centredLeft); }
        for (int k = 0; k < (int) c.cords.size(); ++k) { const auto& x = c.cords[(size_t) k]; if (! good (x.from) || ! good (x.to)) continue; const bool sig = x.from < (int) io.size() && (io[(size_t) x.from].sigOut >> std::min (31, x.out)) & 1; g.setColour (k == cord ? Colour (0xffe0452f) : sig ? Colour (0xff2c62d6) : Colour (0xff55575c)); g.drawLine ({ port (x.from, true, x.out), port (x.to, false, x.in) }, k == cord ? 2.6f : sig ? 2.0f : 1.1f); }
        for (int i = 0; i < n; ++i)
        {
            const auto& b = c.boxes[(size_t) i]; const auto r = area (i); const bool on = sel.count (i) > 0, bad = i < (int) io.size() && ! io[(size_t) i].ok; g.setFont (pdFont()); if (i == editing) continue;
            if (b.kind == PdCanvas::comment) { if (on) { g.setColour (Colour (0x332c62d6)); g.fillRect (r); } g.setColour (Colour (0xff5a5d63)); g.drawFittedText (words (b), r.toNearestInt(), juce::Justification::topLeft, 6, 1.0f); continue; }
            juce::Path p; if (b.kind == PdCanvas::message) { p.startNewSubPath (r.getTopLeft()); p.lineTo (r.getRight() + 5, r.getY()); p.lineTo (r.getRight(), r.getY() + 5); p.lineTo (r.getRight(), r.getBottom() - 5); p.lineTo (r.getRight() + 5, r.getBottom()); p.lineTo (r.getBottomLeft()); p.closeSubPath(); } else if (b.kind == PdCanvas::number) { p.startNewSubPath (r.getTopLeft()); p.lineTo (r.getRight() - 6, r.getY()); p.lineTo (r.getRight(), r.getY() + 6); p.lineTo (r.getBottomRight()); p.lineTo (r.getBottomLeft()); p.closeSubPath(); } else p.addRectangle (r);
            const bool knob = b.text.startsWith ("tl-knob"); g.setColour (on ? Colour (0xffd4e3ff) : bad ? Colour (0xffffdcd6) : knob ? Colour (0xffcfe0ff) : b.kind == PdCanvas::sub ? Colour (0xffeef2e4) : Colour (0xfffafafa)); g.fillPath (p); g.setColour (bad ? Colour (0xffd0321c) : on ? Colour (0xff2c62d6) : Colour (0xff3b3d42)); g.strokePath (p, juce::PathStrokeType (on || bad ? 1.8f : 1.0f));
            g.setColour (bad ? Colour (0xffb02412) : Colour (0xff202226)); const auto v = value.find (i); g.drawText (v != value.end() ? v->second : words (b), r.translated (5, 0), juce::Justification::centredLeft, false);
            if (i < (int) io.size()) { const auto& q = io[(size_t) i]; for (int k = 0; k < q.in; ++k) { const auto at = port (i, false, k); g.setColour ((q.sigIn >> std::min (31, k)) & 1 ? Colour (0xff2c62d6) : Colour (0xff3b3d42)); g.fillRect (at.x - 4, at.y - 1, 8.0f, 3.0f); } for (int k = 0; k < q.out; ++k) { const auto at = port (i, true, k); g.setColour ((q.sigOut >> std::min (31, k)) & 1 ? Colour (0xff2c62d6) : Colour (0xff3b3d42)); g.fillRect (at.x - 4, at.y - 2, 8.0f, 3.0f); } }
        }
        if (doing == wiring) { g.setColour (Colour (0xffe0452f)); g.drawLine ({ port (wireBox, true, wireOut), now }, 2.2f); int t = 0, k = 0; if (target (now, t, k)) { const auto at = port (t, false, k); g.fillEllipse (at.x - 5, at.y - 5, 10, 10); } } if (doing == choosing) { g.setColour (Colour (0x332c62d6)); g.fillRect (marquee); g.setColour (Colour (0xff2c62d6)); g.drawRect (marquee, 1); }
    }
    // ---- what is under the mouse
    int boxAt (P p) { for (int i = (int) here().boxes.size(); --i >= 0;) if (area (i).expanded (1).contains (p)) return i; return -1; }
    bool outletAt (P p, int& b, int& k) { float best = 9; bool hit = false; for (int i = 0; i < (int) std::min (io.size(), here().boxes.size()); ++i) for (int o = 0; o < io[(size_t) i].out; ++o) { const auto at = port (i, true, o); if (p.y < at.y - 6 || p.y > at.y + 9) continue; const float d = std::abs (at.x - p.x); if (d < best) { best = d; b = i; k = o; hit = true; } } return hit; }
    bool target (P p, int& b, int& k) { for (int i = (int) std::min (io.size(), here().boxes.size()); --i >= 0;) { if (i == wireBox || io[(size_t) i].in == 0 || ! area (i).expanded (6, 12).contains (p)) continue; float best = 1.0e9f; for (int q = 0; q < io[(size_t) i].in; ++q) if (const float d = std::abs (port (i, false, q).x - p.x); d < best) { best = d; k = q; } b = i; return true; } return false; }
    int cordAt (P p) { auto& c = here(); for (int k = (int) c.cords.size(); --k >= 0;) { const auto& x = c.cords[(size_t) k]; if (x.from >= (int) c.boxes.size() || x.to >= (int) c.boxes.size()) continue; P near; if (juce::Line<float> (port (x.from, true, x.out), port (x.to, false, x.in)).getDistanceFromPoint (p, near) < 5 / zoom) return k; } return -1; }

    // ---- the mouse
    void mouseMove (const juce::MouseEvent& e) override { int b = 0, k = 0; const auto p = in (e.position); setMouseCursor (outletAt (p, b, k) ? juce::MouseCursor::CrosshairCursor : boxAt (p) >= 0 ? juce::MouseCursor::DraggingHandCursor : cordAt (p) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        finish (true); grabKeyboardFocus(); from = now = in (e.position); doing = nothing; changed = false; const int b = boxAt (from); if (e.mods.isPopupMenu()) return menu (b);
        if (b >= 0 && e.mods.isCommandDown()) { const auto kind = here().boxes[(size_t) b].kind; if (kind == PdCanvas::message) { pane.plug.poke (path, b, true, 0); sel = { b }; repaint(); return; } if (kind == PdCanvas::number) { doing = turning; turned = value.count (b) ? value[b].getFloatValue() : 0; sel = { b }; return; } }
        if (int w = 0, o = 0; outletAt (from, w, o)) { doing = wiring; wireBox = w; wireOut = o; cord = -1; repaint(); return; }
        if (b >= 0) { cord = -1; if (e.mods.isShiftDown()) { if (sel.count (b)) sel.erase (b); else sel.insert (b); } else if (sel.count (b) == 0) sel = { b }; doing = moving; was.clear(); for (auto& x : here().boxes) was.push_back ({ x.x, x.y }); repaint(); return; }
        if (! e.mods.isShiftDown()) sel.clear(); cord = cordAt (from); if (cord < 0) { doing = choosing; marquee = {}; } repaint(); pane.refresh();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        now = in (e.position); const auto d = now - from; if (doing == moving && (changed || d.getDistanceFromOrigin() > 3)) { changed = true; for (int i : sel) if (i < (int) was.size()) { here().boxes[(size_t) i].x = std::max (0.0f, std::round (was[(size_t) i].x + d.x)); here().boxes[(size_t) i].y = std::max (0.0f, std::round (was[(size_t) i].y + d.y)); } }
        if (doing == choosing) { marquee = Rectangle<float> (from, now); sel.clear(); for (int i = 0; i < (int) here().boxes.size(); ++i) if (area (i).intersects (marquee)) sel.insert (i); } if (doing == turning) { const float v = std::round (turned + (float) -e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 1.0f : 0.5f)); value[*sel.begin()] = String (v); pane.plug.poke (path, *sel.begin(), false, v); } repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        const auto was2 = std::exchange (doing, nothing); if (was2 == moving && changed) { pane.keep(); pane.plug.moved (pane.text()); pane.refresh(); fit (false); }
        if (was2 == wiring) { int t = 0, k = 0; if (target (now, t, k)) { const PdCanvas::Cord c { wireBox, wireOut, t, k }; auto& v = here().cords; if (const auto i = std::find (v.begin(), v.end(), c); i != v.end()) v.erase (i); else v.push_back (c); pane.commit(); } } repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override { const auto p = in (e.position); const int b = boxAt (p); if (b >= 0) { if (here().boxes[(size_t) b].kind == PdCanvas::sub) { auto q = path; q.push_back (b); openPath (q); } else edit (b); } else if (cordAt (p) < 0) add (PdCanvas::object, p); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (! e.mods.isCommandDown()) { if (auto* v = findParentComponentOfClass<juce::Viewport>()) v->mouseWheelMove (e.getEventRelativeTo (v), w); return; } zoom = juce::jlimit (0.4f, 2.5f, zoom * (w.deltaY > 0 ? 1.1f : 1 / 1.1f)); finish (true); fit (false); }
    void menu (int b)
    {
        if (b >= 0 && sel.count (b) == 0) sel = { b }; repaint(); PopupMenu m; const auto at = from; if (b >= 0)
        {
            const auto k = here().boxes[(size_t) b]; const auto name = PdCanvas::shown (k.text).upToFirstOccurrenceOf (" ", false, false); if (k.kind == PdCanvas::sub) m.addItem ("Go inside", [this, b] { auto q = path; q.push_back (b); openPath (q); }); if (k.kind != PdCanvas::other) m.addItem ("Change its text", [this, b] { edit (b); }); if (k.kind == PdCanvas::object) m.addItem ("Help for " + name, [name] { if (helpFromPatch()) helpFromPatch() (name, 2); }); if (k.kind == PdCanvas::message) m.addItem ("Send it now   (Ctrl+click)", [this, b] { pane.plug.poke (path, b, true, 0); }); m.addSeparator(); m.addItem ("Copy", [this] { copy(); }); m.addItem ("Duplicate", [this] { copy(); paste(); }); m.addItem ("Delete", [this] { erase(); });
        }
        else { m.addItem ("Object", [this, at] { add (PdCanvas::object, at); }); m.addItem ("Message", [this, at] { add (PdCanvas::message, at); }); m.addItem ("Number", [this, at] { add (PdCanvas::number, at); }); m.addItem ("Comment", [this, at] { add (PdCanvas::comment, at); }); m.addItem ("Knob", [this, at] { add (PdCanvas::object, at, "tl-knob name 0 1 0.5"); }); m.addSeparator(); m.addItem ("Paste", clipboard() != nullptr, false, [this] { paste(); }); if (! path.empty()) m.addItem ("Back up", [this] { auto q = path; q.pop_back(); openPath (q); }); } m.showMenuAsync (PopupMenu::Options());
    }
    // ---- changing it
    void add (PdCanvas::Kind k, P at, const String& text = {}, int link = -1)
    {
        finish (true); if (k == PdCanvas::number) { PdCanvas::Box b; b.kind = k; b.word = "floatatom"; b.x = at.x; b.y = at.y; b.text = "5 0 0 0 - - - 0"; here().boxes.push_back (b); if (link >= 0) here().cords.push_back ({ link, 0, (int) here().boxes.size() - 1, 0 }); sel = { (int) here().boxes.size() - 1 }; pane.commit(); return; }
        fresh = k; freshAt = at; freshFrom = link; editing = -2; write (text, { at.x, at.y, 150, 22 });
    }
    void edit (int b) { const auto& x = here().boxes[(size_t) b]; if (x.kind == PdCanvas::other || x.kind == PdCanvas::number) return; const auto t = PdCanvas::shown (x.text); const auto r = area (b); editing = b; write (t, r.withWidth (std::max (150.0f, 7.6f * (float) t.length() + 40))); }
    void write (const String& t, Rectangle<float> r)
    {
        box = std::make_unique<juce::TextEditor>(); addAndMakeVisible (*box); const auto a = out (r.getTopLeft()), b = out (r.getBottomRight()); box->setBounds (Rectangle<float> (a, b).toNearestInt().withHeight (std::max (22, (int) (22 * zoom)))); box->setFont (pdFont (std::max (13.0f, 12.5f * zoom))); box->setColour (juce::TextEditor::backgroundColourId, juce::Colours::white); box->setColour (juce::TextEditor::textColourId, Colour (0xff101113)); box->setColour (juce::TextEditor::outlineColourId, Colour (0xff2c62d6)); box->setColour (juce::TextEditor::focusedOutlineColourId, Colour (0xff2c62d6)); box->setColour (juce::CaretComponent::caretColourId, Colour (0xff101113)); box->setText (t, false); box->selectAll(); box->addKeyListener (this); box->grabKeyboardFocus();
        box->onTextChange = [this] { suggest(); const int w = (int) ((7.6f * (float) box->getText().length() + 40) * zoom); if (w > box->getWidth()) box->setSize (w, box->getHeight()); }; box->onFocusLost = [this] { juce::Component::SafePointer<Sheet> me (this); juce::MessageManager::callAsync ([me] { if (me && me->box && ! me->box->hasKeyboardFocus (true)) me->finish (true); }); }; repaint();
    }
    bool objectText() { return editing == -2 ? fresh == PdCanvas::object : editing >= 0 && here().boxes[(size_t) editing].kind == PdCanvas::object; }
    void suggest() { names.look (objectText() ? box->getText() : String()); if (names.isVisible()) { auto at = box->getBounds().getBottomLeft(); if (at.y + names.getHeight() > getHeight()) at.y = box->getY() - names.getHeight(); names.setTopLeftPosition (std::max (0, std::min (at.x, getWidth() - names.getWidth())), std::max (0, at.y)); names.toFront (false); } }
    void take (int i) { if (! box || i < 0 || i >= (int) names.v.size()) return; box->setText (names.v[(size_t) i].first + " ", false); box->moveCaretToEnd(); names.setVisible (false); box->grabKeyboardFocus(); }
    void finish (bool use)
    {
        if (! box) return; const auto t = PdCanvas::stored (box->getText()); const int e = std::exchange (editing, -1); auto dead = std::move (box); dead->removeKeyListener (this); dead->onFocusLost = nullptr; names.setVisible (false); if (! use) { repaint(); return; } auto& c = here();
        if (e == -2) { if (t.isEmpty()) { repaint(); return; } PdCanvas::Box b; b.kind = fresh; b.x = freshAt.x; b.y = freshAt.y; b.text = t; if (fresh == PdCanvas::object && (t == "pd" || t.startsWith ("pd "))) { b.kind = PdCanvas::sub; b.inside = std::make_shared<PdCanvas>(); b.inside->head = "#N canvas 0 0 450 300 " + t.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" ", false, false) + " 0"; } c.boxes.push_back (b); const int now2 = (int) c.boxes.size() - 1; if (freshFrom >= 0) c.cords.push_back ({ freshFrom, 0, now2, 0 }); sel = { now2 }; }
        else { if (e >= (int) c.boxes.size() || c.boxes[(size_t) e].text == t) { repaint(); return; } if (t.isEmpty()) c.remove ({ e }); else { c.boxes[(size_t) e].text = t; c.boxes[(size_t) e].width = {}; } sel.clear(); } pane.commit();
    }
    void erase() { auto& c = here(); if (cord >= 0 && cord < (int) c.cords.size()) c.cords.erase (c.cords.begin() + cord); else if (! sel.empty()) c.remove (sel); else return; cord = -1; sel.clear(); value.clear(); pane.commit(); }
    void copy() { if (sel.empty()) return; auto k = here().copy(); std::set<int> rest; for (int i = 0; i < (int) k->boxes.size(); ++i) if (sel.count (i) == 0) rest.insert (i); k->remove (rest); clipboard() = k; }
    void paste() { if (! clipboard()) return; for (auto& b : clipboard()->boxes) { b.x += 24; b.y += 24; } sel = here().paste (*clipboard(), 0, 0); cord = -1; pane.commit(); }
    void nudge (float x, float y) { for (int i : sel) { auto& b = here().boxes[(size_t) i]; b.x = std::max (0.0f, b.x + x); b.y = std::max (0.0f, b.y + y); } pane.keep(); pane.plug.moved (pane.text()); repaint(); pane.refresh(); }
    P below() { if (sel.size() == 1 && *sel.begin() < (int) here().boxes.size()) { const auto r = area (*sel.begin()); auto spot = Rectangle<float> (r.getX(), r.getBottom() + 22, 120, 21); for (bool again = true; again;) { again = false; for (int i = 0; i < (int) here().boxes.size(); ++i) if (area (i).expanded (4, 2).intersects (spot)) { spot.setX (area (i).getRight() + 14); again = true; } } return spot.getTopLeft(); } auto* v = findParentComponentOfClass<juce::Viewport>(); const auto at = v ? v->getViewPosition().toFloat() : P(); return in (at + P (40, 40)); }
    void quick (PdCanvas::Kind k) { int link = -1; if (sel.size() == 1) if (const int s = *sel.begin(); s < (int) io.size() && io[(size_t) s].out > 0 && k != PdCanvas::comment) link = s; add (k, below(), {}, link); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        const auto m = k.getModifiers(); const int c = k.getKeyCode(); using K = juce::KeyPress; if (m.isCommandDown()) switch (c >= 'a' && c <= 'z' ? c - 32 : c) { case 'Z': pane.step (m.isShiftDown() ? 1 : -1); return true; case 'Y': pane.step (1); return true; case 'C': copy(); return true; case 'X': copy(); erase(); return true; case 'V': paste(); return true; case 'D': if (sel.size() == 1 && here().boxes[(size_t) *sel.begin()].kind == PdCanvas::object && m.isShiftDown()) { if (helpFromPatch()) helpFromPatch() (words (here().boxes[(size_t) *sel.begin()]).upToFirstOccurrenceOf (" ", false, false), 2); return true; } copy(); paste(); return true; case 'A': sel.clear(); for (int i = 0; i < (int) here().boxes.size(); ++i) sel.insert (i); repaint(); return true; case '1': quick (PdCanvas::object); return true; case '2': quick (PdCanvas::message); return true; case '3': quick (PdCanvas::number); return true; case '5': quick (PdCanvas::comment); return true; default: return false; }
        if (c == K::deleteKey || c == K::backspaceKey) { erase(); return true; } if (c == K::returnKey && sel.size() == 1) { edit (*sel.begin()); return true; } if (c == K::escapeKey) { if (sel.empty() && cord < 0 && ! path.empty()) { auto q = path; q.pop_back(); openPath (q); } sel.clear(); cord = -1; repaint(); return true; } const float d = m.isShiftDown() ? 10.0f : 1.0f; if (! sel.empty()) { if (c == K::leftKey) { nudge (-d, 0); return true; } if (c == K::rightKey) { nudge (d, 0); return true; } if (c == K::upKey) { nudge (0, -d); return true; } if (c == K::downKey) { nudge (0, d); return true; } } return false;
    }
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override // while a name is being typed
    {
        using K = juce::KeyPress; const bool list = names.isVisible(); if (k == K::escapeKey) { if (list) names.setVisible (false); else { finish (false); grabKeyboardFocus(); } return true; } if (list && (k == K::downKey || k == K::upKey)) { const int n = (int) names.v.size(); names.sel = (names.sel + (k == K::downKey ? 1 : n - 1)) % n; names.repaint(); return true; } if (list && k == K::tabKey) { take (names.sel); return true; } if (k == K::returnKey) { finish (true); grabKeyboardFocus(); return true; } return false;
    }
};

PdPane::PdPane (PatchPlug& p) : plug (p), sheet (std::make_unique<Sheet> (*this))
{
    addAndMakeVisible (view); view.setViewedComponent (sheet.get(), false); for (auto* b : { &obj, &msg, &num, &note, &undoB, &redoB, &up }) { addAndMakeVisible (*b); b->setWantsKeyboardFocus (false); } auto s = sheet.get(); obj.onClick = [s] { s->quick (PdCanvas::object); }; msg.onClick = [s] { s->quick (PdCanvas::message); }; num.onClick = [s] { s->quick (PdCanvas::number); }; note.onClick = [s] { s->quick (PdCanvas::comment); }; undoB.onClick = [this] { step (-1); }; redoB.onClick = [this] { step (1); }; up.onClick = [s] { if (! s->path.empty()) { auto q = s->path; q.pop_back(); s->openPath (q); } };
    obj.setTooltip ("Ctrl+1. With a box selected, the new one is joined to it. Or double-click an empty spot"); msg.setTooltip ("Ctrl+2. Ctrl+click a message to send it"); num.setTooltip ("Ctrl+3. Ctrl+drag a number up or down to change it"); note.setTooltip ("Ctrl+5");
}
PdPane::~PdPane() = default;
String PdPane::text() const { return sheet->top->write(); }
void PdPane::show (const String& file) { sheet->finish (false); sheet->top = PdCanvas::read (file); sheet->path.clear(); sheet->sel.clear(); sheet->cord = -1; sheet->value.clear(); past = { text() }; at = 0; ask(); sheet->fit(); refresh(); }
void PdPane::ask() { sheet->io = plug.ports (sheet->path); sheet->repaint(); }
void PdPane::keep() { const auto t = text(); if (at >= 0 && at < (int) past.size() && past[(size_t) at] == t) return; past.resize ((size_t) (at + 1)); past.push_back (t); if (past.size() > 200) past.erase (past.begin()); at = (int) past.size() - 1; }
void PdPane::commit() { keep(); if (onChange) onChange (text()); ask(); sheet->fit (false); refresh(); }
void PdPane::step (int by) { sheet->finish (true); const int to = at + by; if (to < 0 || to >= (int) past.size()) return; at = to; sheet->top = PdCanvas::read (past[(size_t) at]); sheet->sel.clear(); sheet->cord = -1; auto& q = sheet->path; auto* c = sheet->top.get(); for (size_t i = 0; i < q.size(); ++i) { if (q[i] >= (int) c->boxes.size() || ! c->boxes[(size_t) q[i]].inside) { q.resize (i); break; } c = c->boxes[(size_t) q[i]].inside.get(); } if (onChange) onChange (text()); ask(); sheet->fit (false); refresh(); }
void PdPane::refresh() { undoB.setEnabled (at > 0); redoB.setEnabled (at + 1 < (int) past.size()); up.setVisible (! sheet->path.empty()); repaint(); }
void PdPane::resized() { auto r = getLocalBounds(); auto b = r.removeFromTop (26); for (auto* x : { &obj, &msg, &num, &note }) { x->setBounds (b.removeFromLeft (x == &num ? 78 : 86)); b.removeFromLeft (3); } b.removeFromLeft (8); undoB.setBounds (b.removeFromLeft (52)); b.removeFromLeft (3); redoB.setBounds (b.removeFromLeft (52)); b.removeFromLeft (8); up.setBounds (b.removeFromLeft (76)); hint = b.withTrimmedLeft (6); r.removeFromTop (4); view.setBounds (r); sheet->fit(); }
void PdPane::paint (juce::Graphics& g) { g.setColour (col::text.withAlpha (0.65f)); g.setFont (sans (12.5f)); g.drawFittedText (sheet->path.empty() ? "Double-click: new box, or change one.  Drag from a box's bottom edge to join.  Delete removes." : "Inside a part of the patch. Esc goes back up.", hint, juce::Justification::centredLeft, 2, 0.8f); }
