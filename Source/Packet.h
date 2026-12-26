#pragma once
#include <juce_core/juce_core.h>

namespace tl
{
struct Packet // one OSC message, built without allocating
{
    char d[2048]; int n = 0, tags = 0, tagAt = 0; char tag[256];
    explicit Packet (const char* address) { put (address); tag[tags++] = ','; }
    void put (const char* s) { do d[n++] = *s; while (*s++ != 0 && n < 2000); while (n & 3) d[n++] = 0; }
    void word (juce::uint32 v) { v = juce::ByteOrder::swapIfLittleEndian (v); std::memcpy (args + na, &v, 4); na += 4; }
    Packet& i (int v) { if (tags < 250) { tag[tags++] = 'i'; word ((juce::uint32) v); } return *this; }
    Packet& f (float v) { if (tags < 250) { tag[tags++] = 'f'; juce::uint32 u; std::memcpy (&u, &v, 4); word (u); } return *this; }
    Packet& s (const char* v) { tag[tags++] = 's'; do args[na++] = *v; while (*v++ != 0); while (na & 3) args[na++] = 0; return *this; }
    void done() { tag[tags] = 0; put (tag); std::memcpy (d + n, args, (size_t) na); n += na; }
    char args[1600]; int na = 0;
};
} // namespace tl
