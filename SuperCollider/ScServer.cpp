// SPDX-License-Identifier: GPL-3.0-or-later
// Hosts SuperCollider's server core. The packet unrolling and the run loop follow
// SC_ComPort.cpp and SC_Jack.cpp in SuperCollider 3.14.1 (GPL-3.0-or-later).
#include "ScServer.h"
#include "SC_CoreAudio.h"
#include "SC_HiddenWorld.h"
#include "SC_InterfaceTable.h"
#include "SC_Prototypes.h"
#include "SC_ReplyImpl.hpp"
#include "SC_World.h"
#include "SC_WorldOptions.h"
#include "sc_msg_iter.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>

extern InterfaceTable gInterfaceTable; void loadSC3Plugins (InterfaceTable*); void setStkSamples (const char*);
void Chaos_Load (InterfaceTable*);
void UnpackFFTUGens_Load (InterfaceTable*);
void PV_ThirdParty_Load (InterfaceTable*);
void ML_UGens_Load (InterfaceTable*);
void DiskIO_Load (InterfaceTable*);
void DiskIO_Unload();
void UIUGens_Unload();
#ifdef _WIN32
void UIUGens_Load (InterfaceTable*);
#else
void UIUGens_Unload() {}
#endif
bool ProcessOSCPacket (World*, OSC_Packet*);
int PerformOSCMessage (World*, int, char*, ReplyAddress*);
void World_Run (World*);
void sc_SetDenormalFlags();

// ---- What the server expects its platform to provide ----
extern "C" int64 oscTimeNow()
{
    using namespace std::chrono;
    const auto ns = duration_cast<nanoseconds> (system_clock::now().time_since_epoch()).count();
    const uint64_t s = (uint64_t) (ns / 1000000000) + 2208988800ull, f = (uint64_t) ((double) (ns % 1000000000) * 4.294967296);
    return (int64) ((s << 32) + f);
}
extern "C" int32 server_timeseed() { static int32 n = 0; const int64 t = oscTimeNow(); return (int32) (t >> 32) ^ (int32) t ^ (n += 7919); }
void initializeScheduler() {}
namespace scsynth { void startAsioThread() {} void stopAsioThread() {} bool asioThreadStarted() { return true; } } // no network

