#include "Engrave.h"
#include "BinaryData.h"
#include <juce_gui_basics/juce_gui_basics.h>
#ifdef _MSC_VER
 #pragma warning (push, 0)
#endif
#if defined(__GNUC__)
 #pragma GCC diagnostic push
 #pragma GCC diagnostic ignored "-Wall"
 #pragma GCC diagnostic ignored "-Wextra"
 #pragma GCC diagnostic ignored "-Wpedantic"
 #pragma GCC diagnostic ignored "-Wsign-conversion"
 #pragma GCC diagnostic ignored "-Wconversion"
 #pragma GCC diagnostic ignored "-Woverloaded-virtual"
 #pragma GCC diagnostic ignored "-Wshadow"
#endif
#include "devicecontext.h"
#include "glyph.h"
#include "object.h"
#include "resources.h"
#include "staff.h"
#include "toolkit.h"
#include "vrv.h"
#if defined(__GNUC__)
 #pragma GCC diagnostic pop
#endif
#ifdef _MSC_VER
 #pragma warning (pop)
#endif

namespace tl
{
using juce::String; using juce::Path; using juce::AffineTransform;
static const char* fontZip (int& size) { for (int i = 0; i < BinaryData::namedResourceListSize; ++i) if (String (BinaryData::originalFilenames[i]) == "score-fonts.zip") return BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); size = 0; return nullptr; }
// The outlines of the music signs stay in the zip and are read from there when they are first used. Only the few lists of sizes have to be files.
struct Fonts
{
    juce::MemoryInputStream in; juce::ZipFile zip; juce::File home; std::map<String, Path> paths;
    static Fonts& all() { static Fonts f; return f; }
    Fonts() : in ([] { int n = 0; const char* d = fontZip (n); return juce::MemoryBlock (d, (size_t) n); }(), true), zip (in)
    {
        home = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("score-fonts-" + String::toHexString ((int) in.getTotalLength()));
        if (! home.getFullPathName().containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:/\\-_()~+,'&@!#")) home = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("Twinlane").getChildFile (home.getFileName()); // Verovio opens them by names that Windows takes for plain letters
        for (int i = 0; i < zip.getNumEntries(); ++i) { const auto n = zip.getEntry (i)->filename; if (! n.containsChar ('/') || n.startsWith ("text/")) if (const auto f = home.getChildFile (n); f.getSize() != zip.getEntry (i)->uncompressedSize) { f.getParentDirectory().createDirectory(); std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (i)); f.replaceWithText (s->readEntireStreamAsString(), false, false, "\n"); } }
    }
    const Path& of (const vrv::Glyph& g)
    {
        const auto n = String (g.GetPath()).replaceCharacter ('\\', '/'); const auto key = n.fromLastOccurrenceOf ("/", false, false), folder = n.upToLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("/", false, false), name = folder + "/" + key; auto it = paths.find (name); if (it != paths.end()) return it->second;
        Path p; if (const int i = zip.getIndexOfFileName (name); i >= 0) { std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (i)); if (const auto x = juce::parseXML (s->readEntireStreamAsString())) for (auto* e : x->getChildWithTagNameIterator ("path")) p.addPath (juce::Drawable::parseSVGPath (e->getStringAttribute ("d")), AffineTransform::scale (1, -1)); } return paths[name] = p;
    }
};

struct Painter : vrv::DeviceContext
{
    Painter (EngravedPage& p, const vrv::Resources& r) : DeviceContext (vrv::DEVICE_CONTEXT), page (p) { SetResources (&r); }
    EngravedPage& page; vrv::Point origin { 0, 0 }; float k = 1; struct Group { AffineTransform turn; String id; bool staff = false, bar = false, note = false; int number = 0; }; std::vector<Group> groups;
    std::vector<Engraved::Head> heads; std::vector<Engraved::Lines> lines; struct Mark { String id; float x; }; std::vector<Mark> notes; struct Bar { String id; juce::Rectangle<float> area; }; std::vector<Bar> bars; int inBar = -1;
    struct Bit { String text; float width, size, dy; bool bold, italic; std::vector<std::pair<const vrv::Glyph*, float>> signs; }; std::vector<Bit> run; float tx = 0, ty = 0, dy = 0; vrv::data_HORIZONTALALIGNMENT align = vrv::HORIZONTALALIGNMENT_left;

