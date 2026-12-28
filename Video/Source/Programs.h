#pragma once
#include "Media.h"
namespace tv
{
// The live picture of another program, as a layer. There are two ways in: Twinlane reads one of its windows ("program|window|" and the title), or the program
// sends its pictures itself, over a port that only this computer can reach ("program|sends|" and the name it gave). Like a webcam, each has a thread of its own.
//
// What a program sends: "TWINPIC1", then the length of its name in 4 bytes and the name in UTF-8. Then for each picture 4 bytes each of width, height and
// format, and the pixels from the top left: format 0 is blue, green, red, alpha, and 1 is red, green, blue, alpha. Numbers have their lowest byte first.
// Twinlane answers every picture with one byte once it has it. Who waits for that never sends more than fits.
class Programs
{
public:
    static constexpr int kPort = 49321; enum State { off, starting, on, failed }; struct Info { State state = off; int w = 0, h = 0; double rate = 0; String error; };
    explicit Programs (int port = kPort); ~Programs();
    static bool is (const String& id) { return id.startsWith ("program|"); } static bool ofWindow (const String& id) { return id.startsWith ("program|window|"); } static String name (const String& id) { return id.fromFirstOccurrenceOf ("|", false, false).fromFirstOccurrenceOf ("|", false, false); }
    static String window (const String& title) { return "program|window|" + title; } static String sends (const String& name) { return "program|sends|" + name; }
    void listen(); bool listening() const; juce::StringArray senders() const; // listen() opens the port; until something asks for it, it is shut
    FramePtr picture (const String& id); Info info (const String& id) const; bool any() const; std::atomic<juce::int64> count { 0 };
private:
    struct Source; struct Window; struct Door; struct Guest; std::shared_ptr<Source> source (const String& id, bool make); const int port; mutable std::mutex lock; std::map<String, std::shared_ptr<Source>> all; std::unique_ptr<Door> door;
};
} // namespace tv
