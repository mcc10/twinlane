#include "Guitar.h"
#include "ProjectIO.h"
namespace tl
{
using juce::String; using juce::File;
static const char* const kNetwork = "Mercy Suite guitar.bin"; // what it knows about guitars. Without it, it hears fewer notes
static constexpr double kMostSeconds = 600;

File GuitarEar::findMercy (const juce::Array<juce::PluginDescription>& known)
{
    juce::Array<File> all;
    for (auto& d : known) if (d.name == "Mercy Suite" || d.name == "Mercy Notes") all.addIfNotAlreadyThere (File (d.fileOrIdentifier));
   #if JUCE_WINDOWS
    for (auto* root : { "C:\\Program Files\\Common Files\\VST3", "C:\\VSTs", "C:\\VSTs\\Mercy Suite" }) all.addIfNotAlreadyThere (File (root).getChildFile ("Mercy Suite.vst3"));
    const String inside = "Contents\\x86_64-win\\Mercy Suite.vst3";
   #elif JUCE_ARM
    const String inside = "Contents/aarch64-linux/Mercy Suite.so";
   #else
    const String inside = "Contents/x86_64-linux/Mercy Suite.so";
   #endif
    File best; bool knows = false;
    for (auto f : all)
    {
        if (f.isDirectory()) f = f.getChildFile (inside); if (! f.existsAsFile()) continue;
        const bool k = f.getParentDirectory().getParentDirectory().getChildFile ("Resources").getChildFile (kNetwork).existsAsFile() || f.getSiblingFile (kNetwork).existsAsFile();
        if (best == File() || (k && ! knows) || (k == knows && f.getLastModificationTime() > best.getLastModificationTime())) { best = f; knows = k; }
    }
    return best;
}

void GuitarEar::listen (HeardTake t, const File& mercy)
{
    { const juce::ScopedLock l (lock); jobs.push_back ({ std::move (t), mercy }); ++left; } startThread(); notify();
}
bool GuitarEar::collect (HeardTake& t)
{
    const juce::ScopedLock l (lock); if (done.empty()) return false; t = std::move (done.front()); done.erase (done.begin()); return true;
}
void GuitarEar::run()
{
    while (! threadShouldExit())
    {
        Job j; { const juce::ScopedLock l (lock); if (! jobs.empty()) { j = std::move (jobs.front()); jobs.erase (jobs.begin()); } }
        if (j.take.sound == nullptr) { wait (500); continue; }
        hear (j.take, j.mercy); const juce::ScopedLock l (lock); done.push_back (std::move (j.take)); --left;
    }
}

std::vector<HeardNote> GuitarEar::read (const String& reply, String& problem)
{
    std::vector<HeardNote> v; auto lines = juce::StringArray::fromLines (reply);
    if (! lines[0].startsWith ("ok")) { problem = lines[0].fromFirstOccurrenceOf ("error ", false, false).trim(); if (problem.isEmpty()) problem = "Mercy Suite gave an answer that makes no sense."; return v; }
    for (int i = 1; i < lines.size(); ++i)
    {
        const auto w = juce::StringArray::fromTokens (lines[i], " ", ""); if (w.size() < 3) continue;
        HeardNote n { w[0].getDoubleValue(), w[1].getDoubleValue(), w[2].getIntValue() }; if (n.to > n.from && n.pitch > 0 && n.pitch < 120) v.push_back (n);
    }
    std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.from < b.from; }); return v;
}

void GuitarEar::loudness (std::vector<HeardNote>& v, const juce::AudioBuffer<float>& a, double rate)
{
    std::vector<float> peak; float most = 0;
    for (auto& n : v)
    {
        const int from = juce::jlimit (0, a.getNumSamples(), (int) ((n.from - 0.01) * rate)), len = std::min (a.getNumSamples() - from, (int) (0.08 * rate));
        peak.push_back (len > 0 ? a.getMagnitude (from, len) : 0.0f); most = std::max (most, peak.back());
    }
    for (size_t i = 0; i < v.size(); ++i) v[i].vel = most > 0 ? juce::jlimit (30, 127, juce::roundToInt (120 * std::sqrt (peak[i] / most))) : 100;
}

