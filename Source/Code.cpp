#include "Code.h"
#include "Shared.h"
#include "Signals.h"
#include "Help.h"
#include "Tracks.h"
#include "Packet.h"
#include "Patterns.h"
#include "ProjectIO.h"
#include "ScServer.h"
#include <BinaryData.h>
#include <LanguageData.h>
#include <chrono>
#include <set>
#if JUCE_WINDOWS
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
#else
 #include <csignal>
 #include <fcntl.h>
 #include <sys/wait.h>
 #include <unistd.h>
 #if JUCE_LINUX
  #include <sys/prctl.h>
 #endif
#endif

namespace tl
{
using juce::String; using juce::File;

// ---------------------------------------------------------------- a helper program that dies with us
class Helper
{
public:
    ~Helper() { kill(); }
    bool start (const File& exe, const juce::StringArray& args, const juce::StringPairArray& env)
    {
       #if JUCE_WINDOWS
        SECURITY_ATTRIBUTES sa { sizeof (sa), nullptr, TRUE }; HANDLE w = nullptr;
        if (! CreatePipe (&out, &w, &sa, 0)) return false;
        SetHandleInformation (out, HANDLE_FLAG_INHERIT, 0);
        HANDLE nul = CreateFileW (L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
        STARTUPINFOW si {}; si.cb = sizeof (si); si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = w; si.hStdError = w; si.hStdInput = nul;
        String cmd = "\"" + exe.getFullPathName() + "\""; for (auto& a : args) cmd << " \"" << a << "\"";
        std::vector<wchar_t> line ((size_t) cmd.length() + 1); cmd.copyToUTF16 ((juce::CharPointer_UTF16::CharType*) line.data(), line.size() * sizeof (wchar_t));
        job = CreateJobObjectW (nullptr, nullptr); JOBOBJECT_EXTENDED_LIMIT_INFORMATION li {}; li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE; SetInformationJobObject (job, JobObjectExtendedLimitInformation, &li, sizeof (li));
        bool ok;
        {
            static std::mutex m; std::lock_guard<std::mutex> l (m); // the variables pass through our own environment for a moment
            for (auto& k : env.getAllKeys()) SetEnvironmentVariableW (k.toWideCharPointer(), env[k].toWideCharPointer());
            ok = CreateProcessW (nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, exe.getParentDirectory().getFullPathName().toWideCharPointer(), &si, &pi);
        }
        CloseHandle (w); CloseHandle (nul);
        if (! ok) return false;
        AssignProcessToJobObject (job, pi.hProcess); ResumeThread (pi.hThread); return true;
       #else
        int p[2]; if (pipe (p) != 0) return false;
        std::vector<std::string> words { exe.getFullPathName().toStdString() }; for (auto& a : args) words.push_back (a.toStdString());
        std::vector<char*> argv; for (auto& x : words) argv.push_back (x.data()); argv.push_back (nullptr);
        std::vector<std::pair<std::string, std::string>> vars; for (auto& k : env.getAllKeys()) vars.push_back ({ k.toStdString(), env[k].toStdString() });
        pid = fork();
        if (pid == 0)
        {
           #if JUCE_LINUX
            prctl (PR_SET_PDEATHSIG, SIGKILL);
           #endif
            for (auto& [k, v] : vars) setenv (k.c_str(), v.c_str(), 1);
            dup2 (p[1], 1); dup2 (p[1], 2); const int nul = open ("/dev/null", O_RDONLY); dup2 (nul, 0); for (int i = 3; i < 256; ++i) close (i);
            execv (argv[0], argv.data()); _exit (127);
        }
        close (p[1]); out = p[0]; return pid > 0;
       #endif
    }
    int read (char* d, int n) // waits; 0 when the program is gone
    {
       #if JUCE_WINDOWS
        DWORD got = 0; return ReadFile (out, d, (DWORD) n, &got, nullptr) ? (int) got : 0;
       #else
        const auto r = ::read (out, d, (size_t) n); return r > 0 ? (int) r : 0;
       #endif
    }
    void kill()
    {
       #if JUCE_WINDOWS
        if (pi.hProcess) { TerminateJobObject (job, 0); WaitForSingleObject (pi.hProcess, 2000); CloseHandle (pi.hProcess); CloseHandle (pi.hThread); pi = {}; }
       #else
        if (pid > 0) { ::kill (pid, SIGKILL); waitpid (pid, nullptr, 0); pid = 0; }
       #endif
    }
    void close_() // after the reader has finished
    {
       #if JUCE_WINDOWS
        if (out) CloseHandle (out); if (job) CloseHandle (job); out = job = nullptr;
       #else
        if (out >= 0) close (out); out = -1;
       #endif
    }
private:
   #if JUCE_WINDOWS
    HANDLE out = nullptr, job = nullptr; PROCESS_INFORMATION pi {};
   #else
    int out = -1; pid_t pid = 0;
   #endif
};

// ---------------------------------------------------------------- OSC, just what is needed
struct Osc
{
    juce::MemoryOutputStream body; std::string types = ","; String path;
    explicit Osc (const String& p) : path (p) { body.setNewLineString (""); }
    Osc& operator<< (int v)    { types += 'i'; body.writeIntBigEndian (v); return *this; }
    Osc& operator<< (double v) { types += 'd'; body.writeDoubleBigEndian (v); return *this; }
    Osc& operator<< (const String& s) { types += 's'; text (body, s.toRawUTF8()); return *this; }
    static void text (juce::MemoryOutputStream& o, const char* s) { const auto n = std::strlen (s); o.write (s, n); for (size_t i = 0; i < 4 - n % 4; ++i) o.writeByte (0); }
    juce::MemoryBlock message() const { juce::MemoryOutputStream o; text (o, path.toRawUTF8()); text (o, types.c_str()); o.write (body.getData(), body.getDataSize()); return o.getMemoryBlock(); }
    juce::MemoryBlock at (juce::int64 time) const { const auto m = message(); juce::MemoryOutputStream o; text (o, "#bundle"); o.writeInt64BigEndian (time); o.writeIntBigEndian ((int) m.getSize()); o.write (m.getData(), m.getSize()); return o.getMemoryBlock(); }
};
static juce::int64 oscNow() // NTP time
{
    using namespace std::chrono; const auto ns = duration_cast<nanoseconds> (system_clock::now().time_since_epoch()).count();
    return (juce::int64) ((((juce::uint64) (ns / 1000000000) + 2208988800ull) << 32) + (juce::uint64) ((double) (ns % 1000000000) * 4.294967296));
}

// Takes the messages for the drum rack out of an OSC packet: /twinlane/pad (pad 1-64, velocity 0-127, track number) and
// /twinlane/padoff (pad). What is left is the server's. Numbers may come as integers or floats.
static juce::uint32 big32 (const char* d) { return juce::ByteOrder::bigEndianInt (d); }
juce::MemoryBlock takePads (const char* d, int n, juce::int64 time, std::vector<PadCall>& found, int depth)
{
    juce::MemoryBlock rest;
    if (n >= 16 && std::memcmp (d, "#bundle", 8) == 0)
    {
        if (depth > 8) return rest;
        const auto when = (juce::int64) juce::ByteOrder::bigEndianInt64 (d + 8); rest.append (d, 16); bool any = false;
        for (int at = 16; at + 4 <= n;)
        {
            const auto size = big32 (d + at); at += 4; if (size == 0 || size > (juce::uint32) (n - at)) break;
            const auto part = takePads (d + at, (int) size, when, found, depth + 1); at += (int) size; if (part.getSize() == 0) continue;
            const auto z = juce::ByteOrder::swapIfLittleEndian ((juce::uint32) part.getSize()); rest.append (&z, 4); rest.append (part.getData(), part.getSize()); any = true;
        }
        return any ? rest : juce::MemoryBlock();
    }
    if (n < 16 || std::memcmp (d, "/twinlane/", 10) != 0) { rest.append (d, (size_t) std::max (0, n)); return rest; }
    auto text = [&] (int& at) { const int from = at; while (at < n && d[at] != 0) ++at; const String t = String::fromUTF8 (d + from, at - from); at = (at / 4 + 1) * 4; return t; };
    int at = 0; const auto address = text (at); if (at >= n) return rest; const auto tags = text (at); double v[6] { 0, 100, 0, -1, -1, -1 }; int got = 0;
    for (int i = 1; i < tags.length() && got < 6 && at + 4 <= n; ++i)
    {
        if (tags[i] == 'i') v[got++] = (juce::int32) big32 (d + at); else if (tags[i] == 'f') { const auto b = big32 (d + at); float f; std::memcpy (&f, &b, 4); v[got++] = std::isfinite (f) ? f : 0; } else break;
        at += 4;
    }
    if (address == "/twinlane/fire" && got >= 1) { PadCall c; c.time = time; c.signal = (int) juce::jlimit (0.0, 63.0, v[0]); c.seconds = got > 1 ? (float) v[1] : 1.0f; found.push_back (c); return rest; }
    if (address == "/twinlane/note" && got >= 4) // note, velocity, place of the channel or 0, pattern, seconds, instrument
    {
        PadCall c; c.time = time; c.note = juce::roundToInt (juce::jlimit (0.0, 127.0, v[0])); c.velocity = (int) juce::jlimit (0.0, 127.0, v[1]); c.track = (int) juce::jlimit (0.0, 1000.0, v[2]) - 1; c.pattern = (int) juce::jlimit (0.0, 11.0, v[3]); c.seconds = got > 4 ? (float) v[4] : -1.0f; c.inst = got > 5 ? (int) v[5] : -1; found.push_back (c); return rest;
    }
    if (got == 0 || ! (address == "/twinlane/pad" || address == "/twinlane/padoff")) return rest;
    PadCall c; c.time = time; c.pad = (int) juce::jlimit (0.0, 1000.0, v[0]) - 1; c.velocity = (int) juce::jlimit (0.0, 127.0, v[1]); c.track = (int) juce::jlimit (0.0, 1000.0, v[2]) - 1; c.on = address == "/twinlane/pad" && c.velocity > 0;
    if (c.pad >= 0 && c.pad < kPads) found.push_back (c);
    return rest;
}

// ---------------------------------------------------------------- one run of SuperCollider
struct CodeBridge::Session : CodeSource
{
    std::unique_ptr<ScServer> server; juce::DatagramSocket socket; Helper language; String key; double rate = 48000;
    std::atomic<int> langPort { 0 }, quant { 1 }; std::atomic<bool> quitting { false }, gone { false }; std::thread net, reader;
    std::mutex sendLock, textLock; juce::StringArray lines;
    struct Shot { juce::int64 time = 0; CodeClock clock; } shot; juce::SpinLock shotLock;
    PatternRack* patterns = nullptr; std::array<juce::uint32, PatternRack::kPats> heardBangs {};
    std::vector<int> order; juce::SpinLock orderLock; // track numbers as the user sees them
    std::array<PadCall, 512> calls; int numCalls = 0; juce::SpinLock callLock; // pads waiting for their time (as a signed number, OSC time is below zero until 2036)
    juce::int64 osc = 0; // audio thread: the time of the next block
    static constexpr int kNetBus = 15000; struct Net { SharedLink link; float otherwise = 0; bool first = true; std::atomic<bool> on { false }; float told = 0; bool everTold = false; }; std::array<Net, (size_t) Shared::kSize> nets; // the shared values: each has a control bus

