#include "Processor.h"
#include "VideoRoom.h"
#include "../Video/Source/VideoEditor.h"
using namespace tl;

namespace
{
struct Tap : TrackTap
{
    explicit Tap (tv::TrackEars& e) : ears (e) {} tv::TrackEars& ears;
    void put (int t, const float* l, const float* r, int n) override { ears.put (t, l, r, n); }
    void settle (int n, double) override { ears.settle (n); }
};
struct Listener : Tap // for an export: writes down what the channels do, 60 times a second
{
    Listener (tv::TrackEars& e, tv::SongSound& s, double linesPerBeat) : Tap (e), to (s), lpb (linesPerBeat) {} tv::SongSound& to; const double lpb; int since = 1 << 30;
    void settle (int n, double line) override { Tap::settle (n, line); since = since > (1 << 29) ? 0 : since + n; if (since != 0 && since < to.rate / 60) return; ears.listen (since / to.rate); since = 0; tv::Follow f; ears.read (f); tv::SynthTake::Heard h; h.beat = std::max (0.0, line / lpb); h.v = f.v; if (to.heard.empty() || to.heard.back().v != h.v) to.heard.push_back (h); }
};
}

struct VideoRoom::In : tv::Host, juce::AudioPlayHead
{
    explicit In (Processor& q) : p (q), tap (ears) {}
    // ---- what the video editor asks of Twinlane
    void play (bool on) override { if (on != p.engine.playing.load()) p.togglePlay (startLine()); }
    bool wholeSong() override { if (p.song().order.size() < 2) return false; p.engine.songMode = true; return true; }
    void seek (double b) override
    {
        const auto& s = p.song(); if (s.order.empty()) return; double line = std::max (0.0, b * s.lpb), from = 0; int k = 0;
        for (; k + 1 < (int) s.order.size(); ++k) { const double len = s.patterns[(size_t) s.order[(size_t) k]]->lines; if (line - from < len) break; from += len; } const int len = s.patterns[(size_t) s.order[(size_t) k]]->lines; const double in2 = juce::jlimit (0.0, len - 1.0e-3, line - from);
        cueFrom = from; cueIn = in2; cue = b; p.goTo (k, in2);
    }
    double startLine() const { return cue >= 0 && std::abs (p.engine.songLine - cueFrom) < 0.01 ? cueIn.load() : 0.0; }
    juce::String channel (int t) const override { const auto& s = p.song(); return s.has (t) ? s.tracks[(size_t) t].name : juce::String(); }
    bool whileMuted (int t) const override { return p.song().has (t) && p.song().tracks[(size_t) t].videoMuted; }
    void setWhileMuted (int t, bool b) override { p.edit ([=] (Song& s) { if (s.has (t)) s.tracks[(size_t) t].videoMuted = b; }); }
    std::vector<int> channels() const override { return p.song().layout; }
    double songBeats() const override { return songLines (p.song()) / p.song().lpb; }
    void song (std::function<void (std::shared_ptr<tv::SongSound>)> done) override
    {
        auto s = std::make_shared<Song> (p.songToSave()); bool coded = s->master.code.running(); for (int t : s->layout) coded |= s->tracks[(size_t) t].code.running(); const double rate = p.rate();
        juce::Thread::launch ([s, rate, coded, done]
        {
            auto r = std::make_shared<tv::SongSound>(); r->rate = rate; r->bpm = s->bpm; r->beats = songLines (*s) / s->lpb; auto own = std::make_unique<tv::TrackEars>(); own->prepare (rate); unsigned u = 0; for (int t : s->layout) u |= 1u << t; own->used = u; Listener ear (*own, *r, s->lpb);
            const auto frames = (juce::int64) (songLines (*s) * samplesPerLine (*s, rate)); auto b = renderOffline (s, rate, true, 0, frames, usesTails (*s) ? (juce::int64) (rate * 12) : 0, 2, &ear); int end = b.getNumSamples(); while (end - 1024 > (int) frames && b.getMagnitude (end - 1024, 1024) < 1.0e-4f) end -= 1024; b.setSize (2, end, true); r->audio = std::move (b);
            if (coded) r->note = "Live code is not in this sound. Export > Capture the song as it plays has everything"; juce::MessageManager::callAsync ([r, done] { done (r); });
        });
    }
    // ---- what it is told about the song
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpmNow); i.setIsPlaying (on); i.setPpqPosition (beatNow); i.setTimeSignature (TimeSignature { 4, 4 }); return i; }

    Processor& p; Tap tap; std::unique_ptr<tv::VideoProcessor> v; std::shared_ptr<VideoKeep> from; int kept = -1; juce::MidiBuffer none; bool on = false, was = false; double bpmNow = 120, beatNow = 0;
    std::atomic<double> cue { -1 }, cueFrom { 0 }, cueIn { 0 }, bpm { 120 }, lpb { 4 };
};

