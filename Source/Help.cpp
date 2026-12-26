#include "Help.h"
namespace tl
{
using juce::String; using juce::StringArray; using juce::File;
static bool isWord (juce::juce_wchar c) { return c == '_' || (c < 128 && juce::CharacterFunctions::isLetterOrDigit (c)); }

// ---------------------------------------------------------------- names
std::shared_ptr<const Symbols> Symbols::read (const String& text)
{
    auto s = std::make_shared<Symbols>(); Class* c = nullptr;
    for (auto& l : StringArray::fromLines (text))
    {
        if (l.length() < 3) continue; const auto w = StringArray::fromTokens (l.substring (2), "\t", ""); const auto a = w.size() > 1 ? w[1] : String();
        if (l[0] == 'C') { c = &s->classes[w[0]]; c->name = w[0]; c->super = a; }
        else if (c != nullptr && l[0] == 'S') c->own.push_back ({ w[0], a });
        else if (c != nullptr && l[0] == 'M') { c->inst.push_back ({ w[0], a }); s->methods[w[0]].push_back ({ c->name, a }); }
    }
    return s;
}
File Symbols::cache() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("names.txt"); }
std::shared_ptr<const Symbols>& Symbols::shared() { static std::shared_ptr<const Symbols> s = read (cache().loadFileAsString()); return s; }
const Symbols::Fn* Symbols::find (const String& cls, const String& method, bool own, String* where) const
{
    int guard = 0; for (auto c = classes.find (cls); c != classes.end() && guard < 60; c = classes.find (c->second.super), ++guard) for (auto& f : own ? c->second.own : c->second.inst) if (f.name == method) { if (where) *where = c->first; return &f; }
    return nullptr;
}

// One pass over the code before the caret: which brackets are open, and whether we are inside a string or a comment.
namespace { struct Open { juce::juce_wchar b; int at, commas = 0, argStart; }; struct Scan { std::vector<Open> open; bool quoted = false; }; }
static Scan scan (const std::u32string& t)
{
    Scan s; const int n = (int) t.size();
    for (int i = 0; i < n; ++i)
    {
        const auto c = t[(size_t) i], d = i + 1 < n ? t[(size_t) i + 1] : U'\0';
        if (c == '/' && d == '/') { while (i < n && t[(size_t) i] != '\n') ++i; if (i >= n) { s.quoted = true; return s; } }
        else if (c == '/' && d == '*') { int deep = 1; i += 2; for (; i < n && deep > 0; ++i) { if (i + 1 < n && t[(size_t) i] == '*' && t[(size_t) i + 1] == '/') { --deep; ++i; } else if (i + 1 < n && t[(size_t) i] == '/' && t[(size_t) i + 1] == '*') { ++deep; ++i; } } --i; if (deep > 0) { s.quoted = true; return s; } }
        else if (c == '"' || c == '\'') { ++i; while (i < n && t[(size_t) i] != c) { if (t[(size_t) i] == '\\') ++i; ++i; } if (i >= n) { s.quoted = true; return s; } }
        else if (c == '$') { ++i; if (d == '\\') ++i; }
        else if (c == '(' || c == '[' || c == '{') s.open.push_back ({ (juce::juce_wchar) c, i, 0, i + 1 });
        else if (c == ')' || c == ']' || c == '}') { if (! s.open.empty()) s.open.pop_back(); }
        else if (c == ',' && ! s.open.empty()) { ++s.open.back().commas; s.open.back().argStart = i + 1; }
    }
    return s;
}
static std::u32string wide (const String& s) { std::u32string w; w.reserve ((size_t) s.length()); for (auto p = s.getCharPointer(); ! p.isEmpty();) w += (char32_t) p.getAndAdvance(); return w; }
static String narrow (const std::u32string& w) { String s; for (auto c : w) s += String::charToString ((juce::juce_wchar) c); return s; }
bool insideText (const String& before) { return scan (wide (before)).quoted; }
String wordAt (const String& line, int col)
{
    int a = juce::jlimit (0, line.length(), col), b = a; while (a > 0 && isWord (line[a - 1])) --a; while (b < line.length() && isWord (line[b])) ++b; return line.substring (a, b);
}
static StringArray splitArgs (const String& a)
{
    StringArray out; int deep = 0; String cur; for (auto p = a.getCharPointer(); ! p.isEmpty();) { const auto c = p.getAndAdvance(); if (c == '(' || c == '[' || c == '{') ++deep; if (c == ')' || c == ']' || c == '}') --deep; if (c == ',' && deep == 0) { out.add (cur.trim()); cur = {}; } else cur += String::charToString (c); }
    if (cur.trim().isNotEmpty()) out.add (cur.trim()); return out;
}