void GuitarEar::hear (HeardTake& t, const File& mercy)
{
    if (! mercy.existsAsFile()) { t.problem = "Mercy Suite was not found."; return; }
    const auto folder = File::getSpecialLocation (File::tempDirectory).getChildFile ("Twinlane notes " + String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    if (! folder.createDirectory()) { t.problem = "There is no room for temporary files."; return; }
    struct Tidy { File f; ~Tidy() { f.deleteRecursively(); } } tidy { folder };
    const auto sound = folder.getChildFile ("sound.wav"), request = folder.getChildFile ("request.txt"), reply = folder.getChildFile ("reply.txt");
    // One channel, and loud enough to be judged like any other guitar.
    const auto& a = t.sound->audio; const double rate = t.sound->rate; const int n = std::min (a.getNumSamples(), (int) (kMostSeconds * rate)); juce::AudioBuffer<float> mono (1, n); mono.clear();
    for (int c = 0; c < a.getNumChannels(); ++c) mono.addFrom (0, 0, a, c, 0, n, 1.0f / (float) a.getNumChannels());
    const float top = mono.getMagnitude (0, n); if (top < 0.0005f) return; // silence: no notes, and nothing wrong
    mono.applyGain (std::min (40.0f, 0.5f / top)); if (! writeWav (sound, mono, rate)) { t.problem = "The recording could not be handed over."; return; }
    // The tempo and the strings only matter for the tab, which is not used here.
    request.replaceWithText ("sound=" + sound.getFullPathName() + "\ntab=" + folder.getChildFile ("tab.musicxml").getFullPathName() + "\nreply=" + reply.getFullPathName() + "\nstrings=40 45 50 55 59 64\ntempo=120\ncount=4\nunit=4\nbeat=0\n", false, false, "\n");
   #if JUCE_WINDOWS
    juce::ChildProcess p; if (! p.start ("rundll32.exe \"" + mercy.getFullPathName() + "\",make_tab " + request.getFullPathName(), 0)) { t.problem = "Mercy Suite could not be started."; return; }
    const auto until = juce::Time::getMillisecondCounter() + 30000 + (juce::uint32) (n / rate * 4000);
    while (! reply.existsAsFile())
    {
        if (threadShouldExit() || juce::Time::getMillisecondCounter() > until) { p.kill(); t.problem = "Mercy Suite took too long."; return; }
        if (! p.isRunning()) { wait (300); if (! reply.existsAsFile()) { t.problem = "Mercy Suite stopped without an answer."; return; } break; }
        wait (50);
    }
   #else
    juce::DynamicLibrary lib; if (! lib.open (mercy.getFullPathName())) { t.problem = "Mercy Suite could not be opened."; return; }
    if (auto* f = reinterpret_cast<void (*) (void*, void*, const char*, int)> (lib.getFunction ("make_tab"))) f (nullptr, nullptr, request.getFullPathName().toRawUTF8(), 0);
   #endif
    t.notes = read (reply.loadFileAsString(), t.problem); loudness (t.notes, mono, rate);
}

Written writeHeard (PatternTrack& pt, int lines, const HeardTake& t)
{
    Written w; struct At { double from, to; const HeardNote* n; }; std::vector<At> v; const double rate = t.sound->rate;
    for (auto& c : pt.clips)
    {
        if (c.sample != t.sound) continue; const int a = std::max (0, (int) std::floor (c.startLine)), b = std::min (lines, (int) std::ceil (c.endLine()));
        for (int l = a; l < b; ++l) for (int k = 0; k < kCols; ++k) { auto& x = pt.cell (l, k); const float speed = x.step.speed; x = {}; x.step.speed = speed; }
        for (auto& n : t.notes)
        {
            // A note counts for the piece its attack is in. One found a hair before the start belongs to the first line.
            const double f = std::max (n.from * rate, c.offset < rate * 0.02 ? (double) c.offset : 0.0); if (f < c.offset || f >= c.offset + c.length) continue;
            const double from = std::max (0.0, c.lineAt (f)), to = std::min (c.endLine(), c.lineAt (std::min (n.to * rate, (double) c.offset + c.length))); if (from < lines) v.push_back ({ from, to, &n });
        }
    }
    std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.from < b.from; });
    std::array<double, kCols> busy; busy.fill (-1); std::array<int, kCols> last; last.fill (-1); // until when each column sounds, and its last line
    for (auto& x : v)
    {
        int line = (int) x.from, delay = juce::roundToInt ((x.from - line) * 256); if (delay > 255) { delay = 0; ++line; } if (line >= lines) continue;
        // Strings ring over each other, so a note goes where nothing sounds any more; failing that, where it cuts off the least.
        int col = -1; for (int k = 0; k < kCols && col < 0; ++k) if (last[(size_t) k] < line && busy[(size_t) k] <= x.from + 0.25) col = k;
        if (col < 0) for (int k = 0; k < kCols; ++k) if (last[(size_t) k] < line && (col < 0 || busy[(size_t) k] < busy[(size_t) col])) col = k;
        if (col < 0) continue; auto& c = pt.cell (line, col); c.note = x.n->pitch; c.inst = t.inst; c.vol = x.n->vel; c.delay = delay; c.step.len = (float) std::max (0.1, x.to - x.from);
        busy[(size_t) col] = x.to; last[(size_t) col] = line; ++w.notes; w.cols = std::max (w.cols, col + 1);
    }
    return w;
}
} // namespace tl
