#include "SynthText.h"

namespace tl
{
using juce::String;
static const char* const typeSlug[kModTypes] = { "keys", "out", "osc", "noise", "audio", "string", "mix", "filter", "shape", "ring", "env", "lfo", "vca", "pll" };

String portSlug (const String& s) { return s.toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789"); }
static String plain (const String& s) { return s.toLowerCase().removeCharacters (" \t+"); }
static int sameType (const SynthPatch& p, int type) { int n = 0; for (auto& m : p.modules) n += m.type == type; return n; }

String moduleName (const SynthPatch& p, int id)
{
    const auto* m = p.find (id); if (m == nullptr) return "?";
    return String (typeSlug[m->type]) + (sameType (p, m->type) == 1 && m->num <= 1 ? String() : String (std::max (1, m->num)));
}
static const SynthModule* byName (const SynthPatch& p, const String& name)
{
    const auto n = name.trim().toLowerCase(); for (auto& m : p.modules) if (moduleName (p, m.id) == n || String (typeSlug[m.type]) + String (std::max (1, m.num)) == n) return &m;
    for (auto& m : p.modules) if (n == typeSlug[m.type] && m.num <= 1) return &m; // plain "osc" is osc1
    return nullptr;
}
static String amountText (float a) { auto s = String (a * 100, std::abs (a) < 0.0995f ? 2 : 1); if (s.containsChar ('.')) s = s.trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); return s + "%"; }
static String oneSource (const SynthPatch& p, const SynthCable& c)
{
    const auto* m = p.find (c.from); if (m == nullptr) return "?"; const auto& outs = modSpec (m->type).outs;
    return moduleName (p, c.from) + (c.out > 0 ? "." + portSlug (outs[(size_t) c.out]) : String()) + (std::abs (c.amount - 1) < 5.0e-5f ? String() : " " + amountText (c.amount));
}
String sourcesText (const SynthPatch& p, int to, int in)
{
    juce::StringArray a; for (auto& c : p.cables) if (c.to == to && c.in == in) a.add (oneSource (p, c)); return a.joinIntoString (" + ");
}

bool setSources (SynthPatch& p, int to, int in, const String& text, String& error)
{
    std::vector<SynthCable> made; auto parts = juce::StringArray::fromTokens (text, "+", ""); parts.trim(); parts.removeEmptyStrings();
    if (parts.size() > 4) { error = "an input takes up to 4 sources"; return false; }
    for (auto& part : parts)
    {
        const auto kept = std::find_if (p.cables.begin(), p.cables.end(), [&] (auto& c) { return c.to == to && c.in == in && oneSource (p, c) == part; }); if (kept != p.cables.end()) { made.push_back (*kept); continue; } // unchanged: keep the exact amount
        const auto name = part.upToFirstOccurrenceOf (" ", false, false), rest = part.fromFirstOccurrenceOf (" ", false, false).trim(), mod = name.upToFirstOccurrenceOf (".", false, false), port = portSlug (name.fromFirstOccurrenceOf (".", false, false));
        const auto* m = byName (p, mod); if (m == nullptr) { error = "there is no " + mod.quoted(); return false; }
        const auto& outs = modSpec (m->type).outs; if (outs.empty()) { error = mod + " has no output"; return false; }
        SynthCable c; c.from = m->id; c.to = to; c.in = in;
        if (port.isNotEmpty())
        {
            c.out = -1; juce::StringArray names; for (size_t k = 0; k < outs.size(); ++k) { names.add ("." + portSlug (outs[k])); if (portSlug (outs[k]) == port) c.out = (int) k; }
            if (c.out < 0) { error = mod + " has " + names.joinIntoString (", ") + ", not ." + port; return false; }
        }
        if (rest.isNotEmpty())
        {
            const auto num = rest.removeCharacters ("% "); if (num.isEmpty() || ! num.containsOnly ("-.0123456789") || ! num.containsAnyOf ("0123456789")) { error = rest.quoted() + " is not an amount such as 25%"; return false; }
            c.amount = juce::jlimit (-1.0f, 1.0f, num.getFloatValue() / 100);
        }
        made.push_back (c);
    }
    std::erase_if (p.cables, [&] (auto& c) { return c.to == to && c.in == in; }); p.cables.insert (p.cables.end(), made.begin(), made.end());
    return true;
}

// A shown value as a number that rises with the knob, whatever its unit.
static double number (const String& shown)
{
    const auto s = shown.trim().toLowerCase(); if (s == "off" || s == "-inf") return -1.0e9; if (s == "c") return 0;
    const double x = s.retainCharacters ("-.0123456789").getDoubleValue(); if (s.startsWithChar ('l')) return -x;
    if (s.endsWith ("ms")) return x * 0.001; if (s.endsWithChar ('k') || s.endsWith ("khz")) return x * 1000; return x;
}
bool knobFromText (const KnobSpec& k, const String& text, float now, float& value)
{
    value = now; const auto want = plain (text); if (want == plain (k.text (now))) return true;
    if (k.steps > 0) { for (int i = 0; i < k.steps; ++i) { const float v = ((float) i + 0.5f) / (float) k.steps; if (plain (k.text (v)) == want) { value = v; return true; } } return false; }
    for (float v : { 0.0f, 0.5f, 1.0f }) if (plain (k.text (v)) == want) { value = v; return true; }
    if (! want.containsAnyOf ("0123456789")) return false;
    double x = number (text); if (k.text (1).endsWith (" s") && want.containsOnly (".0123456789")) x *= 0.001; // a bare number on a time knob is milliseconds
    auto edge = [&] (bool above) { double lo = 0, hi = 1; for (int i = 0; i < 40; ++i) { const double m = (lo + hi) / 2; const double y = number (k.text ((float) m)); if (above ? y > x : y >= x) hi = m; else lo = m; } return (lo + hi) / 2; };
    value = juce::jlimit (0.0f, 1.0f, (float) ((edge (false) + edge (true)) / 2)); return true;
}

String rangeText (const KnobSpec& k)
{
    if (k.steps <= 0 || k.text (0).containsAnyOf ("0123456789")) return k.text (0).toLowerCase() + " to " + k.text (1).toLowerCase();
    juce::StringArray all; for (int i = 0; i < k.steps; ++i) all.add (k.text (((float) i + 0.5f) / (float) k.steps).toLowerCase()); return all.joinIntoString (", ");
}
static bool passes (const KnobSpec& k, const String& text) // a number past either end
{
    if (k.steps > 0) return false; const auto want = plain (text); if (! want.containsAnyOf ("0123456789")) return false; double x = number (text); if (k.text (1).endsWith (" s") && want.containsOnly (".0123456789")) x *= 0.001;
    const double lo = number (k.text (0)), hi = number (k.text (1)), slack = 1e-6 + 0.0005 * std::abs (hi); return x > hi + slack || (lo > -1.0e8 && x < lo - slack);
}
String settingInfo (const String& text, int caret)
{
    int from = caret; while (from > 0 && text[from - 1] != '\n') --from; int to = caret; while (to < text.length() && text[to] != '\n' && text[to] != '\r') ++to; const auto line = text.substring (from, to); const int at = caret - from, hash = line.indexOfChar ('#'); if (hash >= 0 && at > hash) return {};
    const auto body = line.upToFirstOccurrenceOf ("#", false, false); const int eq = body.indexOfChar ('='), co = body.indexOfChar (':'); const auto left = body.substring (0, eq >= 0 && (co < 0 || eq < co) ? eq : co >= 0 ? co : body.length()).trim().toLowerCase(); if (left.isEmpty()) return {};
    const auto base = left.upToFirstOccurrenceOf (".", false, false).trimCharactersAtEnd ("0123456789"); int type = -1; for (int t = 0; t < kModTypes; ++t) if (base == typeSlug[t]) type = t; if (type < 0) return {}; const auto& sp = modSpec (type);
    if (eq >= 0 && (co < 0 || eq < co)) return left + " takes up to 4 sources joined with +, each at -100% to 100%";
    if (co >= 0 && at > co)
    {
        int a = at; while (a > co + 1 && body[a - 1] != ',') --a; const auto word = portSlug (body.substring (a).upToFirstOccurrenceOf (",", false, false).trim().upToFirstOccurrenceOf (" ", false, false));
        if (word.isNotEmpty()) for (auto& k : sp.knobs) if (portSlug (k.name) == word) return String (k.name) + ": " + rangeText (k) + ".  Starts at " + k.text (k.def).toLowerCase();
    }
    juce::StringArray all; for (auto& k : sp.knobs) all.add (String (k.name).toLowerCase() + " (" + rangeText (k) + ")"); return left + ", " + sp.hint + (all.isEmpty() ? String() : ": " + all.joinIntoString (", "));
}

String patchText (const SynthPatch& p)
{
    String t;
    for (auto& m : p.modules)
    {
        const auto& sp = modSpec (m.type); juce::StringArray knobs; for (size_t k = 0; k < sp.knobs.size(); ++k) knobs.add (String (sp.knobs[k].name).toLowerCase() + " " + sp.knobs[k].text (m.v[k]).toLowerCase());
        const auto name = moduleName (p, m.id); t << name << ": " << knobs.joinIntoString (", ") << "\n";
        for (size_t i = 0; i < sp.ins.size(); ++i) if (const auto s = sourcesText (p, m.id, (int) i); s.isNotEmpty()) t << "  " << name << "." << portSlug (sp.ins[i]) << " = " << s << "\n";
    }
    return t;
}

bool patchFromText (const SynthPatch& before, const String& text, SynthPatch& result, String& error, String* beyond)
{
    if (beyond) *beyond = {}; struct Line { int no; String left, right; bool input; }; std::vector<Line> lines; const auto raw = juce::StringArray::fromLines (text);
    auto fail = [&] (int no, const String& why) { error = "Line " + String (no) + ": " + why; return false; };
    for (int i = 0; i < raw.size(); ++i)
    {
        const auto s = raw[i].upToFirstOccurrenceOf ("#", false, false).trim(); if (s.isEmpty()) continue;
        const int eq = s.indexOfChar ('='), co = s.indexOfChar (':'); if (eq < 0 && co < 0) { lines.push_back ({ i + 1, s, {}, false }); continue; }
        const bool in = eq >= 0 && (co < 0 || eq < co); const int at = in ? eq : co; lines.push_back ({ i + 1, s.substring (0, at).trim().toLowerCase(), s.substring (at + 1).trim(), in });
    }
    result = {}; std::array<bool, kMaxModules> taken {}; for (auto& m : before.modules) taken[(size_t) m.id] = true;
    for (auto& l : lines) if (! l.input)
    {
        const auto word = l.left.toLowerCase(), base = word.trimCharactersAtEnd ("0123456789"); int type = -1; for (int t = 0; t < kModTypes; ++t) if (base == typeSlug[t]) type = t;
        if (type < 0) return fail (l.no, l.left.quoted() + " is not a module. They are: " + juce::StringArray (typeSlug, kModTypes).joinIntoString (", "));
        const int num = std::max (1, word.substring (base.length()).getIntValue());
        for (auto& m : result.modules) if (m.type == type && (m.num == num || type == mOut)) return fail (l.no, type == mOut ? String ("there can only be one out") : word + " is here twice");
        if ((int) result.modules.size() >= kMaxModules) return fail (l.no, "a patch holds up to " + String (kMaxModules) + " modules");
        SynthModule m; if (const auto* old = byName (before, base + String (num)); old != nullptr && old->type == type) m = *old;
        else { int id = -1; for (int k = 0; k < kMaxModules && id < 0; ++k) if (! taken[(size_t) k]) id = k; for (int k = 0; k < kMaxModules && id < 0; ++k) if (result.find (k) == nullptr) id = k; taken[(size_t) id] = true; m = makeModule (type, id); }
        m.num = num; const auto& sp = modSpec (type); auto knobs = juce::StringArray::fromTokens (l.right, ",", ""); knobs.trim(); knobs.removeEmptyStrings();
        for (auto& k : knobs)
        {
            const auto name = portSlug (k.upToFirstOccurrenceOf (" ", false, false)), val = k.fromFirstOccurrenceOf (" ", false, false).trim(); bool found = false; juce::StringArray all;
            for (size_t i = 0; i < sp.knobs.size(); ++i) { all.add (String (sp.knobs[i].name).toLowerCase()); if (portSlug (sp.knobs[i].name) != name) continue; found = true; if (! knobFromText (sp.knobs[i], val, m.v[i], m.v[i])) return fail (l.no, (val.isEmpty() ? name + " needs a value" : val.quoted() + " does not suit " + name) + ". It can be " + rangeText (sp.knobs[i])); if (beyond && beyond->isEmpty() && passes (sp.knobs[i], val)) *beyond = "Line " + String (l.no) + ": " + name + " goes from " + rangeText (sp.knobs[i]) + ", so " + val + " plays as " + sp.knobs[i].text (m.v[i]).toLowerCase(); }
            if (! found) return fail (l.no, word + " has no " + name.quoted() + ". It has: " + all.joinIntoString (", "));
        }
        result.modules.push_back (m);
    }
    bool out = false; for (auto& m : result.modules) out |= m.type == mOut; if (! out) { error = "A patch needs an out"; return false; }
    for (auto& c : before.cables) if (result.find (c.from) && result.find (c.to)) result.cables.push_back (c); // so unchanged amounts stay exact
    std::vector<std::pair<int, int>> seen;
    for (auto& l : lines) if (l.input)
    {
        const auto mod = l.left.upToFirstOccurrenceOf (".", false, false), port = portSlug (l.left.fromFirstOccurrenceOf (".", false, false)); const auto* m = byName (result, mod); if (m == nullptr) return fail (l.no, "there is no " + mod.quoted());
        const auto& ins = modSpec (m->type).ins; int in = -1; juce::StringArray all; for (size_t i = 0; i < ins.size(); ++i) { all.add (portSlug (ins[i])); if (portSlug (ins[i]) == port) in = (int) i; }
        if (in < 0) return fail (l.no, ins.empty() ? mod + " has no inputs" : mod + " has no input " + port.quoted() + ". It has: " + all.joinIntoString (", "));
        String why; const int id = m->id; if (! setSources (result, id, in, l.right, why)) return fail (l.no, why); seen.push_back ({ id, in });
    }
    std::erase_if (result.cables, [&] (auto& c) { return std::find (seen.begin(), seen.end(), std::pair (c.to, c.in)) == seen.end(); });
    return true;
}
} // namespace tl
