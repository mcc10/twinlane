#pragma once
#include "Editor.h"

// Instruments and pads on the move: dragged by name from the list to a pad and back, and patterns rendered into either.
namespace carry
{
juce::String instrument (int slot); juce::String pad (int slot, int pad); // what a drag carries
int slotOf (const juce::var&); /* the instrument of a drag, or -1 */ bool isOurs (const juce::var&);                                          // one of these, not a file
void start (juce::Component& from, const juce::String& what, const juce::String& name);
void toPad (Processor&, const juce::var&, int rackSlot, int pad);        // dropped on a pad
void toSlot (Processor&, const juce::var&, int slot);                    // dropped on the list; slot -1: the first free one
juce::PopupMenu padMenu (Processor&, int instrument);                    // "Put it on a drum pad": every rack and its pads
void renderMenu (Processor&, juce::Component& at);
}
