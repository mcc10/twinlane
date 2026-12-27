#include "PdDoc.h"
namespace tl
{
using juce::String;
static juce::StringArray sentences (const String& text) // up to each ; that has no backslash
{
    juce::StringArray all; String now; bool esc = false; for (auto p = text.getCharPointer(); ! p.isEmpty(); ++p) { const auto c = *p; if (esc) { now += c; esc = false; continue; } if (c == '\\') { now += c; esc = true; continue; } if (c == ';') { all.add (now.trim()); now = {}; } else now += (juce::juce_wchar) (c == '\n' || c == '\r' || c == '\t' ? ' ' : c); } return all;
}
static String after (const String& s, int words) { auto t = s.trimStart(); for (int i = 0; i < words; ++i) t = t.fromFirstOccurrenceOf (" ", false, false).trimStart(); return t.trimEnd(); }
std::shared_ptr<PdCanvas> PdCanvas::read (const String& file)
{
    std::vector<std::shared_ptr<PdCanvas>> open; std::shared_ptr<PdCanvas> top;
    for (auto& s : sentences (file))
    {
        auto w = juce::StringArray::fromTokens (s, " ", {}); w.removeEmptyStrings(); if (w.size() < 2) continue; if (w[0] == "#N" && w[1] == "canvas") { auto c = std::make_shared<PdCanvas>(); c->head = s; if (! top) top = c; open.push_back (c); continue; } if (open.empty()) continue; auto& c = *open.back();
        if (w[0] == "#A") { if (! c.boxes.empty()) c.boxes.back().extra.add (s); else c.tail.add (s); continue; } if (w[0] != "#X") { c.tail.add (s); continue; } const auto what = w[1];
        if (what == "restore") { if (open.size() < 2) continue; auto inside = open.back(); open.pop_back(); Box b; b.kind = sub; b.x = w[2].getFloatValue(); b.y = w[3].getFloatValue(); b.text = after (s, 4); b.inside = inside; open.back()->boxes.push_back (std::move (b)); continue; }
        if (what == "connect") { c.cords.push_back ({ w[2].getIntValue(), w[3].getIntValue(), w[4].getIntValue(), w[5].getIntValue() }); continue; } if (what == "coords") { c.tail.add (s); continue; } if (what == "f") { if (! c.boxes.empty()) c.boxes.back().extra.add (s); continue; }
        Box b; b.x = w[2].getFloatValue(); b.y = w[3].getFloatValue(); b.text = after (s, 4);
        if (what == "obj") b.kind = object; else if (what == "msg") b.kind = message; else if (what == "text") b.kind = comment; else if (what == "floatatom" || what == "symbolatom" || what == "listbox") { b.kind = number; b.word = what; } else { b.kind = other; b.text = s; }
        if (b.kind != other) if (const int f = b.text.lastIndexOf (", f "); f >= 0 && (f == 0 || b.text[f - 1] != '\\') && b.text.substring (f + 4).trim().containsOnly ("0123456789")) { b.width = b.text.substring (f + 4).trim(); b.text = b.text.substring (0, f).trimEnd(); }
        c.boxes.push_back (std::move (b));
    }
    if (! top) { top = std::make_shared<PdCanvas>(); top->head = "#N canvas 200 200 560 320 12"; } return top;
}
void PdCanvas::put (String& o) const
{
    o << head << ";\n"; for (auto& b : boxes)
    {
        const String at = String (juce::roundToInt (b.x)) + " " + String (juce::roundToInt (b.y)) + " ", end = (b.width.isNotEmpty() ? ", f " + b.width : String()) + ";\n";
        if (b.kind == sub) { if (b.inside) b.inside->put (o); o << "#X restore " << at << b.text << end; } else if (b.kind == other) o << b.text << ";\n"; else o << "#X " << (b.kind == object ? String ("obj") : b.kind == message ? String ("msg") : b.kind == comment ? String ("text") : b.word) << " " << at << b.text << end; for (auto& x : b.extra) o << x << ";\n";
    }
    for (auto& c : cords) o << "#X connect " << c.from << " " << c.out << " " << c.to << " " << c.in << ";\n"; for (auto& t : tail) o << t << ";\n";
}
String PdCanvas::write() const { String o; put (o); return o; }
std::shared_ptr<PdCanvas> PdCanvas::copy() const { auto c = std::make_shared<PdCanvas> (*this); for (auto& b : c->boxes) if (b.inside) b.inside = b.inside->copy(); return c; }
void PdCanvas::remove (const std::set<int>& which)
{
    std::vector<int> now (boxes.size(), -1); std::vector<Box> left; for (int i = 0; i < (int) boxes.size(); ++i) if (which.count (i) == 0) { now[(size_t) i] = (int) left.size(); left.push_back (boxes[(size_t) i]); } std::vector<Cord> c; const auto ok = [&] (int i) { return i >= 0 && i < (int) now.size() && now[(size_t) i] >= 0; };
    for (auto& x : cords) if (ok (x.from) && ok (x.to)) c.push_back ({ now[(size_t) x.from], x.out, now[(size_t) x.to], x.in }); boxes = std::move (left); cords = std::move (c);
}
std::set<int> PdCanvas::paste (const PdCanvas& o, float dx, float dy)
{
    std::set<int> r; const int base = (int) boxes.size(); const auto c = o.copy(); for (auto& b : c->boxes) { b.x += dx; b.y += dy; r.insert ((int) boxes.size()); boxes.push_back (b); } for (auto& x : c->cords) cords.push_back ({ x.from + base, x.out, x.to + base, x.in }); return r;
}
String PdCanvas::shown (const String& s) { return s.replace (" \\,", ",").replace ("\\,", ",").replace (" \\;", ";").replace ("\\;", ";").replace ("\\$", "$").replace ("\\ ", " "); }
String PdCanvas::stored (const String& typed)
{
    String o; for (auto p = typed.trim().getCharPointer(); ! p.isEmpty(); ++p) { const auto c = *p; if (c == ',' || c == ';') { o = o.trimEnd() + " \\"; o += c; o += ' '; } else if (c == '$') o << "\\$"; else if (c == '\n' || c == '\r' || c == '\t') o += ' '; else o += c; } while (o.contains ("  ")) o = o.replace ("  ", " "); return o.trim();
}
} // namespace tl
