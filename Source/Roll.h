#pragma once
#include "Model.h"
// The notes of a channel in one pattern, as a piano roll sees them: each with a start and an end. The grid stays the only place where they are kept.
namespace tl::roll
{
struct Note { int line = 0, col = 0; double at = 0, end = 0; bool open = false; /* nothing ends it: it sounds on */ int inst = -1; Cell cell; double length() const { return end - at; } };
std::vector<Note> notes (const PatternTrack&, int lines);
// Takes a note out. What sounds before and after it in its column stays as it was heard.
Cell take (PatternTrack&, int lines, int line, int col);
// Puts a note in the first column where nothing is cut short, `want` if it can be. Without one, where the only note in the way is one that nothing ended. -1: no room.
// A length of 0 leaves the end open, for drums.
int put (PatternTrack&, int lines, double at, double length, Cell, int want = 0);
}
