#include "VideoProcessor.h"
namespace tv
{
struct VideoProcessor::Loader : juce::Thread
{
    Loader() : juce::Thread ("video files") { startThread (juce::Thread::Priority::low); } ~Loader() override { signalThreadShouldExit(); notify(); stopThread (30000); }
    void run() override { ComThread com; while (! threadShouldExit()) { std::function<void()> f; { const juce::ScopedLock l (lock); if (! jobs.empty()) { f = std::move (jobs.front()); jobs.pop_front(); } } if (f) f(); else wait (-1); } }
    void add (std::function<void()> f) { { const juce::ScopedLock l (lock); jobs.push_back (std::move (f)); } notify(); } juce::CriticalSection lock; std::deque<std::function<void()>> jobs;
};
juce::AudioProcessor::BusesProperties VideoProcessor::busesFor (bool a) { auto b = BusesProperties(); if (! a) b = b.withInput ("Input", juce::AudioChannelSet::stereo()); return b.withOutput ("Output", juce::AudioChannelSet::stereo()); }
static bool isAlone() { return juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_Standalone; }
VideoProcessor::VideoProcessor (Host* h) : AudioProcessor (busesFor (! h && isAlone())), host (h), alone (! h && isAlone()), hostTap (std::make_shared<SoundTap>())
{
    struct K { const char* id; const char* name; float lo, hi, def; }; static const K ks[kHostKnobs] = { { "fade", "Fade to black", 0, 1, 0 }, { "layer1", "Layer 1 opacity", 0, 1, 1 }, { "layer2", "Layer 2 opacity", 0, 1, 1 }, { "layer3", "Layer 3 opacity", 0, 1, 1 }, { "layer4", "Layer 4 opacity", 0, 1, 1 }, { "hue", "Hue", -180, 180, 0 }, { "warp", "Synth warp", 0, 2, 0 }, { "synthHue", "Synth colour", 0, 1, 0 }, { "layer5", "Layer 5 opacity", 0, 1, 1 }, { "layer6", "Layer 6 opacity", 0, 1, 1 }, { "layer7", "Layer 7 opacity", 0, 1, 1 }, { "layer8", "Layer 8 opacity", 0, 1, 1 }, { "saturation", "Saturation", 0, 3, 1 } };
    for (int i = 0; i < kHostKnobs; ++i) addParameter (knobs[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID { ks[i].id, 1 }, ks[i].name, juce::NormalisableRange<float> (ks[i].lo, ks[i].hi), ks[i].def));
    loader = std::make_unique<Loader>(); now = std::make_shared<Project> (starter()); mix = Mix::make (now, sounds); capThread.startThread(); desk.strip ("internal", alone ? "This program" : "Twinlane")->tap (hostTap); desk.strip ("mic", "Microphone")->mute = true; if (canTapComputer()) desk.strip ("computer", "Computer")->mute = true; startTimerHz (30);
}
VideoProcessor::~VideoProcessor() { stopTimer(); capture = off; obs.reset(); exporter.reset(); recorder.reset(); takes.clear(); desk.strip ("mic")->tap ({}); mic.reset(); loader.reset(); capOut.reset(); capThread.stopThread (3000); masterReference.clear(); }
bool VideoProcessor::canTapComputer()
{
   #if JUCE_WINDOWS
    return true;
   #else
    return false;
   #endif
}
void VideoProcessor::tendDesk() // opens what is wanted, and nothing that is not: a muted microphone is closed
{
    const auto m = desk.strip ("mic"); if (m->mute == (mic != nullptr)) { if (m->mute) { m->tap ({}); mic.reset(); } else { mic = std::make_shared<Microphone>(); if (mic->error.isNotEmpty()) { say ("Microphone: " + mic->error); mic.reset(); m->mute = true; } else m->tap (mic); } }
    if (canTapComputer()) { const auto c = desk.strip ("computer"); if (c->mute == (c->tap() != nullptr)) { if (c->mute) c->tap ({}); else if (auto t = tapComputer()) { if (t->error.isNotEmpty()) { say (t->error); c->mute = true; } else c->tap (t); } } }
    const auto on = phones->connected(); for (auto& [id, i] : on) { const auto s = desk.strip ("phone:" + id, i.name.isEmpty() ? String ("Phone") : i.name); if (! s->tap()) { auto t = std::make_shared<SoundTap>(); s->tap (t); phones->listen (id, t); } }
    for (auto& s : desk.strips()) if (s->id.startsWith ("phone:") && s->tap() && std::none_of (on.begin(), on.end(), [&] (auto& o) { return "phone:" + o.first == s->id; })) s->tap ({});
}
File VideoProcessor::folder (const char* sub) { auto f = File::getSpecialLocation (File::userMoviesDirectory); if (! f.isDirectory()) f = File::getSpecialLocation (File::userDocumentsDirectory); f = f.getChildFile ("Twinlane Video").getChildFile (sub); f.createDirectory(); return f; }

// ---------------------------------------------------------------- the project
static void keepKnobs (const Project& was, Project& is) // captured knobs belong to a layer, also when it has moved to another place
{
    if (! is.take || is.take != was.take || is.take->knobs.empty()) return; std::array<int, 8> from; from.fill (-1); bool same = true; for (size_t i = 0; i < 8; ++i) { const int id = i < is.tracks.size() ? is.tracks[i].id : 0; for (size_t k = 0; k < was.tracks.size() && k < 8 && id; ++k) if (was.tracks[k].id == id) from[i] = (int) k; same &= from[i] == (int) i || (i >= is.tracks.size() && i >= was.tracks.size()); } if (same) return;
    auto t = std::make_shared<SynthTake> (*is.take); for (auto& k : t->knobs) { const auto old = k.v; for (size_t i = 0; i < 8; ++i) k.v[1 + i] = from[i] < 0 ? 1.0f : old[(size_t) (1 + from[i])]; } is.take = t;
}
void VideoProcessor::edit (const std::function<void (Project&)>& f, bool step)
{
    auto n = std::make_shared<Project> (*now); f (*n); keepKnobs (*now, *n); if (step || past.empty()) { past.push_back (now); if (past.size() > 200) past.erase (past.begin()); } future.clear(); ProjectPtr old = n; { const juce::SpinLock::ScopedLockType l (lock); std::swap (now, old); } dirty = true; changed();
}
void VideoProcessor::set (Project p, bool keep) { ProjectPtr old = std::make_shared<Project> (std::move (p)); if (! keep) { past.clear(); future.clear(); } { const juce::SpinLock::ScopedLockType l (lock); std::swap (now, old); } if (keep) past.push_back (old); ui.clip = 0; changed(); }
void VideoProcessor::undo() { if (past.empty()) return; future.push_back (now); ProjectPtr n = past.back(); past.pop_back(); { const juce::SpinLock::ScopedLockType l (lock); std::swap (now, n); } dirty = true; changed(); }
void VideoProcessor::redo() { if (future.empty()) return; past.push_back (now); ProjectPtr n = future.back(); future.pop_back(); { const juce::SpinLock::ScopedLockType l (lock); std::swap (now, n); } dirty = true; changed(); }
void VideoProcessor::changed() { ++version; if (ui.clip && ! now->find (ui.clip)) ui.clip = 0; if (alone && now->timing.empty()) bpmNow = now->bpm; need(); swapMix(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
void VideoProcessor::swapMix() { std::shared_ptr<const Mix> m = Mix::make (now, sounds); const juce::SpinLock::ScopedLockType l (lock); std::swap (mix, m); }
void VideoProcessor::work (std::function<void()> f) { ++waiting; loader->add (std::move (f)); }
SoundPtr VideoProcessor::sound (const String& f) const { const auto i = sounds.find (f); return i == sounds.end() ? nullptr : i->second; }
juce::Image VideoProcessor::thumb (const String& f) const { const auto i = thumbs.find (f); return i == thumbs.end() ? juce::Image() : i->second; }
void VideoProcessor::need() // the sounds and small pictures of clips that have none yet
{
    juce::WeakReference<VideoProcessor> me (this); std::set<String> used; for (auto& t : now->tracks) for (auto& c : t.clips) if (c.file.isNotEmpty()) used.insert (c.file); for (auto& u : past) if (past.size() < 60) for (auto& t : u->tracks) for (auto& c : t.clips) if (c.file.isNotEmpty()) used.insert (c.file); for (auto i = sounds.begin(); i != sounds.end();) if (! used.count (i->first)) { asked.erase (i->first); i = sounds.erase (i); } else ++i;
    for (auto& t : now->tracks) for (auto& c : t.clips) if (c.kind != kCamera && c.file.isNotEmpty() && File::isAbsolutePath (c.file) && asked.insert (c.file).second)
        work ([me, f = c.file, kind = c.kind] { SoundPtr s; juce::Image pic; if (kind != kPicture) s = loadSound (File (f)); FramePtr q; if (kind == kPicture) q = fromImage (juce::ImageFileFormat::loadFrom (File (f))); if (kind == kVideo) { String e; if (auto r = openVideo (File (f), e)) q = r->at (std::min (1.0, r->info.seconds * 0.2), 90); } if (q) { while (q->h > 180) q = q->half(); pic = toImage (*q); }
            juce::MessageManager::callAsync ([me, f, s, pic] { if (! me) return; --me->waiting; me->sounds[f] = s; if (pic.isValid()) me->thumbs[f] = pic; me->swapMix(); ++me->version; }); });
}
void VideoProcessor::import (const juce::StringArray& files, double beat, int track, std::function<void (int)> added)
{
    juce::WeakReference<VideoProcessor> me (this);
    for (auto& name : files)
    {
        const File f (name); const bool pic = f.hasFileExtension (pictureFiles().removeCharacters ("*.")), snd = f.hasFileExtension (soundFiles().removeCharacters ("*."));
        work ([me, f, pic, snd, beat, track, added] { MediaInfo i; if (! pic) { if (snd) { juce::AudioFormatManager m; m.registerBasicFormats(); if (std::unique_ptr<juce::AudioFormatReader> r { m.createReaderFor (f) }) { i.audio = true; i.seconds = (double) r->lengthInSamples / r->sampleRate; } else i = probe (f); if (i.seconds <= 0 && i.error.isEmpty()) i.audio = false; else if (i.seconds <= 0) if (auto s = loadSound (f)) { i.audio = true; i.error = {}; i.seconds = s->seconds(); } } else i = probe (f); }
            juce::MessageManager::callAsync ([me, f, i, pic, snd, beat, track, added]
            {
                if (! me) return; --me->waiting; if (! pic && ! (snd ? i.audio : i.video)) { me->say (f.getFileName() + ": " + (i.error.isEmpty() ? String ("it could not be read") : i.error)); return; } int id = 0; me->edit ([&] (Project& p) { auto c = makeClip (p, pic ? kPicture : snd ? kAudio : kVideo, beat, 16); c.name = f.getFileNameWithoutExtension(); c.file = f.getFullPathName(); if (! pic) { c.media = i.seconds; c.len = std::max (0.25, p.beatAt (p.secAt (beat) + i.seconds) - beat); } if (! snd && ! me->alone) c.v[pSound] = 0; // inside Twinlane, the song is the sound
                    int t = track; if (t >= 0 && t < (int) p.tracks.size()) for (auto& o : p.tracks[(size_t) t].clips) if (o.end() > c.start + 1.0e-6 && o.start < c.end() - 1.0e-6) t = -1; if (t < 0 || t >= (int) p.tracks.size()) { t = -1; for (int k = 0; k < (int) p.tracks.size() && t < 0; ++k) if (p.tracks[(size_t) k].name.startsWith ("Layer") && ! snd) { bool ok = true; for (auto& o : p.tracks[(size_t) k].clips) ok &= o.end() <= c.start + 1.0e-6 || o.start >= c.end() - 1.0e-6; if (ok) t = k; } if (t < 0) t = p.freeTrack (c.start, c.end(), snd ? "Sound" : "Video"); } id = c.id; p.add (t, c); }); me->ui.clip = id; ++me->version; if (added) added (id);
            }); });
    }
}
void VideoProcessor::addRecording (const File& f, double beat, const String& layer, bool quiet, int onto, int as, double skip) // skip: seconds of it that came before the song
{
    juce::WeakReference<VideoProcessor> me (this); if (as == 0) as = recordLike; work ([me, f, beat, layer, quiet, onto, as, skip] { const auto i = probe (f); juce::MessageManager::callAsync ([me, f, i, beat, layer, quiet, onto, as, skip] { if (! me) return; --me->waiting; if (! i.video) { me->say ("The recording could not be opened: " + i.error); return; } int id = 0; me->edit ([&] (Project& p) { auto c = makeClip (p, kVideo, beat, 16); if (const auto* o = p.find (as); o && layer == "Camera take") { for (int k = pOpacity; k <= pPulseLight; ++k) c.v[(size_t) k] = o->v[(size_t) k]; c.fill = o->fill; c.key = o->key; c.tint = o->tint; c.band = o->band; } /* where the camera was */ c.name = f.getFileNameWithoutExtension(); c.file = f.getFullPathName(); c.media = i.seconds; c.in = juce::jlimit (0.0, std::max (0.0, i.seconds - 0.1), skip); c.len = std::max (0.25, p.beatAt (p.secAt (beat) + i.seconds - c.in) - beat); if (quiet) c.v[pSound] = 0; id = c.id; int t = -1; for (int k = 0; k < (int) p.tracks.size(); ++k) if (p.tracks[(size_t) k].id == onto) { t = k; for (auto& o : p.tracks[(size_t) k].clips) if (o.end() > c.start + 1.0e-6 && o.start < c.end() - 1.0e-6) t = -1; } p.add (t >= 0 ? t : p.freeTrack (c.start, c.end(), onto != 0 ? layer + " take" : layer), c); }); me->ui.clip = id; ++me->version; if (onto == 0) me->say (quiet ? "Recorded, on the " + layer + " layer. The song is in its sound too, so its Volume is at 0 here" : "Recorded. It is on the " + layer + " layer, and in " + f.getParentDirectory().getFullPathName()); }); });
}

// ---------------------------------------------------------------- time
double VideoProcessor::beat() const { double b = at; if (isPlaying) b += juce::jlimit (0.0, 0.12, (juce::Time::getMillisecondCounterHiRes() - stamp) / 1000) * bpmNow / 60; return std::max (0.0, b); }
String VideoProcessor::sourceText (int w) const { if (! host || w < kWaves) return sourceName (w); w -= kWaves; const auto n = host->channel (w / 2); return (n.isEmpty() ? String ("(a channel that is gone)") : n) + (w & 1 ? " pitch" : " loudness"); }
void VideoProcessor::followed (Follow& f) const { if (host) host->ears.read (f); else followLink.read (f); }
bool VideoProcessor::captured (const Project& q) const { for (auto& t : q.tracks) for (auto& c : t.clips) if (c.guide) return true; return false; }
bool VideoProcessor::withSong (std::function<void (ProjectPtr, std::shared_ptr<const Mix>)> f)
{
    if (busy()) { say ("Files are still being read. Try again in a moment"); return false; } if (preparing) return false; if (! host || captured (*now)) { f (now, mixNow()); return true; } preparing = true; juce::WeakReference<VideoProcessor> me (this);
    host->song ([me, f] (std::shared_ptr<SongSound> s)
    {
        if (! me) return; me->preparing = false; if (! s) { me->say ("The song could not be played"); return; } auto q = std::make_shared<Project> (*me->now); q->bpm = s->bpm; q->timing.clear(); auto take = q->take ? std::make_shared<SynthTake> (*q->take) : std::make_shared<SynthTake>(); take->heard = std::move (s->heard); q->take = take;
        auto snd = std::make_shared<Sound>(); snd->rate = s->rate; const int n = s->audio.getNumSamples(); for (int c = 0; c < 2; ++c) { snd->x[c].resize ((size_t) n + 1); const auto* a = s->audio.getReadPointer (std::min (c, s->audio.getNumChannels() - 1)); for (int i = 0; i < n; ++i) snd->x[c][(size_t) i] = (juce::int16) juce::jlimit (-32767, 32767, juce::roundToInt (a[i] * 32767)); }
        Track t; t.id = q->newId(); t.name = "Song"; auto c = makeClip (*q, kAudio, 0, n / s->rate * s->bpm / 60); c.guide = true; c.name = "The song"; c.file = "song"; c.media = n / s->rate; t.clips.push_back (c); q->tracks.push_back (t); if (std::any_of (q->tracks.begin(), q->tracks.end(), [] (auto& k) { return k.solo; })) q->tracks.back().solo = true; auto all = me->sounds; all["song"] = snd; if (s->note.isNotEmpty()) me->say (s->note); f (q, Mix::make (q, all));
    }); return true;
}
void VideoProcessor::play (bool on) { if (host) host->play (on); else if (alone) wantPlay = on; }
void VideoProcessor::seek (double b) { b = std::max (0.0, b); if (! isPlaying) at = b; if (host) host->seek (b); else if (alone) seekTo = b; }
Live VideoProcessor::live() const
{
    Live l; const auto p = project(); l.idle = idleOn && ! isPlaying && stopped > 0 ? std::max (0.0, juce::Time::getMillisecondCounterHiRes() - stopped) / 1000 : 0; if (alone && p->take && ! p->take->knobs.empty()) recall (*p, beat(), l); else { auto k = [this] (HostKnob i) { return knobs[(size_t) i]->get(); }; l.fade = k (kFade); for (int i = 0; i < 4; ++i) { l.layer[(size_t) i] = k ((HostKnob) (kLayer1 + i)); l.layer[(size_t) i + 4] = k ((HostKnob) (kLayer5 + i)); } l.hue = k (kHostHue); l.sat = k (kSaturation); l.synthWarp = k (kWarp); l.synthHue = k (kSynthColour); }
    if (Follow f; followed (f), f.here != 0) l.follow = f; else if (alone && p->take) recall (*p, beat(), l);
    if (! alone || ! p->take) for (int i = 0; i < 8; ++i) l.has[(size_t) i] = link.read (i, l.synth[(size_t) i]); return l;
}
void VideoProcessor::prepareToPlay (double r, int n) { rate = r; ears.prepare (r); for (auto& t : tmp) t.assign ((size_t) std::max (n, 64), 0); }
bool VideoProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && (l.inputBuses.isEmpty() || l.getMainInputChannelSet() == o || l.getMainInputChannelSet().isDisabled()); }
void VideoProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), chans = b.getNumChannels(); if (n < 1 || chans < 1) return; for (int c = getTotalNumInputChannels(); c < chans; ++c) b.clear (c, 0, n); auto* l = b.getWritePointer (0); auto* r = b.getWritePointer (chans > 1 ? 1 : 0);
    double b0 = at, b1 = b0; bool on = false;
    if (alone) { if (const double s = seekTo.exchange (-1); s >= 0) b0 = s; on = wantPlay; }
    else if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) { if (const auto t = p->getBpm(); t && *t > 0) bpmNow = *t; on = p->getIsPlaying(); if (const auto q = p->getPpqPosition()) { if (on || std::abs (*q - lastHost) > 1.0e-6) b0 = std::max (0.0, *q); lastHost = *q; } if (on) b1 = b0 + n / rate * bpmNow / 60; }
    if (const int c = capture; ! alone && (c == armed || c == running)) // the song as it leaves the host, and where its beats are
    {
        if (c == armed && on) { capBeat = capEnd = b0; capPoints[0] = { b0, 0 }; capCount = 1; capSamples = 0; capture = running; } if (capture == running) { const double done = capSamples; if (! on || std::abs (b0 - capEnd) > 0.05) capture = ended; else { const int k = capCount; const auto& q = capPoints[(size_t) k - 1]; const double secs = done / rate; if (b0 - q.first >= 0.125 && k + 2 < (int) capPoints.size()) { capPoints[(size_t) k] = { b0, secs }; capCount = k + 1; } const float* w[] = { l, r }; if (capOut) capOut->write (w, n); capSamples = done + n; capEnd = b1; } }
    }
    std::shared_ptr<const Mix> m; { const juce::SpinLock::ScopedTryLockType t (lock); if (t.isLocked()) m = mix; }
    if (m && on)
    {
        if (alone) { const double e = m->p->end(), s0 = m->p->secAt (b0); if (loop && e > 0.1 && b0 >= e) b0 = 0; b1 = m->p->beatAt (m->p->secAt (b0) + n / rate); bpmNow = (b1 - b0) * 60 * rate / n; juce::ignoreUnused (s0); } if ((int) tmp[0].size() < n) for (auto& t : tmp) t.resize ((size_t) n); std::fill_n (tmp[0].data(), n, 0.0f); std::fill_n (tmp[1].data(), n, 0.0f);
        for (int i = 0; i < n; i += 128) { const int k = std::min (128, n - i); m->add (b0 + (b1 - b0) * i / n, b0 + (b1 - b0) * (i + k) / n, tmp[0].data() + i, tmp[1].data() + i, k, rate, alone); } if (chans > 1) for (int i = 0; i < n; ++i) { l[i] += tmp[0][(size_t) i]; r[i] += tmp[1][(size_t) i]; } else for (int i = 0; i < n; ++i) l[i] += (tmp[0][(size_t) i] + tmp[1][(size_t) i]) * 0.5f;
        if (alone) for (int c = 0; c < chans; ++c) juce::FloatVectorOperations::clip (b.getWritePointer (c), b.getReadPointer (c), -1, 1, n); if (alone && ! loop && b0 >= m->p->end() && m->p->end() > 0.1 && b0 < m->p->end() + 0.5) wantPlay = false;
    }
    else if (on && alone) b1 = b0;
    ears.feed (l, r, n); hostTap->put (l, r, n, rate); at = on ? b1 : b0; stamp = juce::Time::getMillisecondCounterHiRes(); isPlaying = on;
}
void VideoProcessor::timerCallback()
{
    if (isPlaying) stopped = 0; else if (stopped <= 0) stopped = juce::Time::getMillisecondCounterHiRes();
    tendDesk(); if (host) host->ears.listen (1.0 / 30);
    if (! alone && now->timing.empty() && std::abs (now->bpm - bpmNow) > 0.001) { auto n = std::make_shared<Project> (*now); n->bpm = bpmNow; ProjectPtr o = n; { const juce::SpinLock::ScopedLockType l (lock); std::swap (now, o); } swapMix(); ++version; }
    if (isPlaying && juce::Time::getMillisecondCounterHiRes() - stamp > 600) isPlaying = false; // the host stopped asking for sound
    if (capture == running && capTake) { const double b = beat(); if (b > capSeen + 0.001) { capSeen = b; const auto l = live(); SynthTake::Knobs k; k.beat = b; k.v.fill (0); k.v[0] = l.fade; for (size_t i = 0; i < 8; ++i) k.v[1 + i] = l.layer[i]; k.v[9] = l.hue; k.v[10] = l.sat; k.v[11] = l.synthWarp; k.v[12] = l.synthHue; if (capTake->knobs.empty() || capTake->knobs.back().v != k.v) capTake->knobs.push_back (k); if (l.follow.here && (capTake->heard.empty() || capTake->heard.back().v != l.follow.v)) capTake->heard.push_back ({ b, l.follow.v }); for (int i = 0; i < 8; ++i) if (l.has[(size_t) i]) capTake->all.push_back ({ b, i + 1, l.synth[(size_t) i] }); } }
    if (exporter && ! bounced.empty() && exporter->done)
    {
        const auto e = exporter->error; const auto s = exporter->set; exporter.reset(); const auto ids = bounced; bounced.clear(); if (e.isNotEmpty()) say (e == "Stopped" ? String ("Bounce stopped. Nothing was changed") : "Bounce: " + e); else
        {
            int id = 0; edit ([&] (Project& p)
            {
                Project old; old.w = p.w; old.h = p.h; old.fps = p.fps; old.bpm = p.bpm; int top = -1; for (int i = 0; i < (int) p.tracks.size(); ++i) { auto& t = p.tracks[(size_t) i]; if (std::find (ids.begin(), ids.end(), t.id) == ids.end()) continue; if (top < 0) top = i; auto k = t; auto stays = [] (const Clip& c) { return c.kind == kCamera || c.guide; }; k.clips.erase (std::remove_if (k.clips.begin(), k.clips.end(), stays), k.clips.end()); old.tracks.push_back (k); t.clips.erase (std::remove_if (t.clips.begin(), t.clips.end(), [&] (auto& c) { return ! stays (c); }), t.clips.end()); if (t.clips.empty()) { t.opacity = 1; t.blend = bNormal; t.tintBy = 0; t.moves.lfos.clear(); } } if (top < 0) return;
                if (! p.tracks[(size_t) top].clips.empty()) { Track n; n.id = p.newId(); n.name = "Bounce"; p.tracks.insert (p.tracks.begin() + top, n); } auto& t = p.tracks[(size_t) top]; t.mute = false; auto c = makeClip (p, kVideo, s.from, s.to - s.from); c.name = "Bounce of " + String ((int) ids.size()) + (ids.size() == 1 ? " layer" : " layers"); c.file = s.file.getFullPathName(); c.matte = s.matte.getFullPathName(); c.media = p.secAt (s.to) - p.secAt (s.from); c.v[pSound] = s.sound ? 1.0f : 0.0f; c.origin = old.toXml(); id = c.id; p.add (top, c);
            }); ui.clip = id; ++version; say ("Bounced. The other layers are free again. To go back, right-click the clip: Unbounce");
        }
    }
    if (capture == ended) finishCapture();
    if (recorder && recorder->done) { const auto f = recorder->file; const auto e = recorder->error, layer = recorder->layer; const bool song = desk.strip ("internal")->most > 0.001f && (! desk.strip ("internal")->mute || (canTapComputer() && ! desk.strip ("computer")->mute)); recorder.reset(); if (e.isNotEmpty()) say ("Recording stopped: " + e); else { const bool synced = songZero > 0; addRecording (f, synced ? 0.0 : recordFrom, layer, song, 0, 0, synced ? std::max (0.0, (songZero - (together ? together->t0.load() : songZero)) / 1000 + (recordCamera ? ui.cameraLate : 0) / 1000.0) : 0.0); } together.reset(); syncStep = noSync; songZero = 0; }
    tendTakes(); tendSync();
}

