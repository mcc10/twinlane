#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <functional>
#include <vector>

// Free sounds and SuperCollider quarks that are not in Twinlane. Nothing is downloaded until the user presses Install.
namespace tl
{
struct AddOn
{
    enum Kind { sounds, font, quark }; int kind; const char *id, *name, *what, *license, *address; int megabytes, onDisk; // to download, and what it takes afterwards
    const char *leaveOut = "", *moveFrom = "", *moveTo = "";     // folders that no instrument uses, with | between them; and one that lies in the wrong place
};
struct AddOns
{
    struct Sound { juce::String group, name; juce::File file; };
    static const std::vector<AddOn>& all();
    static juce::File folder(); static void setFolder (const juce::File&);                    // where sounds go
    static juce::File folderOf (const AddOn&);
    static bool has (const AddOn&);                                                          // all of it
    static bool begun (const AddOn&);                                                        // a part of it, or all
    using Progress = std::function<bool (juce::int64 downloaded, const juce::String& now)>;   // false stops it
    static juce::String install (const AddOn&, const Progress&);                             // on a thread of its own. Empty, or what went wrong. What has arrived stays, and is not unpacked again the next time
    static juce::String remove (const AddOn&);
    static std::vector<Sound> soundsOf (const AddOn&);                                       // the instruments in it, as they are listed when it is installed
    static juce::String unzip (juce::InputStream&, const juce::File& to, const AddOn&, const Progress&); // a zip as it arrives: no copy of it is kept
    static std::function<std::unique_ptr<juce::InputStream> (const juce::String& address)>& opener(); // a test puts its own here
};
}
