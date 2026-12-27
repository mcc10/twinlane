#include "VideoProcessor.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new tv::VideoProcessor(); }