// ---------------------------------------------------------------- bounce: some layers down to one, as on a tape deck
bool VideoProcessor::bounce (const std::vector<int>& layers)
{
    if (exporter || preparing) { say ("Something is being exported already"); return false; } if (busy()) { say ("Files are still being read. Try again in a moment"); return false; } auto q = std::make_shared<Project> (*now); double from = 1.0e9, to = 0; bounced.clear();
    for (int i = 0; i < (int) q->tracks.size(); ++i) { auto& t = q->tracks[(size_t) i]; const bool in = std::find (layers.begin(), layers.end(), i) != layers.end(); t.solo = false; t.mute = ! in; if (! in) continue; t.clips.erase (std::remove_if (t.clips.begin(), t.clips.end(), [] (auto& c) { return c.kind == kCamera || c.guide; }), t.clips.end()); if (! t.clips.empty()) bounced.push_back (t.id); for (auto& c : t.clips) { from = std::min (from, c.start); to = std::max (to, c.end()); } }
    if (bounced.empty()) { say ("There is nothing on those layers to bounce"); return false; } ExportSettings s; const auto f = folder ("Bounces").getNonexistentChildFile ("Bounce", ".mp4", true); s.file = f; s.matte = f.getSiblingFile (f.getFileNameWithoutExtension() + " matte.mp4"); s.from = from; s.to = to; s.w = q->w; s.h = q->h; s.fps = q->fps; s.quality = 3; s.only = Mix::make (q, sounds); s.sound = ! s.only->silent(); // it hears everything, so that what moves with the music still does
    const auto ids = bounced; bounced.clear(); return withSong ([this, q, s, ids] (ProjectPtr song, std::shared_ptr<const Mix> all) { auto x = std::make_shared<Project> (*q); x->take = song->take; x->bpm = song->bpm; x->timing = song->timing; bounced = ids; exporter = std::make_unique<Exporter> (x, all, s); });
}

