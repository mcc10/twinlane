#include "SynthPlugin.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new tv::SynthPlugin(); }
