#include "Manual.h"
#include "BinaryData.h"
namespace tl
{
using juce::String;
static const char* find (const char* original, int& size) { for (int i = 0; i < BinaryData::namedResourceListSize; ++i) if (String (BinaryData::originalFilenames[i]) == original) return BinaryData::getNamedResource (BinaryData::namedResourceList[i], size); size = 0; return nullptr; }
const Manual& Manual::csound() { static const Manual m = [] { int n = 0; const char* d = find ("csound-manual.zip", n); return Manual (d, n, "opcodes/"); }(); return m; }
const Manual& Manual::pd() { static const Manual m = [] { int n = 0; const char* d = find ("pd-manual.zip", n); return Manual (d, n, "objects/"); }(); return m; }
juce::File manualSounds()
{
    static const juce::File dir = [] { int n = 0; const char* d = find ("csound-sounds.zip", n); const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("csound-examples-" + String::toHexString (n)); if (d != nullptr && ! f.getChildFile ("fox.wav").existsAsFile()) { f.createDirectory(); juce::MemoryInputStream in (d, (size_t) n, false); juce::ZipFile (in).uncompressTo (f); } return f; }(); return dir;
}
static String plain (const String& s) { return s.replace ("&lt;", "<").replace ("&gt;", ">").replace ("&amp;", "&").replace ("<br>", "").replace ("\\_", "_").replace ("\\*", "*").replace ("&nbsp;", " ").replace ("&verbar;", "|").replace ("&#124;", "|").replace ("&ast;", "*").replace ("&lowbar;", "_"); }
static bool isWord (juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit (c) || c == '_'; }

Manual::Manual (const char* zip, int bytes, const String& folder) : data (zip), size (bytes)
{
    if (data == nullptr) return; juce::MemoryInputStream in (data, (size_t) size, false); juce::ZipFile z (in);
    stay = juce::StringArray::fromLines (text ("no-run.txt")); for (int i = 0; i < z.getNumEntries(); ++i)
    {
        const auto n = z.getEntry (i)->filename; if (! n.startsWith (folder) || ! n.endsWith (".md")) continue; std::unique_ptr<juce::InputStream> s (z.createStreamForEntry (i)); if (s == nullptr) continue; const auto lines = juce::StringArray::fromLines (s->readEntireStreamAsString()); Page p; p.file = n; int k = 0; bool modern = false, code = false, any = false;
        for (; k < lines.size(); ++k) { if (lines[k].startsWith ("category:")) p.category = lines[k].fromFirstOccurrenceOf (":", false, false).trim(); if (lines[k].startsWith ("# ")) { p.name = plain (lines[k].substring (2).trim().removeCharacters ("`\"")); break; } }
        for (++k; k < lines.size(); ++k) { const auto l = lines[k].trim(); if (l.isEmpty() && p.about.isEmpty()) continue; if (l.startsWith ("#")) break; if (l.isEmpty()) break; p.about << (p.about.isEmpty() ? "" : " ") << plain (l); }
        for (; k < lines.size(); ++k) { const auto l = lines[k].trim(); if (l.startsWith ("### ") || l.startsWith ("## Examples")) break; if (l.startsWith ("===")) { modern = l.contains ("Modern"); if (modern) p.syntax.clear(); any |= modern; continue; } if (l.startsWith ("```")) { code = ! code; continue; } if (code && l.isNotEmpty() && (modern || ! any)) p.syntax.add (plain (l)); }
        if (p.name.isNotEmpty()) { const auto name = p.name, stem = n.fromLastOccurrenceOf ("/", false, false).dropLastCharacters (3); if (stem != name && lines.joinIntoString ("\n").contains ("Deprecated alias")) old[stem] = name; pages[name] = std::move (p); }
    }
}
String Manual::text (const String& entry) const { juce::MemoryInputStream in (data, (size_t) size, false); juce::ZipFile z (in); const int i = z.getIndexOfFileName (entry); if (i < 0) return {}; std::unique_ptr<juce::InputStream> s (z.createStreamForEntry (i)); return s ? s->readEntireStreamAsString() : String(); }

static std::vector<HelpRun> runs (const String& line) // **bold**, _italic_, `code`, [words](link)
{
    std::vector<HelpRun> v; String now; auto flush = [&] (HelpRun::Style s = HelpRun::plain) { if (now.isNotEmpty()) v.push_back ({ plain (now), s, {} }); now = {}; };
    for (int i = 0; i < line.length(); ++i)
    {
        const juce::juce_wchar c = line[i], before = i > 0 ? line[i - 1] : (juce::juce_wchar) ' '; if (c == '\\' && i + 1 < line.length() && String ("_*[]`\\").containsChar (line[i + 1])) { now += line[++i]; continue; }
        if (c == '`') { const int e = line.indexOfChar (i + 1, '`'); if (e > 0) { flush(); v.push_back ({ plain (line.substring (i + 1, e)), HelpRun::code, {} }); i = e; continue; } }
        if (c == '*' && line[i + 1] == '*') { const int e = line.indexOf (i + 2, "**"); if (e > 0) { flush(); v.push_back ({ plain (line.substring (i + 2, e)), HelpRun::bold, {} }); i = e + 1; continue; } }
        if ((c == '_' || c == '*') && ! isWord (before)) { int e = i + 1; while ((e = line.indexOfChar (e, c)) > 0 && isWord (line[e + 1])) ++e; if (e > i + 1) { flush(); v.push_back ({ plain (line.substring (i + 1, e)), c == '_' ? HelpRun::code : HelpRun::italic, {} }); i = e; continue; } }
        if (c == '[') { const int e = line.indexOf (i, "]("), f = e > 0 ? line.indexOfChar (e, ')') : -1; if (f > 0) { flush(); const auto to = line.substring (e + 2, f); auto words = line.substring (i + 1, e).removeCharacters ("_*`"); const bool op = to.contains ("opcodes/") && to.endsWith (".md"); v.push_back ({ plain (words), op ? HelpRun::link : HelpRun::plain, op ? to.fromLastOccurrenceOf ("/", false, false).dropLastCharacters (3) : String() }); i = f; continue; } }
        now += c;
    }
    flush(); return v;
}
std::vector<HelpBlock> Manual::read (const String& name) const
{
    auto it = pages.find (name); if (it == pages.end()) for (auto i = pages.begin(); i != pages.end(); ++i) if (i->first.equalsIgnoreCase (name) || i->second.file.fromLastOccurrenceOf ("/", false, false).dropLastCharacters (3) == name) { it = i; break; } if (it == pages.end()) return {};
    std::vector<HelpBlock> b; auto add = [&] (HelpBlock::Kind k, std::vector<HelpRun> r, int in = 0) { HelpBlock x; x.kind = k; x.runs = std::move (r); x.indent = in; b.push_back (std::move (x)); }; const auto lines = juce::StringArray::fromLines (text (it->second.file)); String para; bool shown = false, skip = false, seen = false, comment = false, classic = false; int in = 0;
    auto flush = [&] { if (para.isNotEmpty()) add (! seen ? HelpBlock::summary : HelpBlock::text, runs (para), in); if (para.isNotEmpty()) seen = true; para = {}; };
    for (int k = 0; k < lines.size(); ++k)
    {
        const auto raw = lines[k]; auto l = raw.trim(); while (l.startsWithChar ('>')) l = l.substring (1).trim(); for (auto* t : { ":memo:", ":warning:", ":bulb:" }) l = l.replace (t, "").trimStart(); if (l.startsWith ("<!--")) comment = true; if (comment) { if (l.contains ("-->")) comment = false; continue; }
        if (l.startsWith ("===")) { flush(); classic = l.contains ("Classic"); continue; } if (l.isNotEmpty() && ! raw.startsWithChar (' ') && ! raw.startsWithChar ('\t')) classic = false; if (classic) continue; // the older way of writing the same
        if (l.startsWith ("```"))
        {
            flush(); String code; for (++k; k < lines.size() && ! lines[k].trim().startsWith ("```"); ++k) { auto c = lines[k]; if (c.trim().startsWith ("--8<--")) c = text (c.fromFirstOccurrenceOf ("\"", false, false).upToFirstOccurrenceOf ("\"", false, false)); else if (raw.startsWith ("    ")) c = c.substring (4); code << c << (c.endsWithChar ('\n') ? "" : "\n"); } code = plain (code).trimEnd(); if (code.isEmpty()) continue;
            if (shown || code.contains ("<CsoundSynthesizer>") || code.contains ("instr ")) { add (HelpBlock::code, { { code, HelpRun::plain, {} } }); b.back().indent = code.contains ("<CsoundSynthesizer>") && ! stay.contains (it->first) ? 0 : -1; } /* -1: a piece of a program, or one that cannot run in here */ else for (auto& c : juce::StringArray::fromLines (code)) if (c.trim().isNotEmpty()) add (HelpBlock::method, { { c.trim(), HelpRun::plain, {} } }); continue;
        }
        if (l.startsWith ("#")) { flush(); int n = 0; while (l[n] == '#') ++n; const auto t = plain (l.substring (n).trim().removeCharacters ("`")); in = 0; if (t.startsWith ("Credits")) { skip = true; continue; } skip = false; shown |= t.startsWith ("Example"); add (n == 1 ? HelpBlock::title : n == 2 ? HelpBlock::section : HelpBlock::subsection, { { t, HelpRun::plain, {} } }); continue; } if (skip) continue;
        if (l.isEmpty()) { flush(); continue; } if (l.startsWith ("!!!") || l.startsWith (":::") || l.startsWith ("|--") || l.startsWith ("![")) { flush(); continue; } if (l.startsWith ("* ") || l.startsWith ("- ")) { flush(); auto r = runs (l.substring (2)); r.insert (r.begin(), { juce::String::charToString (0x2022) + "  ", HelpRun::plain, {} }); add (HelpBlock::item, r, 1); continue; } if (l.startsWithChar ('|')) { flush(); add (HelpBlock::item, runs (l.trimCharactersAtStart ("| ").trimCharactersAtEnd ("| ").replace (" | ", "    ")), 1); continue; } para << (para.isEmpty() ? "" : " ") << l;
    }
    flush(); return b;
}
juce::StringArray Manual::search (const String& w, int most) const
{
    const auto words = juce::StringArray::fromTokens (w.trim(), " ", {}); std::vector<std::pair<int, String>> v; for (auto& [n, p] : pages) { int score = 0; for (auto& x : words) { if (x.isEmpty()) continue; const int k = n.equalsIgnoreCase (x) ? 0 : n.startsWithIgnoreCase (x) ? 1 : n.containsIgnoreCase (x) ? 3 : p.about.containsIgnoreCase (x) ? 5 : p.category.containsIgnoreCase (x) ? 6 : 1000; score += k; } if (score < 1000) v.push_back ({ score, n }); }
    std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.first != b.first ? a.first < b.first : juce::CharacterFunctions::isLetter (a.second[0]) != juce::CharacterFunctions::isLetter (b.second[0]) ? juce::CharacterFunctions::isLetter (a.second[0]) : a.second.compareIgnoreCase (b.second) < 0; }); juce::StringArray o; for (auto& x : v) if (o.size() < most) o.add (x.second); return o;
}