    // Signals (see Signals.h). Each that SuperCollider names has two audio buses: what others fire comes in on one, what its own sounds fire goes out on the other.
    static constexpr int kSigIn = 960, kSigOut = 896; struct Sig { int id = -1; std::atomic<bool> on { false }, told { false }; std::atomic<float> value { 1 }; std::atomic<juce::uint32> count { 0 }; juce::uint32 sent = 0; float last = 0; }; std::array<Sig, 64> sigs; SignalEar ear; std::array<int, 64> earOf {};
    void signalsIn()
    {
        for (int k = 0; k < 64; ++k) if (auto& g = sigs[(size_t) k]; g.on) { if (std::find (ear.names.begin(), ear.names.end(), g.id) == ear.names.end() && ear.names.size() < 64) { earOf[ear.names.size()] = k; ear.names.push_back (g.id); } std::fill_n (server->audio (kSigIn + k), kBlock, 0.0f); server->touch (kSigIn + k); }
        ear.hear (this, 0, kBlock, [this] (int w, int at, float v) { const int k = earOf[(size_t) w]; server->audio (kSigIn + k)[at] = v; auto& g = sigs[(size_t) k]; g.value = v; ++g.count; });
    }
    void signalsOut() { for (int k = 0; k < 64; ++k) if (auto& g = sigs[(size_t) k]; g.on) { if (! server->wrote (kSigOut + k)) { g.last = 0; continue; } const auto* x = server->audio (kSigOut + k); for (int i = 0; i < kBlock; ++i) { if (x[i] > 0 && g.last <= 0) Signals::all().fire (g.id, 0, i, x[i], nullptr); g.last = x[i]; } } }

    void say (const String& s) { std::lock_guard<std::mutex> l (textLock); lines.add (s); if (lines.size() > 4000) lines.removeRange (0, 1000); }
    void send (const juce::MemoryBlock& m) { const int p = langPort; if (p <= 0) return; std::lock_guard<std::mutex> l (sendLock); socket.write ("127.0.0.1", p, m.getData(), (int) m.getSize()); }

    ~Session() override
    {
        quitting = true; language.kill(); if (reader.joinable()) reader.join(); language.close_(); if (net.joinable()) net.join(); server.reset();
    }

