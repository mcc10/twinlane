#pragma once
#include <juce_core/juce_core.h>
// Is there a newer Twinlane, with newer languages inside it? The languages are compiled in, so they arrive with a new Twinlane.
// Nothing is asked or downloaded until the user presses a button. The builds are on the twinlane-build branch of the public repo;
// build.yml writes version.txt there: "Twinlane|version", the lines of Languages.txt, and "file|path|SHA-256" for every program.
namespace tl
{
struct Release
{
    struct Part { juce::String name, version, what; }; juce::String version; std::vector<Part> parts; juce::StringPairArray files;
    static Release read (const juce::String& text); static Release here();          // here: this program
    const Part* part (const juce::String& name) const { for (auto& p : parts) if (p.name == name) return &p; return nullptr; }
};
int compareVersions (const juce::String& a, const juce::String& b); // below 0: a is older. "1.5.6-dev" comes before "1.5.6"
struct Updates
{
    static juce::String& listAddress(); static juce::String& zipAddress();        // a test puts its own here
    static juce::String fetch (Release& to);                                       // these run on a thread of their own, and return what went wrong
    struct Result { juce::StringArray done, left; juce::File folder; juce::String problem; };
    static Result install (const Release& wanted, std::function<bool (double)> progress); // progress: 0 to 1, false stops it
    static Result put (const juce::File& unpacked, const Release& wanted, const std::vector<juce::File>& programs); // changes the programs, or none of a program whose file is wrong
    static std::vector<juce::File> programs();                                     // the Twinlanes on this computer: the one that runs, and its other half
    static void tidy();                                                            // removes what the last update left behind
};
}