    AffineTransform turn() const { return groups.empty() ? AffineTransform() : groups.back().turn; }
    AffineTransform place() const { return turn().translated ((float) origin.x, (float) origin.y).scaled (k); }
    void add (Path p) { p.applyTransform (place()); const auto b = p.getBounds(); if (p.isEmpty() || ! std::isfinite (b.getX() + b.getWidth())) return; for (auto& g : groups) if (g.staff && inBar >= 0) { auto& a = bars[(size_t) inBar].area; a = a.isEmpty() ? b : a.getUnion (b); break; } if (! groups.empty() && groups.back().note) { if (heads.empty() || heads.back().id != groups.back().id) heads.push_back ({ 0, b, groups.back().id }); else heads.back().area = heads.back().area.getUnion (b); } if (! groups.empty() && groups.back().staff && b.getHeight() < 12 && b.getWidth() > 60) { if (groups.back().number < 0) lines.back().area = lines.back().area.getUnion (b); else { lines.push_back ({ 0, groups.back().number, b }); groups.back().number = -1; } } page.shapes.push_back ({ std::move (p), b.expanded (1) }); }
    void line (const Path& p, bool roundEnds = false, bool filled = false) // drawn with the pen
    {
        const auto& pen = m_penStack.top(); const float w = (float) std::max (1, pen.GetWidth()); if (pen.GetOpacity() == 0) { if (filled) add (p); return; } juce::PathStrokeType s (w, roundEnds || pen.GetLineJoin() == vrv::LINEJOIN_ROUND ? juce::PathStrokeType::curved : juce::PathStrokeType::mitered, roundEnds || pen.GetLineCap() == vrv::LINECAP_ROUND ? juce::PathStrokeType::rounded : pen.GetLineCap() == vrv::LINECAP_SQUARE ? juce::PathStrokeType::square : juce::PathStrokeType::butt); Path o;
        if (pen.GetDashLength() > 0) { const float d[] { (float) pen.GetDashLength(), (float) (pen.GetGapLength() > 0 ? pen.GetGapLength() : pen.GetDashLength()) }; s.createDashedStroke (o, p, d, 2); } else s.createStrokedPath (o, p, {}, 4); if (filled) o.addPath (p); add (o);
    }
    bool drawn() const { return m_brushStack.empty() || m_brushStack.top().GetOpacity() != 0; }