    // Channel order: the server's outputs begin with the master, so plain SuperCollider code comes out there.
    static int slot (int channel) { return channel == kMaster ? 0 : channel + 1; }
    std::array<std::array<int, kPads>, kMaxInst> padNode {}; int nextNode = 1 << 25;
    void padOn (int offset, int track, int s, int pad, float level, float note, float pan) override
    {
        padOff (offset, s, pad, true); char name[40]; std::snprintf (name, sizeof name, "tl_pad_%d_%d", s, pad); const int id = nextNode++; if (nextNode >= (1 << 26) - 1) nextNode = 1 << 25; padNode[(size_t) s][(size_t) pad] = id; Packet p ("/s_new");
        p.s (name).i (id).i (0).i (0).s ("out").f ((float) (slot (track) * 2)).s ("freq").f (440 * std::pow (2.0f, (note - 69) / 12)).s ("amp").f (level * 0.6f).s ("tlamp").f (level * 0.6f).s ("tlpan").f (pan).s ("pan").f (pan).s ("gate").f (1); p.done(); server->perform (offset, p.d, p.n);
    }
    void padOff (int offset, int s, int pad, bool cut) override
    {
        auto& id = padNode[(size_t) s][(size_t) pad]; if (id == 0) return; Packet p (cut ? "/n_free" : "/n_set"); p.i (id); if (! cut) p.s ("gate").f (0); p.done(); server->perform (offset, p.d, p.n); if (cut) id = 0;
    }
    int run (const float* const* in, float* const* out, const float* const* live, const CodeClock& clock, PadHit* hits) override
    {
        // The audio's own clock, steered gently towards the computer's.
        const auto now = oscNow(), step = (juce::int64) (kBlock / rate * 4294967296.0);
        if (osc == 0 || std::abs ((double) (now - osc)) > 0.25 * 4294967296.0) osc = now; else osc += (juce::int64) ((double) (now - osc) * 0.002);
        { const juce::SpinLock::ScopedTryLockType l (shotLock); if (l.isLocked()) { shot.time = osc; shot.clock = clock; } }
        const float* i[kCodeChannels * 2 + 2]; float* o[kCodeChannels * 2]; i[0] = live[0]; i[1] = live[1];
        for (int c = 0; c < kCodeChannels; ++c) for (int k = 0; k < 2; ++k) { i[2 + slot (c) * 2 + k] = in[c * 2 + k]; o[slot (c) * 2 + k] = out[c * 2 + k]; }
        for (int k = 0; k < Shared::kSize; ++k) if (nets[(size_t) k].on) { auto& w = nets[(size_t) k]; auto& bus = server->controls()[kNetBus + k]; float v; if (std::exchange (w.first, false)) bus = Shared::all().get (w.link.slot, w.otherwise), w.link.last = bus, w.link.any = true; else if (w.link.news (v)) bus = v; }
        signalsIn(); server->run (i, o, osc, rate); signalsOut(); int n = 0; for (int k = 0; k < Shared::kSize; ++k) if (nets[(size_t) k].on) nets[(size_t) k].link.tell (server->controls()[kNetBus + k]);
        // A block early: a track passes through its code cells, which takes a block, and this keeps pads together with code clips.
        { const juce::SpinLock::ScopedTryLockType l (callLock); if (l.isLocked()) for (int k = 0; k < numCalls && n < kMaxHits / 2;) { const auto& c = calls[(size_t) k]; const bool atOnce = c.time == 0 || c.time == 1; if (! atOnce && c.time > osc + 2 * step - 1) { ++k; continue; } if (c.signal >= 0) { if (const auto& g = sigs[(size_t) c.signal]; g.on) Signals::all().fire (g.id, 0, atOnce ? 0 : std::max (0, (int) std::floor ((double) (c.time - osc) / 4294967296.0 * rate + 0.001)), c.seconds, nullptr); calls[(size_t) k] = calls[(size_t) --numCalls]; continue; } hits[n++] = { c.pattern >= 0 ? juce::jlimit (0, kBlock * 2, atOnce ? 0 : 4 + (int) ((double) (c.time - osc) / 4294967296.0 * rate)) /* these go the way of the grid's notes, which take that block as well */ : juce::jlimit (0, kBlock - 1, atOnce ? 0 : (int) ((double) (c.time - osc - step) / 4294967296.0 * rate)), c.pad, c.velocity, c.track, c.on, c.pattern, c.note, c.inst, c.seconds }; calls[(size_t) k] = calls[(size_t) --numCalls]; } }
        osc += step; return n;
    }

