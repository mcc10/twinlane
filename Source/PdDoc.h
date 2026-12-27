#pragma once
#include "Patch.h"

// A Pd patch as boxes and cords, read from its file and written back. What Twinlane does not know about is kept as it was.
namespace tl
{
struct PdCanvas
{
    enum Kind { object, message, comment, number, sub, other }; // other: arrays and drawings, kept as they are
    struct Box { Kind kind = object; float x = 0, y = 0; juce::String text, width; /* as in the file, without its place */ std::shared_ptr<PdCanvas> inside; juce::StringArray extra; juce::String word; /* number boxes: floatatom and the like */ };
    struct Cord { int from = 0, out = 0, to = 0, in = 0; bool operator== (const Cord& c) const { return from == c.from && out == c.out && to == c.to && in == c.in; } };
    juce::String head; std::vector<Box> boxes; std::vector<Cord> cords; juce::StringArray tail;

    static std::shared_ptr<PdCanvas> read (const juce::String& file); juce::String write() const; std::shared_ptr<PdCanvas> copy() const;
    void remove (const std::set<int>& which);                   // with their cords
    std::set<int> paste (const PdCanvas&, float dx, float dy);   // returns which they are now
    static juce::String shown (const juce::String& fileText), stored (const juce::String& typed); // , ; and $ have a backslash in the file
private:
    void put (juce::String& out) const;
};
} // namespace tl
