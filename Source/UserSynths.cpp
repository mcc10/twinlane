#include "UserSynths.h"
#include "Code.h"
namespace tl
{
using juce::String; using juce::File;

std::vector<DefText> findDefs (const String& text)
{
    std::vector<DefText> out; const auto s = text.replace ("\r\n", "\n"); std::vector<juce::juce_wchar> t; t.reserve ((size_t) s.length()); for (auto p = s.getCharPointer(); ! p.isEmpty();) t.push_back (p.getAndAdvance()); const int n = (int) t.size(); auto at = [&] (int i) -> juce::juce_wchar { return i < n && i >= 0 ? t[(size_t) i] : 0; };
    auto skip = [&] (int i) -> int // past a string, a comment or a character, or i itself
    {
        const auto c = at (i); if (c == '/' && at (i + 1) == '/') { while (i < n && at (i) != '\n') ++i; return i; } if (c == '/' && at (i + 1) == '*') { int deep = 1; i += 2; while (i < n && deep > 0) { if (at (i) == '*' && at (i + 1) == '/') { --deep; i += 2; } else if (at (i) == '/' && at (i + 1) == '*') { ++deep; i += 2; } else ++i; } return i; }
        if (c == '"' || c == '\'') { ++i; while (i < n && at (i) != c) i += at (i) == '\\' ? 2 : 1; return i + 1; } if (c == '$') return i + (at (i + 1) == '\\' ? 3 : 2); return i;
    };
    auto word = [&] (int i) { return at (i) == '_' || (at (i) < 128 && juce::CharacterFunctions::isLetterOrDigit (at (i))); };
    for (int i = 0; i < n;)
    {
        if (const int k = skip (i); k != i) { i = k; continue; } const char* key = "SynthDef"; int k = 0; while (key[k] != 0 && at (i + k) == (juce::juce_wchar) key[k]) ++k; if (key[k] != 0 || word (i - 1) || word (i + k)) { ++i; continue; } int j = i + k; if (at (j) == '.' && at (j + 1) == 'n' && at (j + 2) == 'e' && at (j + 3) == 'w') j += 4; while (at (j) == ' ' || at (j) == '\n' || at (j) == '\t') ++j; if (at (j) != '(') { i = j; continue; }
        int q = j + 1, deep = 1; while (q < n && deep > 0) { if (const int z = skip (q); z != q) { q = z; continue; } if (at (q) == '(' || at (q) == '[' || at (q) == '{') ++deep; if (at (q) == ')' || at (q) == ']' || at (q) == '}') --deep; ++q; } if (deep != 0) break;
        DefText d; for (int z = i; z < q; ++z) d.code += String::charToString (at (z)); int z = j + 1; while (at (z) == ' ' || at (z) == '\n' || at (z) == '\t') ++z; if (at (z) == '\\') { ++z; while (word (z)) d.name += String::charToString (at (z++)); } else if (at (z) == '"' || at (z) == '\'') { const auto e = at (z++); while (z < q && at (z) != e) d.name += String::charToString (at (z++)); } if (d.name.isNotEmpty()) out.push_back (d); i = q;
    }
    return out;
}

// ---------------------------------------------------------------- what a compiled SynthDef can do
static void range (LibParam& p, float d)
{
    const auto l = p.name.toLowerCase(); auto ends = [&] (std::initializer_list<const char*> ws) { for (auto* w : ws) if (l.endsWith (w)) return true; return false; }; auto has = [&] (std::initializer_list<const char*> ws) { for (auto* w : ws) if (l.contains (w)) return true; return false; };
    auto set = [&] (float lo, float hi, LibParam::Curve c, const char* u) { p.lo = std::min (lo, c == LibParam::exp ? std::max (1.0e-4f, d) : d); p.hi = std::max (hi, d); p.curve = c; p.unit = u; p.reset = c == LibParam::exp ? std::max (p.lo, d) : d; };
    if (ends ({ "curve", "crv" })) return set (-20, 20, LibParam::lin, ""); if (l == "sustain" || l == "dur") return set (0.02f, 12, LibParam::exp, "s"); if (ends ({ "sus", "level", "lev", "mix", "blend", "width", "depth", "pos", "damp", "drive", "stereo", "vol" }) && d >= 0 && d <= 1) return set (0, 1, LibParam::lin, "");
    if (ends ({ "att", "attack", "atk", "dec", "decay", "rel", "release", "time", "glide", "lag", "hold", "delay" }) && d >= 0 && d <= 30) return set (0.001f, std::max (8.0f, d * 4), LibParam::exp, "s"); if (ends ({ "rq" })) return set (0.05f, 1.5f, LibParam::exp, "");
    if ((has ({ "cutoff", "freq", "filter", "lpf", "hpf" }) || ends ({ "cut", "hz", "ff" })) && d >= 40) return set (20, 20000, LibParam::exp, "Hz"); if (has ({ "rate", "speed", "lfo" }) && d > 0) return set (0.02f, std::max (30.0f, d * 2), LibParam::exp, "Hz"); if (has ({ "detune" })) return set (std::min (0.0f, -std::abs (d) * 4), std::max (1.0f, std::abs (d) * 4), LibParam::lin, "");
    if (has ({ "buf" })) return set (0, std::max (32.0f, d), LibParam::steps, ""); if (d == 0) return set (0, 1, LibParam::lin, ""); if (d < 0) return set (4 * d, -4 * d, LibParam::lin, ""); if (d >= 50) return set (d / 10, d * 10, LibParam::exp, ""); if (d <= 1 && ! has ({ "ratio", "index", "gain", "harm" })) return set (0, 1, LibParam::lin, ""); return set (0, 4 * d, LibParam::lin, "");
}
static String nice (const String& s) { String o; bool low = false; for (auto p = s.getCharPointer(); ! p.isEmpty();) { auto c = p.getAndAdvance(); if (c == '_' || c == '-') c = ' '; if (low && c >= 'A' && c <= 'Z') o << " "; low = c >= 'a' && c <= 'z'; o << String::charToString (c); } return o.substring (0, 1).toUpperCase() + o.substring (1); }
LibParam guessParam (const String& name, float start) { LibParam q; q.name = name; q.label = nice (name); range (q, start); return q; }
bool describeDef (const juce::MemoryBlock& b, LibSynth& o)
{
    const auto* d = (const juce::uint8*) b.getData(); const size_t n = b.getSize(); size_t p = 0; bool bad = false; auto need = [&] (size_t k) { if (p + k > n) { bad = true; return false; } return true; };
    auto i32 = [&] { if (! need (4)) return 0; const auto v = (int) juce::ByteOrder::bigEndianInt (d + p); p += 4; return v; }; auto i16 = [&] { if (! need (2)) return 0; const auto v = (int) (juce::int16) juce::ByteOrder::bigEndianShort (d + p); p += 2; return v; }; auto str = [&] { if (! need (1)) return String(); const size_t k = d[p++]; if (! need (k)) return String(); const auto s = String::fromUTF8 ((const char*) d + p, (int) k); p += k; return s; };
    if (n < 12 || std::memcmp (d, "SCgf", 4) != 0) return false; p = 4; const int ver = i32(); auto num = [&] { return ver >= 2 ? i32() : i16(); }; if (i16() < 1) return false; str(); const int consts = num(); if (consts < 0 || ! need ((size_t) consts * 4)) return false; p += (size_t) consts * 4; const int vals = num(); if (vals < 0 || vals > 100000 || ! need ((size_t) vals * 4)) return false;
    std::vector<float> v; for (int i = 0; i < vals; ++i) { const auto w = (juce::uint32) i32(); float f; std::memcpy (&f, &w, 4); v.push_back (f); } const int names = num(); if (names < 0 || names > 10000) return false; std::vector<std::pair<int, String>> cs; for (int i = 0; i < names && ! bad; ++i) { auto s = str(); cs.push_back ({ num(), s }); } if (bad) return false; std::sort (cs.begin(), cs.end(), [] (auto& a, auto& c) { return a.first < c.first; });
    o.freq = o.note = o.amp = o.pan = o.out = o.gate = -1; o.params.clear(); float level = 0.5f;
    for (size_t i = 0; i < cs.size(); ++i)
    {
        const auto [at, name] = cs[i]; const int size = (i + 1 < cs.size() ? cs[i + 1].first : vals) - at; if (at < 0 || at >= vals) return false; const auto l = name.toLowerCase();
        if (l == "freq") o.freq = at; else if (l == "note" || l == "midinote") o.note = at; else if (l == "amp") { o.amp = at; level = std::abs (v[(size_t) at]); } else if (l == "pan") o.pan = at; else if (l == "out" || l == "outbus" || l == "bus") o.out = at; else if (l == "gate") o.gate = at;
        else if (size == 1 && o.params.size() < 44) { LibParam q; q.name = name; q.label = nice (name); q.index = at; range (q, v[(size_t) at]); o.params.push_back (q); }
    }
    o.gain = juce::jlimit (0.01f, 24.0f, (level > 0 ? level : 0.5f) / 0.63f); o.def = b; return true; // an ordinary hit plays it at the level you wrote
}
int addUserSynth (const String& name, const juce::MemoryBlock& def, const String& source)
{
    auto& all = synthStore(); for (size_t i = 0; i < all.size(); ++i) if (all[i].user && all[i].name == name && all[i].original == def) { for (auto& x : all) if (x.user && x.name == name) x.hidden = &x != &all[i]; if (source.isNotEmpty()) all[i].source = source; return (int) i; } if (all.size() >= all.capacity()) return -1;
    LibSynth s; if (! describeDef (def, s)) return -1; s.name = name; s.label = nice (name); s.bank = "mine"; s.source = source; s.user = true; s.original = def;
    // Two versions, or a song's and yours, must not meet under one name on the server, so each gets its own.
    s.server = "u" + String::toHexString ([&] { juce::uint64 h = 1469598103934665603ull; for (size_t i = 0; i < def.getSize(); ++i) h = (h ^ (juce::uint8) def[i]) * 1099511628211ull; return (juce::int64) h; }()) + "_" + String ((int) all.size()); { const auto* d = (const char*) def.getData(); const size_t old = 10; const size_t len = (juce::uint8) d[old]; juce::MemoryBlock m (d, old); const char k = (char) s.server.length(); m.append (&k, 1); m.append (s.server.toRawUTF8(), (size_t) s.server.length()); m.append (d + old + 1 + len, def.getSize() - old - 1 - len); s.def = m; }
    for (auto& x : all) if (x.user && x.name == name) x.hidden = true; all.push_back (std::move (s)); return (int) all.size() - 1;
}

// ---------------------------------------------------------------- the folder
File UserSynths::folder() { const auto s = userSynthFolder(); return s.isNotEmpty() ? File (s) : File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Twinlane").getChildFile ("My synths"); }
File UserSynths::cache (const String& code) { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("my-synths").getChildFile (String::toHexString (code.hashCode64()) + "-" + String (code.length()) + ".scsyndef"); }
String UserSynths::inside (const String& path) { const auto r = File (path).getRelativePathFrom (folder()).replaceCharacter ('\\', '/'); return r.startsWith ("..") ? File (path).getFileName() : r; }
juce::StringArray UserSynths::folders()
{
    juce::StringArray r; const auto d = folder(); if (d.isDirectory()) for (const auto& f : juce::RangedDirectoryIterator (d, true, "*", File::findDirectories)) if (r.size() < 200 && ! f.getFile().getFileName().startsWithChar ('.')) r.add (inside (f.getFile().getFullPathName())); r.sortNatural(); return r;
}
String UserSynths::move (const String& file, const String& to)
{
    const auto from = folder().getChildFile (file), dir = to.isEmpty() ? folder() : folder().getChildFile (to), dest = dir.getChildFile (from.getFileName()); if (dest == from) return {}; if (! from.existsAsFile()) return file + " is not there any more."; if (dest.exists()) return "That folder already has a file called " + from.getFileName() + ".";
    if (! dir.createDirectory().wasOk() || ! from.moveFileTo (dest)) return "The file could not be moved. It may be open in another program."; look(); return {};
}
bool UserSynths::poll (CodeBridge& code, bool started)
{
    const auto now = juce::Time::getMillisecondCounter(); const bool ready = code.state == CodeBridge::ready;
    if (started) { waiting.clear(); for (size_t i = 0; i < jobs.size(); ++i) waiting.push_back ((int) i); } // the language should know all of them by name, for code and pads
    if (now >= next)
    {
        next = now + 1500; const auto dir = folder(); std::map<String, juce::int64> seen; if (dir.isDirectory()) for (const auto& f : juce::RangedDirectoryIterator (dir, true, "*.scd", File::findFiles)) { if (seen.size() > 500 || f.getFileSize() > 2000000) continue; seen[f.getFile().getFullPathName()] = f.getModificationTime().toMilliseconds(); }
        for (auto& [path, t] : times) if (! seen.count (path)) // gone or moved: off the list, unless it turns up again below. Songs that use it keep it
        {
            const auto was = inside (path); for (auto& x : synthStore()) if (x.user && x.source == was) x.hidden = changed = true; std::erase_if (errors, [&, p = path] (auto& e) { return e.first.startsWith (inside (p) + ": "); });
            for (auto& j : jobs) if (j.file == path) j.code = {};
        }
        for (auto& [path, t] : seen) if (const auto i = times.find (path); i == times.end() || i->second != t)
        {
            std::erase_if (errors, [&, p = path] (auto& e) { return e.first.startsWith (inside (p) + ": "); });
            for (auto& d : findDefs (File (path).loadFileAsString()))
            {
                const auto c = cache (d.code); const Job j { d.name, d.code, path, c }; int at = -1; for (size_t k = 0; k < jobs.size(); ++k) if (jobs[k].name == d.name && jobs[k].file == path) at = (int) k; const bool same = at >= 0 && jobs[(size_t) at].code == d.code; if (same) continue; if (at < 0) { at = (int) jobs.size(); jobs.push_back (j); } else jobs[(size_t) at] = j;
                if (c.existsAsFile()) { juce::MemoryBlock m; c.loadFileAsData (m); if (addUserSynth (d.name, m, inside (path)) >= 0) { fresh.addIfNotAlreadyThere (d.name); changed = true; } } if (std::find (waiting.begin(), waiting.end(), at) == waiting.end() && (ready || ! c.existsAsFile())) waiting.push_back (at);
            }
        }
        times = seen;
    }
    if (ready && ! waiting.empty()) { const int k = waiting.front(); waiting.erase (waiting.begin()); const auto& j = jobs[(size_t) k]; if (j.code.isEmpty()) return std::exchange (changed, false); j.out.getParentDirectory().createDirectory(); code.compileDef (k, j.code, j.out); }
    return std::exchange (changed, false);
}
void UserSynths::heard (int id, bool ok, const String& text)
{
    if (id < 0 || id >= (int) jobs.size()) return; const auto& j = jobs[(size_t) id]; if (j.code.isEmpty()) return; const auto who = inside (j.file) + ": " + j.name; if (! ok) { errors[who] = text; changed = true; return; } errors.erase (who); juce::MemoryBlock m; j.out.loadFileAsData (m); if (addUserSynth (j.name, m, inside (j.file)) >= 0) { fresh.addIfNotAlreadyThere (j.name); changed = true; } else errors[who] = "It could not be read";
}
} // namespace tl
