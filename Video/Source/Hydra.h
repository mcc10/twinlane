#pragma once
#include "Core.h"
#include <juce_events/juce_events.h>
namespace tv
{
// Hydra (hydra.ojack.xyz) inside the editor. The code runs in a small JavaScript engine through Hydra's own generator, which makes a
// shader of it, and the graphics card draws that. All of both happens on one thread of their own, which every part of the program shares.
class Gpu : private juce::Thread
{
public:
    Gpu(); ~Gpu() override; void call (const std::function<void()>&); // does it there, and waits for it
    String error; // why there is no picture: read it inside call(). Empty when all is well
private:
    void run() override; bool open(); void close(); struct Context; std::unique_ptr<Context> context; std::mutex lock; std::condition_variable wake, finished; std::deque<const std::function<void()>*> jobs; bool quit = false;
};
struct HydraIn { double seconds = 0, beat = 0, bpm = 120; std::array<float, 4> knob {}; float loud = 0; const std::array<float, 512>* wave = nullptr; const Frame* below = nullptr; bool exact = false; }; // exact: for an export. Every picture is worked out, none are skipped
class Hydra // the Hydra clips of one Renderer. Any thread
{
public:
    Hydra(); ~Hydra(); FramePtr picture (int clip, const String& code, int w, int h, const HydraIn&); String problem (int clip) const; int problemLine (int clip) const; void forget (const std::function<bool (int)>& stillThere);
    static bool usesBelow (const String& code); // does it use s0
    struct Function { String name, type; std::vector<std::pair<String, String>> in; }; static const std::vector<Function>& functions(); static String check (const String& code, int* line = nullptr); // check: what is wrong with it, without drawing it anywhere
private:
    struct Program; std::map<int, std::shared_ptr<Program>> all; struct Trouble { String text; int line = 0; }; std::map<int, Trouble> troubles; mutable std::mutex lock; juce::SharedResourcePointer<Gpu> gpu;
};
struct HydraExample { const char* name; const char* code; }; const std::vector<HydraExample>& hydraExamples();
} // namespace tv
