#pragma once
#include "Guitar.h"

// What a hand can really play. Notes that were heard but cannot have been picked, such as overtones and six notes on five strings, are taken out. A key is
// optional: without one every note stays the one that was heard.
namespace tl
{
struct GuitarRules { bool hand = true; int key = -1, scale = 0; bool move = false; }; // key: -1 none, else C = 0; scale: a place in genScales(); move: notes outside the key go to the nearest inside, instead of out
bool canFret (std::vector<int> pitches, int stretch = 5);          // together, each on a string of its own
int intoKey (int note, int key, int scale, bool move);              // the note, a neighbour, or -1
int tidyGuitar (std::vector<HeardNote>&, const GuitarRules&);       // returns how many were taken out
juce::uint32 keyMask (int key, int scale);                          // twelve bits, C first
}
