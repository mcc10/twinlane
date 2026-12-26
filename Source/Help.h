#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include <set>

// Everything the code editors know about SuperCollider: its classes and methods, as the running language lists them,
// and the help files that came with it.
namespace tl
{
struct Symbols
{
    struct Fn { juce::String name, args; };                                      // args as written: "freq = 440, phase = 0"
    struct Class { juce::String name, super; std::vector<Fn> own, inst; };       // own: called on the class itself
    struct Item { juce::String text, note; bool call = false; };                 // call: takes arguments
    struct Hint { juce::String name, from; juce::StringArray args; int at = -1; };
    std::map<juce::String, Class> classes; std::map<juce::String, std::vector<std::pair<juce::String, juce::String>>> methods; // method -> class, args

    static std::shared_ptr<const Symbols> read (const juce::String& text);
    static std::shared_ptr<const Symbols>& shared();                             // message thread only; remembered between sessions
    static juce::File cache();
    const Fn* find (const juce::String& cls, const juce::String& method, bool own, juce::String* where = nullptr) const;
    std::vector<Item> complete (const juce::String& before, juce::String& prefix, const juce::StringArray& extra = {}) const;
    Hint hint (const juce::String& before) const;
};
bool insideText (const juce::String& before);                                    // the caret is in a string or a comment
juce::String wordAt (const juce::String& line, int column);

struct HelpRun { juce::String text; enum Style { plain, code, bold, italic, link } style = plain; juce::String target; };
struct HelpBlock { enum Kind { title, summary, section, subsection, method, argument, text, item, code, note, rule } kind = text; std::vector<HelpRun> runs; int indent = 0; juce::String all() const { juce::String s; for (auto& r : runs) s << r.text; return s; } };
std::vector<HelpBlock> readHelp (const juce::String& schelp);
struct HelpIndex
{
    std::map<juce::String, juce::File> pages;                                    // "Classes/SinOsc" -> its file
    static HelpIndex build (const juce::Array<juce::File>& folders);
    juce::String find (const juce::String& name) const;                          // a page for a link or a bare name, or nothing
    juce::StringArray search (const juce::String& words, int most = 200) const;
};
} // namespace tl