    void DrawQuadBezierPath (vrv::Point b[3]) override { Path p; p.startNewSubPath ((float) b[0].x, (float) b[0].y); p.quadraticTo ((float) b[1].x, (float) b[1].y, (float) b[2].x, (float) b[2].y); line (p, true); }
    static void cubic (Path& p, vrv::Point a, vrv::Point b, vrv::Point c, int down = 0) { p.cubicTo ((float) a.x, (float) (a.y + down), (float) b.x, (float) (b.y + down), (float) c.x, (float) (c.y + down)); }
    void DrawCubicBezierPath (vrv::Point b[4]) override { Path p; p.startNewSubPath ((float) b[0].x, (float) b[0].y); cubic (p, b[1], b[2], b[3]); line (p, true); }
    void DrawCubicBezierPathFilled (vrv::Point a[4], vrv::Point b[4]) override { Path p; p.startNewSubPath ((float) a[0].x, (float) a[0].y); cubic (p, a[1], a[2], a[3]); cubic (p, b[2], b[1], b[0]); p.closeSubPath(); line (p, true, true); }
    void DrawBentParallelogramFilled (vrv::Point s[4], int h) override { Path p; p.startNewSubPath ((float) s[0].x, (float) s[0].y); cubic (p, s[1], s[2], s[3]); p.lineTo ((float) s[3].x, (float) (s[3].y + h)); cubic (p, s[2], s[1], s[0], h); p.closeSubPath(); line (p, true, true); }
    void DrawCircle (int x, int y, int r) override { DrawEllipse (x - r, y - r, 2 * r, 2 * r); }
    void DrawEllipse (int x, int y, int w, int h) override { Path p; p.addEllipse ((float) x, (float) y, (float) w, (float) h); if (drawn()) add (p); else line (p); }
    void DrawEllipticArc (int x, int y, int w, int h, double a, double b) override { Path p; const auto f = [] (double d) { return (float) juce::degreesToRadians (90 - d); }; p.addArc ((float) x, (float) y, (float) w, (float) h, f (a), f (b), true); line (p); }
    void DrawLine (int x1, int y1, int x2, int y2) override { Path p; p.startNewSubPath ((float) x1, (float) y1); p.lineTo ((float) x2, (float) y2); line (p); }
    static Path through (int n, vrv::Point q[]) { Path p; for (int i = 0; i < n; ++i) if (i == 0) p.startNewSubPath ((float) q[i].x, (float) q[i].y); else p.lineTo ((float) q[i].x, (float) q[i].y); return p; }
    void DrawPolyline (int n, vrv::Point q[], bool close) override { auto p = through (n, q); if (close) p.closeSubPath(); line (p); }
    void DrawPolygon (int n, vrv::Point q[]) override { auto p = through (n, q); p.closeSubPath(); if (drawn()) add (p); else line (p); }
    void DrawRectangle (int x, int y, int w, int h) override { DrawRoundedRectangle (x, y, w, h, 0); }
    void DrawRoundedRectangle (int x, int y, int w, int h, int r) override { if (h < 0) { h = -h; y -= h; } if (w < 0) { w = -w; x -= w; } Path p; if (r > 0) p.addRoundedRectangle ((float) x, (float) y, (float) w, (float) h, (float) r); else p.addRectangle ((float) x, (float) y, (float) w, (float) h); if (drawn()) add (p); else line (p); }
    void DrawRotatedText (const std::string&, int, int, double) override {} void DrawSpline (int, vrv::Point[]) override {} void DrawGraphicUri (int, int, int, int, const std::string&) override {} void DrawSvgShape (int, int, int, int, double, pugi::xml_node) override {} void DrawBackgroundImage (int, int) override {}
    void SetBackground (int, int) override {} void SetBackgroundImage (void*, double) override {} void SetBackgroundMode (int) override {} void SetTextForeground (int) override {} void SetTextBackground (int) override {}
    void SetLogicalOrigin (int x, int y) override { origin = { -x, -y }; } vrv::Point GetLogicalOrigin() override { return origin; }
    void sign (const vrv::Glyph& g, float x, float y, float size, float stretch = 1) { const float z = size * (float) DEFINITION_FACTOR / (float) g.GetUnitsPerEm(); Path p (Fonts::all().of (g)); p.applyTransform (AffineTransform::scale (z * stretch, z).translated (x, y)); add (p); }
    static float advance (const vrv::Glyph& g, float size) { int x, y, w, h; g.GetBoundingBox (x, y, w, h); return (float) (g.GetHorizAdvX() > 0 ? g.GetHorizAdvX() : w) * size / (float) g.GetUnitsPerEm(); }
    void DrawMusicText (const std::u32string& t, int x, int y, bool) override { const auto* f = m_fontStack.top(); float at = (float) x; for (auto c : t) if (const auto* g = GetResources()->GetGlyph (c)) { sign (*g, at, (float) y, (float) f->GetPointSize(), (float) f->GetWidthToHeightRatio()); at += advance (*g, (float) f->GetPointSize()); } }

