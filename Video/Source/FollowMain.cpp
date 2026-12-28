#include "FollowPlugin.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new tv::FollowPlugin(); }
