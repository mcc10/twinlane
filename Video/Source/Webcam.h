#pragma once
#include "Media.h"
namespace tv
{
// The webcams of this computer, and anything else that shows up as one, such as a capture card. Each that is wanted has a thread of its own, and is let go
// a few seconds after nobody asks for it. A clip names one by its id: "webcam|" or "webcam|mirror|", and its name.
class Webcams
{
public:
    enum State { off, starting, on, failed }; struct Info { State state = off; int height = 720, w = 0, h = 0; double rate = 0; String error; };
    Webcams(); ~Webcams();
    static bool is (const String& id) { return id.startsWith ("webcam|"); } static String name (const String& id) { return id.fromLastOccurrenceOf ("|", false, false); } static bool mirrored (const String& id) { return id.startsWith ("webcam|mirror|"); }
    static String idFor (const String& name, bool mirror) { return (mirror ? "webcam|mirror|" : "webcam|") + name; }
    juce::StringArray found(); // the list as it is known. It looks again by itself while this is called
    FramePtr picture (const String& id); Info info (const String& id) const; void height (const String& id, int); bool any() const; std::atomic<juce::int64> count { 0 };
private:
    struct Cam; struct Looker; std::shared_ptr<Cam> cam (const String& name, bool make); mutable std::mutex lock; std::map<String, std::shared_ptr<Cam>> cams; std::unique_ptr<Looker> looker;
};
} // namespace tv
