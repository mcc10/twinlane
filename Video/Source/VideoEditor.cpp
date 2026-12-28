#include "VideoEditor.h"
namespace tv
{
using juce::Colour; using juce::PopupMenu; using juce::Graphics; using juce::MouseEvent;
juce::AudioProcessorEditor* VideoProcessor::createEditor() { return new VideoEditor (*this); }

// ---------------------------------------------------------------- drawing it
Painter::Painter (VideoProcessor& q) : juce::Thread ("video picture"), p (q) { startThread(); }
void Painter::run()
{
    ComThread com; juce::SharedResourcePointer<Phones> phones; juce::int64 lastPhone = -1; double lastBeat = -1; int lastV = -2, lastW = 0, lastH = 0; Live lastL; bool any = false;
    while (! threadShouldExit())
    {
        const double t0 = juce::Time::getMillisecondCounterHiRes(); const int v = version, ww = w, hh = h; const double b = p.beat(); const auto l = p.live(); const auto ear = p.ears.hear(); const auto phone = phones->pictures(); const bool loud = ear.band[0] > 0.002f; bool same = any && v == lastV && ww == lastW && hh == lastH && b == lastBeat && phone == lastPhone && ! loud && l.layer == lastL.layer && l.fade == lastL.fade && l.hue == lastL.hue && l.sat == lastL.sat && l.synthWarp == lastL.synthWarp && l.synthHue == lastL.synthHue; for (bool h2 : l.has) same &= ! h2; same &= l.has == lastL.has;
        if (same) { if (phones->any()) for (auto& t : p.project()->tracks) for (auto& c : t.clips) if (c.kind == kCamera && c.covers (b)) phones->picture (c.file); wait (15); continue; } const auto pr = p.project(); const auto f = r.render (*pr, b, ww, hh, ear, l); { const auto i = toImage (*f); const juce::ScopedLock s (lock); picture = i; } ++shown; any = true; lastV = v; lastW = ww; lastH = hh; lastBeat = b; lastPhone = phone; lastL = l;
        took = (float) (juce::Time::getMillisecondCounterHiRes() - t0); if (p.playing()) r.prepare (*pr, b, hh); const double left = 1000.0 / std::min (60, std::max (24, pr->fps)) - (juce::Time::getMillisecondCounterHiRes() - t0); if (left > 1) wait ((int) left);
    }
}

// ---------------------------------------------------------------- the picture
juce::Rectangle<float> Stage::area() const { const auto q = p.project(); const auto r = getLocalBounds().toFloat().reduced (bare ? 0.0f : 6.0f); const float k = std::min (r.getWidth() / (float) q->w, r.getHeight() / (float) q->h); return r.withSizeKeepingCentre ((float) q->w * k, (float) q->h * k); }
void Stage::paint (Graphics& g)
{
    g.fillAll (bare ? juce::Colours::black : Colour (0xff101113)); const auto a = area(); if (const auto i = paintr.get(); i.isValid()) { g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality); g.drawImage (i, a); } if (bare) return;
    const auto q = p.project(); if (const auto* c = q->find (p.ui.clip); c && c->picture() && c->covers (p.beat())) { const double b = p.beat(); const float x = a.getX() + a.getWidth() * (0.5f + 0.5f * c->at (pX, b)), y = a.getY() + a.getHeight() * (0.5f + 0.5f * c->at (pY, b)); if (isMouseOverOrDragging()) { g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawEllipse (x - 6, y - 6, 12, 12, 4); g.setColour (col::blue); g.drawEllipse (x - 6, y - 6, 12, 12, 2); } }
}
void Stage::mouseDown (const MouseEvent&) { const auto q = p.project(); moving = false; if (const auto* c = q->find (p.ui.clip); c && c->picture()) { x0 = c->at (pX, p.beat()); y0 = c->at (pY, p.beat()); moving = first = true; } }
void Stage::mouseDrag (const MouseEvent& e)
{
    if (! moving || bare || e.getDistanceFromDragStart() < 3) return; const auto a = area(); auto put = [this] (float v) { return std::abs (v) < 0.02f ? 0.0f : v; }; setValue (p, p.ui.clip, pX, put (x0 + 2 * (float) e.getDistanceFromDragStartX() / a.getWidth()), first); first = false; setValue (p, p.ui.clip, pY, put (y0 + 2 * (float) e.getDistanceFromDragStartY() / a.getHeight()), false);
}
void Stage::mouseDoubleClick (const MouseEvent&) { if (onDouble) onDouble(); }
void Stage::mouseWheelMove (const MouseEvent&, const juce::MouseWheelDetails& d) { const auto q = p.project(); if (const auto* c = q->find (p.ui.clip); c && c->picture() && ! bare) { const auto t = juce::Time::getMillisecondCounter(); setValue (p, p.ui.clip, pSize, c->at (pSize, p.beat()) * std::exp (d.deltaY * 0.5f), t - lastWheel > 700); lastWheel = t; } }

void setValue (VideoProcessor& p, int id, int k, float v, bool step)
{
    const double b = p.beat(); v = juce::jlimit (info (k).lo, info (k).hi, v); p.edit ([&] (Project& q)
    {
        auto* c = q.find (id); if (! c) return; const auto i = c->curves.find (k); if (i == c->curves.end()) { c->v[(size_t) k] = v; return; } const double at = juce::jlimit (0.0, c->len, b - c->start); auto& u = i->second; for (auto& x : u) if (std::abs (x.beat - at) < 0.06) { x.v = v; return; } u.insert (std::upper_bound (u.begin(), u.end(), at, [] (double t, const Key& x) { return t < x.beat; }), Key { at, v, 0 });
    }, step);
}
void toggleCurve (VideoProcessor& p, int id, int k)
{
    const auto q = p.project(); const auto* c = q->find (id); if (! c) return; if (c->curves.count (k)) { p.ui.param = p.ui.param == k ? -1 : k; ++p.version; return; }
    p.ui.param = k; p.edit ([&] (Project& o) { auto* x = o.find (id); x->curves[k] = { { 0, x->v[(size_t) k], 0 }, { x->len, x->v[(size_t) k], 0 } }; });
}

