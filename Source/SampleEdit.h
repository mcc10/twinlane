#pragma once
#include "Model.h"

// Changes to a sample. Each makes a new one, so anything else that plays the old sample is left alone and undo just goes back to it.
namespace tl::wave
{
struct Edit { SamplePtr sample; int at = 0, removed = 0, added = 0; double scale = 0; /* above 0: the whole of it is that much longer */ }; // the new sample, and which part was taken out or put in, so marks can follow
constexpr int kShortest = 64;

Edit cut (const SampleData&, int a, int b);                  // takes a..b out and blends the join; null if hardly anything would be left
Edit trim (const SampleData&, int a, int b);                 // keeps only a..b
Edit paste (const SampleData&, int a, int b, const SampleData& what); // puts it in place of a..b, at this sample's own rate and channels
Edit gain (const SampleData&, int a, int b, float by);
Edit silence (const SampleData&, int a, int b);
Edit fade (const SampleData&, int a, int b, bool in);
Edit reverse (const SampleData&, int a, int b);
Edit normalise (const SampleData&, int a, int b);
Edit mono (const SampleData&, int which);                    // 0 both together, 1 left, 2 right
Edit atRate (const SampleData&, double rate, bool rough);     // as if recorded at another sample rate. rough: without the filter old samplers lacked, so it rings
juce::AudioBuffer<float> toRate (const juce::AudioBuffer<float>&, double from, double to, bool rough = false);
Edit smoothLoop (const SampleData&, int a, int b, double seconds); // blends the end of the loop into what comes before its start
SamplePtr copy (const SampleData&, int a, int b);
int nearZero (const SampleData&, int at);                    // the closest place where the sound crosses zero

int slicesToPads (const Instrument&, Rack&);                 // a copy of each slice on a pad from A1 on; the pads keep their other settings. Returns how many
void apply (Instrument&, const Edit&); void apply (Pad&, const Edit&, int layer); // puts it there and moves the start, end, loop and slices along
}
