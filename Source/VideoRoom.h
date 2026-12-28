#pragma once
#include "Model.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
class Processor; namespace tv { class VideoProcessor; }

// The video editor as a part of Twinlane (its code is in Video/). It is made when the Video view is first opened, or when a song with
// a video is loaded into it, so songs without one pay nothing for it. It follows the song's own clock, hears every channel by itself,
// and is saved with the song.
class VideoRoom
{
public:
    explicit VideoRoom (Processor&); ~VideoRoom();
    std::unique_ptr<juce::Component> view();                 // the editor. One at a time
    void prepare (double rate, int block);                   // the audio is stopped while this runs
    void process (juce::AudioBuffer<float>&);                // audio thread, after the song: adds the sound of the videos
    void songChanged();                                      // the song has another version, or is another song
    bool keep (bool always);                                 // puts the video as it is now into the song's VideoKeep. False: nothing was new
    double startLine() const;                                // where in the current pattern Play starts: where you clicked in the video's timeline
    void undo(); void redo();
    tv::VideoProcessor& editor();                            // for the tests
private:
    struct In; std::unique_ptr<In> in;                       // see VideoRoom.cpp
};