    // Words come in pieces, and where they start depends on how wide all of them are.
    void StartText (int x, int y, vrv::data_HORIZONTALALIGNMENT a) override { flush(); tx = (float) x; ty = (float) y; dy = 0; align = a; }
    void MoveTextTo (int x, int y, vrv::data_HORIZONTALALIGNMENT a) override { flush(); tx = (float) x; ty = (float) y; dy = 0; if (a != vrv::HORIZONTALALIGNMENT_NONE) align = a; }
    void MoveTextVerticallyTo (int y) override { dy = (float) y - ty; }
    void EndText() override { flush(); }
    void DrawText (const std::string& t, const std::u32string& wide, int x, int y, int, int) override
    {
        auto* f = m_fontStack.top(); if (x != 0 && y != 0 && x != VRV_UNSET && y != VRV_UNSET) { flush(); tx = (float) x; ty = (float) y; dy = 0; } Bit b { String::fromUTF8 (t.c_str()), 0, (float) f->GetPointSize(), dy, f->GetWeight() == vrv::FONTWEIGHT_bold, f->GetStyle() == vrv::FONTSTYLE_italic, {} }; if (b.text.isEmpty() || b.size <= 0) return;
        if (f->GetSmuflFont() != vrv::SMUFL_NONE) { for (auto p = b.text.getCharPointer(); ! p.isEmpty();) if (const auto c = p.getAndAdvance(); const auto* g = GetResources()->GetGlyph ((char32_t) c)) { b.signs.push_back ({ g, b.width }); b.width += advance (*g, b.size); } }
        else { vrv::TextExtend e; GetTextExtent (wide.empty() ? vrv::UTF8to32 (t) : wide, &e, true); b.width = (float) e.m_width; if (t.back() == ' ') b.width = std::max (b.width, 1.0f); } run.push_back (std::move (b));
    }
    void flush()
    {
        float all = 0; for (auto& b : run) all += b.width; float x = tx - (align == vrv::HORIZONTALALIGNMENT_right ? all : align == vrv::HORIZONTALALIGNMENT_center ? all / 2 : 0);
        for (auto& b : run) { if (! b.signs.empty()) for (auto& [g, at] : b.signs) sign (*g, x + at, ty + b.dy, b.size); else { auto q = juce::Point<float> (x, ty + b.dy).transformedBy (place()); page.words.push_back ({ b.text, q.x, q.y, b.size * k, b.bold, b.italic }); } x += b.width; } run.clear();
    }
    void StartGraphic (vrv::Object* o, const std::string&, const std::string& id, vrv::GraphicID, bool) override
    {
        Group g { turn(), String (id), o != nullptr && o->Is (vrv::STAFF), o != nullptr && o->Is (vrv::MEASURE) }; g.note = o != nullptr && o->Is (vrv::NOTE); if (g.staff) if (auto* f = dynamic_cast<vrv::Staff*> (o)) g.number = std::max (0, f->GetN() - 1); if (g.bar) { inBar = -1; for (size_t i = 0; i < bars.size(); ++i) if (bars[i].id == g.id) inBar = (int) i; if (inBar < 0) { inBar = (int) bars.size(); bars.push_back ({ g.id, {} }); } } if (o != nullptr && (o->Is (vrv::NOTE) || o->Is (vrv::REST))) notes.push_back ({ g.id, ((float) o->GetDrawingX() + (float) origin.x) * k }); groups.push_back (std::move (g));
    }
    void EndGraphic (vrv::Object*, vrv::View*) override { if (! groups.empty()) { if (groups.back().bar) inBar = -1; groups.pop_back(); } }
    void ResumeGraphic (vrv::Object* o, std::string id) override { StartGraphic (o, {}, id, vrv::PRIMARY, false); if (! notes.empty() && notes.back().id == String (id)) notes.pop_back(); } void EndResumedGraphic (vrv::Object* o, vrv::View* v) override { EndGraphic (o, v); }
    void RotateGraphic (vrv::Point const& at, double angle) override { if (! groups.empty()) groups.back().turn = AffineTransform::rotation ((float) juce::degreesToRadians (angle), (float) at.x, (float) at.y).followedBy (groups.back().turn); }
    void StartPage() override {} void EndPage() override { flush(); }
    void ready (float pageWidth) { k = pageWidth / ((float) GetWidth() * (float) GetViewBoxFactor()); }
};