namespace
{
class HostedDriver : public SC_AudioDriver
{
public:
    explicit HostedDriver (World* w) : SC_AudioDriver (w) { nobody.mReplyFunc = [] (ReplyAddress*, char*, int) {}; nobody.mReplyData = nullptr; nobody.mProtocol = kUDP; }
    // The server's own shutdown wakes its helper thread once and then waits for it. If that thread was just about to sleep it misses
    // the call and both wait forever. So it is woken here until it is gone, and an empty thread is left for the base class to join.
    ~HostedDriver() override
    {
        mRunThreadFlag = false; std::atomic<bool> gone { false }; std::thread wake ([&] { while (! gone) { mAudioSync.Signal(); std::this_thread::sleep_for (std::chrono::milliseconds (1)); } });
        if (mThread.joinable()) mThread.join(); gone = true; wake.join(); mThread = std::thread ([] {});
    }
    // Messages for the next block, from the audio thread itself.
    struct Now { int offset, size; alignas (8) char data[2048]; }; std::unique_ptr<Now[]> now { new Now[128] }; int numNow = 0; ReplyAddress nobody;
    void perform (int offset, const char* d, int n) { if (numNow >= 128 || n > 2048) return; auto& m = now[(size_t) numNow++]; m.offset = offset; m.size = n; std::memcpy (m.data, d, (size_t) n); }
    void run (const float* const* in, float* const* out, int64 oscTime, double rate)
    {
        sc_SetDenormalFlags();
        World* w = mWorld; const int n = w->mBufLength;
        try
        {
            mFromEngine.Free(); mToEngine.Perform(); mOscPacketsToEngine.Perform();
            mSmoothSampleRate = rate; mOSCtoSamples = rate / 4294967296.0;
            mOSCbuftime = oscTime; mOSCincrement = (int64) (n * 4294967296.0 / rate);

            const int32 count = w->mBufCounter;
            for (uint32 k = 0; k < w->mNumInputs; ++k)
                if (in != nullptr && in[k] != nullptr)
                {
                    std::memcpy (w->mAudioBus + (w->mNumOutputs + k) * n, in[k], sizeof (float) * (size_t) n);
                    w->mAudioBusTouched[w->mNumOutputs + k] = count;
                }
            const int64 next = oscTime + mOSCincrement;
            for (int64 t; (t = mScheduler.NextTime()) < next;)
            {
                const double d = (double) (t - oscTime) * mOSCtoSamples + 1.0e-3, fl = std::floor (d);
                w->mSampleOffset = std::min (std::max ((int) fl, 0), n - 1); w->mSubsampleOffset = (float) (d - fl);
                auto e = mScheduler.Remove(); e.Perform();
            }
            for (int i = 0; i < numNow; ++i) { auto& m = now[(size_t) i]; w->mSampleOffset = m.offset; w->mSubsampleOffset = 0; PerformOSCMessage (w, m.size, m.data, &nobody); }
            numNow = 0; w->mSampleOffset = 0; w->mSubsampleOffset = 0;
            World_Run (w);
            for (uint32 k = 0; k < w->mNumOutputs; ++k)
                if (out != nullptr && out[k] != nullptr)
                {
                    if (w->mAudioBusTouched[k] == count) std::memcpy (out[k], w->mAudioBus + k * n, sizeof (float) * (size_t) n);
                    else std::memset (out[k], 0, sizeof (float) * (size_t) n);
                }
            w->mBufCounter++;
            mOSCbuftime = next;
        }
        catch (...) {}
        mAudioSync.Signal();
    }
protected:
    bool DriverSetup (int* frames, double* rate) override { *frames = mWorld->mBufLength; *rate = mPreferredSampleRate; return true; }
    bool DriverStart() override { return true; }
    bool DriverStop() override { return true; }
};

std::mutex printLock; std::function<void (const char*)> printTo;
int print (const char* f, va_list a)
{
    char b[1024]; const int n = vsnprintf (b, sizeof b, f, a);
    std::lock_guard<std::mutex> l (printLock); if (printTo) printTo (b); return n;
}

// Bundles inside bundles are filed one by one, each with its own time.
bool deliver (World* w, const char* data, int size, ReplyFunc fn, void* ctx)
{
    auto file = [&] (const char* d, int n)
    {
        auto* p = (OSC_Packet*) std::calloc (1, sizeof (OSC_Packet)); new (&p->mReplyAddr) ReplyAddress();
        p->mReplyAddr.mReplyFunc = fn; p->mReplyAddr.mReplyData = ctx; p->mReplyAddr.mProtocol = kUDP;
        p->mSize = n; p->mData = (char*) std::malloc ((size_t) n); std::memcpy (p->mData, d, (size_t) n);
        if (ProcessOSCPacket (w, p)) return true;
        std::free (p->mData); std::free (p); return false;
    };
    if (size < 4 || (size & 3)) return false;
    if (size < 16 || std::memcmp (data, "#bundle", 8) != 0) return file (data, size);
    std::string flat (data, 16); bool ok = true;
    for (int at = 16; at + 4 <= size;)
    {
        const int n = (int) OSCint (data + at); if (n <= 0 || (n & 3) || at + 4 + n > size) return false;
        if (n >= 16 && std::memcmp (data + at + 4, "#bundle", 8) == 0) ok = deliver (w, data + at + 4, n, fn, ctx) && ok;
        else flat.append (data + at, (size_t) n + 4);
        at += 4 + n;
    }
    return (flat.size() > 16 ? file (flat.data(), (int) flat.size()) : true) && ok;
}
} // namespace

SC_AudioDriver* SC_NewAudioDriver (World* w) { return new HostedDriver (w); }