// ---------------------------------------------------------------- keeping the host's song
bool VideoProcessor::startCapture()
{
    if (alone || capture != off) return false; capFile = folder ("Songs").getNonexistentChildFile ("Song", ".wav", true); auto s = capFile.createOutputStream(); if (! s) { say ("The song cannot be written to " + capFile.getParentDirectory().getFullPathName()); return false; } juce::WavAudioFormat f; auto* w = f.createWriterFor (s.get(), rate, 2, 24, {}, 0); if (! w) return false; s.release(); capOut = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w, capThread, 1 << 18);
    capPoints.assign (200000, {}); capCount = 0; capSamples = 0; capTake = std::make_shared<SynthTake>(); capSeen = -1; capture = armed; return true;
}
void VideoProcessor::stopCapture() { int a = armed; if (capture.compare_exchange_strong (a, off)) { const juce::ScopedLock l (getCallbackLock()); capOut.reset(); capFile.deleteFile(); return; } int r = running; capture.compare_exchange_strong (r, ended); }
void VideoProcessor::finishCapture()
{
    { const juce::ScopedLock l (getCallbackLock()); capture = off; } capOut.reset(); const double secs = capSamples / rate; if (secs < 0.2) { capFile.deleteFile(); say ("Nothing was captured: the song stopped at once"); return; }
    std::vector<std::pair<double, double>> all (capPoints.begin(), capPoints.begin() + capCount.load()), keep; all.push_back ({ capEnd, secs }); const double first = (all[std::min<size_t> (all.size() - 1, 4)].second - all[0].second) / std::max (1.0e-9, all[std::min<size_t> (all.size() - 1, 4)].first - all[0].first), t0 = all[0].first * first;
    for (size_t i = 0; i < all.size(); ++i) { if (keep.empty() || i + 1 == all.size()) { keep.push_back (all[i]); continue; } const auto &a = keep.back(), &z = all[i + 1]; bool line = true; const size_t from = (size_t) (std::upper_bound (all.begin(), all.begin() + (std::ptrdiff_t) i, a) - all.begin()); for (size_t k = std::max (from, i > 40 ? i - 40 : 0); k <= i && line; ++k) line = std::abs (a.second + (all[k].first - a.first) * (z.second - a.second) / (z.first - a.first) - all[k].second) < 0.002; if (! line) keep.push_back (all[i]); }
    for (auto& k : keep) k.second += t0; const auto take = capTake; const auto f = capFile; edit ([&] (Project& p)
    {
        p.bpm = 60 / std::max (0.01, first); p.timing = keep.size() > 2 ? keep : std::vector<std::pair<double, double>>(); p.take = take; for (auto& t : p.tracks) t.clips.erase (std::remove_if (t.clips.begin(), t.clips.end(), [] (auto& c) { return c.guide; }), t.clips.end()); auto c = makeClip (p, kAudio, capBeat, capEnd - capBeat); c.guide = true; c.name = "The song"; c.file = f.getFullPathName(); c.media = secs; int t = -1; for (int i = 0; i < (int) p.tracks.size(); ++i) if (p.tracks[(size_t) i].name == "Song" && p.tracks[(size_t) i].clips.empty()) t = i; if (t < 0) { Track n; n.id = p.newId(); n.name = "Song"; p.tracks.push_back (n); t = (int) p.tracks.size() - 1; } p.add (t, c);
    }); say ("The song is captured, with its tempo and knobs. Export now has the sound"); capTake.reset();
}
bool VideoProcessor::startRecording (ScreenRecorder::Source s, const String& layer, int like) // with the mixer's sound
{
    if (recording()) return false; std::vector<std::shared_ptr<SoundTap>> taps { desk.listen() }; desk.strip ("internal")->most = 0;
    together = std::make_shared<Together>(); together->waiting = 1; together->beat = [this] { return beat(); }; beginSync(); recordFrom = beat(); recordLike = like; recorder = std::make_unique<ScreenRecorder> (std::move (s), 30, folder ("Recordings").getNonexistentChildFile (layer + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H.%M.%S"), ".mp4", false), std::move (taps), together); recorder->layer = layer; recordCamera = like != 0; return true;
}
void VideoProcessor::setObs (bool on) { if (! on) { obs.reset(); return; } if (obs) return; obs = std::make_unique<ObsFeed> (*this); if (obs->error().isNotEmpty()) { say ("OBS: " + obs->error()); obs.reset(); } }
void VideoProcessor::getStateInformation (juce::MemoryBlock& m)
{
    juce::MemoryOutputStream o (m, false); o.writeInt (0x31564c54); juce::GZIPCompressorOutputStream z (o, 6); juce::XmlElement x ("STATE"); for (auto* k : knobs) x.setAttribute (k->paramID, k->get()); x.setAttribute ("file", file.getFullPathName()); x.setAttribute ("w", ui.w); x.setAttribute ("h", ui.h); x.setAttribute ("tools", ui.tools); x.setAttribute ("obs", obs != nullptr); x.setAttribute ("obsSound", obsSound.load()); x.setAttribute ("mixer", ui.mixer); x.setAttribute ("sync", ui.sync); x.setAttribute ("syncWait", ui.wait); x.setAttribute ("cameraLate", ui.cameraLate); { auto put = [&x] (const Desk::Strip& k) { auto* e = x.createNewChildElement ("STRIP"); e->setAttribute ("id", k.id); e->setAttribute ("name", k.name); e->setAttribute ("gain", k.gain.load()); e->setAttribute ("mute", k.mute.load()); }; for (auto& k : desk.strips()) put (*k); put (*desk.out); } x.createNewChildElement ("P")->addTextElement (now->toXml()); z.writeString (x.toString());
}
void VideoProcessor::setStateInformation (const void* d, int n)
{
    juce::MemoryInputStream i (d, (size_t) std::max (0, n), false); if (i.readInt() != 0x31564c54) return; juce::GZIPDecompressorInputStream z (i); const auto x = juce::parseXML (z.readString()); if (! x) return; for (auto* k : knobs) if (x->hasAttribute (k->paramID)) *k = (float) x->getDoubleAttribute (k->paramID); obsSound = x->getBoolAttribute ("obsSound", true); ui.mixer = x->getBoolAttribute ("mixer", true); ui.sync = x->getBoolAttribute ("sync"); ui.wait = juce::jlimit (0.0, 30.0, x->getDoubleAttribute ("syncWait", 3)); ui.cameraLate = juce::jlimit (-500, 1000, x->getIntAttribute ("cameraLate"));
    for (auto* e : x->getChildWithTagNameIterator ("STRIP")) { const auto id = e->getStringAttribute ("id"); auto k = id == "mix" ? desk.out : desk.strip (id, e->getStringAttribute ("name")); k->gain = juce::jlimit (0.0f, 2.0f, (float) e->getDoubleAttribute ("gain", 1)); if (id != "mic" && id != "computer") k->mute = e->getBoolAttribute ("mute"); } // a microphone is never opened by a song
    Project p; auto* e = x->getChildByName ("P"); if (! e || ! Project::fromXml (e->getAllSubText(), p)) return;
    auto go = [this, p = std::move (p), f = x->getStringAttribute ("file"), w = x->getIntAttribute ("w", 1180), h = x->getIntAttribute ("h", 760), t = x->getIntAttribute ("tools", 280), ob = x->getBoolAttribute ("obs")] () mutable { setObs (ob); file = File::isAbsolutePath (f) ? File (f) : File(); ui.w = juce::jlimit (760, 4000, w); ui.h = juce::jlimit (480, 3000, h); ui.tools = juce::jlimit (150, 1500, t); set (std::move (p)); };
    if (juce::MessageManager::existsAndIsCurrentThread()) go(); else { juce::WeakReference<VideoProcessor> me (this); juce::MessageManager::callAsync ([me, go] () mutable { if (me) go(); }); }
}
} // namespace tv
