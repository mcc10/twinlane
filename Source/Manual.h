#pragma once
#include "Help.h"

// The reference pages of Csound, Pd and ChucK that come inside Twinlane: found by name or by what you look for, shown in the help window, and used
// by the code editors for suggestions and hints.
namespace tl
{
struct Manual
{
    struct Page { juce::String name, about, category, file, parent; /* what it is a kind of, in ChucK */ juce::StringArray syntax; };
    std::map<juce::String, Page> pages;

    static const Manual& csound(); static const Manual& pd(); static const Manual& chuck();
    std::map<juce::String, juce::String> old; bool has (const juce::String& n) const { return pages.count (n) > 0 || old.count (n) > 0; } // names from before, and what they are called now
    std::vector<HelpBlock> read (const juce::String& name) const;                 // empty: no such page. A link's target "example:x.csd" cannot be; examples stand in the page
    juce::StringArray search (const juce::String& words, int most = 300) const;
    std::vector<Symbols::Item> complete (const juce::String& before, juce::String& prefix, const juce::String& whole) const; // Csound
    Symbols::Hint hint (const juce::String& before) const;                         // Csound: name(a, b  and  name a, b
    // ChucK's: the same, knowing what kind of thing each variable is. kindOf: "SinOsc s" somewhere in the code makes s a SinOsc. meant: the page for a word in the code
    std::vector<Symbols::Item> completeCk (const juce::String& before, juce::String& prefix, const juce::String& whole) const; Symbols::Hint hintCk (const juce::String& before, const juce::String& whole) const;
    juce::String kindOf (const juce::String& word, const juce::String& whole) const; juce::String meant (const juce::String& word, const juce::String& whole) const;
private:
    juce::StringArray stay; const char* data = nullptr; int size = 0; juce::String text (const juce::String& entry) const; Manual (const char* zip, int bytes, const juce::String& folder);
};
juce::File manualSounds(); // where the sound files of the examples are; unpacked the first time
bool insideCsText (const juce::String& before);
} // namespace tl
