#pragma once
#include <vector>
#include "Model.h"

// Knobs, faders, wheels and pitch strips of any MIDI controller. Each kind says how what it sends is meant; while something is learned, a second of listening tells them apart.
namespace tl
{
struct CcEvent { int cc, value, channel = 1; }; // cc 128: the pitch wheel, with 14 bits
const char* const* ccKindNames(); // kCcKinds of them
bool ccTurns (int kind);          // a wheel without an end: it says how far, not where
int ccSteps (int kind, int value); // how far one message turns it
struct CcGuess { int cc = -1, channel = 0, kind = CcMap::absolute; }; CcGuess guessController (const std::vector<CcEvent>& heard);
}
