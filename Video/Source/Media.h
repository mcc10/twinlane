#pragma once
#include "Core.h"

// Reading and writing video. On Windows by Media Foundation, which is part of Windows, so nothing has to be installed. On Linux by the ffmpeg program.
namespace tv
{
struct MediaInfo { bool video = false, audio = false; int w = 0, h = 0; double seconds = 0, fps = 30; String error; };
MediaInfo probe (const File&);

class VideoReader { public: virtual ~VideoReader() = default; MediaInfo info; virtual FramePtr at (double second, int height) = 0; /* height: how big it is wanted. The picture may be smaller than the file's, but not smaller than this */ };
std::unique_ptr<VideoReader> openVideo (const File&, String& error);

struct Sound { std::vector<juce::int16> x[2]; double rate = 48000; std::vector<float> peaks; size_t size() const { return x[0].size(); } double seconds() const { return (double) size() / rate; } void measure(); static constexpr int kPeak = 1024; }; // peaks: the loudest of every 1024
using SoundPtr = std::shared_ptr<const Sound>;
SoundPtr loadSound (const File&); SoundPtr soundOfVideo (const File&); // the second is made by the system

class MovieWriter // H.264 and AAC in an MP4 file. Sound is 48000 a second, stereo
{
public:
    virtual ~MovieWriter() = default; virtual bool picture (const Frame&) = 0; virtual bool sound (const float* l, const float* r, int n) = 0; virtual bool finish() = 0; String error; int most = 0; /* pictures that waited for the encoder at once */ static bool& patient() { static bool b = true; return b; } // false, for a test: never waits for the encoder
    static std::unique_ptr<MovieWriter> create (const File&, int w, int h, int fps, bool withSound, double quality, String& error); // quality: 1 is good, 2 is better
};

struct Screen { String name; juce::Rectangle<int> area; };
std::vector<Screen> screens();
class ScreenGrabber { public: virtual ~ScreenGrabber() = default; virtual std::shared_ptr<const Frame> grab() = 0; virtual bool gone() const { return false; } /* what it reads is no longer there */ static std::unique_ptr<ScreenGrabber> create (const Screen&, int fps, String& error); static std::unique_ptr<ScreenGrabber> window (const String& title, void* own, String& error, bool inside = false /* without its frame and title bar */); /* one window, wherever it is moved. No title: the one it is given */ };
juce::StringArray windowTitles(); // the windows of other programs

juce::StringArray webcamNames(); // two of the same kind are told apart by a number
class WebcamReader { public: virtual ~WebcamReader() = default; virtual FramePtr next() = 0; /* waits for the next picture; null: none came */ String error; };
std::unique_ptr<WebcamReader> openWebcam (const String& name, int height, String& error); // the size that comes closest to that height

class SoundTap // sound that arrives by itself, turned into 48000 a second
{
public:
    virtual ~SoundTap() = default; void put (const float* l, const float* r, int n, double rate); int take (float* l, float* r, int n); String error; // take adds to what is there
    int ready() const { return (int) (in.load (std::memory_order_acquire) - out.load (std::memory_order_relaxed)); } void skip (int n) { out.store (out.load (std::memory_order_relaxed) + (juce::uint32) std::min (n, ready()), std::memory_order_release); } // both for the one who takes
private:
    static constexpr juce::uint32 kSize = 1u << 18; std::vector<float> ring = std::vector<float> (kSize * 2); std::atomic<juce::uint32> in { 0 }, out { 0 }; double pos = 0; float last[2] {}; // one thread puts, one takes, neither waits
};
std::shared_ptr<SoundTap> tapComputer(); // what the computer plays. null: not possible here
String videoFiles(); String soundFiles(); String pictureFiles();
} // namespace tv