VideoRoom::VideoRoom (Processor& p) : in (std::make_unique<In> (p)) { in->v = std::make_unique<tv::VideoProcessor> (in.get()); in->v->setPlayHead (in.get()); prepare (p.rate(), 1024); songChanged(); p.engine.trackTap = &in->tap; }
VideoRoom::~VideoRoom() { in->p.engine.trackTap = nullptr; in->v.reset(); }
void VideoRoom::prepare (double rate, int block) { in->ears.prepare (rate); in->v->setRateAndBufferSizeDetails (rate, block); in->v->prepareToPlay (rate, block); }
void VideoRoom::process (juce::AudioBuffer<float>& out)
{
    auto& e = in->p.engine; const int n = out.getNumSamples(); in->tap.settle (n, 0); if (out.getNumChannels() < 2) return; const double lpb = std::max (1.0, in->lpb.load()), rate = std::max (1.0, e.sampleRate()), speed = e.linesPerSample; in->on = e.playing; in->bpmNow = in->on && speed > 0 ? speed * rate * 60 / lpb : in->bpm.load();
    const double line = e.songLine; if (in->on) { in->cue = -1; in->beatNow = std::max (0.0, line / lpb - n / rate * in->bpmNow / 60); } else { const double c = in->cue; in->beatNow = c >= 0 && std::abs (line - in->cueFrom) < 0.01 ? c : line / lpb; }
    juce::AudioBuffer<float> two (out.getArrayOfWritePointers(), 2, n); in->v->processBlock (two, in->none);
}
void VideoRoom::songChanged()
{
    const auto& s = in->p.song(); in->bpm = s.bpm; in->lpb = s.lpb; unsigned u = 0; for (int t : s.layout) u |= 1u << t; in->ears.used = u; if (in->from == s.video) { ++in->v->version; return; } in->from = s.video;
    juce::MemoryBlock d; { const juce::ScopedLock l (in->from->lock); d = in->from->data; } if (d.isEmpty()) { auto q = tv::starter(); q.bpm = s.bpm; in->v->file = juce::File(); in->v->set (std::move (q)); } else in->v->setStateInformation (d.getData(), (int) d.getSize()); in->v->dirty = false; in->kept = in->v->version;
}
bool VideoRoom::keep (bool always)
{
    if (! always && in->kept == in->v->version) return false; in->kept = in->v->version; if (! in->v->dirty && ! in->v->canUndo()) { const juce::ScopedLock l (in->from->lock); if (in->from->data.isEmpty()) return false; } /* only looked at */ juce::MemoryBlock d; in->v->getStateInformation (d); const juce::ScopedLock l (in->from->lock); if (d == in->from->data) return false; in->from->data = std::move (d); return true;
}
tv::VideoProcessor& VideoRoom::editor() { return *in->v; }
double VideoRoom::startLine() const { return in->startLine(); }
void VideoRoom::undo() { in->v->undo(); } void VideoRoom::redo() { in->v->redo(); }
std::unique_ptr<juce::Component> VideoRoom::view() { return std::unique_ptr<juce::Component> (in->v->createEditor()); }