// ---------------------------------------------------------------- the settings of what is chosen
Inspector::Inspector (VideoProcessor& q, Painter& a) : p (q), paintr (a) { addAndMakeVisible (port); port.setViewedComponent (&inner, false); port.setScrollBarsShown (true, false); port.setScrollBarThickness (9); }
template <typename T> T* Inspector::add (int h) { auto u = std::make_unique<T>(); auto* t = u.get(); inner.addAndMakeVisible (t); rows.emplace_back (std::move (u), h); return t; }
void Inspector::head (const String& t) { auto* l = add<Label2> (28); l->text = t; l->head = true; }
void Inspector::note (const String& t, bool wrong) { auto* l = add<Label2> (wrong ? 48 : 34); l->text = t; l->wrong = wrong; }
void Inspector::row (int k)
{
    auto* d = add<Dial> (25); const auto& i = info (k); d->name = i.name; d->lo = i.lo; d->hi = i.hi; d->def = i.def; d->skew = i.skew; d->canAuto = true; d->text = [k] (float v) { return paramText (k, v); }; const int id = p.ui.clip;
    d->onChange = [this, id, k] (float v, bool first) { setValue (p, id, k, v, first); }; d->onAuto = [this, id, k] { toggleCurve (p, id, k); }; d->onMenu = [this, id, k] (PopupMenu& m) { const auto q = p.project(); const auto* c = q->find (id); if (! c) return; m.addSeparator(); if (c->curves.count (k)) m.addItem ("Stop automating it", [this, id, k] { p.edit ([&] (Project& o) { if (auto* x = o.find (id)) { x->v[(size_t) k] = x->at (k, p.beat()); x->curves.erase (k); } }); }); else m.addItem ("Automate it", [this, id, k] { toggleCurve (p, id, k); }); };
    updates.push_back ([this, d, k] (const Project&, const Clip* c) { const float v = c->at (k, p.beat()); const bool a = c->curves.count (k) > 0, s = p.ui.param == k; if (v != d->value || a != d->isAuto || s != d->shown) { d->value = v; d->isAuto = a; d->shown = s; d->repaint(); } });
}
void Inspector::choice (const String& n, std::function<String (const Clip&)> value, std::function<void (PopupMenu&, const Clip&)> fill)
{
    auto* c = add<Choice> (25); c->name = n; const int id = p.ui.clip; c->fill = [this, id, fill] (PopupMenu& m) { const auto q = p.project(); if (const auto* x = q->find (id)) fill (m, *x); }; updates.push_back ([c, value] (const Project&, const Clip* x) { const auto v = value (*x); if (v != c->value) { c->value = v; c->repaint(); } });
}
void Inspector::colour (const String& n, juce::uint32 Clip::* w)
{
    auto* s = add<Swatch> (25); s->name = n; const int id = p.ui.clip; s->on = [this, id, w] (Colour c, bool first) { p.edit ([&] (Project& q) { if (auto* x = q.find (id)) x->*w = c.withAlpha (1.0f).getARGB(); }, first); }; updates.push_back ([s, w] (const Project&, const Clip* c) { const Colour v (c->*w); if (v != s->colour) { s->colour = v; s->repaint(); } });
}
void Inspector::number (const String& n, float lo, float hi, float def, std::function<double (const Clip&)> get, std::function<void (Project&, Clip&, float)> put, std::function<String (float)> text)
{
    auto* d = add<Dial> (25); d->name = n; d->lo = lo; d->hi = hi; d->def = def; d->text = text; const int id = p.ui.clip; d->onChange = [this, id, put] (float v, bool first) { p.edit ([&] (Project& q) { if (auto* c = q.find (id)) put (q, *c, v); }, first); }; updates.push_back ([d, get] (const Project&, const Clip* c) { const auto v = (float) get (*c); if (v != d->value) { d->value = v; d->repaint(); } });
}
void Inspector::toggle (PopupMenu& m, const String& n, bool Clip::* w, const Clip& c) { const int id = c.id; m.addItem (n, true, c.*w, [this, id, w] { p.edit ([&] (Project& q) { if (auto* x = q.find (id)) x->*w = ! (x->*w); }); }); }
void Inspector::build()
{
    rows.clear(); updates.clear(); words = nullptr; const auto q = p.project(); const auto* c = q->find (p.ui.clip); auto setInt = [this] (PopupMenu& m, const String& n, bool on, int id, std::function<void (Clip&)> f) { m.addItem (n, true, on, [this, id, f] { p.edit ([&] (Project& o) { if (auto* x = o.find (id)) f (*x); }); ++p.version; }); };
    if (! c)
    {
        head ("The video"); auto* size = add<Choice> (25); size->name = "Size"; size->fill = [this] (PopupMenu& m) { struct S { const char* n; int w, h; }; const auto q2 = p.project(); for (auto& s : { S { "1920 x 1080   (full HD)", 1920, 1080 }, S { "1280 x 720", 1280, 720 }, S { "2560 x 1440", 2560, 1440 }, S { "3840 x 2160   (4K)", 3840, 2160 }, S { "1080 x 1920   (upright, for phones)", 1080, 1920 }, S { "1080 x 1080   (square)", 1080, 1080 }, S { "640 x 480   (old television)", 640, 480 } }) m.addItem (s.n, true, q2->w == s.w && q2->h == s.h, [this, s] { p.edit ([&] (Project& o) { o.w = s.w; o.h = s.h; }); }); };
        auto* fps = add<Choice> (25); fps->name = "Pictures a second"; fps->fill = [this] (PopupMenu& m) { for (int f : { 24, 25, 30, 50, 60 }) m.addItem (String (f), true, p.project()->fps == f, [this, f] { p.edit ([&] (Project& o) { o.fps = f; }); }); }; updates.push_back ([size, fps] (const Project& o, const Clip*) { size->value = String (o.w) + " x " + String (o.h); fps->value = String (o.fps); size->repaint(); fps->repaint(); });
        if (p.alone) { auto* d = add<Dial> (25); d->name = "Tempo"; d->lo = 40; d->hi = 240; d->def = 120; d->text = [] (float v) { return String (v, 1) + " BPM"; }; d->onChange = [this] (float v, bool first) { p.edit ([&] (Project& o) { o.bpm = std::round (v * 10) / 10; o.timing.clear(); }, first); }; updates.push_back ([d] (const Project& o, const Clip*) { d->value = (float) o.bpm; d->repaint(); }); }
        head ("How it works"); note ("Choose a clip below to see its settings."); note ("Drag its ends to trim it, and its top corners to fade it."); note ("A beside a setting automates it: the line is drawn in the clip."); note ("Drag in the picture to move the clip, use the wheel to size it."); if (! p.alone) note ("Twinlane moves the first 8 knobs: fade, layers 1 to 4, hue and synth."); return;
    }
    const int id = c->id; head (c->name); if (const auto e = paintr.r.problem (id); e.isNotEmpty()) note (e, true); else if (c->kind != kCamera && c->file.isNotEmpty() && ! File (c->file).existsAsFile()) note ("The file is not there any more: " + c->file, true); if (c->kind != kCamera && c->file.isNotEmpty() && ! File (c->file).existsAsFile()) { auto* b = add<Btn> (26); b->setButtonText ("Find the file..."); b->onClick = [this, id] { auto ch = std::make_shared<juce::FileChooser> ("Where is it now?"); ch->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, id, ch] (auto& x) { const auto f = x.getResult(); if (f.existsAsFile()) p.edit ([&] (Project& o) { const auto old = o.find (id) ? o.find (id)->file : String(); for (auto& t : o.tracks) for (auto& k : t.clips) if (k.file == old) k.file = f.getFullPathName(); }); }); }; }
    if (c->kind == kText)
    {
        words = add<juce::TextEditor> (74); words->setMultiLine (true); words->setReturnKeyStartsNewLine (true); words->setFont (sans (15)); words->setText (c->text, false); words->onTextChange = [this, id, first = std::make_shared<bool> (true)] { const auto t = words->getText(); p.edit ([&] (Project& o) { if (auto* x = o.find (id)) { x->text = t; x->name = t.upToFirstOccurrenceOf ("\n", false, false).substring (0, 40); if (x->name.isEmpty()) x->name = "Text"; } }, *first); *first = false; };
        choice ("Font", [] (const Clip& x) { return x.font.isEmpty() ? String ("Standard") : x.font; }, [setInt] (PopupMenu& m, const Clip& x) { static const auto all = juce::Font::findAllTypefaceNames(); setInt (m, "Standard", x.font.isEmpty(), x.id, [] (Clip& k) { k.font = {}; }); m.addSeparator(); PopupMenu s; int n = 0; String from; for (int i = 0; i < all.size(); ++i) { if (n == 0) from = all[i]; const auto f = all[i]; setInt (all.size() > 30 ? s : m, f, x.font == f, x.id, [f] (Clip& k) { k.font = f; }); if (all.size() > 30 && (++n == 30 || i + 1 == all.size())) { m.addSubMenu (from.substring (0, 14) + "  to  " + f.substring (0, 14), s); s.clear(); n = 0; } } });
        choice ("Style", [] (const Clip& x) { static const char* al[] = { "left", "centred", "right" }; return String (x.bold ? "Bold, " : "Plain, ") + (x.italic ? "italic, " : "") + al[x.align]; }, [this, setInt] (PopupMenu& m, const Clip& x) { toggle (m, "Bold", &Clip::bold, x); toggle (m, "Italic", &Clip::italic, x); m.addSeparator(); static const char* al[] = { "Left", "Centred", "Right" }; for (int i = 0; i < 3; ++i) setInt (m, al[i], x.align == i, x.id, [i] (Clip& k) { k.align = i; }); }); colour ("Text colour", &Clip::colour); for (int k : { pTextSize, pReveal, pOutline }) row (k);
    }
    if (c->kind == kColour) colour ("Colour", &Clip::colour);
    if (c->kind == kCamera)
    {
        const auto ph = c->file; auto* l = add<Label2> (36); auto* rec = add<Btn> (30); rec->setButtonText ("Record this camera"); rec->setColour (juce::TextButton::buttonOnColourId, col::rec); rec->onClick = [this, ph] { if (onRecordCamera) onRecordCamera (ph); }; auto* cam = add<Choice> (25); cam->name = "Camera"; cam->fill = [this, ph] (PopupMenu& m) { const auto i = phones->info (ph); for (int k = 0; k < i.lenses.size(); ++k) m.addItem (i.lenses[k], true, k == i.lens, [this, ph, k] { phones->tell (ph, "LENS " + String (k)); }); }; auto* z = add<Dial> (25); z->name = "Zoom"; z->text = [] (float v) { return String (v, 1) + "x"; }; z->onChange = [this, ph] (float v, bool) { phones->tell (ph, "ZOOM " + String (v, 3)); };
        auto* q2 = add<Choice> (25); q2->name = "Phone sends"; q2->fill = [this, ph] (PopupMenu& m) { const auto i = phones->info (ph); for (int h : { 720, 1080 }) m.addItem (String (h) + "p" + (h == 720 ? "   (smoother)" : "   (sharper)"), true, i.height == h, [this, ph, h] { phones->tell (ph, "HEIGHT " + String (h)); }); }; auto* li = add<Btn> (26); li->onClick = [this, ph] { phones->tell (ph, phones->info (ph).light ? "LIGHT 0" : "LIGHT 1"); }; auto* pair = add<Btn> (26); pair->setButtonText ("Connect it again..."); pair->onClick = [this, ph] { if (onPair) onPair (ph); };
        updates.push_back ([this, l, rec, cam, z, q2, li, ph] (const Project&, const Clip*)
        {
            const auto i = phones->info (ph); String t; switch (i.state) { case Phones::on: t = "Live, " + String (juce::roundToInt (i.rate)) + " pictures a second. It is recorded only when you press this:"; break; case Phones::joining: t = "Connecting to the phone..."; break; case Phones::wrongCode: t = "The code on the phone has changed. Connect it again"; break; case Phones::wait: t = "Too many wrong codes. The phone waits half a minute"; break; case Phones::busy: t = "The phone already sends to six places"; break; default: t = "Not connected. Open Twinlane Camera on the phone, on the same Wi-Fi"; } l->wrong = i.state != Phones::on && i.state != Phones::joining; if (l->text != t) { l->text = t; l->repaint(); }
            const bool on = i.state == Phones::on; for (auto* k : std::initializer_list<juce::Component*> { cam, z, q2 }) { k->setEnabled (on); k->setAlpha (on ? 1.0f : 0.4f); } rec->setEnabled (on || p.recorder); rec->setToggleState (p.recorder != nullptr, juce::dontSendNotification); rec->setButtonText (p.recorder ? "Stop recording" : "Record this camera"); const auto name = i.lenses[i.lens], hh = String (i.height) + "p"; if (cam->value != name || q2->value != hh) { cam->value = name; q2->value = hh; cam->repaint(); q2->repaint(); } if (! z->isMouseButtonDown() && ((float) i.zoom != z->value || (float) i.zoomMax != z->hi)) { z->lo = (float) i.zoomMin; z->hi = std::max (z->lo + 0.01f, (float) i.zoomMax); z->def = 1; z->value = (float) i.zoom; z->skew = 2; z->repaint(); } li->setEnabled (on && i.hasLight); li->setButtonText (i.light ? "Light off" : "Light on");
        });
    }
    if (c->kind == kSynth)
    {
        choice ("Played by", [] (const Clip& x) { return x.source == 0 ? String ("The settings below") : "Video Synth plug-in, channel " + String (x.source); }, [setInt] (PopupMenu& m, const Clip& x) { setInt (m, "The settings below", x.source == 0, x.id, [] (Clip& k) { k.source = 0; }); m.addSeparator(); for (int i = 1; i <= 8; ++i) setInt (m, "Video Synth plug-in, channel " + String (i), x.source == i, x.id, [i] (Clip& k) { k.source = i; }); });
        if (c->source == 0) { choice ("Shape", [] (const Clip& x) { return String (shapeNames[x.shape]); }, [setInt] (PopupMenu& m, const Clip& x) { for (int i = 0; i < kShapes; ++i) setInt (m, shapeNames[i], x.shape == i, x.id, [i] (Clip& k) { k.shape = i; k.name = shapeNames[i]; }); }); for (int k = pFreqX; k <= pPixel; ++k) row (k); } else note ("Put Twinlane Video Synth on a track, set it to this channel, and give it notes.");
    }
    if (c->kind == kVideo || c->kind == kAudio)
    {
        if (c->kind == kVideo) head ("Time and sound"); row (pSound); number ("Speed", 0.05f, 4, 1, [] (const Clip& x) { return std::abs (x.speed); }, [] (Project& o, Clip& x, float v) { const double old = std::abs (x.speed), s = std::abs (v - 1) < 0.02f ? 1.0 : (double) v; if (! x.loop) { const double secs = (x.follow ? x.len * x.spb : o.secAt (x.end()) - o.secAt (x.start)) * old / s; x.len = std::max (0.25, x.follow ? secs / x.spb : o.beatAt (o.secAt (x.start) + secs) - x.start); } x.speed = x.speed < 0 ? -s : s; }, [] (float v) { return String (v, 2) + "x"; });
        number ("Starts at", 0, (float) std::max (1.0, c->media), 0, [] (const Clip& x) { return x.in; }, [] (Project&, Clip& x, float v) { x.in = v; }, [] (float v) { return String ((int) v / 60) + ":" + String (std::fmod (v, 60.0f), 2).paddedLeft ('0', 5); });
        choice ("Playing", [] (const Clip& x) { String s = x.loop ? "Again and again" : "Once"; if (x.speed < 0) s << ", backwards"; if (x.follow) s << ", with the tempo"; return s; }, [this, setInt] (PopupMenu& m, const Clip& x) { toggle (m, "Again and again (loop)", &Clip::loop, x); setInt (m, "Backwards", x.speed < 0, x.id, [] (Clip& k) { k.speed = -k.speed; if (k.speed < 0 && k.in <= 0) k.in = std::max (0.0, k.media - 0.01); else if (k.speed > 0 && k.in >= k.media - 0.02) k.in = 0; }); toggle (m, "Speed goes with the song's tempo", &Clip::follow, x); });
    }
    if (c->kind != kAudio)
    {
        head ("Picture"); for (int k : { pOpacity, pSize, pX, pY, pRotate }) row (k); if (c->kind == kVideo || c->kind == kPicture || c->kind == kCamera) choice ("Shape", [] (const Clip& x) { return String (x.fill ? "Fills the screen" : "All of it shows"); }, [this] (PopupMenu& m, const Clip& x) { toggle (m, "Fill the screen", &Clip::fill, x); }); head ("Colour"); for (int k : { pHue, pSat, pLight, pContrast }) row (k); colour ("Tint colour", &Clip::tint); row (pTint); if (c->has (pKey)) { colour ("Key colour (green screen)", &Clip::key); row (pKey); }
        head ("Moves with the music"); choice ("Listens to", [] (const Clip& x) { return String (bandNames[x.band]); }, [setInt] (PopupMenu& m, const Clip& x) { for (int i = 0; i < 4; ++i) setInt (m, bandNames[i], x.band == i, x.id, [i] (Clip& k) { k.band = i; }); }); for (int k : { pPulseSize, pPulseLight }) row (k); if (c->has (pPulseWarp)) row (pPulseWarp);
    }
    head ("Fades"); auto beats = [] (float v) { return String (v, 2) + " beats"; }; number ("Fade in", 0, 32, 0, [] (const Clip& x) { return x.fadeIn; }, [] (Project&, Clip& x, float v) { x.fadeIn = std::min ((double) v, x.len); }, beats); number ("Fade out", 0, 32, 0, [] (const Clip& x) { return x.fadeOut; }, [] (Project&, Clip& x, float v) { x.fadeOut = std::min ((double) v, x.len); }, beats);
}
void Inspector::refresh()
{
    const auto q = p.project(); const auto* c = q->find (p.ui.clip); String key; key << p.ui.clip; if (c) key << "/" << c->source << (c->kind == kText ? String() : c->name) << c->file << paintr.r.problem (c->id); if (key != built) { const bool same = built.upToFirstOccurrenceOf ("/", false, false) == key.upToFirstOccurrenceOf ("/", false, false); const auto at = port.getViewPosition(); built = key; build(); resized(); if (same) port.setViewPosition (at); else port.setViewPosition (0, 0); }
    if (words && c && ! words->hasKeyboardFocus (true) && words->getText() != c->text) words->setText (c->text, false); for (auto& u : updates) u (*q, c);
}
void Inspector::resized() { port.setBounds (getLocalBounds().withTrimmedLeft (8)); const int w = port.getWidth() - 17; int y = 4; for (auto& [c, h] : rows) { c->setBounds (0, y, w, h - 2); y += h; } inner.setSize (w, y + 10); }

