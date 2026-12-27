#pragma once
#include "Model.h"

namespace tl
{
using juce::String;
SamplePtr demoBreak(); // two bars of drums at 160, made from nothing (Demos.cpp)
struct Writer // fills tracks from short lines of text
{
    Pattern& p;
    static int note (const String& s) // "e2", "f#3", "bb2"; middle C is c4
    {
        const int k = String ("c d ef g a b").indexOfChar (s[0]); int at = 1, n = std::array<int, 12> { 0, 0, 2, 0, 4, 5, 0, 7, 0, 9, 0, 11 }[(size_t) k]; if (s[1] == '#') { ++n; ++at; } else if (s[1] == 'b' && s.length() > 2) { --n; ++at; } return n + 12 * (s.substring (at).getIntValue() + 1);
    }
    // One word a step: a note, notes together as e2|b2|e3, . for nothing, = to let go. ' after it is loud, , soft.
    void notes (int t, int inst, int line, int step, const String& text, int vol = 100, int base = 0) // base: the first column it uses
    {
        int held = 0;
        for (auto& w : juce::StringArray::fromTokens (text, " ", ""))
        {
            if (w.isEmpty()) continue; auto x = w.retainCharacters ("abcdefg#0123456789|="); const int v = w.containsChar ('\'') ? 124 : w.containsChar (',') ? std::max (1, vol * 6 / 10) : vol;
            if (x.isNotEmpty()) { const auto all = x == "=" ? juce::StringArray() : juce::StringArray::fromTokens (x, "|", ""); for (int c = 0; c < std::max ({ held, all.size(), x == "=" ? 1 : 0 }); ++c) p.tracks[(size_t) t].cell (line, base + c) = c < all.size() ? Cell { note (all[c]), inst, v, 0 } : Cell { kOff, -1, -1, 0 }; held = all.size(); } // strings that are not in the next chord are let go
            line += step;
        }
    }
    void triplet (int t, int inst, int line, const String& a, const String& b, const String& c, int span = 4) // three in the time of 'span' steps
    {
        const String* n[] = { &a, &b, &c }; for (int k = 0; k < 3; ++k) { const int at = (line * 256 * 3 + k * span * 256 + 1) / 3; p.tracks[(size_t) t].cell (at / 256, 0) = { note (*n[k]), inst, 104, at % 256 }; }
    }
    void drums (int t, int inst, int line, int pad, const String& text) // X loud, x normal, o soft, . nothing
    {
        for (int i = 0; i < text.length(); ++i) if (const auto c = text[i]; c != '.') { int k = 0; while (p.tracks[(size_t) t].cell (line + i, k).note != kEmpty && k < kCols - 1) ++k; p.tracks[(size_t) t].cell (line + i, k) = { 36 + pad, inst, c == 'X' ? 122 : c == 'x' ? 96 : 46, 0 }; }
    }
    void chop (int t, int inst, int line, const String& text, int vol = 112) // slices of a break, 0 to f
    {
        for (int i = 0; i < text.length(); ++i) if (const int s = String ("0123456789abcdef").indexOfChar (text[i]); s >= 0) p.tracks[(size_t) t].cell (line + i, 0) = { kSliceBase + s, inst, vol, 0 };
    }
};
}
