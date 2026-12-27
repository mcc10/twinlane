#pragma once
#include "Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <map>
#include <set>
struct AppTest;

// VST3 plug-ins inside Twinlane: finding them, running them, their windows, and keeping their state in the song.
// Everything here belongs to the message thread, except what Live does in run(), midi() and set().
namespace tl
{
class PatchPlug;
class PluginHost : public PluginShelf
{
public:
    PluginHost(); ~PluginHost() override;
    bool enabled = false, vst = false, windowless = false /* for tests */; double rate = 44100;                          // vst: only the program opens other plug-ins, not Twinlane as a plug-in. Patches run in both
    std::shared_ptr<PluginBox> box (int id) override;
    void sync (Song&);                                                  // makes what the song needs, puts away what it does not
    void forget();                                                      // another song is coming: its numbers mean other plug-ins
    void prepare (double newRate);                                      // the audio is stopped while this runs
    Song withStates (const Song&) const;                                // for saving
    std::shared_ptr<PluginShelf> copies (const Song&, double rate);     // for an export; any thread
    std::set<int> relearn; juce::uint32 nextLook = 0; void learn (Song&, int id, bool& any); bool poll (Song&);                                                  // true: a plug-in's own window changed a knob, or its delay changed

    std::shared_ptr<const PluginRef> make (const juce::PluginDescription&, int id, std::array<float, kPlugKnobs>& knobs, juce::String& error);
    PatchPlug* patch (int id) const; std::shared_ptr<const PluginRef> relist (int id, const PluginRef&, std::array<float, kPlugKnobs>& knobs); // its knobs again, after its text was changed
    juce::String problem (int id) const { const auto i = problems.find (id); return i == problems.end() ? juce::String() : i->second; } void retry (int id) { problems.erase (id); blocked.clear(); }
    void open (int id, const juce::String& title); void closeAll(); bool isOpen (int id) const { return windows.count (id) > 0; }
    juce::StringArray params (int id) const; int lastTouched (int id) const; // the parameters by name, and the one moved last
    std::shared_ptr<const PluginRef> assign (int id, const PluginRef&, int param, float& value) const; juce::String text (int id, int knob, float v) const;

    juce::Array<juce::PluginDescription> known() const { return list.getTypes(); } std::vector<juce::PluginDescription> found (bool instruments) const; juce::PopupMenu menu (bool instruments, std::function<void (juce::PluginDescription)> chosen); void scan (bool everything); juce::String scanning() const; std::function<void()> onScanned;
    static bool scanInThisProcess (const juce::StringArray& commandLine); // the helper process: looks at one file, writes what it is, and is gone
    struct Live; struct Window; struct Scanner;
private:
    friend struct ::AppTest;
    std::shared_ptr<Live> create (const PluginRef&, const juce::String& state, double rate, bool live, juce::String& error); void saveList(); juce::File file (const char* name) const;
    juce::AudioPluginFormatManager formats; juce::KnownPluginList list; std::map<int, std::shared_ptr<Live>> live; std::map<int, juce::String> parked, problems; std::set<juce::String> blocked; std::map<int, std::unique_ptr<Window>> windows; std::unique_ptr<Scanner> scanner; std::unique_ptr<juce::FileChooser> chooser; std::set<juce::String> failed; juce::StringArray folders;
    JUCE_DECLARE_WEAK_REFERENCEABLE (PluginHost)
};
} // namespace tl
