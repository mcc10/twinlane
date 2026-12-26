#pragma once
#include "Model.h"

namespace tl
{
InstPtr makePiano();                    // the built-in piano; its samples are unpacked once and shared
InstPtr makeRack (bool withKit);        // a drum rack, with sixteen starter sounds in bank A or empty
SamplePtr drumSound (int pad);          // one of those sounds, 0-15
juce::String padName (int pad);         // "A1" to "D16"
}
