#include "VideoProcessor.h"
namespace tv
{
// Recording onto layers: every layer that is armed takes what is live on it, a screen, a window, a camera or the picture of another layer. All begin together.
struct LayerGrabber : ScreenGrabber // the picture of one layer, as it is played, on black
{
    LayerGrabber (VideoProcessor& q, int t) : p (q), track (t) {} VideoProcessor& p; const int track; Renderer r; ProjectPtr of; std::shared_ptr<Project> alone; int w = 0, h = 0;
    std::shared_ptr<const Frame> grab() override
    {
        if (const auto now = p.project(); now != of) { of = now; alone = std::make_shared<Project> (*now); bool any = false; for (auto& t : alone->tracks) { t.solo = false; t.mute = t.id != track; if (t.id == track) { any = true; t.blend = bNormal; } else t.clips.clear(); } if (! any) return nullptr; if (w == 0) { h = std::min (720, now->h) & ~1; w = juce::roundToInt ((double) h * now->w / std::max (1, now->h)) & ~1; } }
        return r.render (*alone, p.beat(), w, h, p.ears.hear(), p.live());
    }
};
static const Clip* liveClip (const Track& t, double beat) { const Clip* first = nullptr; for (auto& c : t.clips) if (c.kind == kCamera) { if (c.covers (beat)) return &c; if (! first) first = &c; } return first; }
static bool plays (const Track& t) { for (auto& c : t.clips) if (c.kind == kSynth || c.kind == kHydra) return true; return false; }
String VideoProcessor::sourceOf (const Track& t) const { if (t.input.isNotEmpty()) return t.input; if (const auto* c = liveClip (t, beat())) return c->file; return plays (t) ? "layer|" + String (t.id) : String(); }
String VideoProcessor::liveName (const String& id) const
{
    const auto rest = id.fromFirstOccurrenceOf ("|", false, false); if (id.isEmpty()) return "nothing live"; if (id == "window|self") return "Twinlane's window"; if (id.startsWith ("screen|")) return rest.upToFirstOccurrenceOf ("   ", false, false); if (id.startsWith ("window|")) return rest; if (id.startsWith ("layer|")) { for (auto& t : project()->tracks) if (t.id == rest.getIntValue()) return "the picture of " + t.name; return "a layer that is gone"; } if (Webcams::is (id)) return Webcams::name (id); if (Programs::is (id)) return Programs::name (id); const auto n = phones->known (id).name; return n.isEmpty() ? String ("Phone") : n;
}
std::vector<std::pair<String, String>> VideoProcessor::cameras() const { std::vector<std::pair<String, String>> v; for (auto& n : phones->webcams.found()) v.push_back ({ Webcams::idFor (n, false), n }); for (auto& n : phones->programs.senders()) v.push_back ({ Programs::sends (n), n }); for (auto& [id, i] : phones->connected()) v.push_back ({ id, i.name }); return v; }
ScreenRecorder::Source VideoProcessor::grabber (const String& id)
{
    const auto rest = id.fromFirstOccurrenceOf ("|", false, false); if (id.startsWith ("screen|")) return [rest] (String& e) -> std::unique_ptr<ScreenGrabber> { for (auto& s : screens()) if (s.name == rest) return ScreenGrabber::create (s, 30, e); e = "That screen is not connected"; return nullptr; };
    if (id.startsWith ("window|")) return [rest, own = ownWindow] (String& e) { return ScreenGrabber::window (rest == "self" ? String() : rest, own, e); };
    if (id.startsWith ("layer|")) return [this, t = rest.getIntValue()] (String& e) -> std::unique_ptr<ScreenGrabber> { auto g = std::make_unique<LayerGrabber> (*this, t); if (! g->grab()) { e = "That layer is gone"; return nullptr; } return g; };
    return [id, ph = phones] (String& e) -> std::unique_ptr<ScreenGrabber> { auto g = std::make_unique<PhoneGrabber> (id); for (int i = 0; i < 100; ++i) { if (g->grab()) return g; juce::Thread::sleep (50); } e = Webcams::is (id) ? ph->webcams.info (id).error : Programs::is (id) ? (ph->programs.info (id).error.isEmpty() ? Programs::name (id) + " sends no picture" : ph->programs.info (id).error) : String(); if (e.isEmpty()) e = "The camera sends no picture"; return nullptr; };
}
int VideoProcessor::armedLayers() const { int n = 0; for (auto& t : project()->tracks) n += t.arm && sourceOf (t).isNotEmpty(); return n; }
bool VideoProcessor::startArmed()
{
    if (recording()) return false; const auto q = project(); std::vector<const Track*> on; String without; for (auto& t : q->tracks) if (t.arm) { if (sourceOf (t).isEmpty()) without = t.name; else on.push_back (&t); } if (on.empty()) { say (without.isEmpty() ? String ("No layer is armed: click the ring beside its name") : without + " has nothing live to record. Right-click its ring to choose"); return false; }
    auto with = std::make_shared<Together>(); with->waiting = (int) on.size(); with->beat = [this] { return beat(); }; desk.strip ("internal")->most = 0; const auto stamp2 = juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H.%M.%S");
    beginSync();
    for (auto* t : on)
    {
        std::vector<std::shared_ptr<SoundTap>> taps; if (takes.empty()) taps.push_back (desk.listen()); // the sound goes with the first
        Take k; k.track = t->id; if (const auto* c = liveClip (*t, beat()); c && t->input.isEmpty()) k.like = c->id; k.rec = std::make_unique<ScreenRecorder> (grabber (sourceOf (*t)), 30, folder ("Recordings").getNonexistentChildFile (File::createLegalFileName (t->name) + " " + stamp2, ".mp4", false), std::move (taps), with); k.rec->layer = t->name; { const auto src = sourceOf (*t); k.camera = ! src.startsWith ("screen|") && ! src.startsWith ("window|") && ! src.startsWith ("layer|"); } takes.push_back (std::move (k));
    }
    together = with; return true;
}
// Sync: the recorders run first, then, after a countdown, the song from its beginning. What they took before that is cut off again.
void VideoProcessor::beginSync() { songZero = 0; syncStep = noSync; countdown = 0; if (! ui.sync) return; play (false); seek (0); syncStep = rolling; }
void VideoProcessor::tendSync()
{
    if (syncStep == noSync) return; const double now2 = juce::Time::getMillisecondCounterHiRes(); if (! recording() || ! together) { syncStep = noSync; countdown = 0; return; }
    switch (syncStep)
    {
        case rolling: if (together->from >= 0 && ! isPlaying) { syncAt = now2 + ui.wait * 1000; syncStep = counting; } break;
        case counting: countdown = std::max (0.0, (syncAt - now2) / 1000); if (now2 >= syncAt) { whole = host != nullptr && host->wholeSong(); seek (0); play (true); syncAt = now2; syncStep = starting; } break;
        case starting: if (isPlaying && beat() > 0) { songZero = now2 - project()->secAt (beat()) * 1000; syncStep = running2; } else if (now2 - syncAt > 4000) { say ("The song did not start"); syncStep = noSync; } break;
        case running2: if (isPlaying && whole && now2 - songZero > project()->secAt (host->songBeats()) * 1000) play (false); /* it would begin again */ if (! isPlaying) { syncAt = now2 + 800; syncStep = ending; } break; // the song has ended, or was stopped
        case ending: if (now2 >= syncAt) { stopRecording(); syncStep = noSync; } break;
        default: break;
    }
}
void VideoProcessor::stopRecording() { if (recorder) recorder->stop(); for (auto& t : takes) t.rec->stop(); }
void VideoProcessor::tendTakes()
{
    if (takes.empty()) return; for (auto& t : takes) if (! t.rec->done) { if (t.rec->error.isEmpty()) return; return; } // they are put on the layers all at once
    const bool synced = songZero > 0; const double from = synced ? 0 : together ? together->from.load() : -1, before = synced && together ? (songZero - together->t0) / 1000 : 0; const bool song = desk.strip ("internal")->most > 0.001f && (! desk.strip ("internal")->mute || (canTapComputer() && ! desk.strip ("computer")->mute)); int n = 0, late = 0; String wrong; auto all = std::move (takes); takes.clear(); together.reset(); syncStep = noSync; songZero = 0; bool first = true;
    for (auto& t : all) { if (t.rec->error.isNotEmpty()) wrong = t.rec->layer + ": " + t.rec->error; else { recordLike = t.like; addRecording (t.rec->file, from < 0 ? beat() : from, t.like != 0 ? String ("Camera take") : t.rec->layer, ! first || song, t.track, t.like, synced ? std::max (0.0, before + (t.camera ? ui.cameraLate : 0) / 1000.0) : 0.0); ++n; late += t.rec->late; } first = false; }
    if (wrong.isNotEmpty()) say ("Not recorded. " + wrong); else if (n > 0) say (String (n) + (n == 1 ? " layer" : " layers") + " recorded" + (late > 8 ? ". " + String (late) + " pictures came too late and were filled in" : String()));
}
} // namespace tv
