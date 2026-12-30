#include "AddOns.h"
#include "Font.h"
#include "Editor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
using juce::String; using juce::File; using juce::StringArray; using juce::int64; using juce::uint32;


namespace tl
{
void useQuark (const File& folder, bool on); File quarkFolder(); // Code.cpp
const std::vector<AddOn>& AddOns::all()
{
    // Each address names one exact state of its project, so what arrives is what was tested here.
    static const std::vector<AddOn> v {
        { AddOn::font, "musescore-small", "General MIDI set, small", "128 instruments and drum kits in one SoundFont: MuseScore General", "MIT", "https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/MuseScore_General.sf3", 36, 36 },
        { AddOn::font, "musescore", "General MIDI set, uncompressed", "The same instruments. Loads faster and takes more room", "MIT", "https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/MuseScore_General.sf2", 208, 208 },
        { AddOn::sounds, "vsco2", "Orchestra", "Strings, brass, woodwinds, percussion, harp, organ and piano: VSCO 2 Community Edition", "CC0, no conditions", "https://codeload.github.com/sgossner/VSCO-2-CE/zip/6dd651d55dde97fd4028699be9d4481f26917891", 2298, 860, "Miscellania Raw|VSCO 1 Percussion" },
        { AddOn::sounds, "vcsl", "Instruments of the world", "Kalimba, mbira, balafon, dan tranh, didgeridoo, ocarinas, recorders, saxophones, harpsichords, pianos, bells, gongs and drums: VCSL", "CC0, no conditions", "https://codeload.github.com/sgossner/VCSL/zip/1c8769679c4bda22cd7d8f493dc4c248623b1ceb", 4048, 2100, "Assets|Scripts", "Chordophones/Zithers/Harpsichord, Italian/Psaltery, Bowed and Plucked/", "Chordophones/Zithers/Psaltery, Bowed and Plucked/" },
        { AddOn::quark, "Bjorklund", "Bjorklund", "Euclidean rhythms", "none stated", "https://codeload.github.com/supercollider-quarks/Bjorklund/zip/6b56cdb1ef37849bd6b04cb59bd16e85b2a09070", 1, 1 },
        { AddOn::quark, "miSCellaneous_lib", "miSCellaneous", "Patterns for effects and granulation, wave folding, sieves, by Daniel Mayer", "GPL 2", "https://codeload.github.com/dkmayer/miSCellaneous_lib/zip/1e141ff8364b9cba66479e458e6eaca325118967", 5, 10 },
        { AddOn::quark, "ddwPatterns", "ddwPatterns", "More pattern classes, by James Harkins", "GPL", "https://codeload.github.com/jamshark70/ddwPatterns/zip/80a8d5e5dd1ff02bc8da3ee34de89d35f4d8d2fe", 1, 1 },
        { AddOn::quark, "JITLibExtensions", "JITLibExtensions", "Extras for live coding with Ndef and Tdef", "GPL 2", "https://codeload.github.com/supercollider-quarks/JITLibExtensions/zip/8938ef230e809d51a5394b1b8fa9277eaa3641c5", 1, 1 },
        { AddOn::quark, "Vowel", "Vowel", "Formants of sung vowels", "LGPL 2.1", "https://codeload.github.com/supercollider-quarks/Vowel/zip/ab59caa870201ecf2604b3efdd2196e21a8b5446", 2, 3 },
        { AddOn::quark, "MathLib", "MathLib", "Mathematics: matrices, statistics, number series", "GPL 3", "https://codeload.github.com/supercollider-quarks/MathLib/zip/c539982578da73ad29ea291ddb82babd9465df12", 1, 1 } };
    return v;
}
static const char* const kList = "twinlane instruments.txt"; // written last: it says that everything is there, and names the instruments
File AddOns::folder() { const auto s = settings().getValue ("addOnFolder"); return File::isAbsolutePath (s) ? File (s) : File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Twinlane").getChildFile ("Add-ons"); }
void AddOns::setFolder (const File& f) { settings().setValue ("addOnFolder", f.getFullPathName()); }
File AddOns::folderOf (const AddOn& a) { return (a.kind == AddOn::quark ? quarkFolder() : folder()).getChildFile (a.id); }
bool AddOns::has (const AddOn& a) { return folderOf (a).getChildFile (kList).existsAsFile(); }
bool AddOns::begun (const AddOn& a) { return folderOf (a).isDirectory(); }
std::function<std::unique_ptr<juce::InputStream> (const String&)>& AddOns::opener()
{
    static std::function<std::unique_ptr<juce::InputStream> (const String&)> f = [] (const String& address) -> std::unique_ptr<juce::InputStream>
    {
        int status = 0; auto in = juce::URL (address).createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (30000).withNumRedirectsToFollow (5).withStatusCode (&status)); if (status != 0 && status != 200) return {}; return in;
    };
    return f;
}

namespace
{
uint32 crcOf (const void* data, size_t n) { static const auto t = [] { std::array<uint32, 256> a {}; for (uint32 i = 0; i < 256; ++i) { auto c = i; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; a[i] = c; } return a; }(); uint32 c = 0xffffffffu; auto* b = static_cast<const juce::uint8*> (data); for (size_t i = 0; i < n; ++i) c = t[(c ^ b[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; }
bool put (const File& f, const void* data, size_t n) // whole or not at all
{
    if (f.getParentDirectory().createDirectory().failed()) return false; const auto part = f.getSiblingFile (f.getFileName() + ".part"); part.deleteFile(); { juce::FileOutputStream o (part); if (! o.openedOk() || (n > 0 && ! o.write (data, n))) return false; o.flush(); if (o.getStatus().failed()) return false; } return part.moveFileTo (f);
}
// A WAV as FLAC: the same sound to the last bit in about half the room. Those with a loop or a key written in them stay, for a FLAC would lose that.
bool putSmaller (const File& wav, const juce::MemoryBlock& m)
{
    juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (new juce::MemoryInputStream (m, false), true)); if (! r || r->usesFloatingPointData || (r->bitsPerSample != 16 && r->bitsPerSample != 24) || r->numChannels > 2 || r->lengthInSamples < 64 || r->metadataValues.containsKey ("MidiUnityNote")) return put (wav, m.getData(), m.getSize());
    juce::MemoryBlock out; { juce::FlacAudioFormat f; auto o = std::make_unique<juce::MemoryOutputStream> (out, false); std::unique_ptr<juce::AudioFormatWriter> x (f.createWriterFor (o.get(), r->sampleRate, r->numChannels, (int) r->bitsPerSample, {}, 5)); if (! x) return put (wav, m.getData(), m.getSize()); o.release(); if (! x->writeFromAudioReader (*r, 0, r->lengthInSamples)) return put (wav, m.getData(), m.getSize()); }
    if (out.getSize() == 0 || out.getSize() >= m.getSize()) return put (wav, m.getData(), m.getSize()); return put (wav.withFileExtension ("flac"), out.getData(), out.getSize());
}
struct Hands // a few threads that write files; the download waits when they fall behind
{
    std::mutex lock; std::condition_variable more, room; std::deque<std::pair<std::function<bool()>, size_t>> jobs; size_t waiting = 0; bool over = false; std::atomic<bool> bad { false }; std::vector<std::thread> threads;
    Hands() { for (int i = 0, n = juce::jlimit (1, 6, juce::SystemStats::getNumCpus() - 1); i < n; ++i) threads.emplace_back ([this] { for (;;) { std::pair<std::function<bool()>, size_t> j; { std::unique_lock l (lock); more.wait (l, [this] { return over || ! jobs.empty(); }); if (jobs.empty()) return; j = std::move (jobs.front()); jobs.pop_front(); } try { if (! bad && ! j.first()) bad = true; } catch (const std::bad_alloc&) { bad = true; } j.first = nullptr; { const std::lock_guard l (lock); waiting -= j.second; } room.notify_all(); } }); }
    void add (std::function<bool()> f, size_t bytes) { { std::unique_lock l (lock); room.wait (l, [this] { return waiting < 200000000; }); waiting += bytes; jobs.push_back ({ std::move (f), bytes }); } more.notify_one(); }
    void finish() { { const std::lock_guard l (lock); over = true; } more.notify_all(); for (auto& t : threads) if (t.joinable()) t.join(); }
    ~Hands() { finish(); }
};
struct Pull // reads exactly so many bytes, from a stream that gives them as they come
{
    juce::InputStream& in; const AddOns::Progress& progress; String now; int64 got = 0; juce::HeapBlock<char> b { 1 << 16 }; int have = 0, at = 0; bool stopped = false; juce::uint32 told = 0;
    bool take (void* to, size_t n) { auto* d = static_cast<char*> (to); while (n > 0) { if (at == have) { have = in.read (b, 1 << 16); at = 0; if (have <= 0) { have = 0; return false; } got += have; if (const auto t = juce::Time::getMillisecondCounter(); t - told > 100) { told = t; if (! progress (got, now)) { stopped = true; return false; } } } const auto k = std::min (n, (size_t) (have - at)); std::memcpy (d, b + at, k); d += k; at += (int) k; n -= k; } return true; }
};
}

String AddOns::unzip (juce::InputStream& in, const File& to, const AddOn& a, const Progress& progress)
{
    Pull p { in, progress }; const auto leave = StringArray::fromTokens (a.leaveOut, "|", ""); const String full ("The disk is full, or it cannot be written to: " + to.getFullPathName()), broke ("The download broke off. Press Install again: what has arrived is not unpacked twice"); int files = 0; Hands hands;
    for (;;)
    {
        juce::uint8 h[30]; if (! p.take (h, 4)) return p.stopped ? "Stopped" : broke; auto u32 = [&h] (int i) { return juce::ByteOrder::littleEndianInt (h + i); }; auto u16 = [&h] (int i) { return juce::ByteOrder::littleEndianShort (h + i); };
        if (u32 (0) == 0x02014b50 || u32 (0) == 0x06054b50) break; if (u32 (0) != 0x04034b50) return "The download is not what it should be"; if (! p.take (h + 4, 26)) return p.stopped ? "Stopped" : broke;
        const int flags = u16 (6), method = u16 (8); const auto crc = u32 (14), packed = u32 (18), size = u32 (22); if ((flags & 9) != 0 || (method != 0 && method != 8) || packed > (1u << 30) || size > (1u << 30)) return "The download is packed in a way that Twinlane does not know";
        juce::HeapBlock<char> n (u16 (26) + 1, true); juce::MemoryBlock skip (u16 (28)); if (! p.take (n, u16 (26)) || ! p.take (skip.getData(), skip.getSize())) return p.stopped ? "Stopped" : broke;
        auto path = String::fromUTF8 (n, u16 (26)).replaceCharacter ('\\', '/').fromFirstOccurrenceOf ("/", false, false); if (*a.moveFrom != 0 && path.startsWith (a.moveFrom)) path = a.moveTo + path.substring ((int) String (a.moveFrom).length()); // the first folder is the name of the project
        juce::MemoryBlock data (packed); if (! p.take (data.getData(), packed)) return p.stopped ? "Stopped" : broke; if (path.isEmpty() || path.endsWithChar ('/')) continue;
        if (StringArray::fromTokens (path, "/", "").contains ("..") || path.containsAnyOf (":*?\"<>|") || path.startsWithChar ('/')) return "The download is not what it should be"; if (leave.contains (path.upToFirstOccurrenceOf ("/", false, false)) || path.startsWith (".git")) continue;
        const auto f = to.getChildFile (path); p.now = path.fromLastOccurrenceOf ("/", false, false); ++files; if (f.existsAsFile() || (f.hasFileExtension ("wav") && f.withFileExtension ("flac").existsAsFile())) continue;
        const bool wav = a.kind == AddOn::sounds && f.hasFileExtension ("wav"); if (hands.bad) return full;
        hands.add ([f, wav, method, size, crc, data = std::make_shared<juce::MemoryBlock> (std::move (data))]
        {
            juce::MemoryBlock out; if (method == 0) out = std::move (*data); else { juce::GZIPDecompressorInputStream z (new juce::MemoryInputStream (*data, false), true, juce::GZIPDecompressorInputStream::deflateFormat, (int64) size); out.setSize (size); size_t at = 0; while (at < size) { const int k = z.read (static_cast<char*> (out.getData()) + at, (int) (size - at)); if (k <= 0) break; at += (size_t) k; } if (at != size) return false; }
            return out.getSize() == size && crcOf (out.getData(), out.getSize()) == crc && (wav ? putSmaller (f, out) : put (f, out.getData(), out.getSize()));
        }, (size_t) packed + size);
    }
    if (files == 0) return "The download is empty"; if (! progress (p.got, "Finishing")) return "Stopped"; hands.finish(); return hands.bad ? full : String();
}

// ---------------------------------------------------------------- the names of the instruments
static String plain (String s) // ViolinEnsSusVib, as in the orchestra: Violins, sustained, vibrato
{
    if (s.containsChar (' ')) return s.replace (" - ", ", "); String out; for (auto* solo : { "SViolin", "SViola", "SCello", "SBass", "SContrabass" }) if (s.startsWith (solo)) { out = "Solo "; s = s.substring (1); break; } s = s.replace ("FHorn", "FrenchHorn"); for (int i = 0; i < s.length(); ++i) { const auto c = s[i]; if (i > 0 && juce::CharacterFunctions::isUpperCase (c) && ! juce::CharacterFunctions::isUpperCase (s[i - 1]) && s[i - 1] != '-') out << ' '; out << String::charToString (c == '-' ? ' ' : c); }
    static const std::pair<const char*, const char*> words[] = { { "Ens", "section" }, { "Sus", "sustained" }, { "Vib", "vibrato" }, { "Stac", "short" }, { "Spic", "spiccato" }, { "Pizz", "plucked" }, { "Trem", "tremolo" }, { "Mute", "muted" } }; StringArray w; w.addTokens (out, " ", ""); for (auto& x : w) for (auto& [a, b] : words) if (x == a) x = b; return w.joinIntoString (" ");
}
static StringArray listOf (const AddOn& a, const File& dir)
{
    StringArray lines; auto files = dir.findChildFiles (File::findFiles, true, kFonts); files.sort();
    for (auto& f : files)
    {
        const auto path = f.getRelativePathFrom (dir).replaceCharacter ('\\', '/'), name = f.getFileNameWithoutExtension(); if (name.endsWith ("-KS") || name.endsWith ("Keyswitch")) continue; // each way of playing has a file of its own
        String group = path.containsChar ('/') ? path.upToFirstOccurrenceOf ("/", false, false) : a.kind == AddOn::sounds ? f.loadFileAsString().fromFirstOccurrenceOf ("default_path=", false, false).upToFirstOccurrenceOf ("\n", false, false).trim().replaceCharacter ('\\', '/').upToFirstOccurrenceOf ("/", false, false) : String();
        static const std::pair<const char*, const char*> kinds[] = { { "Aerophones", "Winds" }, { "Chordophones", "Strings and keyboards" }, { "Idiophones", "Bells, mallets and shakers" }, { "Membranophones", "Drums" }, { "Electrophones", "Electronic" } }; for (auto& [x, y] : kinds) if (group == x) group = y;
        lines.add ((group.isEmpty() ? String ("Other") : group) + "|" + (a.kind == AddOn::font ? String (a.name) : plain (name)) + "|" + path);
    }
    lines.sort (true); return lines;
}
std::vector<AddOns::Sound> AddOns::soundsOf (const AddOn& a)
{
    std::vector<Sound> v; const auto dir = folderOf (a); for (auto& l : StringArray::fromLines (dir.getChildFile (kList).loadFileAsString())) { const auto t = StringArray::fromTokens (l, "|", ""); if (t.size() == 3 && ! t[2].contains ("..")) v.push_back ({ t[0], t[1], dir.getChildFile (t[2]) }); } return v;
}
String AddOns::install (const AddOn& a, const Progress& progress)
{
    const auto dir = folderOf (a); const bool fresh = ! dir.isDirectory(); if (dir.createDirectory().failed()) return "The folder cannot be made: " + dir.getFullPathName();
    if (const auto free = dir.getBytesFreeOnVolume(); fresh && free > 0 && free < (int64) a.onDisk * 1100000) { dir.deleteFile(); return "There is not enough room on that disk"; }
    auto in = opener() (a.address); if (! in) return "The download could not start. Is this computer online?"; String wrong;
    if (a.kind == AddOn::font)
    {
        const auto f = dir.getChildFile (String (a.address).fromLastOccurrenceOf ("/", false, false)), part = f.getSiblingFile (f.getFileName() + ".part"); part.deleteFile();
        { juce::FileOutputStream o (part); Pull p { *in, progress }; p.now = f.getFileName(); const auto all = in->getTotalLength(); int64 done = 0; juce::HeapBlock<char> b (1 << 16); if (! o.openedOk()) return "The disk cannot be written to: " + dir.getFullPathName(); for (;;) { const auto n = all > 0 ? (size_t) std::min<int64> (1 << 16, all - done) : (size_t) 1; if (n == 0) break; if (! p.take (b, n)) { if (p.stopped) return "Stopped"; if (all > 0) return "The download broke off. Please try again"; break; } if (! o.write (b, n)) return "The disk is full"; done += (int64) n; } }
        if (fontPresets (part.moveFileTo (f) ? f : part, wrong).empty()) { f.deleteFile(); part.deleteFile(); return "The download broke off. Please try again"; } wrong = {};
    }
    else wrong = unzip (*in, dir, a, progress);
    if (wrong.isNotEmpty()) return wrong; if (a.kind != AddOn::quark) if (const auto l = listOf (a, dir); l.isEmpty()) return "There are no instruments in the download"; else { if (! dir.getChildFile (kList).replaceWithText (l.joinIntoString ("\n"))) return "The disk is full"; return {}; }
    if (dir.findChildFiles (File::findFiles, false, "*.quark").isEmpty()) return "The download is not what it should be"; if (! dir.getChildFile (kList).replaceWithText ("\n")) return "The disk is full"; return {};
}
String AddOns::remove (const AddOn& a)
{
    const auto dir = folderOf (a); if (! dir.isDirectory()) return {}; if (a.kind == AddOn::quark) useQuark (dir, false); dir.getChildFile (kList).deleteFile(); return dir.deleteRecursively() ? String() : "Some of its files are in use. Close the songs that play them, and try again"; // the list goes first: half an instrument is not offered
}

// ---------------------------------------------------------------- the download, which goes on when the window is closed
struct AddOnJob : juce::Thread, juce::ChangeBroadcaster, juce::DeletedAtShutdown
{
    JUCE_DECLARE_SINGLETON_INLINE (AddOnJob, false)
    AddOnJob() : Thread ("Twinlane add-ons") {} ~AddOnJob() override { stopThread (30000); clearSingletonInstance(); }
    void go (int k, bool out) { if (isThreadRunning()) return; which = k; removing = out; bytes = 0; stopping = false; { const juce::ScopedLock l (lock); now = {}; } wrong[(size_t) k] = {}; startThread(); sendChangeMessage(); }
    void run() override
    {
        const int k = which; const auto& a = AddOns::all()[(size_t) k]; String w; try { w = removing ? AddOns::remove (a) : AddOns::install (a, [this] (int64 n, const String& s) { bytes = n; { const juce::ScopedLock l (lock); now = s; } sendChangeMessage(); return ! threadShouldExit() && ! stopping; }); } catch (const std::bad_alloc&) { w = "There is not enough memory"; }
        if (! removing && w.isEmpty() && a.kind == AddOn::quark) useQuark (AddOns::folderOf (a), true); { const juce::ScopedLock l (lock); wrong[(size_t) k] = w; } which = -1; sendChangeMessage();
    }
    std::atomic<int> which { -1 }; std::atomic<bool> removing { false }, stopping { false }; std::atomic<int64> bytes { 0 }; juce::CriticalSection lock; String now; std::array<String, 32> wrong;
};

static String big (double mb) { return mb >= 1000 ? String (mb / 1000, 1) + " GB" : String (juce::roundToInt (mb)) + " MB"; }
struct AddOnView : juce::Component, juce::ChangeListener
{
    struct Row : juce::Component
    {
        explicit Row (int i) : k (i), a (AddOns::all()[(size_t) i]) { addAndMakeVisible (act); act.onClick = [this] { press(); }; refresh(); }
        void press()
        {
            auto& j = *AddOnJob::getInstance(); if (j.which == k) { if (! j.removing) j.stopping = true; return; } if (j.isThreadRunning()) return; if (! AddOns::has (a)) return j.go (k, false);
            juce::PopupMenu m; m.addSectionHeader ("Songs that use it will be silent there"); m.addItem ("Remove " + String (a.name), [i = k] { AddOnJob::getInstance()->go (i, true); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (act));
        }
        void refresh()
        {
            auto& j = *AddOnJob::getInstance(); const bool mine = j.which == k, busy = j.which >= 0, has = AddOns::has (a); act.setButtonText (mine ? (j.removing ? "Removing" : j.stopping ? "Stopping" : "Stop") : has ? "Remove" : AddOns::begun (a) ? "Continue" : "Install"); act.setEnabled (mine ? ! j.removing && ! j.stopping : ! busy); part = -1; const juce::ScopedLock l (j.lock);
            if (mine && ! j.removing) { part = (float) juce::jlimit (0.0, 1.0, (double) j.bytes / 1.0e6 / a.megabytes); state = big ((double) j.bytes / 1.0e6) + " of " + big (a.megabytes) + "   " + j.now; bad = false; } else if (j.wrong[(size_t) k].isNotEmpty() && ! mine) { state = j.wrong[(size_t) k]; bad = state != "Stopped"; } else { bad = false; state = has ? String ("Installed. ") + (a.kind == AddOn::quark ? "Restart SuperCollider in Twinlane to use it" : "Find it under New on the Sound tab") : "Download " + (a.megabytes <= 1 ? String ("1 MB") : big (a.megabytes)) + (a.onDisk > 0 && a.onDisk == a.megabytes ? String() : ", takes about " + big (a.onDisk) + " on disk") + ".  License: " + a.license; }
            repaint();
        }
        void resized() override { act.setBounds (getLocalBounds().reduced (10).removeFromRight (96).withSizeKeepingCentre (96, 28)); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().reduced (0, 2); g.setColour (col::panel); g.fillRect (r); r = r.reduced (12, 6).withTrimmedRight (112); g.setColour (col::text); g.setFont (sans (15, true)); g.drawText (a.name, r.removeFromTop (20), juce::Justification::centredLeft); g.setFont (sans (13)); g.drawFittedText (a.what, r.removeFromTop (a.kind == AddOn::quark ? 17 : 33), juce::Justification::topLeft, 2, 1.0f);
            if (part >= 0) { auto b = r.removeFromBottom (4); g.setColour (col::bg); g.fillRect (b); g.setColour (col::now); g.fillRect (b.withWidth (juce::roundToInt ((float) b.getWidth() * part))); } g.setColour (bad ? col::rec : col::dim); g.setFont (sans (12)); g.drawText (state, r, juce::Justification::centredLeft);
        }
        int k; const AddOn& a; Btn act { "Install", col::now }; String state; bool bad = false; float part = -1;
    };
    struct List : juce::Component { void paint (juce::Graphics& g) override { g.setColour (col::dim); g.setFont (sans (13, true)); for (auto& [y, t] : heads) g.drawText (t, 4, y, getWidth(), 24, juce::Justification::centredLeft); } std::vector<std::pair<int, String>> heads; };
    AddOnView()
    {
        for (int i = 0; i < (int) AddOns::all().size(); ++i) list.addAndMakeVisible (rows.add (new Row (i))); port.setViewedComponent (&list, false); port.setScrollBarsShown (true, false); addAndMakeVisible (port); addAndMakeVisible (where); where.onClick = [this] { choose(); }; AddOnJob::getInstance()->addChangeListener (this);
    }
    ~AddOnView() override { if (auto* j = AddOnJob::getInstanceWithoutCreating()) j->removeChangeListener (this); }
    void choose()
    {
        if (AddOnJob::getInstance()->which >= 0) return tell ("Add-ons", "Wait until the download is done."); chooser = std::make_unique<juce::FileChooser> ("Where should the sounds go?", AddOns::folder()); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { if (const auto d = c.getResult(); d.isDirectory()) { AddOns::setFolder (d); for (auto* r : rows) r->refresh(); repaint(); } });
    }
    void changeListenerCallback (juce::ChangeBroadcaster*) override { for (auto* r : rows) r->refresh(); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12); auto foot = r.removeFromBottom (30); where.setBounds (foot.removeFromRight (150)); text = foot.withTrimmedRight (10); r.removeFromBottom (8); port.setBounds (r); const int w = r.getWidth() - 14; int y = 0, kind = -1; list.heads.clear();
        for (auto* x : rows) { const int k = x->a.kind == AddOn::quark; if (k != kind) { kind = k; list.heads.push_back ({ y, k ? "SuperCollider quarks: more classes for your code" : "Sounds" }); y += 26; } const int h = k ? 66 : 86; x->setBounds (0, y, w, h); y += h; } list.setSize (w, y);
    }
    void paint (juce::Graphics& g) override { g.fillAll (col::bg); g.setColour (col::dim); g.setFont (sans (12)); g.drawFittedText ("Sounds go to " + AddOns::folder().getFullPathName(), text, juce::Justification::centredLeft, 2, 0.9f); }
    juce::OwnedArray<Row> rows; List list; juce::Viewport port; Btn where { "Another folder..." }; juce::Rectangle<int> text; std::unique_ptr<juce::FileChooser> chooser;
};
}
juce::Component* makeAddOnView() { return new tl::AddOnView; }