struct Kit : vrv::Toolkit { Kit() : Toolkit (false) {} const vrv::Resources& fonts() const { return m_doc.GetResources(); } };
std::shared_ptr<const Engraved> engrave (const String& xml, const EngraveStyle& st)
{
    static std::mutex one; std::lock_guard<std::mutex> l (one); auto o = std::make_shared<Engraved>(); auto& fonts = Fonts::all(); vrv::EnableLog (vrv::LogLevel (vrv::LOG_OFF)); static std::unique_ptr<Kit> kit; if (! kit) { kit = std::make_unique<Kit>(); if (! kit->SetResourcePath (fonts.home.getFullPathName().toStdString())) { kit.reset(); o->problem = "The music fonts could not be read"; return o; } }
    o->w = st.letter ? 2159 : 2100; o->h = st.letter ? 2794 : 2970; if (st.landscape) std::swap (o->w, o->h);
    auto* j = new juce::DynamicObject(); j->setProperty ("pageWidth", (int) o->w); j->setProperty ("pageHeight", (int) o->h); j->setProperty ("pageMarginLeft", 130); j->setProperty ("pageMarginRight", 130); j->setProperty ("pageMarginTop", 120); j->setProperty ("pageMarginBottom", 120); j->setProperty ("scale", juce::jlimit (40, 200, st.size)); j->setProperty ("scaleToPageSize", true); j->setProperty ("font", st.hand ? "Petaluma" : "Leipzig"); j->setProperty ("breaks", "auto"); j->setProperty ("footer", "none"); j->setProperty ("header", "auto"); j->setProperty ("justifyVertically", false);
    if (! kit->SetOptions (juce::JSON::toString (juce::var (j), true).toStdString()) || ! kit->LoadData (xml.toStdString())) { o->problem = "The notes could not be laid out"; return o; }
    std::map<String, Engraved::Moment> notes; std::map<String, Engraved::Moment> bars; const int n = kit->GetPageCount();
    for (int i = 0; i < n; ++i)
    {
        struct Setup : Painter { using Painter::Painter; float want = 0; bool first = true; void StartPage() override { ready (want); } }; o->pages.emplace_back(); Setup p (o->pages.back(), kit->fonts()); p.want = o->w; if (! kit->RenderToDeviceContext (i + 1, &p)) { o->problem = "A page could not be drawn"; return o; }
        for (auto& h : p.heads) { h.page = i; o->heads.push_back (h); } for (auto& h : p.lines) { h.page = i; o->lines.push_back (h); } std::vector<juce::Rectangle<float>> tall; for (auto& b : p.bars) { bars[b.id] = { 0, i, b.area.getX(), b.area.getY(), b.area.getBottom(), true }; tall.push_back (b.area); } for (auto& m : p.notes) notes[m.id] = { 0, i, m.x, 0, 0, false };
    }
    const auto map = juce::JSON::parse (String (kit->RenderToTimemap ("{\"includeMeasures\":true,\"includeRests\":true}"))); Engraved::Moment bar; if (auto* a = map.getArray()) for (auto& e : *a)
    {
        const double at = (double) e["qstamp"]; if (const auto id = e["measureOn"].toString(); id.isNotEmpty()) if (const auto it = bars.find (id); it != bars.end()) { bar = it->second; bar.at = at; bar.bar = true; o->moments.push_back (bar); }
        for (auto* what : { "on", "restsOn" }) if (auto* ids = e[what].getArray()) { Engraved::Moment best; bool any = false; for (auto& id : *ids) if (const auto it = notes.find (id.toString()); it != notes.end() && it->second.page == bar.page) { if (! any || it->second.x < best.x) best = it->second; any = true; } if (any) { best.at = at; best.top = bar.top; best.bottom = bar.bottom; if (! o->moments.empty() && o->moments.back().at == at) { if (o->moments.back().bar || best.x < o->moments.back().x) o->moments.back().x = best.x; } else o->moments.push_back (best); } }
    }
    return o;
}
Engraved::Place Engraved::placeOf (double q) const
{
    auto it = std::upper_bound (moments.begin(), moments.end(), q + 1e-6, [] (double v, const Moment& m) { return v < m.at; }); if (it == moments.begin()) return {}; const auto& a = *std::prev (it); Place p { a.page, a.x, a.top, a.bottom };
    if (it != moments.end() && it->page == a.page && std::abs (it->top - a.top) < 1 && it->x > a.x) p.x += (float) ((q - a.at) / (it->at - a.at)) * (it->x - a.x); return p; // it glides from note to note, and waits at the end of a line
}
double Engraved::timeAt (int page, float x, float y) const
{
    double best = -1; float d = 1.0e9f; for (auto& m : moments) if (m.page == page) { const float v = y < m.top ? m.top - y : y > m.bottom ? y - m.bottom : 0, e = v * 4 + std::abs (m.x - x); if (e < d) { d = e; best = m.at; } } return best;
}
double Engraved::timeBetween (int page, float x, float y) const
{
    const double near = timeAt (page, x, y); if (near < 0) return near; const Moment *a = nullptr, *b = nullptr; for (auto& m : moments) if (m.page == page && std::abs (m.at - near) < 1e-9) { a = &m; } if (a == nullptr) return near;
    for (auto& m : moments) if (m.page == page && std::abs (m.top - a->top) < 1 && (x >= a->x ? m.x > a->x + 1 && (b == nullptr || m.x < b->x) : m.x < a->x - 1 && (b == nullptr || m.x > b->x))) b = &m; if (b == nullptr) return near; return a->at + (double) (x - a->x) / (b->x - a->x) * (b->at - a->at);
}
static juce::Font serif (float size, bool bold, bool italic) { return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), size, (bold ? juce::Font::bold : 0) | (italic ? juce::Font::italic : 0))); }
void drawPage (juce::Graphics& g, const Engraved& e, int page, float s)
{
    if (page < 0 || page >= (int) e.pages.size()) return; const auto& p = e.pages[(size_t) page]; const auto clip = g.getClipBounds().toFloat() / s; const auto t = AffineTransform::scale (s); for (auto& x : p.shapes) if (x.area.intersects (clip)) g.fillPath (x.path, t);
    for (auto& w : p.words) { auto f = serif (10, w.bold, w.italic); f = f.withPointHeight (w.size * s); g.setFont (f); g.drawSingleLineText (w.text, juce::roundToInt (w.x * s), juce::roundToInt (w.y * s)); }
}