std::vector<Symbols::Item> Symbols::complete (const String& before, String& prefix, const StringArray& extra) const
{
    std::vector<Item> out; const auto t = wide (before); int a = (int) t.size(); while (a > 0 && isWord ((juce::juce_wchar) t[(size_t) a - 1])) --a;
    prefix = narrow (t.substr ((size_t) a)); if (prefix.isNotEmpty() && juce::CharacterFunctions::isDigit (prefix[0])) return out; const auto prev = a > 0 ? t[(size_t) a - 1] : U'\0';
    if (scan (t).quoted) return out; std::set<String> seen; const auto low = prefix.toLowerCase();
    auto fits = [&] (const String& s) { return s.length() > prefix.length() ? s.startsWithIgnoreCase (prefix) : false; };
    auto add = [&] (const String& s, const String& note, bool call) { if (fits (s) && seen.insert (s).second) out.push_back ({ s, note, call }); };
    if (prev == '.' && a > 1 && t[(size_t) a - 2] != '.')
    {
        int b = a - 1; while (b > 0 && isWord ((juce::juce_wchar) t[(size_t) b - 1])) --b; const auto who = narrow (t.substr ((size_t) b, (size_t) (a - 1 - b)));
        if (who.isNotEmpty() && juce::CharacterFunctions::isDigit (who[0]) && prefix.isEmpty()) return out; // a number like 0.5
        if (classes.count (who))
        {
            int guard = 0; for (auto c = classes.find (who); c != classes.end() && guard < 60; c = classes.find (c->second.super), ++guard) { if (c->first == "Object" && prefix.isEmpty()) break; for (auto& f : c->second.own) add (f.name, f.args, f.args.isNotEmpty()); }
        }
        else if (prefix.length() >= 2)
            for (auto m = methods.lower_bound (prefix); m != methods.end() && m->first.startsWith (prefix); ++m) if (isWord (m->first[0])) { String args; for (auto& x : m->second) if (args.isEmpty() || x.first == "UGen") args = x.second; const int k = (int) m->second.size(); add (m->first, k == 1 ? m->second[0].first + (args.isEmpty() ? String() : ":  " + args) : args.isEmpty() ? String (k) + " classes" : args, args.isNotEmpty()); }
    }
    else if (prev == '~') { if (prefix.isNotEmpty() || true) for (auto* s : { "track", "bus", "clock", "master", "song" }) add (s, "Twinlane", false); for (auto& e : extra) if (e.startsWith ("~")) add (e.substring (1), "", false); }
    else if (prev == '\\')
    {
        static const std::pair<const char*, const char*> keys[] = { { "instrument", "event" }, { "degree", "event" }, { "midinote", "event" }, { "note", "event" }, { "freq", "event" }, { "octave", "event" }, { "scale", "event" }, { "root", "event" }, { "dur", "event" }, { "legato", "event" }, { "sustain", "event" }, { "stretch", "event" }, { "amp", "event" }, { "db", "event" }, { "pan", "event" }, { "strum", "event" }, { "type", "event" }, { "rest", "type" },
            { "sample", "Twinlane: one of your samples" }, { "slice", "Twinlane sample" }, { "loopBeats", "Twinlane sample" }, { "rate", "Twinlane sample" }, { "pitch", "Twinlane sample" }, { "offset", "Twinlane sample" }, { "cut", "Twinlane sample" }, { "pad", "Twinlane: a drum pad, 1 to 64" }, { "velocity", "Twinlane pad" }, { "track", "Twinlane pad: which track" }, { "cc_kick", "Twinlane sound" }, { "cc_snare", "Twinlane sound" }, { "cc_hat", "Twinlane sound" }, { "cc_bass", "Twinlane sound" }, { "cc_pad", "Twinlane sound" } };
        for (auto& e : extra) if (e.startsWith ("\\")) add (e.substring (1), "your sample", false); if (prefix.isNotEmpty()) for (auto& k : keys) add (k.first, k.second, false);
    }
    else if (prefix.length() >= 2 && juce::CharacterFunctions::isUpperCase (prefix[0]))
        for (auto c = classes.lower_bound (prefix.substring (0, 1)); c != classes.end() && c->first[0] == prefix[0]; ++c) add (c->first, c->second.super, false);
    else if (prefix.length() >= 2)
    {
        std::set<String> words; String w; for (int i = 0; i < a; ++i) { const auto c = (juce::juce_wchar) t[(size_t) i]; if (isWord (c)) w += String::charToString (c); else { if (w.length() > 2 && juce::CharacterFunctions::isLowerCase (w[0])) words.insert (w); w = {}; } } // names already used in this code
        for (auto& x : words) add (x, "", false); for (auto* k : { "arg", "var", "nil", "true", "false", "this", "inf", "thisThread", "thisProcess", "currentEnvironment" }) add (k, "", false);
    }
    std::stable_sort (out.begin(), out.end(), [&] (const Item& x, const Item& y) { const bool p = x.text.startsWith (prefix), q = y.text.startsWith (prefix); return p != q ? p : x.text.length() != y.text.length() && prefix.isNotEmpty() ? x.text.length() < y.text.length() : x.text.compareIgnoreCase (y.text) < 0; });
    if (out.size() > 60) out.resize (60); return out;
}
Symbols::Hint Symbols::hint (const String& before) const
{
    Hint h; const auto t = wide (before); const auto s = scan (t); if (s.quoted) return h; const Open* o = nullptr; for (auto i = s.open.rbegin(); i != s.open.rend(); ++i) { if (i->b == '{') return h; if (i->b == '(') { o = &*i; break; } } if (o == nullptr) return h;
    int e = o->at; while (e > 0 && t[(size_t) e - 1] == ' ') --e; int b = e; while (b > 0 && isWord ((juce::juce_wchar) t[(size_t) b - 1])) --b; auto name = narrow (t.substr ((size_t) b, (size_t) (e - b))); if (name.isEmpty()) return h; const Fn* f = nullptr; String args, from;
    if (classes.count (name)) { f = find (name, "new", true, &from); h.name = name; }
    else if (b > 0 && t[(size_t) b - 1] == '.')
    {
        int q = b - 1; while (q > 0 && isWord ((juce::juce_wchar) t[(size_t) q - 1])) --q; const auto who = narrow (t.substr ((size_t) q, (size_t) (b - 1 - q))); h.name = name;
        if (classes.count (who)) { h.name = who + "." + name; f = find (who, name, true, &from); if (f == nullptr) f = find ("Object", name, false, &from); }
        else if (const auto m = methods.find (name); m != methods.end()) { std::map<String, int> votes; for (auto& x : m->second) if (x.second.isNotEmpty()) ++votes[x.second]; int most = 0; for (auto& v : votes) if (v.second > most) { most = v.second; args = v.first; } for (auto& x : m->second) if (x.first == "UGen" && x.second.isNotEmpty()) args = x.second; for (auto& x : m->second) if (x.second == args) { from = x.first; break; } }
    }
    if (f != nullptr) args = f->args; if (args.isEmpty()) return h; h.args = splitArgs (args); h.from = from; h.at = o->commas;
    const auto cur = narrow (t.substr ((size_t) o->argStart)).trimStart(); int k = 0; while (k < cur.length() && isWord (cur[k])) ++k; if (k > 0 && k < cur.length() && cur[k] == ':') for (int i = 0; i < h.args.size(); ++i) if (h.args[i].upToFirstOccurrenceOf ("=", false, false).trim() == cur.substring (0, k)) h.at = i; // freq: 200
    if (h.at >= h.args.size()) h.at = h.args[h.args.size() - 1].startsWith ("...") ? h.args.size() - 1 : -1; return h;
}

