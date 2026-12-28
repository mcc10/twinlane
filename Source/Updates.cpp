#include "Updates.h"
#include "Editor.h"
#include <BinaryData.h>
#include <juce_cryptography/juce_cryptography.h>
using juce::String; using juce::File; using juce::StringArray;
namespace tl
{
Release Release::read (const String& text)
{
    Release r; for (auto& l : StringArray::fromLines (text))
    {
        if (l.startsWithChar ('#') || ! l.containsChar ('|')) continue; const auto f = StringArray::fromTokens (l, "|", {});
        if (f[0] == "Twinlane") r.version = f[1].trim(); else if (f[0] == "file") r.files.set (f[1], f[2].trim().toLowerCase()); else r.parts.push_back ({ f[0], f[1], f[2] });
    }
    return r;
}
Release Release::here() { auto r = read (String::fromUTF8 (BinaryData::Languages_txt, BinaryData::Languages_txtSize)); r.version = JucePlugin_VersionString; return r; }
int compareVersions (const String& a, const String& b)
{
    auto numbers = [] (const String& s) { std::vector<int> n; for (auto& t : StringArray::fromTokens (s.upToFirstOccurrenceOf ("-dev", false, false), ".-", {})) n.push_back (t.getIntValue()); return n; };
    const auto x = numbers (a), y = numbers (b); for (size_t i = 0; i < std::max (x.size(), y.size()); ++i) { const int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0; if (p != q) return p < q ? -1 : 1; }
    return (int) b.endsWith ("-dev") - (int) a.endsWith ("-dev");
}
String& Updates::listAddress() { static String s { "https://raw.githubusercontent.com/mcc10/twinlane/twinlane-build/version.txt" }; return s; }
String& Updates::zipAddress()  { static String s { "https://codeload.github.com/mcc10/twinlane/zip/refs/heads/twinlane-build" }; return s; }
static std::unique_ptr<juce::InputStream> open (const String& address)
{
    int status = 0; auto in = juce::URL (address).createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (15000).withNumRedirectsToFollow (5).withStatusCode (&status));
    if (status != 0 && status != 200) return {}; return in;
}
String Updates::fetch (Release& to)
{
    auto in = open (listAddress()); if (! in) return "The list of versions could not be reached. Is this computer online?";
    to = Release::read (in->readEntireStreamAsString()); return to.version.isEmpty() ? String ("The newest build does not say which version it is.") : String();
}
std::vector<File> Updates::programs()
{
    std::vector<File> v; auto add = [&] (const File& f) { if (f.existsAsFile() && std::find (v.begin(), v.end(), f) == v.end()) v.push_back (f); };
    add (File::getSpecialLocation (File::currentExecutableFile)); if (v.empty()) return v;
   #if JUCE_WINDOWS
    const String inside ("Contents/x86_64-win/Twinlane.vst3"); auto plug = [&] (const File& f) { if (f.isDirectory()) add (f.getChildFile (inside)); else add (f); };
    for (auto& d : { File::getSpecialLocation (File::globalApplicationsDirectory).getChildFile ("Common Files/VST3"), File (juce::SystemStats::getEnvironmentVariable ("LOCALAPPDATA", {})).getChildFile ("Programs/Common/VST3") }) plug (d.getChildFile ("Twinlane.vst3"));
    const auto up = v[0].getParentDirectory(); if (v[0].hasFileExtension ("exe")) { plug (up.getChildFile ("Twinlane.vst3")); plug (up.getSiblingFile ("VST3").getChildFile ("Twinlane.vst3")); }
   #endif
    return v;
}
static String sha (const File& f) { juce::FileInputStream in (f); return in.openedOk() ? juce::SHA256 (in).toHexString().toLowerCase() : String(); }
Updates::Result Updates::put (const File& unpacked, const Release& wanted, const std::vector<File>& to)
{
    Result r; r.folder = unpacked; const auto root = [&] { if (unpacked.getChildFile ("version.txt").existsAsFile()) return unpacked; for (auto& d : unpacked.findChildFiles (File::findDirectories, false)) if (d.getChildFile ("version.txt").existsAsFile()) return d; return unpacked; }(); r.folder = root;
    if (Release::read (root.getChildFile ("version.txt").loadFileAsString()).version != wanted.version) { r.problem = "A newer build arrived in the meantime. Please check again."; return r; }
    if (wanted.files.size() == 0) { r.problem = "The newest build does not list its programs."; return r; }
    for (auto& path : wanted.files.getAllKeys()) if (path.contains ("..") || File::isAbsolutePath (path) || sha (root.getChildFile (path)) != wanted.files[path]) { r.problem = "The download is damaged: " + path + " is not as it should be. Nothing was changed."; return r; }
    for (auto& old : to)
    {
        String from; for (auto& path : wanted.files.getAllKeys()) if (File::createFileWithoutCheckingPath (root.getChildFile (path).getFullPathName()).hasFileExtension (old.getFileExtension())) from = path; if (from.isEmpty()) continue;
        const auto fresh = root.getChildFile (from), next = old.getSiblingFile (old.getFileName() + ".new"); auto aside = old.getSiblingFile (old.getFileName() + ".old"); if (aside.exists() && ! aside.deleteFile()) aside = old.getSiblingFile (old.getFileName() + "." + String::toHexString (juce::Random::getSystemRandom().nextInt()) + ".old");
        // A program that runs can be renamed on Windows, though not overwritten. The new file is complete before the old one moves.
        if (! fresh.copyFileTo (next) || sha (next) != wanted.files[from]) { next.deleteFile(); r.left.add (old.getFullPathName()); continue; }
        if (! old.moveFileTo (aside)) { next.deleteFile(); r.left.add (old.getFullPathName()); continue; }
        if (! next.moveFileTo (old)) { aside.moveFileTo (old); next.deleteFile(); r.left.add (old.getFullPathName()); continue; }
        old.setExecutePermission (true); r.done.add (old.getFullPathName());
    }
    return r;
}
static File updateFolder() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Twinlane").getChildFile ("update"); }
Updates::Result Updates::install (const Release& wanted, std::function<bool (double)> progress)
{
    Result r; const auto dir = updateFolder(); dir.deleteRecursively(); if (dir.createDirectory().failed()) { r.problem = "There is no room to download to."; return r; }
    const auto zip = dir.getChildFile ("twinlane.zip"); auto in = open (zipAddress()); if (! in) { r.problem = "The download could not start. Is this computer online?"; return r; }
    {
        juce::FileOutputStream out (zip); if (! out.openedOk()) { r.problem = "The download could not be written."; return r; }
        juce::HeapBlock<char> b (1 << 16); const auto all = in->getTotalLength(); juce::int64 got = 0; // GitHub does not always tell how long it is; then progress goes by a usual size
        for (;;) { const int n = in->read (b, 1 << 16); if (n <= 0) break; if (! out.write (b, (size_t) n)) { r.problem = "The disk is full."; return r; } got += n; if (! progress (std::min (0.95, (double) got / (double) (all > 0 ? all : (juce::int64) 90 << 20)))) { r.problem = "Stopped. Nothing was changed."; return r; } }
    }
    juce::ZipFile z (zip); if (z.getNumEntries() == 0 || z.uncompressTo (dir.getChildFile ("new")).failed()) { r.problem = "The download broke off. Please try again."; return r; } zip.deleteFile(); progress (0.97);
    r = put (dir.getChildFile ("new"), wanted, programs()); progress (1); return r;
}
void Updates::tidy()
{
    for (auto& f : programs()) for (auto& o : f.getParentDirectory().findChildFiles (File::findFiles, false, f.getFileName() + "*.old")) o.deleteFile();
}

