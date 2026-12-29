// The mini games in Demos/. They are ordinary songs: ChucK is the game, the Video view shows the rules and the score, and you play on the keys of channel 1.
// "TwinlaneAppTests --make-games Demos" writes them again, "--games" plays them with a robot.
#include "../Source/Processor.h"
#include "../Source/ProjectIO.h"
#include "../Source/Signals.h"
#include "../Source/Shared.h"
#include "../Source/Effects.h"
#include "../Video/Source/VideoProcessor.h"
#include <iostream>
using namespace tl; using juce::String;

struct Game { const char *file, *title, *rules, *code; juce::uint32 colour; int shape; const char *left, *right; /* the two signs of a rule that changes */ };
// What every game shares. note1 is the note that you play on channel 1: Z is C, X is D, C is E and so on.
static const char* const kCommon = R"(
int score; int mode;
fun float by(float easy, float medium, float hard) { if (mode == 1) return easy; if (mode == 2) return medium; return hard; }
[0, 4, 7, 12, 16, 19, 24, 28] @=> int glory[];
fun void show() { TL.send("score", score / 8.0); }
fun int key() { TL.on("note1") => now; return TL.value("note1") $ int; }
fun void tone(float hz, float gain, dur len) { SinOsc a => ADSR e => dac; SinOsc b => e; hz => a.freq; hz * 2.003 => b.freq; gain => a.gain; gain * 0.3 => b.gain; e.set(5::ms, 60::ms, 0.6, 120::ms); e.keyOn(); len => now; e.keyOff(); 150::ms => now; }
fun void buzz() { SqrOsc a => LPF f => ADSR e => dac; 500 => f.freq; 82 => a.freq; 0.16 => a.gain; e.set(4::ms, 40::ms, 0.8, 60::ms); e.keyOn(); 220::ms => now; e.keyOff(); 80::ms => now; }
fun void point() { spork ~ tone(Std.mtof(72 + score), 0.14, 70::ms); }
fun void more() { if (score < 8) score++; show(); point(); }
fun void less() { if (score > 0) score--; show(); spork ~ buzz(); }
fun void choose() { // Z easy, X medium, C hard
  0 => score; show(); TL.send("win", 0); 0 => mode;
  while (mode == 0) { key() % 12 => int k; if (k == 0) 1 => mode; if (k == 2) 2 => mode; if (k == 4) 3 => mode; }
  <<< "Mode", mode >>>; TL.fire("begin", mode); 900::ms => now;
}
fun void won() { <<< "You win" >>>; TL.send("win", 1); TL.fire("won", 1); for (0 => int i; i < 8; i++) { spork ~ tone(Std.mtof(60 + glory[i]), 0.13, 260::ms); 130::ms => now; } 2::second => now; }
)";
static const Game kGames[] {
{ "Bell or Duck", "BELL OR DUCK", "Press any key the moment you hear the bell, and only then.\nEvery other sound is a trap.\nAt the gong the rule changes: bell, then duck, then bell.",
R"(
[1.0, 1.48, 2.1, 2.7, 3.6] @=> float metal[];
int rule; int hot; int answered; int running;
fun void bell() { SinOsc m => SinOsc c => ADSR e => dac; 2 => c.sync; 988 => c.freq; 988 * 2.76 => m.freq; 900 => m.gain; 0.3 => c.gain; e.set(1::ms, 900::ms, 0, 10::ms); e.keyOn(); 900::ms => now; }
fun void quack() { SawOsc a => BPF f => ADSR e => dac; 3 => f.Q; 1.1 => a.gain; e.set(6::ms, 150::ms, 0.2, 60::ms); e.keyOn(); for (0 => int i; i < 24; i++) { 330 - i * 5 => a.freq; 1300 - Math.fabs(i - 8) * 55 => f.freq; 8::ms => now; } e.keyOff(); 70::ms => now; }
fun void drum() { SinOsc a => ADSR e => dac; 0.5 => a.gain; e.set(1::ms, 200::ms, 0, 5::ms); e.keyOn(); for (0 => int i; i < 40; i++) { 60 + 160 * Math.exp(-i / 6.0) => a.freq; 5::ms => now; } }
fun void bird() { SinOsc a => ADSR e => dac; 0.2 => a.gain; e.set(5::ms, 10::ms, 1, 20::ms); for (0 => int k; k < 3; k++) { e.keyOn(); for (0 => int i; i < 12; i++) { 2300 + 120 * i => a.freq; 5::ms => now; } e.keyOff(); 40::ms => now; } }
fun void drop() { SinOsc a => ADSR e => dac; 0.3 => a.gain; e.set(2::ms, 90::ms, 0, 5::ms); e.keyOn(); for (0 => int i; i < 20; i++) { 420 + i * i * 4 => a.freq; 5::ms => now; } }
fun void gong() { for (0 => int i; i < 5; i++) spork ~ tone(98 * metal[i], 0.11, 1400::ms); 1600::ms => now; }
fun void sound(int k) { if (k == 0) bell(); if (k == 1) quack(); if (k == 2) drum(); if (k == 3) bird(); if (k == 4) drop(); }
fun void you() { while (true) { key(); if (running) { if (hot && !answered) { 1 => answered; more(); } else if (!answered) { 1 => answered; less(); } } } }
fun void sign() { TL.send("rule", rule); }
show(); sign(); spork ~ you();
while (true) {
  0 => running; choose(); 0 => rule; sign(); 0 => int last; 1 => running;
  while (score < 8) {
    Math.random2(2, 4) => int k; if (Math.randomf() < 0.42) rule => k; else if (Math.randomf() < 0.4) 1 - rule => k;
    k == rule => hot; 0 => answered; TL.fire("hot", hot); spork ~ sound(k);
    (by(1.7, 1.25, 0.9) + Math.randomf() * 0.4)::second => now;
    if (hot && !answered) less();
    0 => hot; 1 => answered;
    if (score >= last + 3 && score < 8) { score => last; 1 - rule => rule; spork ~ gong(); sign(); 1900::ms => now; }
    if (score < last) score => last;
  }
  0 => running; won();
}
)", 0xff2a4d7a, tv::sRings, "NOW: THE BELL", "NOW: THE DUCK" },
{ "Follow Me", "FOLLOW ME", "Listen to the tune, then play it back on the keys.\nEach time you are right it grows by a note.\nEasy has three notes, medium five, hard all seven white keys.",
R"(
int tune[64];
[0, 4, 7] @=> int three[]; [0, 2, 4, 7, 9] @=> int five[]; [0, 2, 4, 5, 7, 9, 11] @=> int seven[];
fun void ask(int n, dur step) { TL.send("rule", 0); 400::ms => now; for (0 => int i; i < n; i++) { TL.fire("ask", tune[i]); spork ~ tone(Std.mtof(60 + tune[i]), 0.22, step * 0.7); step => now; } TL.send("rule", 1); TL.fire("yours", n); }
show(); TL.send("rule", 0);
while (true) {
  choose(); seven @=> int from[]; if (mode == 1) three @=> from; if (mode == 2) five @=> from; for (0 => int i; i < 64; i++) { from[Math.random2(0, from.size() - 1)] => tune[i]; if (i > 1) while (tune[i] == tune[i - 1] && tune[i] == tune[i - 2]) from[Math.random2(0, from.size() - 1)] => tune[i]; }
  while (score < 8) {
    score + 1 => int n; ask(n, by(620, 500, 380)::ms); 1 => int right;
    for (0 => int i; i < n && right; i++) if ((key() + 120) % 12 != tune[i]) 0 => right;
    250::ms => now; if (right) more(); else { spork ~ buzz(); } 600::ms => now;
  }
  won();
}
)", 0xff5a2a7a, tv::sWeave, "LISTEN", "YOUR TURN" },
{ "Keep the Beat", "KEEP THE BEAT", "You get a few clicks. Then they stop, and you go on without them.\nPress a key on every beat you no longer hear.\nSix of eight in time is a point, all eight are two. Hard wants you closer.",
R"(
fun void click(float hz) { SinOsc a => ADSR e => dac; hz => a.freq; 0.35 => a.gain; e.set(1::ms, 35::ms, 0, 2::ms); e.keyOn(); 40::ms => now; }
show(); TL.send("rule", 0);
while (true) {
  choose();
  while (score < 8) {
    (60.0 / Math.random2f(by(85, 75, 60), by(115, 135, 160)))::second => dur beat; by(8, 6, 4) $ int => int clicks;
    TL.send("rule", 0); for (0 => int i; i < clicks; i++) { TL.fire("click", beat / second); spork ~ click(i % 4 == 0 ? 1760 : 1320); beat => now; } TL.send("rule", 1);
    now => time due; TL.fire("yours", beat / second); // the first of yours is here
    0 => int hits; 0 => int good; 0 => int off; while (hits < 8 && score < 8) {
      key(); now - due => dur late; Math.round(late / beat) => float whole; if (whole > 2) break; // you stopped
      late - whole * beat => dur miss; Std.fabs(miss / beat) => float x; <<< "off by", miss / ms, "ms" >>>;
      if (x < by(0.2, 0.13, 0.08)) good++; else { off++; spork ~ buzz(); } now - miss * 0.5 + beat => due; hits++; if (off > 3) break;
    }
    500::ms => now; if (good >= 6) { more(); 150::ms => now; if (good == 8) more(); } else less(); // six of eight is a point, all eight are two
    900::ms => now;
  }
  won();
}
)", 0xff7a4a1a, tv::sBars, "LISTEN", "GO ON ALONE" },
{ "Higher or Lower", "HIGHER OR LOWER", "Two notes. Was the second higher or lower?\nLower: a key from Z to C.   Higher: a key from B to M.\nEach time you are right they come closer together.",
R"(
show(); TL.send("rule", 0);
while (true) {
  choose(); by(5, 2, 1) => float gap;
  while (score < 8) {
    Math.random2f(55, 74) => float a; Math.random2(0, 1) => int up; TL.send("rule", 0); 300::ms => now;
    tone(Std.mtof(a), 0.25, 450::ms); 150::ms => now; tone(Std.mtof(a + (up ? gap : -gap)), 0.25, 450::ms); TL.send("rule", 1); TL.fire("yours", up);
    int k; do { (key() + 120) % 12 => k; } while (k == 5 || k == 6);
    if ((k > 6) == up) { more(); gap * 0.68 => gap; } else { less(); Math.min(6, gap * 1.5) => gap; } <<< "Now", gap * 100, "cents apart" >>>; 800::ms => now;
  }
  <<< "Your ear can tell", gap * 100, "cents" >>>; won();
}
)", 0xff1a6a5a, tv::sTunnel, "LISTEN", "HIGHER OR LOWER?" },
{ "Spirit Sound", "SPIRIT SOUND", "Your spirit hides in one note. Close your eyes and look for it.\nThe nearer the note you play, the faster its heart beats and the clearer it sings.\nFind it four times.",
R"(
[0, 7, 12, 16] @=> int chord[]; [0, 2, 4, 5, 7, 9, 11] @=> int white[];
int hidden; 12 => int far; int found;
fun void heart() { while (true) { if (!found) spork ~ tone(Std.mtof(48 + (12 - far)), 0.05 + 0.012 * (12 - far), 50::ms); (110 + far * 75)::ms => now; } }
fun void mist() { Noise n => BPF f => Gain g => dac; 4 => f.Q; while (true) { Std.mtof(60 + hidden % 12) * (1 + far * 0.12) => f.freq; 0.02 + 0.012 * far => g.gain; 20::ms => now; } }
fun void warm() { 12 - far => int w; TL.send("rule", w / 12.0); }
fun void sing() { for (0 => int i; i < 4; i++) { spork ~ tone(Std.mtof(hidden + chord[i]), 0.13, 900::ms); 120::ms => now; } 1300::ms => now; }
show(); warm(); spork ~ heart(); spork ~ mist();
while (true) {
  1 => found; 12 => far; warm(); choose();
  while (score < 8) {
    if (mode == 1) 60 + white[Math.random2(0, 6)] => hidden; else if (mode == 2) Math.random2(60, 71) => hidden; else Math.random2(55, 79) => hidden;
    0 => found; 12 => far; warm(); TL.fire("hide", hidden);
    while (!found) { key() => int k; if (mode < 3) 60 + (k + 120) % 12 => k; Math.min(12, Std.abs(k - hidden)) $ int => far; warm(); if (far == 0) 1 => found; }
    score + 1 => score; more(); sing();
  }
  won();
}
)", 0xff3a1a5a, tv::sClouds, "COLD", "WARM" } };

static std::shared_ptr<Song> makeGame (const Game& g)
{
    auto s = std::make_shared<Song>(); s->layout.clear(); s->stage = true; s->bpm = 120; s->lpb = 4; s->sheet.title = g.file; s->sheet.composer = "Twinlane mini game"; s->patterns = { std::make_shared<Pattern> (64) }; s->order = { 0 }; auto keys = std::make_shared<Instrument> (*makeSynth (6)); keys->name = "Your keys"; s->instruments = { keys };
    enum { you, game, scoreT, sign, win }; const char* const names[] { "You", "Game", "Score", "Sign", "Win" }; for (int t = 0; t < 5; ++t) { s->layout.push_back (t); auto& x = s->tracks[(size_t) t]; x.name = names[t]; x.params[pVolume] = t == you ? 0.5f : 0.75f; x.cols = 1; if (t >= scoreT) { x.mute = true; x.videoMuted = true; } }
    auto code = [&] (int t, const String& text, const char* name) { auto& c = s->tracks[(size_t) t].code; c.text[0] = text; c.lang[0] = "ck"; c.names[0] = name; c.playing = 0; };
    code (game, "// " + String (g.title) + "\n// " + String (g.rules).replace ("\n", "\n// ") + "\n// Press Play, then a key on channel 1:  Z easy   X medium   C hard. Eight points win.\n// Change anything here and press Ctrl+Enter: it is only a song.\n" + String (kCommon).trimStart() + String (g.code).trimStart(), g.file);
    // These two make no sound: they turn a number into a pitch, or a loudness, and the pictures follow that.
    auto pitch = [] (const char* what, int low, int wide) { return "// The number " + String (what) + " as a pitch that only the pictures hear.\nSinOsc s => dac; 0.4 => s.gain; while (true) { Std.mtof(" + String (low) + " + " + String (wide) + " * TL.get(\"" + what + "\", 0)) => s.freq; 10::ms => now; }\n"; };
    code (scoreT, pitch ("score", 34, 54), "Score as a pitch"); code (sign, pitch ("rule", 29, 55), "Sign as a pitch"); code (win, "// Loud once you have won. Only the pictures hear it.\nSinOsc s => dac; 330 => s.freq; while (true) { TL.get(\"win\", 0) => s.gain; 10::ms => now; }\n", "Win as a loudness");
    s->master.notebook = String (g.title) + "\n\n" + g.rules + "\n\nPress Play and open the Video view. Then, on channel 1: Z easy, X medium, C hard. Eight points win.\n";

    tv::Project p; p.bpm = 120; const double all = 100000; auto loud = [] (int t) { return tv::kWaves + t * 2; }; auto high = [] (int t) { return tv::kWaves + t * 2 + 1; };
    for (auto* n : { "Win", "Score", "Sign", "Rules", "Picture" }) { tv::Track t; t.id = p.newId(); t.name = n; p.tracks.push_back (t); }
    auto text = [&] (int layer, const String& what, float size, float y, float x = 0) { auto c = tv::makeClip (p, tv::kText, 0, all); c.text = what; c.name = what.upToFirstOccurrenceOf ("\n", false, false); c.v[tv::pTextSize] = size; c.v[tv::pY] = y; c.v[tv::pX] = x; c.v[tv::pOutline] = 0.15f; return std::pair { layer, c }; };
    { auto [l, c] = text (0, "YOU WIN", 0.23f, 0.2f); c.v[tv::pOpacity] = 0; c.colour = 0xffffe060; c.lfos.push_back ({ tv::pOpacity, loud (win), 2.0f, 4, 0 }); p.add (l, c); }
    { String row ("POINTS  "); for (int k = 1; k <= 8; ++k) row << "  " << k << "    "; auto [l, c] = text (1, row, 0.065f, 0.82f); c.align = 0; c.v[tv::pReveal] = 0; c.colour = 0xff80ffb0; c.lfos.push_back ({ tv::pReveal, high (scoreT), 1.0f, 4, 0 }); p.add (l, c); }
    for (bool second : { false, true }) { auto [l, c] = text (2, second ? g.right : g.left, 0.12f, 0.5f, second ? -1.5f : -0.03f); c.lfos.push_back ({ tv::pX, high (sign), 0.55f, 4, 0 }); c.lfos.push_back ({ tv::pOpacity, high (sign), second ? 1.0f : -1.0f, 4, 0 }); c.v[tv::pOpacity] = second ? 0.0f : 1.0f; tv::Track t; t.id = p.newId(); t.name = second ? "Sign, second" : "Sign, first"; p.tracks[(size_t) l].name = "Sign, first"; if (second) { p.tracks.push_back (t); p.add ((int) p.tracks.size() - 1, c); } else p.add (l, c); }
    { auto [l, c] = text (3, String (g.title), 0.13f, -0.72f); p.add (l, c); auto [m, r] = text (3, String (g.rules) + "\n\nZ easy    X medium    C hard", 0.05f, -0.2f); r.bold = false; r.colour = 0xffe8e8e8; r.v[tv::pOutline] = 0.1f; tv::Track more; more.id = p.newId(); more.name = "Rules, small"; p.tracks.insert (p.tracks.begin() + 4, more); p.add (4, r); juce::ignoreUnused (m); }
    { auto c = tv::makeClip (p, tv::kSynth, 0, all); c.shape = g.shape; c.name = "Picture"; c.v[tv::pSynHue] = juce::Colour (g.colour).getHue(); c.v[tv::pSynSat] = 0.75f; c.v[tv::pOpacity] = 0.45f; c.lfos.push_back ({ tv::pWarp, loud (game), 0.9f, 4, 0 }); c.lfos.push_back ({ tv::pOpacity, loud (game), 0.8f, 4, 0 }); c.lfos.push_back ({ tv::pSynHue, high (sign), 0.35f, 4, 0 }); c.lfos.push_back ({ tv::pFreqX, tv::wDrift, 0.15f, 16, 0 }); for (int k = 0; k < (int) p.tracks.size(); ++k) if (p.tracks[(size_t) k].name == "Picture") { std::rotate (p.tracks.begin() + k, p.tracks.begin() + k + 1, p.tracks.end()); break; } p.add ((int) p.tracks.size() - 1, c); }
    tv::VideoProcessor v; v.set (p); juce::MemoryBlock d; v.getStateInformation (d); s->video = std::make_shared<VideoKeep>(); s->video->data = d; return s;
}
int makeGames (const juce::File& to) { to.createDirectory(); int bad = 0; for (auto& g : kGames) { const auto f = to.getChildFile (String (g.file) + ".twinlane"); f.deleteFile(); juce::FileOutputStream o (f); saveSong (*makeGame (g), o); o.flush(); juce::FileInputStream i (f); const auto s = loadSong (i); const bool ok = s && s->stage && s->tracks[1].code.playing == 0 && s->tracks[1].code.lang[0] == "ck" && ! s->video->data.isEmpty(); bad += ! ok; std::cout << (ok ? "  ok    " : "  FAIL  ") << f.getFileName() << "  " << f.getSize() << " bytes\n"; } return bad; }

// A robot that knows what each game tells it, plays right for a while, wrong once, and has to win. It hears the same sound as you do.
int playGames (Processor& p, const std::function<void()>& tick)
{
    std::vector<int> down, up; int turnOf = 0; auto hear = [&] (double secs) { std::vector<float> v; for (int i = 0; i < std::max (1, (int) (secs * p.rate() / 256)); ++i) { if (++turnOf % 3 == 0) tick(); juce::AudioBuffer<float> x (p.getTotalNumOutputChannels(), 256); x.clear(); juce::MidiBuffer m; for (int n : down) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); for (int n : up) m.addEvent (juce::MidiMessage::noteOff (1, n), 0); down.clear(); up.clear(); p.processBlock (x, m); v.insert (v.end(), x.getReadPointer (0), x.getReadPointer (0) + 256); } return v; };
    int bad = 0; auto& all = Signals::all(); for (auto& g : kGames) for (int mode = 1; mode <= 3; mode += 2)
    {
        auto s = makeGame (g); for (auto& t : s->tracks) for (auto& x : t.code.text) if (x.isNotEmpty()) p.allow (x); p.replaceSong (s); p.engine.midiTrack = 0; hear (0.3); auto press = [&] (int n) { down.push_back (n); hear (0.03); up.push_back (n); }; const String name (g.file);
        SignalEar ear; for (auto* n : { "begin", "hot", "ask", "yours", "click", "hide", "won" }) ear.names.push_back (all.find (n)); enum { begin, hot, ask, yours, click, hide, won }; std::vector<int> tune; int turn = -1, hid = -1, wrong = 0; float value = 0; bool isHot = false, done = false, began = false; auto look = [&] { ear.hear (nullptr, 0, 1 << 30, [&] (int k, int, float v) { if (k == begin) began = true; if (k == hot && v > 0) isHot = true; if (k == ask) tune.push_back ((int) v); if (k == yours) { turn = 1; value = v; } if (k == hide) hid = (int) v; if (k == won) done = true; }); };
        look(); p.togglePlay(); for (int i = 0; i < 40; ++i) hear (0.05); for (int t = 1; t < 5; ++t) if (p.code.cells[(size_t) t][0] != CodeBridge::playing) { ++bad; std::cout << "  FAIL  " << g.file << ", channel " << t + 1 << ", state " << (int) p.code.cells[(size_t) t][0] << ": " << p.code.errors[(size_t) t][0] << p.code.log.getLastCharacters (600) << "\n"; break; } press (60 + (mode - 1) * 2); double secs = 0; float loud = 0; const auto pictures = juce::SystemStats::getEnvironmentVariable ("PICTURES", {}); float shot = 0; auto shoot = [&] (const String& what) { if (pictures.isEmpty()) return; auto& v = p.video().editor(); hear (0.3); for (int k = 0; k < 20; ++k) v.host->ears.listen (0.05); tv::Renderer r; const auto f = r.render (*v.project(), v.beat(), 1280, 720, v.ears.hear(), v.live()); juce::File o (juce::File (pictures).getChildFile (name + ", " + what + ".png")); o.deleteFile(); juce::FileOutputStream q (o); juce::PNGImageFormat().writeImageToStream (tv::toImage (*f), q); };
        auto step = [&] (double t) { const auto x = hear (t); for (float q : x) loud = std::max (loud, std::abs (q)); secs += t; look(); };
        while (! done && secs < 240)
        {
            step (0.02); if (const float k = Shared::all().get (Shared::all().find ("score")); shot == 0 && k >= 0.5f) { shot = 1; hear (0.3); shoot ("half way"); } if (isHot) { isHot = false; step (0.1); if (++wrong % 7 == 3) continue; press (64); } else if (hid >= 0) { press (hid > 66 ? 60 : 71); step (0.2); const int k = hid; hid = -1; press (k); }
            else if (turn == 1) { turn = 0; if (shot == 1) { shot = 2; hear (0.3); shoot ("your turn"); } if (name == "Follow Me") { for (int n : tune) { step (0.12); press (72 + n); } tune.clear(); } else if (name == "Higher or Lower") press (value > 0 ? 71 : 60); else { for (int i = 0; i < 8 && ! done; ++i) { press (62); step (value - 0.03 - 0.0); } } }
        }
        const auto at = Shared::all().get (Shared::all().find ("score")); hear (0.3); if (mode == 1) shoot ("won"); const bool ok = done && began && loud > 0.05f && loud < 1.01f; bad += ! ok; std::cout << (ok ? "  ok    " : "  FAIL  ") << g.file << (mode == 1 ? ", easy: " : ", hard: ") << (done ? "won" : began ? "not won" : "did not begin") << " after " << (int) secs << " s, score " << at * 8 << ", as loud as " << loud << "\n"; p.stopSong(); hear (0.2);
    }
    return bad;
}