// ---------------------------------------------------------------- PDF
static juce::MemoryBlock latin (const String& t) // as the fonts every PDF reader has want it, with ( ) \ marked
{
    juce::MemoryBlock b; static const std::map<juce::juce_wchar, int> also { { 0x2013, 0x96 }, { 0x2014, 0x97 }, { 0x2018, 0x91 }, { 0x2019, 0x92 }, { 0x201c, 0x93 }, { 0x201d, 0x94 }, { 0x2022, 0x95 }, { 0x2026, 0x85 }, { 0x20ac, 0x80 }, { 0x266d, 'b' }, { 0x266f, '#' }, { 0x152, 0x8c }, { 0x153, 0x9c }, { 0x160, 0x8a }, { 0x161, 0x9a }, { 0x17d, 0x8e }, { 0x17e, 0x9e } };
    for (auto p = t.getCharPointer(); ! p.isEmpty();) { const auto c = p.getAndAdvance(); int k = '?'; if ((c >= 32 && c < 127) || (c >= 160 && c < 256)) k = (int) c; else if (const auto i = also.find (c); i != also.end()) k = i->second; if (k == '(' || k == ')' || k == '\\') b.append ("\\", 1); const char q = (char) k; b.append (&q, 1); } return b;
}
bool savePdf (const Engraved& e, const juce::File& file, const String& title)
{
    if (e.pages.empty()) return false; juce::MemoryOutputStream o; std::vector<juce::int64> where; auto start = [&] { where.push_back (o.getPosition()); o << (int) where.size() << " 0 obj\n"; }; auto num = [] (float v) { return String (v, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); }; const float k = 72 / 254.0f; const int n = (int) e.pages.size();
    o << "%PDF-1.4\n%\xe2\xe3\xcf\xd3\n"; start(); o << "<< /Type /Catalog /Pages 2 0 R >>\nendobj\n"; start(); o << "<< /Type /Pages /Count " << n << " /Kids ["; for (int i = 0; i < n; ++i) o << (8 + i * 2) << " 0 R "; o << "] >>\nendobj\n"; int f = 0; for (auto* name : { "Times-Roman", "Times-Bold", "Times-Italic", "Times-BoldItalic" }) { start(); o << "<< /Type /Font /Subtype /Type1 /BaseFont /" << name << " /Encoding /WinAnsiEncoding >>\nendobj\n"; ++f; }
    start(); o << "<< /Producer (Twinlane) /Title ("; { const auto t = latin (title); o.write (t.getData(), t.getSize()); } o << ") >>\nendobj\n";
    for (int i = 0; i < n; ++i)
    {
        const auto& p = e.pages[(size_t) i]; juce::MemoryOutputStream c; auto at = [&] (float x, float y) { c << num (x * k) << " " << num ((e.h - y) * k) << " "; };
        for (auto& s : p.shapes) { float x = 0, y = 0; for (Path::Iterator q (s.path); q.next();) switch (q.elementType) { case Path::Iterator::startNewSubPath: at (x = q.x1, y = q.y1); c << "m\n"; break; case Path::Iterator::lineTo: at (x = q.x1, y = q.y1); c << "l\n"; break; case Path::Iterator::quadraticTo: at (x + (q.x1 - x) * 2 / 3, y + (q.y1 - y) * 2 / 3); at (q.x2 + (q.x1 - q.x2) * 2 / 3, q.y2 + (q.y1 - q.y2) * 2 / 3); at (x = q.x2, y = q.y2); c << "c\n"; break; case Path::Iterator::cubicTo: at (q.x1, q.y1); at (q.x2, q.y2); at (x = q.x3, y = q.y3); c << "c\n"; break; case Path::Iterator::closePath: c << "h\n"; break; } c << (s.path.isUsingNonZeroWinding() ? "f\n" : "f*\n"); }
        for (auto& w : p.words) { c << "BT /F" << (w.bold ? (w.italic ? 4 : 2) : w.italic ? 3 : 1) << " " << num (w.size * k) << " Tf "; at (w.x, w.y); c << "Td ("; const auto t = latin (w.text); c.write (t.getData(), t.getSize()); c << ") Tj ET\n"; }
        juce::MemoryOutputStream z; { juce::GZIPCompressorOutputStream g (z, 9); g.write (c.getData(), c.getDataSize()); }
        start(); o << "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " << num (e.w * k) << " " << num (e.h * k) << "] /Contents " << (9 + i * 2) << " 0 R /Resources << /Font << /F1 3 0 R /F2 4 0 R /F3 5 0 R /F4 6 0 R >> >> >>\nendobj\n"; start(); o << "<< /Filter /FlateDecode /Length " << (juce::int64) z.getDataSize() << " >>\nstream\n"; o.write (z.getData(), z.getDataSize()); o << "\nendstream\nendobj\n";
    }
    const auto x = o.getPosition(); o << "xref\n0 " << (int) where.size() + 1 << "\n0000000000 65535 f \n"; for (auto w : where) o << String (w).paddedLeft ('0', 10) << " 00000 n \n"; o << "trailer\n<< /Size " << (int) where.size() + 1 << " /Root 1 0 R /Info 7 0 R >>\nstartxref\n" << x << "\n%%EOF\n"; return file.replaceWithData (o.getData(), o.getDataSize());
}
} // namespace tl