// ---------------------------------------------------------------- the window
struct UpdateView : juce::Component, juce::Thread, juce::AsyncUpdater
{
    UpdateView() : Thread ("Twinlane updates"), now (Release::here())
    {
        for (auto* b : { &look, &get, &show }) addAndMakeVisible (b); get.setVisible (false); show.setVisible (false); say ("Press Check for updates to look for a newer Twinlane. It asks GitHub for a list and sends nothing about you or your songs.");
        look.onClick = [this] { job = 0; get.setVisible (false); show.setVisible (false); say ("Looking..."); look.setEnabled (false); startThread(); };
        get.onClick = [this] { if (isThreadRunning()) { signalThreadShouldExit(); return; } job = 1; at = 0; get.setButtonText ("Stop"); look.setEnabled (false); say ("Downloading..."); startThread(); };
        show.onClick = [this] { result.folder.revealToUser(); };
    }
    ~UpdateView() override { stopThread (20000); cancelPendingUpdate(); }
    void say (const String& t) { text = t; repaint(); }
    void run() override
    {
        if (job == 0) { Release r; const auto e = Updates::fetch (r); const juce::ScopedLock sl (lock); found = r; error = e; }
        else { Release r; { const juce::ScopedLock sl (lock); r = found; } auto x = Updates::install (r, [this] (double v) { at = v; triggerAsyncUpdate(); return ! threadShouldExit(); }); const juce::ScopedLock sl (lock); result = x; }
        over = true; triggerAsyncUpdate();
    }
    void handleAsyncUpdate() override
    {
        if (! over.exchange (false)) { if (isThreadRunning() && job == 1) say (at < 0.96 ? "Downloading...  " + String (juce::roundToInt (at.load() * 100)) + "%" : String ("Putting it in place...")); return; }
        waitForThreadToExit (2000); look.setEnabled (true); const juce::ScopedLock sl (lock);
        if (job == 0)
        {
            if (error.isNotEmpty()) { found = {}; say (error); return; } const int c = compareVersions (now.version, found.version); int newer = 0; for (auto& p : found.parts) if (auto* q = now.part (p.name)) newer += compareVersions (q->version, p.version) < 0;
            if (c >= 0) { say ("You have the newest Twinlane."); return; }
            say ("Twinlane " + found.version + " is ready" + (newer ? ", with " + String (newer) + (newer == 1 ? " newer language." : " newer languages.") : String (".")) + " Save your song first; the new version starts the next time you open Twinlane."); get.setButtonText ("Download and install"); get.setVisible (true);
        }
        else
        {
            get.setButtonText ("Download and install"); if (result.problem.isNotEmpty()) { say (result.problem); return; } get.setVisible (false);
            String t = result.done.isEmpty() ? String() : "Done. Close Twinlane and open it again to use version " + found.version + ".";
            if (! result.left.isEmpty()) { t << (t.isEmpty() ? "" : "\n") << "Windows did not let me change:\n" << result.left.joinIntoString ("\n") << "\nPress Show the new files, and copy that one yourself."; show.setVisible (true); }
            say (t);
        }
    }
    void resized() override { auto r = getLocalBounds().reduced (16); auto b = r.removeFromBottom (30); look.setBounds (b.removeFromLeft (160)); b.removeFromLeft (8); get.setBounds (b.removeFromLeft (180)); b.removeFromLeft (8); show.setBounds (b.removeFromLeft (160)); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg); auto r = getLocalBounds().reduced (16); r.removeFromBottom (38); const juce::ScopedLock sl (lock); const bool two = found.version.isNotEmpty(); const int w = r.getWidth();
        auto row = [&] (const String& a, const String& b, const String& c, const String& d, juce::Colour ink, bool fresh, bool bold) { auto l = r.removeFromTop (24); g.setFont (juce::FontOptions (14.0f, bold ? juce::Font::bold : juce::Font::plain)); g.setColour (ink); g.drawText (a, l.removeFromLeft (w * 24 / 100), juce::Justification::centredLeft); g.drawText (b, l.removeFromLeft (w * 20 / 100), juce::Justification::centredLeft); g.setColour (fresh ? col::now.brighter (0.9f) : ink); g.drawText (c, l.removeFromLeft (w * 20 / 100), juce::Justification::centredLeft); g.setColour (bold ? ink : col::dim); g.drawText (d, l, juce::Justification::centredLeft); };
        row ("Inside", "Yours", two ? "Newest" : "", "", col::dim, false, true); row ("Twinlane", now.version, two ? found.version : String(), "", col::text, two && compareVersions (now.version, found.version) < 0, true);
        for (auto& p : now.parts) { auto* q = found.part (p.name); row (p.name, p.version, q ? q->version : String(), p.what, col::text, q && compareVersions (p.version, q->version) < 0, false); }
        r.removeFromTop (12); g.setColour (col::text); g.setFont (juce::FontOptions (14.0f)); g.drawFittedText (text, r, juce::Justification::topLeft, 8, 1.0f);
    }
    Btn look { "Check for updates" }, get { "Download and install", col::now }, show { "Show the new files" }; Release now, found; Updates::Result result; String text, error; juce::CriticalSection lock; int job = 0; std::atomic<double> at { 0 }; std::atomic<bool> over { false };
};

}
juce::Component* makeUpdateView() { return new tl::UpdateView; }
