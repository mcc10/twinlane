#pragma once
#include <cstdint>
#include <functional>
#include <memory>

// SuperCollider's sound server, run by Twinlane's own audio thread. It opens no audio device
// and no network port: the caller hands it packets and gets its replies back.
class ScServer
{
public:
    static constexpr int kBlock = 64;
    using Reply = std::function<void (const char* data, int size)>;   // called on the server's own thread

    // Null when it cannot start. `print` receives the server's messages.
    static void setSampleFolder (const char* path); // where the Synthesis ToolKit finds its little waveforms, with a slash at the end
    static std::unique_ptr<ScServer> create (double sampleRate, int inputs, int outputs, Reply, std::function<void (const char*)> print, bool small = false); // small: for a single patch, with less memory
    ~ScServer();

    bool send (const char* data, int size);     // an OSC packet; any one thread, not the audio thread

    // Audio thread: one block of kBlock samples that begins at `oscTime` (NTP units).
    // Unused channels may be null.
    void perform (int offset, const char* data, int size); // audio thread: an OSC message carried out within the next block
    float* controls(); int numControls() const; // audio thread: the control buses
    void run (const float* const* in, float* const* out, int64_t oscTime, double sampleRate);

private:
    ScServer() = default;
    struct Impl; std::unique_ptr<Impl> impl;
};
