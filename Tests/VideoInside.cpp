// The video editor inside Twinlane, as it is used: the window is open, a stand-in for the sound card asks for sound in real time, and
// everything that belongs to the message thread is done there.
#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include "../Source/ProjectIO.h"
#include "../Video/Source/VideoEditor.h"
#include "../Source/VideoRoom.h"
#include <iostream>
using namespace tl;
static int bad = 0;
#define CHECK(x) do { const bool ok_ = (x); bad += ! ok_; std::cout << (ok_ ? "  ok    " : "  FAIL  ") << #x << std::endl; } while (0)
static void on (std::function<void()> f) { juce::MessageManager::getInstance()->callFunctionOnMessageThread ([] (void* d) -> void* { (*static_cast<std::function<void()>*> (d))(); return nullptr; }, &f); }
static void rest (int ms) { juce::Thread::sleep (ms); }
struct Card : juce::Thread // the sound card
{
    explicit Card (Processor& q) : juce::Thread ("card"), p (q) { startThread (juce::Thread::Priority::high); } ~Card() override { stopThread (3000); } Processor& p; std::atomic<float> top { 0 }, worst { 0 };
    void run() override { juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; double t = juce::Time::getMillisecondCounterHiRes(); while (! threadShouldExit()) { b.clear(); { const juce::ScopedLock l (p.getCallbackLock()); p.processBlock (b, m); } top = std::max (top.load(), b.getMagnitude (0, 256)); t += 256 / 48.0; const double now = juce::Time::getMillisecondCounterHiRes(); if (now < t) juce::Thread::sleep (std::max (1, (int) (t - now))); else { worst = std::max (worst.load(), (float) (now - t)); if (now - t > 200) t = now; } } }
};
static void png (const juce::Image& i, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
static SamplePtr tone (double hz) { auto d = std::make_shared<SampleData>(); d->rate = 48000; d->name = "tone"; d->audio.setSize (1, 48000); for (int i = 0; i < 48000; ++i) d->audio.setSample (0, i, 0.5f * (float) std::sin (i * hz * juce::MathConstants<double>::twoPi / 48000)); d->buildPeaks(); return d; }

int videoInside (Processor& p, juce::File out)
{
    out.createDirectory(); Card card (p); std::unique_ptr<juce::DocumentWindow> win; Editor* ed = nullptr; int track = 0;
    struct Win : juce::DocumentWindow { Win() : DocumentWindow ("Twinlane", juce::Colours::black, allButtons) { setUsingNativeTitleBar (true); } void closeButtonPressed() override {} };
    on ([&]
    {
        auto s = std::make_shared<Song>(); s->layout = { 0, 1 }; s->tracks[0].name = "Lead"; s->tracks[1].name = "Bass"; s->bpm = 120; s->lpb = 4; s->patterns = { std::make_shared<Pattern> (16), std::make_shared<Pattern> (16) }; s->order = { 0, 1, 0 }; p.replaceSong (s); const int k = p.addInstrument (makeInstrument (tone (440)));
        p.edit ([k] (Song& x) { auto q = std::make_shared<Pattern> (*x.patterns[1]); q->tracks[0].cell (0, 0) = { 69, k, 127, 0 }; x.patterns[1] = q; }); track = p.song().layout[0]; p.engine.songMode = true;
        win = std::make_unique<Win>(); ed = dynamic_cast<Editor*> (p.createEditor()); win->setContentOwned (ed, true); win->setVisible (true);
    });
    std::cout << "A song without video\n"; CHECK (p.videoIfAny() == nullptr); juce::MemoryBlock plain; on ([&] { p.getStateInformation (plain); }); rest (300);
    auto press = [&] (int key, int mods = 0) { on ([&] { auto* f = juce::Component::getCurrentlyFocusedComponent(); juce::KeyPress k (key, juce::ModifierKeys (mods), 0); for (auto* c = f != nullptr && ed->isParentOf (f) ? f : ed; c != nullptr; c = c->getParentComponent()) if (c->keyPressed (k)) break; }); };
    std::cout << "Opening the Video view\n"; press ('V', juce::ModifierKeys::altModifier); rest (900); CHECK (p.videoIfAny() != nullptr); auto* v = &p.video().editor(); CHECK (v->host != nullptr && ! v->alone); juce::MemoryBlock looked; on ([&] { p.getStateInformation (looked); }); CHECK (looked == plain); // looking at it adds nothing to the song
    on ([&] { png (ed->createComponentSnapshot (ed->getLocalBounds()), out.getChildFile ("inside.png")); });
    tv::VideoEditor* view = nullptr; on ([&] { for (auto* c : ed->getChildren()) if (auto* e = dynamic_cast<tv::VideoEditor*> (c)) view = e; }); CHECK (view != nullptr && view->isShowing()); if (! view) return bad;

    std::cout << "Playing together\n"; card.worst = 0; press (juce::KeyPress::spaceKey); rest (1200); CHECK (p.engine.playing && v->playing()); double a = 0, b = 0; on ([&] { a = p.engine.songLine / 4; b = v->beat(); }); std::cout << "        beat " << a << " in the song, " << b << " in the video\n"; CHECK (a > 1.5 && std::abs (a - b) < 0.12);
    rest (1500); on ([&] { a = p.engine.songLine / 4; b = v->beat(); }); std::cout << "        beat " << a << " in the song, " << b << " in the video, in the second pattern\n"; CHECK (p.engine.seqPos == 1 && a > 4 && std::abs (a - b) < 0.12);
    tv::Follow f; v->followed (f); std::cout << "        Lead: loud " << f.v[(size_t) track * 2] << ", pitch " << f.v[(size_t) track * 2 + 1] << ".  Bass: " << f.v[2] << "\n"; CHECK (f.v[0] > 0.1f && std::abs (f.v[1] - (78 - 28) / 60.0f) < 0.03f /* the sample is an A, played nine keys above its own */ && f.v[2] < 0.001f); std::cout << "        the sound was at most " << card.worst << " ms late\n";
    press (juce::KeyPress::spaceKey); rest (300); CHECK (! p.engine.playing && ! v->playing());
    std::cout << "Clicking in the video's timeline\n"; on ([&] { v->seek (6.5); }); rest (250); on ([&] { b = v->beat(); }); CHECK (std::abs (b - 6.5) < 0.01 && p.engine.seqPos == 1); press (juce::KeyPress::spaceKey); rest (400); on ([&] { b = v->beat(); }); std::cout << "        plays on from beat " << b << "\n"; CHECK (b > 6.6 && b < 7.6); on ([&] { v->seek (1); }); rest (250); on ([&] { b = v->beat(); }); CHECK (p.engine.playing && p.engine.seqPos == 0 && b > 1 && b < 2.2); on ([&] { v->play (false); }); rest (250); CHECK (! p.engine.playing);

    std::cout << "Saved with the song\n"; int text = 0; on ([&] { v->edit ([&] (tv::Project& q) { auto c = tv::makeClip (q, tv::kText, 0, 12); c.text = "HELLO FROM INSIDE"; c.lfos.push_back ({ tv::pOpacity, tv::kWaves + track * 2, 1.0f, 4, 0 }); c.v[tv::pOpacity] = 0; text = c.id; q.add (q.freeTrack (0, 12, "Text"), c); }); v->ui.clip = text; });
    CHECK (v->sourceText (tv::kWaves + track * 2) == "Lead loudness"); rest (1500); on ([&] { png (ed->createComponentSnapshot (ed->getLocalBounds()), out.getChildFile ("inside-clip.png")); });
    auto words = [&] { juce::String t; for (auto& k : v->project()->tracks) for (auto& c : k.clips) if (c.kind == tv::kText) t << c.text << "|"; return t; }; juce::MemoryOutputStream mo; on ([&] { saveSong (p.songToSave(), mo); }); std::shared_ptr<Song> back; { juce::MemoryInputStream mi (mo.getData(), mo.getDataSize(), false); back = loadSong (mi); } CHECK (back && ! back->video->data.isEmpty());
    on ([&] { p.edit ([] (Song& s) { s.bpm = 121; }); p.undo(); }); CHECK (words().contains ("HELLO")); // undoing notes leaves the video alone
    on ([&] { p.replaceSong (starterSong (false)); }); CHECK (! words().contains ("HELLO")); on ([&] { p.undo(); }); CHECK (words().contains ("HELLO")); on ([&] { p.replaceSong (starterSong (false)); p.replaceSong (back); }); CHECK (words().contains ("HELLO")); on ([&] { p.engine.songMode = true; });
    press ('Z', juce::ModifierKeys::commandModifier); CHECK (words().contains ("HELLO")); // a song that was just opened has nothing to undo in its video

    std::cout << "Export: the picture with the mix\n"; const auto mp4 = out.getChildFile ("inside.mp4"); mp4.deleteFile(); std::atomic<int> state { 0 }; juce::String error;
    on ([&] { v->withSong ([&] (tv::ProjectPtr q, std::shared_ptr<const tv::Mix> m) { std::cout << "        the song took down " << q->take->heard.size() << " moments\n"; tv::ExportSettings s; s.file = mp4; s.w = 320; s.h = 180; s.to = 12; v->exporter = std::make_unique<tv::Exporter> (q, m, s); state = 1; }); });
    for (int i = 0; i < 600 && state < 2; ++i) { rest (100); if (state == 1) on ([&] { if (! v->exporter) state = 2; /* the window was first */ else if (v->exporter->done) { error = v->exporter->error; v->exporter.reset(); state = 2; } }); } CHECK (state == 2 && error.isEmpty() && mp4.existsAsFile()); if (error.isNotEmpty()) std::cout << error << "\n";
    if (mp4.existsAsFile()) { tv::ComThread com; const auto s = tv::loadSound (mp4); CHECK (s != nullptr); if (s) { double first = -1; for (size_t i = 0; i < s->size() && first < 0; ++i) if (std::abs (s->x[0][i]) > 1500) first = (double) i / s->rate; std::cout << "        the note comes at " << first << " s, the file is " << s->seconds() << " s\n"; CHECK (std::abs (first - 2) < 0.06 && std::abs (s->seconds() - 6) < 0.2); }
        juce::String e; auto r = tv::openVideo (mp4, e); auto light = [&] (double t) { long n = 0; const auto q = r->at (t, 180); for (size_t i = 0; i < q->px.size(); i += 4) n += q->px[i] + q->px[i + 1] + q->px[i + 2]; return (double) n / (double) q->px.size(); }; if (r) { const double x = light (1), y = light (2.4); std::cout << "        light " << x << " before the note, " << y << " while it sounds\n"; CHECK (y > x + 1); } else CHECK (false); } // the text is seen while Lead sounds

    std::cout << "A video's own sound\n"; const auto wav = out.getChildFile ("beep.wav"); { juce::AudioBuffer<float> x (2, 96000); for (int i = 0; i < 96000; ++i) for (int c = 0; c < 2; ++c) x.setSample (c, i, 0.4f * (float) std::sin (i * 0.05)); writeWav (wav, x, 48000); } on ([&] { v->import ({ wav.getFullPathName() }, 0, -1); }); rest (1200); on ([&] { p.toStart(); }); rest (300); card.top = 0; on ([&] { p.togglePlay(); }); rest (900); CHECK (card.top > 0.2f); on ([&] { p.togglePlay(); }); rest (300); card.top = 0; rest (200); CHECK (card.top < 0.001f);
    press (juce::KeyPress::escapeKey); rest (300); bool gone = false; on ([&] { gone = std::none_of (ed->getChildren().begin(), ed->getChildren().end(), [] (auto* c) { return dynamic_cast<tv::VideoEditor*> (c) != nullptr; }); }); CHECK (gone); on ([&] { png (ed->createComponentSnapshot (ed->getLocalBounds()), out.getChildFile ("grid.png")); });
    on ([&] { p.toStart(); }); rest (200); card.top = 0; on ([&] { p.togglePlay(); }); rest (700); CHECK (card.top > 0.2f); on ([&] { p.togglePlay(); }); // heard without its window
    on ([&] { win.reset(); }); return bad;
}
int runVideoInside (Processor& p, juce::File out)
{
    std::atomic<int> r { 1 }; juce::Thread::launch ([&] { r = videoInside (p, out); juce::MessageManager::getInstance()->stopDispatchLoop(); }); juce::MessageManager::getInstance()->runDispatchLoop(); return r;
}
