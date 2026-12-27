#pragma once
#include "SynthLibrary.h"
#include <map>

// Your own SynthDefs: .scd files in a folder become synths like the ones that come with Twinlane.
namespace tl
{
struct DefText { juce::String name, code; };
std::vector<DefText> findDefs (const juce::String& scd);                 // each SynthDef(...) in the text, wherever it stands
bool describeDef (const juce::MemoryBlock& scsyndef, LibSynth& out);      // its controls as sliders; false if it is not a SynthDef
LibParam guessParam (const juce::String& name, float start);            // a range that suits the name
int addUserSynth (const juce::String& name, const juce::MemoryBlock& def, const juce::String& source); // its place in the library: a new one, unless this very version is there

class CodeBridge;
class UserSynths
{
public:
    static juce::File folder(); static void setFolder (const juce::File&); static juce::String inside (const juce::String& path); // a file's place in it, with /
    static juce::StringArray folders(); juce::String move (const juce::String& file, const juce::String& toFolder); // both as inside() gives them; the answer is what went wrong
    bool poll (CodeBridge&, bool sessionStarted);                        // looks at the folder; true when synths were added or changed
    void heard (int id, bool ok, const juce::String& text);              // the language's answer about one of them
    void look() { next = 0; } bool pending() const { return ! waiting.empty(); }
    std::map<juce::String, juce::String> errors; juce::StringArray fresh; // fresh: names with a new version, to be taken over by the song
private:
    struct Job { juce::String name, code, file; juce::File out; }; std::map<juce::String, juce::int64> times; std::vector<Job> jobs; std::vector<int> waiting; juce::uint32 next = 0; bool changed = false; static juce::File cache (const juce::String& code);
};
} // namespace tl