bool insideCsText (const String& b)
{
    bool text = false, line = false, block = false; for (auto p = b.getCharPointer(); ! p.isEmpty(); ++p) { const auto c = *p, d = p[1]; if (line) { if (c == '\n') line = false; continue; } if (block) { if (c == '*' && d == '/') { block = false; ++p; } continue; } if (text) { if (c == '\\') { ++p; if (p.isEmpty()) break; } else if (c == '"' || c == '\n') text = false; continue; } if (c == ';' || (c == '/' && d == '/')) line = true; else if (c == '/' && d == '*') { block = true; ++p; } else if (c == '"') text = true; } return text || line || block;
}
std::vector<Symbols::Item> Manual::complete (const String& before, String& prefix, const String& whole) const
{
    std::vector<Symbols::Item> v; prefix = {}; if (insideCsText (before)) return v; int a = before.length(); while (a > 0 && isWord (before[a - 1])) --a; prefix = before.substring (a); if (prefix.length() < 2 || juce::CharacterFunctions::isDigit (prefix[0])) return v;
    std::set<String> own; { String w; for (auto p = whole.getCharPointer();; ++p) { const auto c = *p; if (isWord (c)) w += c; else { if (w.length() > prefix.length() && w.startsWith (prefix)) own.insert (w); w = {}; } if (p.isEmpty()) break; } } for (auto& w : own) if (pages.count (w) == 0) v.push_back ({ w, "yours", false });
    for (auto& [n, p] : pages) if (n.startsWithIgnoreCase (prefix) && isWord (n[0])) v.push_back ({ n, p.about.upToFirstOccurrenceOf (".", false, false).substring (0, 70), false }); for (auto& [n, p] : pages) if (v.size() < 60 && prefix.length() > 2 && ! n.startsWithIgnoreCase (prefix) && n.containsIgnoreCase (prefix)) v.push_back ({ n, p.about.upToFirstOccurrenceOf (".", false, false).substring (0, 70), false });
    if (v.size() == 1 && v[0].text == prefix) v.clear(); return v;
}
Symbols::Hint Manual::hint (const String& before) const
{
    Symbols::Hint h; if (insideCsText (before)) return h; const auto line = before.fromLastOccurrenceOf ("\n", false, false); int deep = 0, commas = 0, open = -1; bool text = false; for (int i = line.length(); --i >= 0;) { const auto c = line[i]; if (c == '"') text = ! text; if (text) continue; if (c == ')' || c == ']') ++deep; else if (c == '(' || c == '[') { if (deep == 0) { if (c == '(') { open = i; break; } commas = 0; continue; } --deep; } else if (c == ',' && deep == 0) ++commas; }
    auto nameBefore = [&] (int e) { while (e > 0 && line[e - 1] == ' ') --e; int b = e; while (b > 0 && isWord (line[b - 1])) --b; auto n = line.substring (b, e); if (b > 0 && line[b - 1] == ':' && n.length() < 4) { int f = b - 1, q = f; while (q > 0 && isWord (line[q - 1])) --q; n = line.substring (q, f); } return n; };
    const Page* p = nullptr; if (open >= 0) { auto w = nameBefore (open); if (const auto o = old.find (w); o != old.end()) w = o->second; const auto it = pages.find (w); if (it != pages.end()) p = &it->second; } else for (int i = 0; i < line.length();) { while (i < line.length() && ! isWord (line[i])) ++i; int e = i; while (e < line.length() && isWord (line[e])) ++e; if (e < line.length() && line[e] == ' ') if (const auto it = pages.find (line.substring (i, e)); it != pages.end() && it->first != "instr" && it->first != "opcode" && it->first != "if") { p = &it->second; commas = 0; int d2 = 0; for (int q = e; q < line.length(); ++q) { if (line[q] == '(') ++d2; if (line[q] == ')') --d2; if (line[q] == ',' && d2 == 0) ++commas; } break; } i = std::max (e, i + 1); }
    if (p == nullptr || p->syntax.isEmpty()) return h; String best; int most = -1; for (auto& s : p->syntax) { auto t = s.fromFirstOccurrenceOf (p->name, false, false).trim(); if (t.startsWithChar ('(')) t = t.substring (1).upToLastOccurrenceOf (")", false, false); juce::StringArray a; String w; bool opt = false; for (auto q = t.getCharPointer(); ! q.isEmpty(); ++q) { const auto c = *q; if (c == '[') { opt = true; continue; } if (c == ']') continue; if (c == ',') { if (w.trim().isNotEmpty()) a.add (w.trim() + (opt && ! w.contains ("?") ? "?" : "")); w = {}; continue; } w += c; } if (w.trim().isNotEmpty()) a.add (w.trim() + (opt ? "?" : "")); if (a.size() > most) { most = a.size(); h.args = a; } }
    h.name = p->name; h.at = commas < h.args.size() ? commas : h.args.size() > 0 && h.args[h.args.size() - 1].contains ("...") ? h.args.size() - 1 : -1; return h;
}
} // namespace tl