struct ScServer::Impl
{
    World* world = nullptr; HostedDriver* driver = nullptr; Reply reply;
    static void onReply (ReplyAddress* a, char* d, int n) { if (auto* me = (Impl*) a->mReplyData) if (me->reply) me->reply (d, n); }
};

// Some plug-ins keep a thread of their own. It runs only while a server does, so closing the
// program, or a host unloading the plugin, never leaves one behind.
static std::mutex once; static int servers = 0; static bool helpersStopped = false;

std::unique_ptr<ScServer> ScServer::create (double rate, int ins, int outs, Reply reply, std::function<void (const char*)> out, bool small)
{
    std::lock_guard<std::mutex> l (once);
    if (out) { std::lock_guard<std::mutex> p (printLock); printTo = std::move (out); }
    SetPrintFunc (print);
    WorldOptions o;
    o.mBufLength = kBlock; o.mNumInputBusChannels = (uint32) ins; o.mNumOutputBusChannels = (uint32) outs;
    o.mNumAudioBusChannels = 1024; o.mNumControlBusChannels = 16384; o.mMaxNodes = 4096; o.mMaxGraphDefs = 4096; o.mMaxWireBufs = 512;
    o.mRealTimeMemorySize = small ? 32768 : 131072; o.mPreferredSampleRate = (uint32) (rate + 0.5); o.mPreferredHardwareBufferFrameSize = kBlock;
    if (small) { o.mNumAudioBusChannels = 256; o.mNumControlBusChannels = 1024; o.mMaxNodes = 512; o.mMaxGraphDefs = 64; } o.mLoadGraphDefs = 0; o.mRendezvous = false; o.mVerbosity = -1; o.mMaxLogins = 8; o.mRealTime = true;
    std::unique_ptr<ScServer> s (new ScServer); s->impl = std::make_unique<Impl>(); s->impl->reply = std::move (reply);
    s->impl->world = World_New (&o);
    if (s->impl->world == nullptr) return {};
    static bool more = false;
    if (! more)
    {
        more = true; auto* t = &gInterfaceTable;
        Chaos_Load (t); UnpackFFTUGens_Load (t); PV_ThirdParty_Load (t); ML_UGens_Load (t); loadSC3Plugins (t);
       #ifdef _WIN32
        UIUGens_Load (t);
       #endif
    }
    else if (helpersStopped)
    {
        DiskIO_Load (&gInterfaceTable);
       #ifdef _WIN32
        UIUGens_Load (&gInterfaceTable);
       #endif
    }
    helpersStopped = false; ++servers;
    s->impl->driver = static_cast<HostedDriver*> (s->impl->world->hw->mAudioDriver);
    return s;
}
void ScServer::setSampleFolder (const char* path) { std::lock_guard<std::mutex> l (once); setStkSamples (path); }
ScServer::~ScServer()
{
    if (! impl || ! impl->world) return;
    std::lock_guard<std::mutex> l (once); World_Cleanup (impl->world, false);
    if (--servers == 0) { DiskIO_Unload(); UIUGens_Unload(); helpersStopped = true; }
}
bool ScServer::send (const char* d, int n) { return deliver (impl->world, d, n, &Impl::onReply, impl.get()); }
void ScServer::perform (int offset, const char* d, int n) { impl->driver->perform (offset, d, n); }
float* ScServer::audio (int b) { auto* w = impl->world; return w->mAudioBus + b * w->mBufLength; }
bool ScServer::wrote (int b) const { auto* w = impl->world; return w->mAudioBusTouched[b] == w->mBufCounter - 1; }
void ScServer::touch (int b) { auto* w = impl->world; w->mAudioBusTouched[b] = w->mBufCounter; }
float* ScServer::controls() { return impl->world->mControlBus; }
int ScServer::numControls() const { return (int) impl->world->mNumControlBusChannels; }
void ScServer::run (const float* const* in, float* const* out, int64_t t, double r) { impl->driver->run (in, out, (int64) t, r); }