// ---------------------------------------------------------------- the window
VideoEditor::VideoEditor (VideoProcessor& q) : AudioProcessorEditor (q), painter (q), p (q), stage (q, painter), line (q), inspector (q, painter)
{
    setLookAndFeel (&look); for (auto* c : std::initializer_list<juce::Component*> { &stage, &line, &inspector, &fileB, &undoB, &redoB, &videoB, &textB, &synthB, &colourB, &soundB, &cameraB, &obsB, &recB, &exportB, &fullB, &snapB }) addAndMakeVisible (c); if (p.alone) for (auto* c : { &startB, &playB, &loopB }) addAndMakeVisible (c); else addAndMakeVisible (capB);
    fileB.onClick = [this] { fileMenu(); }; undoB.onClick = [this] { p.undo(); }; redoB.onClick = [this] { p.redo(); }; startB.onClick = [this] { p.seek (0); p.ui.from = 0; }; playB.onClick = [this] { p.play (! p.playing()); }; loopB.onClick = [this] { p.loop = ! p.loop; }; snapB.onClick = [this] { p.ui.snap = ! p.ui.snap; }; auto here = [this] { return line.snapped (p.beat()); };
    videoB.onClick = [this, here] { chooseFiles (here(), -1, false); }; soundB.onClick = [this, here] { chooseFiles (here(), -1, true); }; textB.onClick = [this, here] { addClip (kText, here(), -1); }; synthB.onClick = [this, here] { addClip (kSynth, here(), -1); }; colourB.onClick = [this, here] { addClip (kColour, here(), -1); }; cameraB.onClick = [this] { cameraPanel(); }; obsB.onClick = [this] { obsMenu(); }; inspector.onPair = [this] (String id) { auto c = std::make_unique<CameraPanel> ([] (String) {}, id); juce::CallOutBox::launchAsynchronously (std::move (c), getLocalArea (&inspector, inspector.getLocalBounds()), this); }; inspector.onRecordCamera = [this] (String id) { if (p.recorder) { p.recorder->stop(); return; } record ([id] (String& e) -> std::unique_ptr<ScreenGrabber> { auto g = std::make_unique<PhoneGrabber> (id); if (! g->grab()) { e = "The phone sends no picture"; return nullptr; } return g; }, "Camera take"); }; recB.onClick = [this] { if (p.recorder) p.recorder->stop(); else recordMenu(); }; capB.onClick = [this] { if (p.capture != VideoProcessor::off) p.stopCapture(); else if (p.startCapture()) p.say ("Now press Play in Twinlane. It captures until the song stops"); }; exportB.onClick = [this] { if (p.exporter) p.exporter->signalThreadShouldExit(); else exportMenu(); }; fullB.onClick = [this] { if (output) output.reset(); else screenMenu(); }; stage.onDouble = [this] { fullScreen (-1); }; line.onImport = [this] (double b, int t) { chooseFiles (b, t, false); };
    videoB.setTooltip ("Videos and pictures. You can also drop files on the window"); snapB.setTooltip ("Clips and points land on beats. Hold Alt to place them freely"); capB.setTooltip ("Keeps the song as it plays, with its tempo and knobs, so that the exported video has sound and matches"); fullB.setTooltip ("The picture over a whole screen, for a second monitor or a projector");
    setWantsKeyboardFocus (true); setResizable (true, true); setResizeLimits (1100, 560, 4096, 2400); setSize (std::max (1100, p.ui.w), std::max (560, p.ui.h)); startTimerHz (40);
}
VideoEditor::~VideoEditor() { stopTimer(); painter.stopThread (10000); output.reset(); setLookAndFeel (nullptr); }
void VideoEditor::resized()
{
    p.ui.w = getWidth(); p.ui.h = getHeight(); auto r = getLocalBounds(); auto top = r.removeFromTop (36).reduced (6, 5); auto put = [&] (Btn& b, int gap = 4) { b.setBounds (top.removeFromLeft (b.wide())); top.removeFromLeft (gap); }; put (fileB); put (undoB); put (redoB, 12); if (p.alone) { put (startB); playB.setBounds (top.removeFromLeft (54)); top.removeFromLeft (4); put (loopB, 6); } timeBox = top.removeFromLeft (92); top.removeFromLeft (6); for (auto* b : { &videoB, &textB, &synthB, &colourB, &soundB, &cameraB }) put (*b);
    auto right = [&] (Btn& b, int w) { b.setBounds (top.removeFromRight (w)); top.removeFromRight (4); }; right (fullB, fullB.wide()); right (obsB, 50); right (exportB, 74); if (! p.alone) right (capB, 100); right (recB, 104); auto foot = r.removeFromBottom (22); foot.removeFromRight (18); snapB.setBounds (foot.removeFromRight (52).reduced (4, 2)); statusBox = foot.reduced (10, 0); p.ui.tools = juce::jlimit (150, std::max (150, r.getHeight() - 170), p.ui.tools); line.setBounds (r.removeFromBottom (p.ui.tools)); r.removeFromBottom (4); inspector.setBounds (r.removeFromRight (300)); stage.setBounds (r);
}
void VideoEditor::paint (Graphics& g)
{
    g.fillAll (col::panel); g.setColour (col::bg); g.fillRoundedRectangle (timeBox.toFloat(), 1.5f); const double b = p.beat(); const auto q = p.project(); const double s = q->secAt (b); g.setColour (p.playing() ? col::play : col::text); g.setFont (sans (14, true)); g.drawText (String ((int) (b / 4) + 1) + "." + String ((int) b % 4 + 1) + "   " + String ((int) s / 60) + ":" + String ((int) s % 60).paddedLeft ('0', 2), timeBox, juce::Justification::centred); g.setColour (bad ? col::rec : col::dim); g.setFont (sans (12.5f)); g.drawText (status, statusBox, juce::Justification::centredLeft); g.setColour (col::line); g.fillRect (0, line.getY() - 3, getWidth(), 1);
}
void VideoEditor::mouseMove (const MouseEvent& e) { setMouseCursor (std::abs (e.y - line.getY() + 2) < 5 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
void VideoEditor::mouseDown (const MouseEvent& e) { sizing = std::abs (e.y - line.getY() + 2) < 5; if (statusBox.contains (e.getPosition()) && exported.existsAsFile() && status.contains (exported.getFileName())) exported.revealToUser(); grabKeyboardFocus(); }
void VideoEditor::mouseDrag (const MouseEvent& e) { if (sizing) { p.ui.tools = getHeight() - 22 - e.y; resized(); } }
void VideoEditor::timerCallback()
{
    plainDrawing (*this); if (output) plainDrawing (*output);
    const auto a = stage.area(); const auto q = p.project(); float hh = std::max (90.0f, std::min (a.getHeight(), 540.0f)); if (output) hh = std::min (720.0f, (float) output->getHeight()); const int h = ((int) hh / 2) * 2, w = std::max (16, juce::roundToInt ((float) h * (float) q->w / (float) q->h) & ~1); painter.w = w; painter.h = h; painter.version = p.version; if (const int n = painter.shown; n != last) { last = n; stage.repaint(); if (output) output->stage.repaint(); }
    if (p.playing()) line.follow(); if (seen != p.version) { seen = p.version; line.repaint(); } inspector.refresh(); auto on = [] (Btn& b, bool v) { if (b.getToggleState() != v) b.setToggleState (v, juce::dontSendNotification); }; on (playB, p.playing()); playB.setButtonText (p.playing() ? "Stop" : "Play"); on (loopB, p.loop); on (snapB, p.ui.snap); on (fullB, output != nullptr); on (obsB, p.obs != nullptr); undoB.setEnabled (p.canUndo()); redoB.setEnabled (p.canRedo());
    status = {}; bad = false; if (p.recorder) { const double s = p.recorder->seconds; recB.setButtonText ("Stop   " + String ((int) s / 60) + ":" + String ((int) s % 60).paddedLeft ('0', 2)); status = "Recording: " + p.recorder->layer; } else recB.setButtonText ("Record screen"); on (recB, p.recorder != nullptr);
    if (! p.alone) { const int c = p.capture; on (capB, c != VideoProcessor::off); const double s = p.captured(); capB.setButtonText (c == VideoProcessor::armed ? "Waiting..." : c == VideoProcessor::running ? "Stop   " + String ((int) s / 60) + ":" + String ((int) s % 60).paddedLeft ('0', 2) : String ("Capture song")); }
    if (p.exporter) { const float f = p.exporter->progress; exportB.setButtonText ("Stop"); status = "Exporting " + p.exporter->set.file.getFileName() + "   " + String (juce::roundToInt (f * 100)) + "%"; if (p.exporter->done) { const auto e = p.exporter->error; if (e.isEmpty()) { exported = p.exporter->set.file; p.say ("Saved " + exported.getFileName() + ". Click here to see it in its folder"); } else p.say (e == "Stopped" ? String ("Export stopped") : "Export: " + e); p.exporter.reset(); } } else exportB.setButtonText ("Export");
    if (status.isEmpty() && p.message.isNotEmpty() && juce::Time::getMillisecondCounter() - p.messageAt < 12000) status = p.message; if (status.isEmpty() && p.busy()) status = "Reading files..."; if (status.isEmpty() && p.playing() && painter.took > 1000.0f / 20) status = "The picture is slower than the music here. An export has every picture";
    repaint (timeBox); if (status != shownStatus) { shownStatus = status; repaint (statusBox); }
}
void VideoEditor::addClip (Kind k, double b, int t)
{
    int id = 0; p.edit ([&] (Project& q) { auto c = makeClip (q, k, b, 16); if (k == kSynth) c.name = shapeNames[c.shape]; if (k == kText) c.fadeIn = c.fadeOut = 1; id = c.id; bool ok = t >= 0 && t < (int) q.tracks.size(); if (! ok) { static const char* names[] = { "Video", "Video", "Text", "Synth", "Colour", "Sound", "Camera" }; t = q.freeTrack (c.start, c.end(), names[k]); } q.add (t, c); }); p.ui.clip = id; ++p.version;
}
void VideoEditor::chooseFiles (double b, int t, bool snd)
{
    chooser = std::make_unique<juce::FileChooser> (snd ? "Sounds" : "Videos and pictures", File(), snd ? soundFiles() : videoFiles() + ";" + pictureFiles()); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this, b, t] (const juce::FileChooser& c) { juce::StringArray f; for (auto& x : c.getResults()) f.add (x.getFullPathName()); if (! f.isEmpty()) p.import (f, b, t); });
}
void VideoEditor::filesDropped (const juce::StringArray& f, int x, int y) { if (f.size() == 1 && File (f[0]).hasFileExtension ("twinvideo")) { sure ([this, a = File (f[0])] { open (a); }); return; } const auto q = line.getLocalPoint (this, juce::Point<int> (x, y)); const bool on = line.getLocalBounds().contains (q) && q.x > Timeline::kHead; p.import (f, on ? line.snapped (line.beatAt (q.x)) : line.snapped (p.beat()), on ? line.trackAt (q.y) : -1); }
bool VideoEditor::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers(); const int c = k.getKeyCode(); const bool ctrl = m.isCommandDown(); if (k == juce::KeyPress::spaceKey && p.alone) { p.play (! p.playing()); return true; } if (ctrl && c == 'Z') { m.isShiftDown() ? p.redo() : p.undo(); return true; } if (ctrl && c == 'Y') { p.redo(); return true; } if (ctrl && c == 'S') { save (m.isShiftDown()); return true; } if (ctrl && c == 'O') { sure ([this] { chooser = std::make_unique<juce::FileChooser> ("Open a video project", File(), "*.twinvideo"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (auto& x) { if (x.getResult().existsAsFile()) open (x.getResult()); }); }); return true; } if (k == juce::KeyPress::homeKey) { p.seek (0); return true; }
    const int id = p.ui.clip; if (! id) return false; if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { p.edit ([&] (Project& q) { for (auto& t : q.tracks) t.clips.erase (std::remove_if (t.clips.begin(), t.clips.end(), [&] (auto& x) { return x.id == id; }), t.clips.end()); }); return true; }
    if (ctrl && c == 'D') { int n = 0; p.edit ([&] (Project& q) { const int t = q.trackOf (id); if (t < 0) return; Clip x = *q.find (id); x.id = n = q.newId(); x.start = x.end(); q.add (t, x); }); p.ui.clip = n; ++p.version; return true; } if (! ctrl && c == 'S') { p.edit ([&] (Project& q) { splitClip (q, id, line.snapped (p.beat(), true)); }); return true; } return false;
}
void VideoEditor::sure (std::function<void()> f) { if (! p.dirty) { f(); return; } juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "The project has changes", "They are lost if you go on without saving.", "Go on", "Cancel", this, juce::ModalCallbackFunction::create ([f] (int r) { if (r == 1) f(); })); }
void VideoEditor::open (const File& f) { Project q; if (! Project::fromXml (f.loadFileAsString(), q)) { p.say (f.getFileName() + " is not a Twinlane Video project"); return; } p.play (false); p.set (std::move (q)); p.file = f; p.dirty = false; p.seek (0); }
void VideoEditor::save (bool as)
{
    auto go = [this] (File f) { if (! f.replaceWithText (p.project()->toXml())) { p.say ("It could not be saved there"); return; } p.file = f; p.dirty = false; p.say ("Saved " + f.getFileName()); }; if (! as && p.file != File()) { go (p.file); return; } chooser = std::make_unique<juce::FileChooser> ("Save the project", p.file != File() ? p.file : VideoProcessor::folder ("Projects").getChildFile ("Video.twinvideo"), "*.twinvideo"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [go] (auto& x) { if (x.getResult() != File()) go (x.getResult().withFileExtension ("twinvideo")); });
}
void VideoEditor::fileMenu()
{
    PopupMenu m; m.addItem ("New", [this] { sure ([this] { p.play (false); auto q = starter(); q.bpm = p.project()->bpm; p.set (std::move (q)); p.file = File(); p.dirty = false; p.seek (0); }); }); m.addItem ("Open...", [this] { keyPressed (juce::KeyPress ('O', juce::ModifierKeys::commandModifier, 0)); }); m.addItem ("Save", [this] { save (false); }); m.addItem ("Save as...", [this] { save (true); }); m.addSeparator(); m.addItem ("Load the demo", [this] { sure ([this] { auto q = demo(); q.bpm = p.project()->bpm; p.play (false); p.set (std::move (q)); p.file = File(); p.dirty = false; p.seek (8); }); }); m.addItem ("Open the folder with recordings", [] { VideoProcessor::folder ("Recordings").startAsProcess(); });
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (fileB));
}
void VideoEditor::soundMenu (PopupMenu& m, std::function<void()> again)
{
    m.addSeparator(); m.addSectionHeader ("With this sound"); auto flip = [this, again] (bool VideoEditor::* b) { return [this, b, again] { this->*b = ! (this->*b); again(); }; }; if (! p.alone) m.addItem ("The song in Twinlane", true, recHost, flip (&VideoEditor::recHost));
   #if JUCE_WINDOWS
    m.addItem ("What the computer plays", p.alone || ! recHost, recComputer && (p.alone || ! recHost), flip (&VideoEditor::recComputer));
   #endif
    m.addItem ("The computer's microphone", true, recMic, flip (&VideoEditor::recMic));
}
void VideoEditor::record (ScreenRecorder::Source s, const String& layer) { if (p.startRecording (std::move (s), layer, recComputer && (p.alone || ! recHost), recMic, ! p.alone && recHost)) p.say ("Recording. Press Stop when you are done"); }
void VideoEditor::recordMenu()
{
    PopupMenu m; m.addSectionHeader ("Which screen"); for (auto& s : screens()) m.addItem (s.name, [this, s] { record ([s] (String& e) { return ScreenGrabber::create (s, 30, e); }, "Screen"); }); soundMenu (m, [this] { recordMenu(); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (recB));
}
void VideoEditor::addCamera (const String& id)
{
    const auto k = phones->known (id); const double b = line.snapped (p.beat()); int n = 0; p.edit ([&] (Project& q) { auto c = makeClip (q, kCamera, b, std::max (64.0, q.end() - b)); c.name = k.name.isEmpty() ? String ("Phone") : k.name; c.file = id; n = c.id; q.add (q.freeTrack (c.start, c.end(), "Camera"), c); }); p.ui.clip = n; ++p.version;
}
void VideoEditor::cameraPanel() { auto c = std::make_unique<CameraPanel> ([me = juce::Component::SafePointer<VideoEditor> (this)] (String id) { if (me) me->addCamera (id); }); juce::CallOutBox::launchAsynchronously (std::move (c), cameraB.getBounds(), this); }
void VideoEditor::obsMenu()
{
    PopupMenu m; const bool on = p.obs != nullptr; m.addItem ("Send the picture to OBS", true, on, [this, on] { p.setObs (! on); if (p.obs) { juce::SystemClipboard::copyTextToClipboard (p.obs->address()); p.say ("The address is copied. In OBS: Sources, +, Browser, and paste it as the URL"); } p.dirty = true; }); m.addSeparator(); if (on) { m.addItem ("Copy the address", [this] { if (p.obs) juce::SystemClipboard::copyTextToClipboard (p.obs->address()); p.say ("The address is copied"); }); m.addItem (p.obs->watching() > 0 ? "OBS is showing it now" : "Nothing is showing it yet", false, false, nullptr); m.addSeparator(); } const auto q = p.project(); const float k = std::min (1.0f, 720.0f / (float) std::min (q->w, q->h)); m.addSectionHeader ("In OBS"); for (auto t : { String ("1.  Sources, +, Browser"), String ("2.  Paste the address as the URL"), "3.  Width " + String (juce::roundToInt ((float) q->w * k)) + ", height " + String (juce::roundToInt ((float) q->h * k)), String ("Sound: OBS records it from the desktop, not from here") }) m.addItem (t, false, false, nullptr); m.showMenuAsync (PopupMenu::Options().withTargetComponent (obsB));
}

// ---------------------------------------------------------------- phones
CameraPanel::CameraPanel (std::function<void (String)> d, String only) : ready (std::move (d))
{
    for (auto* e : { &code, &address }) { addChildComponent (e); e->setFont (sans (16)); } code.setInputRestrictions (7, "0123456789 "); code.setTextToShowWhenEmpty ("The 6 numbers on the phone", col::dim); address.setTextToShowWhenEmpty ("Such as 192.168.1.23", col::dim); address.setVisible (true); addAndMakeVisible (other); addChildComponent (go); go.onClick = [this] { join(); }; code.onReturnKey = [this] { join(); };
    other.onClick = [this] { const auto t = address.getText().trim(); if (juce::IPAddress (t).toString() == t && t != "0.0.0.0") { chosen = {}; chosen.id = "at " + t; chosen.host = t; chosen.name = "Phone at " + t; code.clear(); trying = false; wrong = {}; resized(); code.grabKeyboardFocus(); } else { wrong = "That is not an address. It is four numbers with dots, and stands on the phone"; repaint(); } }; address.onReturnKey = [this] { other.onClick(); }; if (only.isNotEmpty()) chosen = phones->known (only); setSize (330, 290); startTimer (250); timerCallback();
}
void CameraPanel::join() { const auto t = code.getText().retainCharacters ("0123456789"); if (t.length() != 6) { wrong = "The code has 6 numbers"; repaint(); return; } chosen.code = t; wrong = {}; phones->join (chosen); trying = true; repaint(); }
void CameraPanel::timerCallback()
{
    phones->look(); auto f = phones->found(); if (f.size() != shown.size() || ! std::equal (f.begin(), f.end(), shown.begin(), [] (auto& a, auto& b) { return a.id == b.id && a.host == b.host; })) { shown = f; list.clear(); for (auto& k : shown) { auto b = std::make_unique<Btn> (k.name + "    " + k.host); b->onClick = [this, k] { chosen = k; if (const auto old = phones->known (k.id); old.code.isNotEmpty()) { chosen.code = old.code; code.setText (old.code, false); phones->join (chosen); trying = true; } else { code.clear(); trying = false; } wrong = {}; resized(); if (code.isVisible()) code.grabKeyboardFocus(); }; addAndMakeVisible (*b); list.push_back (std::move (b)); } resized(); }
    if (trying) { const auto s = phones->info (chosen.id).state; phones->picture (chosen.id); if (s == Phones::on) { trying = false; stopTimer(); const auto id = chosen.id; const auto r = ready; if (auto* b = findParentComponentOfClass<juce::CallOutBox>()) b->dismiss(); r (id); return; } if (s == Phones::wrongCode) { wrong = "That is not the code. Look at the phone again"; trying = false; } else if (s == Phones::wait) { wrong = "Too many wrong codes. Wait half a minute"; trying = false; } else if (s == Phones::busy) { wrong = "The phone already sends to six places"; trying = false; } }
    const String t = chosen.id.isNotEmpty() ? (trying ? "Connecting to " : "The code on ") + chosen.name + (trying ? "..." : ":") : shown.empty() ? String ("Looking for phones. Open Twinlane Camera on the phone. It has to be on the same Wi-Fi as this computer.") : String ("Choose a phone:"); if (t != text) { text = t; } repaint();
}
void CameraPanel::resized()
{
    auto r = getLocalBounds().reduced (12); r.removeFromTop (24); auto foot = r.removeFromBottom (26); other.setBounds (foot.removeFromRight (112)); foot.removeFromRight (6); address.setBounds (foot); r.removeFromBottom (24); const bool c = chosen.id.isNotEmpty(); code.setVisible (c); go.setVisible (c); for (auto& b : list) b->setVisible (! c); r.removeFromTop (50); if (c) { auto k = r.removeFromTop (32); go.setBounds (k.removeFromRight (90)); k.removeFromRight (6); code.setBounds (k); } else for (auto& b : list) { b->setBounds (r.removeFromTop (30)); r.removeFromTop (5); }
}
void CameraPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().reduced (12); g.setColour (col::text); g.setFont (sans (14, true)); g.drawText ("Phone cameras", r.removeFromTop (22), juce::Justification::centredLeft); g.setFont (sans (13)); g.setColour (col::dim); g.drawFittedText (text, r.removeFromTop (48), juce::Justification::centredLeft, 3, 1); auto b = getLocalBounds().reduced (12); b.removeFromBottom (28); g.drawText ("Not in the list? Type the address on the phone:", b.removeFromBottom (22), juce::Justification::centredLeft); if (wrong.isNotEmpty()) { g.setColour (col::rec); g.drawFittedText (wrong, r.withTrimmedTop (40).removeFromTop (36), juce::Justification::topLeft, 2, 1); }
}
void VideoEditor::exportMenu()
{
    const auto q = p.project(); PopupMenu m; m.addSectionHeader (String (q->w) + " x " + String (q->h) + ", " + String (q->fps) + " pictures a second"); m.addItem ("Video, good quality...", q->end() > 0, false, [this] { exportTo (1); }); m.addItem ("Video, best quality (twice as big)...", q->end() > 0, false, [this] { exportTo (2.2); }); m.addSeparator(); m.addItem ("This picture (PNG)...", [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Save the picture", VideoProcessor::folder ("Exports").getChildFile ("Picture.png"), "*.png"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (auto& x) { auto f = x.getResult(); if (f == File()) return; f = f.withFileExtension ("png"); const auto pr = p.project(); Renderer r; const auto i = toImage (*r.render (*pr, p.beat(), pr->w, pr->h, p.ears.hear(), p.live())); f.deleteFile(); juce::FileOutputStream o (f); if (o.openedOk() && juce::PNGImageFormat().writeImageToStream (i, o)) { exported = f; p.say ("Saved " + f.getFileName() + ". Click here to see it in its folder"); } else p.say ("It could not be saved there"); });
    });
    for (auto& t : q->tracks) if (std::any_of (t.clips.begin(), t.clips.end(), [] (auto& c) { return c.kind == kCamera; })) { m.addSeparator(); m.addItem ("Live cameras are left out: only their recordings are exported", false, false, nullptr); break; }
    if (! p.alone) { bool have = false; for (auto& t : q->tracks) for (auto& c : t.clips) have |= c.guide; m.addSeparator(); m.addItem (have ? "The song is captured, so the video has its sound" : "Without sound: press Capture song first", false, false, nullptr); } m.showMenuAsync (PopupMenu::Options().withTargetComponent (exportB));
}
void VideoEditor::exportTo (double quality)
{
    chooser = std::make_unique<juce::FileChooser> ("Export the video", VideoProcessor::folder ("Exports").getChildFile ((p.file == File() ? String ("Video") : p.file.getFileNameWithoutExtension()) + ".mp4"), "*.mp4"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, quality] (auto& x)
    {
        const auto f = x.getResult(); if (f == File()) return; const auto q = p.project(); for (auto& t : q->tracks) for (auto& c : t.clips) if (File (c.file) == f.withFileExtension ("mp4")) { p.say ("That file is used in this project. Choose another name"); return; } ExportSettings s; s.file = f.withFileExtension ("mp4"); s.w = q->w; s.h = q->h; s.fps = q->fps; s.quality = quality; s.to = q->end(); for (auto& t : q->tracks) for (auto& c : t.clips) if (c.guide) { s.from = c.start; s.to = c.end(); } if (p.busy()) { p.say ("Files are still being read. Try again in a moment"); return; } p.exporter = std::make_unique<Exporter> (q, p.mixNow(), s);
    });
}
void VideoEditor::screenMenu() { const auto& ds = juce::Desktop::getInstance().getDisplays().displays; if (ds.size() < 2) { fullScreen (0); return; } PopupMenu m; for (int i = 0; i < ds.size(); ++i) m.addItem ("Screen " + String (i + 1) + (ds[i].isMain ? "   (main)" : ""), [this, i] { fullScreen (i); }); m.showMenuAsync (PopupMenu::Options().withTargetComponent (fullB)); }
void VideoEditor::fullScreen (int i)
{
    if (output) { output.reset(); return; } auto& d = juce::Desktop::getInstance().getDisplays(); const auto* s = i >= 0 && i < d.displays.size() ? &d.displays.getReference (i) : d.getDisplayForRect (getScreenBounds()); if (! s) return; output = std::make_unique<Output> (p, painter); juce::Component::SafePointer<VideoEditor> me (this); output->onClose = [me] { juce::MessageManager::callAsync ([me] { if (me) me->output.reset(); }); }; output->stage.onDouble = output->onClose; output->setBounds (s->totalArea); output->addToDesktop (juce::ComponentPeer::windowIsTemporary); output->setBounds (s->totalArea); output->setVisible (true); output->setAlwaysOnTop (true); output->grabKeyboardFocus();
}
} // namespace tv