// ---------------------------------------------------------------- help files
namespace
{
struct Reader
{
    String s; int at = 0; std::vector<HelpBlock> out; HelpBlock cur; int indent = 0; HelpBlock::Kind base = HelpBlock::text; bool hide = false; std::u32string t;
    explicit Reader (const String& x) : s (x.replace ("\r\n", "\n")), t (wide (s)) {}
    int n() const { return (int) t.size(); } juce::juce_wchar ch (int i) const { return i >= 0 && i < n() ? (juce::juce_wchar) t[(size_t) i] : 0; }
    void flush()
    {
        String all; for (auto& r : cur.runs) all << r.text; while (! cur.runs.empty() && cur.runs.back().text.trim().isEmpty()) cur.runs.pop_back();
        if (all.trim().isNotEmpty() && ! hide) { cur.runs.front().text = cur.runs.front().text.trimStart(); cur.runs.back().text = cur.runs.back().text.trimEnd(); cur.indent = indent; if (cur.kind == HelpBlock::text) cur.kind = base; out.push_back (cur); } cur = {}; }
    void add (const String& x, HelpRun::Style st = HelpRun::plain, const String& target = {}) { if (x.isEmpty()) return; if (st == HelpRun::plain && ! cur.runs.empty() && cur.runs.back().style == st) cur.runs.back().text << x; else cur.runs.push_back ({ x, st, target }); }
    String until() // up to the closing ::
    {
        std::u32string x; while (at < n()) { if (ch (at) == '\\' && ch (at + 1) == ':' && ch (at + 2) == ':') { x += U"::"; at += 3; continue; } if (ch (at) == ':' && ch (at + 1) == ':') { at += 2; break; } x += t[(size_t) at++]; } return narrow (x);
    }
    String line() { std::u32string x; while (at < n() && ch (at) != '\n') x += t[(size_t) at++]; return narrow (x).trim(); }
    void block (HelpBlock::Kind k, const String& x) { flush(); if (x.isEmpty() || hide) return; HelpBlock b; b.kind = k; b.indent = k == HelpBlock::argument ? 1 : 0; b.runs.push_back ({ x, HelpRun::plain, {} }); out.push_back (b); }
    static String clean (String x) { return x.replace ("::", "").trim(); }
    void parse (int depth)
    {
        bool lineStart = true; if (depth > 40) return;
        while (at < n())
        {
            const auto c = ch (at);
            if (c == '\n') { int k = at + 1; while (ch (k) == ' ' || ch (k) == '\t') ++k; if (ch (k) == '\n') { flush(); while (at < n() && (ch (at) == '\n' || ch (at) == ' ' || ch (at) == '\t')) ++at; } else { add (" "); at = k; } lineStart = true; continue; }
            if (c == '\\' && ch (at + 1) == ':' && ch (at + 2) == ':') { add ("::"); at += 3; lineStart = false; continue; }
            if (c == ':' && ch (at + 1) == ':') { at += 2; if (depth > 0) return; continue; }
            if (c == '#' && ch (at + 1) == '#' && depth > 0) { flush(); at += 2; while (ch (at) == ' ') ++at; add (juce::String::fromUTF8 ("\xe2\x80\xa2 ")); lineStart = false; continue; }
            if (c == '|' && ch (at + 1) == '|' && depth > 0) { add ("   "); at += 2; continue; }
            if (juce::CharacterFunctions::isLetter (c) && ! isWord (ch (at - 1)))
            {
                int e = at; while (juce::CharacterFunctions::isLetter (ch (e))) ++e;
                if (ch (e) == ':' && ch (e + 1) == ':') { const auto tag = narrow (t.substr ((size_t) at, (size_t) (e - at))).toLowerCase(); const int back = at; at = e + 2; if (handle (tag, lineStart, depth)) { lineStart = false; continue; } at = back; }
                add (narrow (t.substr ((size_t) at, (size_t) (e - at)))); at = e; lineStart = false; continue;
            }
            add (String::charToString (c)); ++at; if (c != ' ' && c != '\t') lineStart = false;
        }
    }
    bool handle (const String& tag, bool start, int depth)
    {
        using B = HelpBlock; using R = HelpRun;
        if (tag == "code" || tag == "teletype")
        {
            auto x = until(); if (tag == "code" && x.containsChar ('\n')) { flush(); if (! hide) { auto ls = StringArray::fromLines (x); while (ls.size() > 0 && ls[0].trim().isEmpty()) ls.remove (0); while (ls.size() > 0 && ls[ls.size() - 1].trim().isEmpty()) ls.remove (ls.size() - 1); if (ls.size() > 0) { B b; b.kind = B::code; b.indent = indent; b.runs.push_back ({ ls.joinIntoString ("\n").replace ("\t", "    "), R::code, {} }); out.push_back (b); } } }
            else if (x.isNotEmpty()) add (x.trim(), R::code); return true;
        }
        if (tag == "strong") { add (until(), R::bold); return true; } if (tag == "emphasis" || tag == "soft" || tag == "math") { add (until(), R::italic); return true; } if (tag == "anchor" || tag == "image") { until(); return true; } if (tag == "footnote") { add (" (" + until().trim() + ")", R::italic); return true; }
        if (tag == "link")
        {
            const auto x = until().trim(); auto parts = StringArray::fromTokens (x, "#", ""); const auto target = parts[0].trim(); auto label = parts.size() > 2 && parts[2].isNotEmpty() ? parts[2] : parts.size() > 1 && parts[1].isNotEmpty() && target.isEmpty() ? parts[1] : target.fromLastOccurrenceOf ("/", false, false) + (parts.size() > 1 && parts[1].isNotEmpty() ? " " + parts[1] : String()); add (label, R::link, target.isEmpty() ? "#" + parts[1] : target); return true;
        }
        if (tag == "note" || tag == "warning") { flush(); const auto was = base; base = B::note; if (tag == "warning") add ("Warning: ", R::bold); parse (depth + 1); flush(); base = was; return true; }
        if (tag == "list" || tag == "tree" || tag == "numberedlist" || tag == "definitionlist" || tag == "table") { flush(); const auto was = base; base = B::item; ++indent; parse (depth + 1); flush(); --indent; base = was; return true; }
        if (! start) return false;
        static const StringArray skip { "categories", "keyword", "superclass", "redirect", "copymethod", "definedin", "index" }; if (skip.contains (tag)) { flush(); line(); return true; }
        if (tag == "private") { flush(); line(); return true; }
        if (tag == "class" || tag == "title") { block (B::title, clean (line())); return true; } if (tag == "summary") { const auto x = line(); flush(); Reader r (x); r.base = B::summary; r.parse (0); r.flush(); for (auto& b : r.out) out.push_back (b); return true; }
        if (tag == "related") { const auto x = StringArray::fromTokens (line(), ",", ""); flush(); add ("See also: "); bool first = true; for (auto& y : x) if (y.trim().isNotEmpty()) { if (! first) add (", "); first = false; add (y.trim().fromLastOccurrenceOf ("/", false, false), R::link, y.trim()); } if (first) cur = {}; flush(); return true; }
        auto section = [&] (const String& name) { indent = 0; base = B::text; block (B::section, name); }; const auto big = tag;
        if (big == "description") { line(); section ("Description"); return true; } if (big == "classmethods") { line(); section ("Class methods"); return true; } if (big == "instancemethods") { line(); section ("Instance methods"); return true; } if (big == "examples") { line(); section ("Examples"); return true; }
        if (big == "section") { section (clean (line())); return true; } if (big == "subsection") { indent = 0; block (B::subsection, clean (line())); return true; }
        if (big == "method") { indent = 0; block (B::method, clean (line())); indent = 1; return true; } if (big == "argument") { indent = 1; block (B::argument, clean (line())); indent = 2; return true; }
        if (big == "returns") { flush(); indent = 1; add ("Returns: ", R::bold); return true; } if (big == "discussion") { flush(); line(); indent = 1; return true; }
        return false;
    }
};
}
std::vector<HelpBlock> readHelp (const String& x) { Reader r (x); r.parse (0); r.flush(); return std::move (r.out); }