    void netLoop()
    {
        std::vector<char> buf (65536); juce::uint32 last = 0, seen = ~0u;
        while (! quitting)
        {
            if (socket.waitUntilReady (true, 4) == 1)
            {
                String host; int from = 0; const int n = socket.read (buf.data(), (int) buf.size(), false, host, from);
                if (n > 0)
                {
                    langPort = from; std::vector<PadCall> found; const auto rest = takePads (buf.data(), n, 0, found);
                    if (rest.getSize() > 0) server->send ((const char*) rest.getData(), (int) rest.getSize());
                    if (! found.empty()) { auto at = [this] (int t) { const juce::SpinLock::ScopedLockType o (orderLock); return t >= 0 && t < (int) order.size() ? order[(size_t) t] : -1; }; for (auto& c : found) if (c.pattern < 0 && c.signal < 0) c.track = at (c.track); const juce::SpinLock::ScopedLockType l (callLock); for (auto& c : found) if (numCalls < (int) calls.size()) calls[(size_t) numCalls++] = c; }
                }
            }
            if (patterns != nullptr) for (int k = 0; k < PatternRack::kPats; ++k) if (const auto now2 = patterns->noteBangs[(size_t) k].load(); std::exchange (heardBangs[(size_t) k], now2) != now2) { Osc m ("/tl/patbang"); m << key << k << 0.0; send (m.message()); }
            for (int k = 0; k < 64; ++k) if (auto& g = sigs[(size_t) k]; g.on) if (const auto now3 = g.count.load(); now3 != g.sent) { g.sent = now3; Osc m ("/tl/sig"); m << key << k << (double) g.value.load(); send (m.message()); }
            Shot s; { const juce::SpinLock::ScopedLockType l (shotLock); s = shot; }
            const auto ms = juce::Time::getMillisecondCounter(); if (s.time == 0 || (s.clock.epoch == seen && ms - last < 40)) continue;
            last = ms; seen = s.clock.epoch; Osc m ("/tl/clock"); m << key << (int) s.clock.epoch << (s.clock.running ? 1 : 0) << quant.load();
            for (int c = 0; c < kCodeChannels; ++c) if (const auto k = (size_t) c; s.clock.used[k]) m << (double) c << s.clock.beat[k] << s.clock.perSecond[k] << s.clock.start[k];
            send (m.at (s.time));
        }
    }
    void readLoop()
    {
        std::string part; char b[4096];
        for (int n; (n = language.read (b, sizeof b)) > 0;)
        {
            part.append (b, (size_t) n);
            for (size_t e; (e = part.find ('\n')) != std::string::npos; part.erase (0, e + 1)) say (String::fromUTF8 (part.data(), (int) e).trimCharactersAtEnd ("\r"));
        }
        gone = true;
    }
};

String codeBlockAt (const String& code, int line)
{
    const String t = code.replace ("\r\n", "\n"); std::vector<juce::juce_wchar> c; for (auto q = t.getCharPointer(); ! q.isEmpty(); ++q) c.push_back (*q);
    int depth = 0, row = 0, from = -1, fromRow = 0; const auto size = c.size();
    for (size_t i = 0; i < size; ++i)
    {
        const auto x = c[i]; const auto next = i + 1 < size ? c[i + 1] : 0;
        if (x == '\n') { ++row; continue; }
        if (x == '/' && next == '/') { while (i + 1 < size && c[i + 1] != '\n') ++i; continue; }
        if (x == '/' && next == '*') { for (i += 2; i < size && ! (c[i] == '*' && i + 1 < size && c[i + 1] == '/'); ++i) if (c[i] == '\n') ++row; ++i; continue; }
        if (x == '$') { ++i; continue; }
        if (x == '"' || x == '\'') { for (++i; i < size && c[i] != x; ++i) { if (c[i] == '\\') ++i; else if (c[i] == '\n') ++row; } continue; }
        if (x == '(' || x == '[' || x == '{') { if (depth == 0 && x == '(' && (i == 0 || c[i - 1] == '\n')) { from = (int) i; fromRow = row; } ++depth; }
        else if (x == ')' || x == ']' || x == '}') { depth = std::max (0, depth - 1); if (depth == 0 && from >= 0) { if (line >= fromRow && line <= row) { String o; for (int k = from; k <= (int) i; ++k) o += c[(size_t) k]; return o; } from = -1; } }
    }
    return {};
}
// The code to run with the cursor on a line: the ( block ) round it or the whole statement it is part of. On a comment or an empty line
// that is the next code below, or else the last above, so that there is always something to hear.
String codeToRun (const String& code, int line, int& from, int& to)
{
    const auto lines = juce::StringArray::fromLines (code); struct Part { int from, to; bool any; }; std::vector<Part> parts; int depth = 0; bool note = false; juce::juce_wchar quote = 0; Part now { 0, 0, false };
    for (int r = 0; r < lines.size(); ++r)
    {
        const auto& l = lines[r]; if (depth == 0 && quote == 0 && ! note && r > now.from && ! (now.any && l.trimStart().startsWithChar ('.'))) { parts.push_back (now); now = { r, r, false }; } now.to = r;
        const int n = l.length(); for (int i = 0; i < n; ++i)
        {
            const juce::juce_wchar x = l[i], next = i + 1 < n ? l[i + 1] : 0; if (note) { if (x == '*' && next == '/') { note = false; ++i; } continue; } if (quote) { if (x == '\\') ++i; else if (x == quote) quote = 0; continue; }
            if (x == '/' && next == '/') break; if (x == '/' && next == '*') { note = true; ++i; continue; } if (juce::CharacterFunctions::isWhitespace (x)) continue; now.any = true;
            if (x == '$') ++i; else if (x == '"' || x == '\'') quote = x; else if (x == '(' || x == '[' || x == '{') ++depth; else if (x == ')' || x == ']' || x == '}') depth = std::max (0, depth - 1);
        }
    }
    parts.push_back (now); const Part* use = nullptr;
    for (auto& q : parts) { if (! q.any) continue; if (line >= q.from && line <= q.to) { use = &q; break; } if (q.from > line) { use = &q; break; } use = &q; }
    if (use == nullptr) { from = to = line; return {}; }
    if (use == &parts.back() && (depth > 0 || quote) && line >= use->from && line <= use->to) { from = to = line; return lines[line]; } // a bracket is still open: only the line, as SuperCollider's own editor does
    from = use->from; to = use->to; if (const auto b = codeBlockAt (code, line >= from && line <= to ? line : from); b.isNotEmpty()) return b; return lines.joinIntoString ("\n", from, to - from + 1);
}

// ---------------------------------------------------------------- the bridge
File& CodeBridge::chosenLanguage() { static File f; return f; }
// Twinlane carries SuperCollider's language in itself (SuperCollider/Language.cmake). It is unpacked once, the first time it is needed.
static File builtInFolder() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("sclang-" + String (TWINLANE_SC_VERSION) + "-" + String::toHexString (LanguageData::sclang_zipSize)); }
File CodeBridge::builtInLanguage()
{
    static juce::CriticalSection one; const juce::ScopedLock sl (one); const auto root = builtInFolder(), done = root.getChildFile ("complete");
   #if JUCE_WINDOWS
    const auto exe = root.getChildFile ("sclang.exe");
   #else
    const auto exe = root.getChildFile ("sclang");
   #endif
    if (done.existsAsFile() && exe.existsAsFile()) return exe;
    static juce::InterProcessLock across ("TwinlaneUnpacksSclang"); const juce::InterProcessLock::ScopedLockType held (across); if (done.existsAsFile() && exe.existsAsFile()) return exe; // another Twinlane may be doing it at this moment
    root.deleteRecursively(); juce::MemoryInputStream in (LanguageData::sclang_zip, (size_t) LanguageData::sclang_zipSize, false); juce::ZipFile zip (in);
    if (zip.uncompressTo (root).failed() || ! exe.existsAsFile()) return {}; exe.setExecutePermission (true); done.create();
    for (auto& d : root.getParentDirectory().findChildFiles (File::findDirectories, false, "sclang-*")) if (d != root) d.deleteRecursively(); // the one from before an update
    return exe;
}
bool CodeBridge::isBuiltIn (const File& exe) { return exe.getParentDirectory() == builtInFolder(); }
File CodeBridge::findLanguage()
{
    if (chosenLanguage().existsAsFile()) return chosenLanguage(); if (onlyBuiltIn) return builtInLanguage();
   #if JUCE_WINDOWS
    juce::Array<File> found;
    for (auto* v : { "ProgramFiles", "ProgramW6432", "ProgramFiles(x86)", "LOCALAPPDATA", "USERPROFILE" })
        if (const auto p = juce::SystemStats::getEnvironmentVariable (v, {}); p.isNotEmpty())
            for (auto d : File (p).findChildFiles (File::findDirectories, false, "SuperCollider*")) if (d.getChildFile ("sclang.exe").existsAsFile()) found.add (d.getChildFile ("sclang.exe"));
    struct Newest { static int compareElements (const File& a, const File& b) { return b.getParentDirectory().getFileName().compareNatural (a.getParentDirectory().getFileName()); } } cmp; found.sort (cmp);
    return found.isEmpty() ? builtInLanguage() : found[0];
   #else
    for (auto* p : { "/usr/bin/sclang", "/usr/local/bin/sclang" }) if (File (p).existsAsFile()) return File (p);
    return builtInLanguage();
   #endif
}

// ---------------------------------------------------------------- the classes of sc3-plugins, whose generators are built into the engine
static std::set<String> classesIn (const String& code)
{
    std::set<String> found; bool block = false;
    for (auto line : juce::StringArray::fromLines (code))
    {
        if (block) { const int e = line.indexOf ("*/"); if (e < 0) continue; line = line.substring (e + 2); block = false; }
        if (const int b = line.indexOf ("/*"); b >= 0) { block = line.indexOf (b, "*/") < 0; line = line.substring (0, b); }
        auto t = line.getCharPointer(); if (! (*t >= 'A' && *t <= 'Z')) continue; // a class starts its line, by habit everywhere
        String name; while (juce::CharacterFunctions::isLetterOrDigit (*t) || *t == '_') name += juce::String::charToString (t.getAndAdvance());
        const auto rest = String (t).trimStart(); if (rest.isEmpty() || rest[0] == ':' || rest[0] == '{' || rest[0] == '[') found.insert (name);
    }
    return found;
}
static File userFolder()
{
   #if JUCE_WINDOWS
    return File (juce::SystemStats::getEnvironmentVariable ("LOCALAPPDATA", {})).getChildFile ("SuperCollider");
   #else
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile (".local/share/SuperCollider");
   #endif
}
static File userConfig()
{
   #if JUCE_WINDOWS
    return userFolder().getChildFile ("sclang_conf.yaml");
   #else
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile (".config/SuperCollider/sclang_conf.yaml");
   #endif
}
static juce::StringArray configList (const String& yaml, const String& key)
{
    juce::StringArray out; bool in = false;
    for (auto& l : juce::StringArray::fromLines (yaml)) { const auto t = l.trim(); if (t.startsWith (key + ":")) in = true; else if (in && t.startsWith ("- ")) out.add (t.substring (2).trim().unquoted()); else if (t.isNotEmpty()) in = false; }
    return out;
}
File quarkFolder() { return userFolder().getChildFile ("downloaded-quarks"); }
void useQuark (const File& folder, bool on) // switches it on in the user's settings, as Quarks.install does
{
    auto text = userConfig().loadFileAsString(); auto in = configList (text, "includePaths"); const auto path = folder.getFullPathName(); if (in.contains (path) == on) return; if (on) in.add (path); else in.removeString (path);
    juce::StringArray rest; bool skip = false; for (auto& l : juce::StringArray::fromLines (text)) { const auto t = l.trim(); if (t.startsWith ("includePaths:")) { skip = true; continue; } if (skip && (t.startsWith ("- ") || t == "[]" || t.isEmpty())) continue; skip = false; rest.add (l); }
    String y = in.isEmpty() ? "includePaths:\n    []\n" : "includePaths:\n"; for (auto& l : in) y << "    - '" << l.replace ("'", "''") << "'\n"; if (rest.joinIntoString ("").trim().isEmpty()) rest = { "excludePaths:", "    []", "postInlineWarnings: false", "" };
    userConfig().getParentDirectory().createDirectory(); userConfig().replaceWithText (y + rest.joinIntoString ("\n"), false, false, "\n");
}
// Unpacks what this SuperCollider does not have yet. A class that is defined twice stops the language from starting,
// so a file is left out when the user's own extensions, quarks or class library already hold one of its classes.
static File unpackPlugins (const File& exe)
{
    std::set<String> theirs; juce::StringArray places { userFolder().getChildFile ("Extensions").getFullPathName(), userFolder().getChildFile ("downloaded-quarks").getFullPathName(), exe.getSiblingFile ("SCClassLibrary").getFullPathName() };
   #if JUCE_WINDOWS
    if (! CodeBridge::isBuiltIn (exe)) places.add (juce::SystemStats::getEnvironmentVariable ("ProgramData", {}) + "\\SuperCollider\\Extensions");
   #else
    for (auto* d : { "/usr/share/SuperCollider", "/usr/local/share/SuperCollider" }) for (auto* k : { "/SCClassLibrary", "/Extensions" }) if (! CodeBridge::isBuiltIn (exe)) places.add (String (d) + k);
   #endif
    places.remove (1); for (auto& q : configList (userConfig().loadFileAsString(), "includePaths")) places.addIfNotAlreadyThere (q); // quarks count when they are switched on
    for (auto& d : places) if (File::isAbsolutePath (d)) for (const auto& f : juce::RangedDirectoryIterator (File (d), true, "*.sc", File::findFiles)) if (f.getFileSize() < 2000000) for (auto& c : classesIn (f.getFile().loadFileAsString())) theirs.insert (c);
    juce::MemoryInputStream in (BinaryData::plugins_zip, (size_t) BinaryData::plugins_zipSize, false); juce::ZipFile zip (in); juce::StringArray leave;
    for (int i = 0; i < zip.getNumEntries(); ++i) if (const auto n = zip.getEntry (i)->filename; n.endsWith (".sc")) { std::unique_ptr<juce::InputStream> f (zip.createStreamForEntry (i)); for (auto& c : classesIn (f->readEntireStreamAsString())) if (theirs.count (c)) { leave.add (n); break; } }
    const auto root = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("sc3-plugins-" + String::toHexString (BinaryData::plugins_zipSize) + "-" + String::toHexString (leave.joinIntoString ("|").hashCode())); const auto done = root.getChildFile ("complete");
    if (! done.existsAsFile()) { root.deleteRecursively(); for (int i = 0; i < zip.getNumEntries(); ++i) if (! leave.contains (zip.getEntry (i)->filename)) if (zip.uncompressEntry (i, root).failed()) return {}; done.create(); }
    ScServer::setSampleFolder ((root.getChildFile ("rawwaves").getFullPathName() + File::getSeparatorString()).toRawUTF8()); root.getChildFile ("classes/SystemOverwrites").createDirectory(); root.getChildFile ("classes/SystemOverwrites/TwinlaneRoute.sc").replaceWithData (BinaryData::TwinlaneRoute_sc, (size_t) BinaryData::TwinlaneRoute_scSize); return root.getChildFile ("classes");
}
// The user's settings for the language, plus our folder. Quarks installed from a terminal are written to this copy, so keepConfig takes them back.
static String configWith (const File& classes, const File& exe)
{
    const auto mine = userConfig().loadFileAsString(); String y = "includePaths:\n    - '" + classes.getFullPathName().replace ("'", "''") + "'\n"; for (auto& l : configList (mine, "includePaths")) y << "    - '" << l.replace ("'", "''") << "'\n";
    const bool own = CodeBridge::isBuiltIn (exe); // it must not take the classes of another SuperCollider, so it is told every folder
    if (own) { y << "    - '" << exe.getSiblingFile ("SCClassLibrary").getFullPathName().replace ("'", "''") << "'\n"; if (const auto e = userFolder().getChildFile ("Extensions"); e.isDirectory()) y << "    - '" << e.getFullPathName().replace ("'", "''") << "'\n"; }
    const auto ex = configList (mine, "excludePaths"); y << "excludePaths:" << (ex.isEmpty() ? " []\n" : "\n"); for (auto& l : ex) y << "    - '" << l.replace ("'", "''") << "'\n";
    for (auto& l : juce::StringArray::fromLines (mine)) if (l.startsWith ("postInlineWarnings:") || (! own && l.startsWith ("excludeDefaultPaths:"))) y << l << "\n";
    if (! y.contains ("postInlineWarnings:")) y << "postInlineWarnings: false\n"; if (own) y << "excludeDefaultPaths: true\n"; return y;
}
void CodeBridge::keepConfig()
{
    if (config == File() || ! config.existsAsFile() || config.getLastModificationTime() == configTime) return; configTime = config.getLastModificationTime(); const auto now = config.loadFileAsString(); juce::StringArray kept;
    for (auto& l : juce::StringArray::fromLines (now)) if (! (l.contains ("Twinlane") && (l.contains ("sc3-plugins-") || l.contains ("sclang-"))) && ! (isBuiltIn (findLanguage()) && (l.startsWith ("excludeDefaultPaths:") || l.contains (userFolder().getChildFile ("Extensions").getFullPathName())))) kept.add (l);
    auto text = kept.joinIntoString ("\n"); if (configList (text, "includePaths").isEmpty()) text = text.replace ("includePaths:\n", "includePaths:\n    []\n"); const auto old = userConfig().loadFileAsString();
    if (configList (text, "includePaths") == configList (old, "includePaths") && configList (text, "excludePaths") == configList (old, "excludePaths")) return;
    userConfig().getParentDirectory().createDirectory(); if (userConfig().replaceWithText (text, false, false, "\n")) line ("Your Quarks settings were saved. Restart SuperCollider here to use them");
}

void CodeBridge::start (double sampleRate)
{
    if (state == starting || state == ready) return;
    problem.clear(); const auto exe = findLanguage();
    if (! exe.existsAsFile()) { state = missing; problem = "SuperCollider was not found on this computer"; if (onChange) onChange(); return; }
    auto s = std::make_shared<Session>(); s->rate = rate = sampleRate; s->quant = quantBars; s->patterns = engine.patterns.get(); for (int k = 0; k < PatternRack::kPats; ++k) s->heardBangs[(size_t) k] = engine.patterns->noteBangs[(size_t) k]; patternSet.fill ({}); patternIs.fill (0); s->key = juce::Uuid().toString();
    auto* raw = s.get();
    if (s->socket.bindToPort (0, "127.0.0.1"))
        s->server = ScServer::create (sampleRate, kCodeChannels * 2 + 2, kCodeChannels * 2, [raw] (const char* d, int n) { raw->send (juce::MemoryBlock (d, (size_t) n)); }, {});
    folder = File::getSpecialLocation (File::tempDirectory).getChildFile ("Twinlane-" + s->key.substring (0, 12)); folder.createDirectory();
    const auto boot = folder.getChildFile ("twinlane.scd"); boot.replaceWithData (BinaryData::twinlane_scd, (size_t) BinaryData::twinlane_scdSize);
    int freePort = 57120; { juce::DatagramSocket probe; if (probe.bindToPort (0)) freePort = probe.getBoundPort(); } // Windows often keeps SuperCollider's usual 57120 for itself
    juce::StringPairArray env; env.set ("TWINLANE_PORT", String (s->socket.getBoundPort())); env.set ("TWINLANE_KEY", s->key); env.set ("QTWEBENGINE_DISABLE_SANDBOX", "1");
   #if ! JUCE_WINDOWS
    if (juce::SystemStats::getEnvironmentVariable ("DISPLAY", {}).isEmpty()) env.set ("QT_QPA_PLATFORM", "offscreen");
   #endif
    juce::StringArray args { "-D", "-u", String (freePort) }; config = File();
    if (withPlugins) if (const auto classes = unpackPlugins (exe); classes != File()) { config = folder.getChildFile ("sclang_conf.yaml"); config.replaceWithText (configWith (classes, exe), false, false, "\n"); configTime = config.getLastModificationTime(); args.addArray ({ "-l", config.getFullPathName() }); }
    args.add (boot.getFullPathName());
    if (! s->server || ! s->language.start (exe, args, env)) { state = failed; problem = "SuperCollider could not start"; if (onChange) onChange(); return; }
    s->net = std::thread ([raw] { raw->netLoop(); }); s->reader = std::thread ([raw] { raw->readLoop(); });
    session = s; engine.setCode (s); state = starting; startedAt = juce::Time::getMillisecondCounter(); line ("Starting SuperCollider: " + exe.getFullPathName()); if (onChange) onChange();
}
juce::Array<File> CodeBridge::helpFolders()
{
    juce::Array<File> out; const auto exe = findLanguage(); if (exe.existsAsFile()) out.add (exe.getSiblingFile ("HelpSource"));
   #if JUCE_WINDOWS
    out.add (File (juce::SystemStats::getEnvironmentVariable ("ProgramData", {})).getChildFile ("SuperCollider").getChildFile ("Extensions"));
   #else
    for (auto* d : { "/usr/share/SuperCollider", "/usr/local/share/SuperCollider" }) for (auto* k : { "/HelpSource", "/Extensions" }) out.add (File (String (d) + k));
   #endif
    out.add (userFolder().getChildFile ("Extensions")); for (auto& q : configList (userConfig().loadFileAsString(), "includePaths")) if (File::isAbsolutePath (q)) out.add (File (q));
    const auto mine = exe.existsAsFile() ? unpackPlugins (exe) : File(); if (mine != File()) out.add (mine); return out;
}
void CodeBridge::shutdown()
{
    keepConfig(); engine.setCode (nullptr); if (session) { session->quitting = true; session->language.kill(); } session.reset(); sent.clear(); padCode.clear(); padErrors.clear(); if (folder != File()) folder.deleteRecursively(); folder = File();
    state = off; patternIs.fill (0); for (auto& o : ordered) o.clear(); loose.fill (false); for (auto& c : cells) c.fill (stopped);
}
File CodeBridge::write (const String& code) { auto f = folder.getChildFile ("c" + String (++fileCount % 64) + ".scd"); f.replaceWithText (tracksToCode (code), false, false, "\n"); return f; }
void CodeBridge::run (int c, int row, const String& code, bool armOnly)
{
    if (state != ready) return; errors[(size_t) c][(size_t) row].clear();
    Osc m ("/tl/run"); m << session->key << c << row << (armOnly ? 1 : 0) << write (code).getFullPathName().replaceCharacter ('\\', '/'); session->send (m.message());
}
void CodeBridge::stop (int c, int row) { cells[(size_t) c][(size_t) row] = stopped; if (state != ready) return; Osc m ("/tl/stop"); m << session->key << c << row; session->send (m.message()); }
void CodeBridge::setPattern (int id, int channel, int clock, double ratio, float every)
{
    if (state != ready) return; const String now = String (channel) + " " + String (clock) + " " + String (ratio, 6) + " " + String (every); auto& was = patternSet[(size_t) id]; if (now == was) return; was = now; Osc m ("/tl/patset"); m << session->key << id << channel << clock << ratio << (double) every; session->send (m.message());
}
void CodeBridge::runPattern (int id, const String& code, int how, bool bangToo) { if (state != ready) return; patternError[(size_t) id].clear(); patternIs[(size_t) id] = PatternRack::queued; Osc m ("/tl/patrun"); m << session->key << id << write (code).getFullPathName().replaceCharacter ('\\', '/') << how << (bangToo ? 1 : 0); session->send (m.message()); }
void CodeBridge::stopPattern (int id) { patternIs[(size_t) id] = PatternRack::stopped; if (state != ready) return; Osc m ("/tl/patstop"); m << session->key << id; session->send (m.message()); }
void CodeBridge::bangPattern (int id, float beats) { if (state != ready) return; Osc m ("/tl/patbang"); m << session->key << id << (double) beats; session->send (m.message()); }
void CodeBridge::makeReady (int c, int row, const String& code)
{
    if (state != ready) return; auto& was = readied[{ c, row }]; if (was == code) return; was = code; errors[(size_t) c][(size_t) row].clear();
    Osc m ("/tl/ready"); m << session->key << c << row << write (code).getFullPathName().replaceCharacter ('\\', '/'); session->send (m.message());
}
void CodeBridge::hush (bool clips, bool terminal)
{
    if (state != ready) { hushSent = 0; return; } const int want = (clips ? 1 : 0) | (terminal ? 2 : 0); if (want == hushSent || juce::Time::getMillisecondCounter() < hushAfter) return;
    for (int k = 0; k < 2; ++k) if (((want ^ hushSent) >> k) & 1) { Osc m ("/tl/hush"); m << session->key << k << ((want >> k) & 1); session->send (m.message()); } hushSent = want;
}
void CodeBridge::route (int c, int to) { auto& was = routed[(size_t) c]; if (state != ready || was == to) return; was = to; Osc m ("/tl/route"); m << session->key << c << to; session->send (m.message()); }
void CodeBridge::setOrder (int c, const std::vector<int>& blocks) { std::vector<int> v; for (int r : blocks) if (isFxRow (r)) v.push_back (r); auto& was = ordered[(size_t) c]; if (state != ready || was == v) return; was = v; Osc m ("/tl/order"); m << session->key << c; for (int r : v) m << r; session->send (m.message()); }
void CodeBridge::cue (juce::uint32 epoch, int c, int row, double beat) { if (state != ready) return; Osc m ("/tl/cue"); m << session->key << (int) epoch << c << row << beat; session->send (m.message()); }
// "Synth(\mykick)" or just "\mykick" on a pad means: the SynthDef of that name.
static String padText (const String& c) { String t; for (auto l : juce::StringArray::fromLines (c)) t << l.upToFirstOccurrenceOf ("//", false, false) << "\n"; t = t.trim().trimCharactersAtEnd ("; \n"); if (t.startsWith ("Synth")) { const auto r = t.substring (5).trimStart(); if (r.startsWithChar ('(')) t = r.substring (1).trimStart(); else return c; } if (! t.startsWithChar ('\\')) return c; const auto n = t.substring (1).initialSectionContainingOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"); const auto rest = t.substring (1 + n.length()).trimStart(); return n.isNotEmpty() && (rest.isEmpty() || rest[0] == ')' || rest[0] == ',') ? "\\" + n : c; }
void CodeBridge::sendPad (int slot, int pad, const String& code) { if (state != ready) return; padCode[{ slot, pad }] = code; padErrors.erase ({ slot, pad }); Osc m ("/tl/pad"); m << session->key << slot << pad << write (padText (code)).getFullPathName().replaceCharacter ('\\', '/'); session->send (m.message()); }
void CodeBridge::compileDef (int id, const String& code, const File& out) { if (state != ready) return; Osc m ("/tl/def"); m << session->key << id << write (code).getFullPathName().replaceCharacter ('\\', '/') << out.getFullPathName().replaceCharacter ('\\', '/'); session->send (m.message()); }
void CodeBridge::compilePatch (int id, const String& code, const File& out) { if (state != ready) return; Osc m ("/tl/patch"); m << session->key << id << write (code).getFullPathName().replaceCharacter ('\\', '/') << out.getFullPathName().replaceCharacter ('\\', '/'); session->send (m.message()); }
void CodeBridge::eval (const String& code, int channel) { if (state != ready) return; line (">  " + code.trim().replace ("\n", "\n   ")); Osc m ("/tl/eval"); m << session->key << write (code).getFullPathName().replaceCharacter ('\\', '/') << channel; session->send (m.message()); }

void CodeBridge::sendSamples (const Song& s)
{
    if (session) { const juce::SpinLock::ScopedLockType o (session->orderLock); session->order = s.layout; }
    if (state != ready) return; std::map<String, int> taken;
    for (auto& i : s.instruments)
    {
        if (! i || ! i->sample || i->sample->length() < 2) continue;
        String n; for (auto t = i->name.getCharPointer(); ! t.isEmpty(); ++t) n += juce::CharacterFunctions::isLetterOrDigit (*t) && *t < 128 ? String::charToString (*t) : String ("_");
        if (n.isEmpty() || ! juce::CharacterFunctions::isLetter (n[0])) n = "s" + n; n = n.substring (0, 1).toLowerCase() + n.substring (1, 60);
        if (const int k = ++taken[n]; k > 1) n << "_" << k;
        auto& was = sent[n]; File f = was.second;
        if (was.first != i.get())
        {
            bool have = false; for (auto& [k, v] : sent) if (k == n && v.second.existsAsFile() && v.second.getFileNameWithoutExtension().endsWith (String::toHexString ((juce::pointer_sized_int) i->sample.get()))) have = true;
            if (! have) { f = folder.getChildFile (n + "-" + String::toHexString ((juce::pointer_sized_int) i->sample.get()) + ".wav"); if (! writeWav (f, i->sample->audio, i->sample->rate)) continue; }
            was = { i.get(), f }; const double len = i->sample->length();
            Osc m ("/tl/sample"); m << session->key << n << f.getFullPathName().replaceCharacter ('\\', '/') << i->sample->length() << i->sample->rate << i->sample->audio.getNumChannels() << i->start * len << i->end * len; for (int x : i->slices) m << x;
            session->send (m.message());
        }
    }
}

void CodeBridge::line (const String& s)
{
    log << s << "\n"; if (s.contains ("A primitive was not bound") && ! toldWindows && isBuiltIn (findLanguage())) { toldWindows = true; log << "(This code uses a part that the SuperCollider inside Twinlane leaves out: windows and sliders of its own. For those, install the full SuperCollider, free, from supercollider.github.io. Twinlane then uses that one.)\n"; }
    if (log.length() > 60000) log = log.substring (log.length() - 40000).fromFirstOccurrenceOf ("\n", false, false); ++logCount; }
void CodeBridge::poll()
{
    if (! session) return; session->quant = quantBars; juce::StringArray in; { std::lock_guard<std::mutex> l (session->textLock); in.swapWith (session->lines); }
    bool changed = false, justReady = false, unusable = false;
    if (state == ready) for (int k = 0; k < Shared::kSize; ++k) if (auto& n = session->nets[(size_t) k]; n.on && Shared::all().known (n.link.slot)) if (const float v = Shared::all().get (n.link.slot); ! n.everTold || v != n.told) { n.told = v; n.everTold = true; Osc m ("/tl/net"); m << session->key << k << v; session->send (m.message()); } // for patterns, which read it in the language
    for (auto& s : in)
    {
        if (! s.startsWith ("@tl ")) { line (s); if (const auto q = s.trim(); q.startsWith ("line ") && q.contains (" char ")) place = q.fromFirstOccurrenceOf ("line ", false, false).upToFirstOccurrenceOf (" ", false, false); if (s.contains ("not been compiled successfully") || s.contains ("error parsing") || s.contains ("duplicate class")) unusable = true; continue; }
        const auto w = juce::StringArray::fromTokens (s, " ", ""); const auto what = w[1]; const int c = juce::jlimit (0, kCodeChannels - 1, w[2].getIntValue()), row = juce::jlimit (0, kCodeRows - 1, w[3].getIntValue()); const auto text = w.joinIntoString (" ", 4);
        if (what == "def" || what == "deferror") { if (onDef) onDef (w[2].getIntValue(), what == "def", text.startsWith ("Syntax") && place.isNotEmpty() ? text + ", line " + place : text); place = {}; if (what == "deferror") line ("ERROR in one of your synths: " + text); changed = true; continue; }
        if (what == "grid") { if (w[2] == "1") gridNotes.clear(); for (auto& q : juce::StringArray::fromTokens (text.fromFirstOccurrenceOf ("|", false, false), ";", "")) { const auto x = juce::StringArray::fromTokens (q, ",", ""); if (x.size() >= 4) gridNotes.push_back ({ x[0].getDoubleValue(), x[1].getDoubleValue(), x[2].getDoubleValue(), x[3].getDoubleValue() }); } if (w[3] == "1" && onGrid) onGrid (text.upToFirstOccurrenceOf ("|", false, false).trim(), gridNotes); continue; }
        if (what == "sig") { if (const int k = w[2].getIntValue(); k >= 0 && k < 64 && ! session->sigs[(size_t) k].on) { session->sigs[(size_t) k].id = Signals::all().find (text.trim().toRawUTF8()); session->sigs[(size_t) k].on = true; } continue; }
        if (what == "net") { if (const int k = w[2].getIntValue(); k >= 0 && k < Shared::kSize && ! session->nets[(size_t) k].on) { auto& n = session->nets[(size_t) k]; n.link.slot = Shared::all().find (text.trim().toRawUTF8()); n.otherwise = w[3].getFloatValue(); n.on = true; } continue; }
        if (what == "pattern") { const int id = juce::jlimit (0, PatternRack::kPats - 1, w[2].getIntValue()); patternIs[(size_t) id] = w[3].getIntValue(); if (w[3].getIntValue() == PatternRack::broken) { patternError[(size_t) id] = text; line ("ERROR in a pattern: " + text); } changed = true; continue; }
        if (what == "patbang") { if (onPatternBang) onPatternBang (juce::jlimit (0, PatternRack::kPats - 1, w[2].getIntValue())); continue; }
        if (what == "busy") { patterns = w[3].getIntValue() > 0; continue; }
        if (what == "names") { const auto names = File (text.trim()).loadFileAsString(); if (auto n = Symbols::read (names); n->classes.size() > 100) { Symbols::shared() = n; Symbols::cache().replaceWithText (names, false, false, "\n"); } changed = true; continue; }
        if (what == "padok" || what == "paderror") { const std::pair<int, int> at { w[2].getIntValue(), w[3].getIntValue() }; if (what == "padok") padErrors.erase (at); else { padErrors[at] = text; line ("ERROR in a pad: " + text); } changed = true; continue; }
        auto& cell = cells[(size_t) c]; changed = true;
        if (what == "ready") { state = ready; triedPlain = false; version = text; justReady = true; line ("SuperCollider " + text + " is ready"); }
        else if (what == "queued") cell[(size_t) row] = queued;
        else if (what == "armed") cell[(size_t) row] = armed;
        else if (what == "playing") { if (row < kClips) for (int r = 0; r < kClips; ++r) if (r != row && cell[(size_t) r] != broken) cell[(size_t) r] = stopped; cell[(size_t) row] = playing; }
        else if (what == "stopped") { if (w[3].getIntValue() < 0) { for (int r = 0; r < kClips; ++r) if (cell[(size_t) r] != broken) cell[(size_t) r] = stopped; } else cell[(size_t) row] = stopped; }
        else if (what == "cueready") { if (cell[(size_t) row] == broken) cell[(size_t) row] = stopped; }
        else if (what == "loose") { loose[(size_t) c] = true; for (int r = 0; r < kClips; ++r) if (cell[(size_t) r] != broken) cell[(size_t) r] = stopped; cell[(size_t) row] = playing; line ("This code plays by itself, not as a clip on the beat. Stop ends it, and whatever a terminal is playing"); }
        else if (what == "allstopped") { loose.fill (false); for (auto& x : cells) x.fill (stopped); hushSent = 0; hushAfter = juce::Time::getMillisecondCounter() + 300; }
        else if (what == "error") { if (text.startsWith ("A clip must end")) loose[(size_t) c] = true; cell[(size_t) row] = broken; errors[(size_t) c][(size_t) row] = text; line ("ERROR: " + text); }
    }
    if ((session->gone || unusable) && state == starting && withPlugins && ! triedPlain) { triedPlain = true; withPlugins = false; line ("Starting again without the extra sound generators' classes"); const double r = rate; shutdown(); start (r); withPlugins = true; return; }
    if (session->gone && state != failed) { state = failed; triedPlain = false; problem = "SuperCollider stopped. The log below says more"; line (problem); changed = true; for (auto& x : cells) x.fill (stopped); }
    if (state == starting && juce::Time::getMillisecondCounter() - startedAt > 90000) { state = failed; problem = "SuperCollider did not answer"; changed = true; }
    if ((++polls & 31) == 0) keepConfig(); if (justReady && onReady) onReady();
    if (changed && onChange) onChange();
}
} // namespace tl
