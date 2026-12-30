#pragma once
#include "Core.h"
#include "Media.h"
#include "Webcam.h"
#include "Programs.h"
namespace tv
{
// Every live camera: phones that run Twinlane Camera, and the computer's webcams (see Webcam.h). One of these is shared by everything in the program; each phone that is wanted has a thread of its own.
class Phones
{
public:
    struct Known { String id, name, host, code; int port = 47801; }; enum State { away, joining, on, wrongCode, wait, busy };
    struct Info { State state = away; String name; juce::StringArray lenses; int lens = 0, height = 720; bool hasLight = false, light = false, hasMic = false, mic = false; double zoom = 1, zoomMin = 1, zoomMax = 1, rate = 0; };
    Phones(); ~Phones(); static File settings();
    void look(); std::vector<Known> found() const;                       // asks the network who is there; call it again and again while the answers are wanted
    void join (const Known&);                                            // with its code. A phone typed in by its address has "host" as its id until it says who it is
    FramePtr picture (const String& id); void keep (const String& id); /* stays connected for its sound alone: its pictures are not even unpacked */ std::vector<Known> remembered() const; Info info (const String& id) const; void tell (const String& id, const String& command); juce::int64 pictures() const { return count + webcams.count + programs.count; } bool any() const; Webcams webcams; Programs programs; std::vector<std::pair<String, Info>> connected() const; void listen (const String& id, std::shared_ptr<SoundTap>); // its microphone goes there for as long as you keep the tap
     bool knows (const String& id) const; Known known (const String& id) const; // picture() also keeps the phone wanted: nobody asks for ten seconds, and it is let go
private:
    struct Link; struct Finder; std::shared_ptr<Link> link (const String& id, bool make); void save(); void load(); mutable std::mutex lock; std::map<String, std::shared_ptr<Link>> links; std::map<String, Known> all; std::map<String, std::pair<Known, juce::uint32>> seen; std::unique_ptr<Finder> finder; std::atomic<juce::int64> count { 0 }; std::atomic<bool> quit { false };
};
class PhoneGrabber : public ScreenGrabber // for recording it
{
public:
    explicit PhoneGrabber (String i) : id (std::move (i)) {} std::shared_ptr<const Frame> grab() override;
private:
    String id; int w = 0, h = 0; juce::SharedResourcePointer<Phones> phones; juce::SharedResourcePointer<Pool> pool;
};
FramePtr turned (const FramePtr&, int degrees);
FramePtr fromJpeg (const void*, size_t);
juce::MemoryBlock toJpeg (const Frame&, float quality);
} // namespace tv