HelpIndex HelpIndex::build (const juce::Array<File>& folders)
{
    HelpIndex x;
    for (auto& d : folders) if (d.isDirectory()) for (const auto& f : juce::RangedDirectoryIterator (d, true, "*.schelp", File::findFiles))
    {
        const auto path = f.getFile().getFullPathName().replaceCharacter ('\\', '/'); auto kind = f.getFile().getParentDirectory().getFileName(); static const StringArray kinds { "Classes", "Guides", "Overviews", "Reference", "Tutorials", "Other", "Browsing" };
        if (const int h = path.indexOf ("/HelpSource/"); h >= 0) kind = path.substring (h + 12).upToLastOccurrenceOf ("/", false, false); else if (! kinds.contains (kind)) kind = "Classes"; x.pages.insert ({ (kind.isEmpty() ? String() : kind + "/") + f.getFile().getFileNameWithoutExtension(), f.getFile() });
    }
    return x;
}
String HelpIndex::find (const String& name) const
{
    if (name.isEmpty()) return {}; if (pages.count (name)) return name; if (pages.count ("Classes/" + name)) return "Classes/" + name; const auto last = name.fromLastOccurrenceOf ("/", false, false); for (auto& p : pages) if (p.first.fromLastOccurrenceOf ("/", false, false).equalsIgnoreCase (last)) return p.first; return {};
}
StringArray HelpIndex::search (const String& words, int most) const
{
    const auto q = words.trim(); std::vector<std::pair<int, String>> hits;
    for (auto& p : pages) { const auto n = p.first.fromLastOccurrenceOf ("/", false, false); int score = q.isEmpty() ? (p.first.startsWith ("Classes/") ? 5 : 1) : n.equalsIgnoreCase (q) ? 0 : n.startsWithIgnoreCase (q) ? 1 : n.containsIgnoreCase (q) ? 2 : p.first.containsIgnoreCase (q) ? 3 : -1; if (score >= 0) hits.push_back ({ score * 1000 + n.length(), p.first }); }
    if (q.isEmpty()) { static const StringArray order { "Overviews", "Guides", "Tutorials", "Reference", "Other", "Classes" }; for (auto& h : hits) h.first = 1 + (order.indexOf (h.second.upToFirstOccurrenceOf ("/", false, false)) + 7) % 7; std::sort (hits.begin(), hits.end(), [] (auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second.compareNatural (b.second) < 0; }); }
    else std::sort (hits.begin(), hits.end());
    StringArray out; for (auto& h : hits) { if (out.size() >= most) break; out.add (h.second); } return out;
}
} // namespace tl
