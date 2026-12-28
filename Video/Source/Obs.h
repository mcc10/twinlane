#pragma once
#include "Render.h"
#include <juce_events/juce_events.h>
namespace tv
{
class VideoProcessor;
// The finished picture for OBS, as a web page that only this computer can open. OBS shows it with a Browser source. It draws by itself, so the window may be closed.
class ObsFeed : private juce::Thread
{
public:
    explicit ObsFeed (VideoProcessor&); ~ObsFeed() override; String address() const; int watching() const { return count; } String error() const { return port == 0 ? String ("No free network port was found") : String(); } static constexpr int kFirst = 47810;
private:
    struct Guest; void run() override; void greet (std::unique_ptr<juce::StreamingSocket>); VideoProcessor& p; juce::StreamingSocket door; int port = 0; String key; std::atomic<int> count { 0 }; std::vector<std::unique_ptr<Guest>> guests; struct Hearer; std::vector<std::unique_ptr<Hearer>> listeners; std::mutex lock; struct Drawer; std::unique_ptr<Drawer> drawer;
};
} // namespace tv
