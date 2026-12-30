# Handover: start here in a new chat

Written 29 December 2026, after version 505. Twinlane is Matt's **Digital Artist Workstation**: a tracker in C++ (JUCE 8.0.8) for Windows, standalone and VST3. Claude writes it, Matt decides. He writes from a phone.

## Rules Matt has set

- Only this public repo is built and pushed (`mcc10/twinlane`). Nothing that could cost money. Never build or push in the private `mcc10/SCSS`.
- Send him the new zip in the chat each time a build passes on Windows, with a short, plain, honest note.
- Builds are numbered: 505, 506 ... (`VERSION 0.506.0` in `CMakeLists.txt`, zip `Twinlane-506.zip`).
- No features beyond what he has asked for. No more big programs or languages inside; extras are optional downloads.
- Usage is tight: he wants **the rest in one Windows build**, 506. Make the parts one after another, each finished, tested here and committed before the next, and push to `main` once at the end. If usage runs out, push what is finished.

## What is left, in this order

1. **SoundFont player: done on 29 December, for 506.** `Font.cpp` reads SF2, SF3 and SFZ into `Zone`s; `Engine::fireFont` plays them, several voices for one note. In New, dropping, the Files tab, README and manual list. Compared with FluidSynth on FluidR3, TimGM6mb and MuseScore_General_Lite: pitch and sides agree, and levels are 3 dB over it throughout, a few notes excepted. `TwinlaneTests --fonts` tests it; `--font file [bank preset note velocity out.wav]` lists presets or renders one. Not played: LFOs and moving filters of the file, wheels and pedals, SFZ release sounds. He does not want any SoundFont built in: they are optional downloads (parts 2 and 3).
2. **Orchestra and exotic instruments, and 3. the add-ons window: done on 29 December, for 506, but for the Pure Data libraries.** `AddOns.cpp`: General MIDI (MuseScore General, SF3 and SF2), VSCO 2 CE and VCSL (their SFZ branches, pinned to a commit) and six quarks. A zip is unpacked as it arrives, checked, and its WAVs become FLAC (9.4 GB become 2.8). All 332 presets of both libraries load and play (`TwinlaneTests --allfonts folder`; `TwinlaneAppTests --addon vsco2 zip folder` installs from a file). Not tried yet: the downloads themselves on Windows, and ftp.osuosl.org, which could not be reached from here. ELSE, cyclone and Zexy are compiled for the Pd program and cannot load into the Pd that is built in; they would have to be compiled into Twinlane or into a library of our own. He has been told; ask him.

   Also done, asked for on 29 December: **samples from disk** (`Stream.cpp`; instruments above 256 MB by themselves, and the **From disk** switch in the sampler), and **the song's clock** at the bottom right (`SongClock.cpp`).
4. **MIDI clips and audio clips: done on 29 December, for 506.** They stand in the code stacks (`CodeCells::parts`, `StackClip` in `Model.h`: a small lane of its own, so notes keep commands and settings). `Stack.cpp`: how they play (`cueParts` ends a stretch of samples where a clip changes; `chasePart` works out what plays when the song starts further on) and to and from the grid and the twinlane. `StackPane.h` is their window, with `RollView` for the notes. One clip per channel, code or not; a MIDI clip rests the channel's grid notes. `TwinlaneTests --stacks`, `TwinlaneAppTests --stacks`. Not made: MIDI clips recorded from a keyboard, a `.mid` dropped on one, clips in MIDI files.

**506 was pushed here, because his usage was nearly up (his choice, 29 December). Everything below is for 507 or later; the phone's microphone comes first.**

5. **A demo that runs on MIDI clips**, built in under File > Load a demo: hard IDM with Aphex-style acid, original music. A 303-like line with slides, accents and resonance, slightly out of tune, the filter moving over bars. Chopped, distorted drums with ratchets, clips of 7, 11 and 13 steps against 16, cold detuned chords and 16-note clusters, a lead that breaks up. Demos are written by `Tests/Songs.cpp` (`TwinlaneTests --demos Demos`).
6. **Up to 128 channels** (`kTracks` in `Model.h`, now 32). Watch: `1u << t` masks (`ghosts`, `PatternRecord`, `TrackEars::used`), `kMaster == kTracks` in saved songs (old files mean 32), channel numbers in `SuperCollider/twinlane.scd` (33 channels, master 32), at most 64 stereo outputs as a VST. Empty channels should cost no memory in patterns.
7. **Leftovers:** WarpBuf, GVerb and PitchTrack for ChucK; channel knobs as shared events; chords from the guitar and rough notes while playing; pictures and movement of video or webcam making sound; Twinlane's picture live to other programs. "Follow this channel" in the video view needs his yes.
8. **Measure guitar to MIDI** when he sends a WAV with what he played. The live tracking got 12 of 12 made-up plucks, at most 27 ms late. Real guitar and Mercy Suite are not measured. Do not promise a number before that.

## The order now (30 December; this goes over any order named further down)

**507:** 1 lighter drawing. 2 stop all sound. 3 send tracks beside the master. 4 delete automation. 5 the phone's microphone into a slot or pad. 6 clips: MIDI recording, MIDI learn, one Clips view. 7 pitches in Pattern text. 8 standard notation: moving, deleting and undo first, then adding notes and lengths. He wants 7 and 8 in 507 "if you can": if usage runs short, push what is finished and move the rest to 508. Commit after each.

**508:** the phone app as an input and a mixer, the video synth in the open eye, then the Pure Data and Csound extensions. After that the older list above (demo, 128 channels, leftovers) and Go live.

**For 507, asked for on 29 December:** record the phone's microphone straight into an instrument slot or a drum pad. The phone's sound already reaches the video editor (`Video/Source/Phones.cpp`, `SoundTap`, `Link::ears`); the recorder is `RecorderView.cpp` and `Engine::CaptureSource`, which knows the input, the output and code.
That comes first in 507. Second: **recording a MIDI clip straight from a keyboard** (notes played while a clip plays go into the clip, round after round; see `Processor::recordNote` and `Engine::gather`, which now write to the grid). Third: **writing in standard notation**, described below. All three before any language extensions (his order, 29 December). After them: the Pure Data libraries (ELSE's core and cyclone, 2.7 MB of code in each program on Linux, about 3 MB more to download, 6 to 7 MB with help patches; leave out ELSE's sfz~, sfont~, plaits~, circuit~ and what needs ffmpeg; Zexy was not measured), and the Csound opcodes of github.com/csound-plugins (else, klib, poly, beosc, mverb, chua), compiled in like the others and each checked on Csound 7.

**Too much processor on his ThinkPad (30 December): look at this first in 507.** The demos lag now and then. Measured here: the engine takes 1 to 3.4 % of a core for the demos (`TwinlaneTests --speed`), one picture of the window 6 to 13 ms, 30 times a second, so 20 to 40 % of a core (`TwinlaneAppTests --drawing`). Not measured: SuperCollider and its programs (every demo has code), and Windows itself. Ideas: repaint only what changed (playheads, meters) instead of whole views; 15 pictures a second for what is not a playhead; none while minimised. Ask what his test said: minimised, SuperCollider off, bigger buffer.

**MIDI learn for clips, and one view for all clips (asked for on 30 December; do it together with recording a MIDI clip, second in 507):** right-click a clip, a channel's Stop or a scene, choose MIDI learn, then hit a pad, key or knob button; from then on that starts it (`launchCode`, or what `CodeView::mouseDown` does for `scene`, which should move into `Processor`). A note that is learned no longer plays the instrument. Keep them with the song or per controller, show what is learned on the clip, and have Forget. `ccMap` and `learnTrack` in `Processor` do this for knobs, controllers only; notes come through `Engine::readLive`. The code lane and the Code page already start all three kinds (506), but still say "Code": call the page and the lane **Clips**, and show each step in the colour of its kind (`langColour`), so that it reads as one view.

**The video synth over the screen, like the eyes (asked for on 30 December):** its picture full screen over everything with an opacity (wheel or right-click, as on an eye) and locked, so that clicks go through and moving the mouse does not end it. The eyes do this already (`OpenEye.cpp`, `Eyelid.cpp`, `ClickThrough.cpp`, `Eyes.h`); the picture is the stage window in `Video/Source/VideoEditor.cpp`, which only goes full screen with a double click. Way chosen (his yes, 30 December): "Video synth" as something the open eye can show, in layers with the rest. After the lighter drawing. Mind the processor: his ThinkPad already struggles, so start at 720 lines and few pictures a second.

**Send tracks to the right of the master (asked for on 30 December):** the engine has them already: returns 1 to 4, fed by the Send effect with its amount (`fxSend`, `Song::returns`, `runReturns`). He could not find them. Show them as strips to the right of the master, in the grid and in the mixer, also while empty (`MixerView::strips` leaves out those without effects), with **+ Send track**, name, effects, volume and mute; and let the effect be found as "Send to a send track". A small job: no new sound code.

**Deleting automation from a slider (asked for on 30 December):** right-click already has "Clear automation in this pattern" (`PatternView::automationMenu`), for the chosen track only. Call it **Delete automation**, near the top of the menu, and add **Delete it in every pattern** (`eraseCurves`), also for curves of the same knob on other tracks, which returns, groups, the master and synths can have.

**Pitches in Pattern text (asked for on 30 December):** a starting pitch and then semitones above or below it, for the text under the grid (`PatternText.cpp`) and "Type pattern as text" on a trigger lane. Proposed: `from C3  0 . +3 . +7 . -2 .` as another rule beside every, euclid and random; the pitch is always counted from the start, not from the note before. With it a pitch box and up and down buttons (semitone, octave) that move all the notes of a channel or the chosen ones. Like the other rules it is worked out into steps and shown as `notes` afterwards. Decided (30 December): both. Without a scale the numbers are semitones; with one, `from C3 minor  0 1 2 3`, they are steps of that scale (C D Eb F), below as well as above, using the scales of `genScales()`. The pitch box has the same choice, chromatic first. Rests as in `notes`: `.` is a rest and `-` alone holds the note, while `-2` is a pitch below. `@80` and `0+3+7` work here too.

**Stop all sound (30 December: "needs improvement"):** today only a line in the File menu that calls `Engine::panic` and SuperCollider's `CmdPeriod`. The song plays on, so the next note sounds at once; clips, blocks and terminal documents in Pd, Csound and ChucK, pattern documents and the preview of a sound are not stopped. Make it a red button beside Play, with a key that works in every window and can be learned by MIDI. One press: a fade of a few milliseconds, then the song, all clips, all code in every language, patterns, loopers, previews, held notes (note-offs to plug-ins too) and tails of echo and reverb. What a looper holds must not be lost. Test it with one of each sounding: silent within 50 ms and silent a second later. On his ThinkPad it "sometimes" does nothing: probably because the song or a clip plays on, or because the window is too busy to take the click (see the processor item above). So the key must not wait for the drawing. Ask him what stayed on.

**Writing in standard notation (asked for on 29 December; third in 507, his yes):** today the Sheet music window (`ScoreView.cpp`, drawn by Verovio in `Engrave.cpp`) only shows the grid. It should also write to it: click a note and move it by line and space (Alt or the arrows for a semitone), delete it, change its length, add one at a chosen value. Way in: give every note in the MusicXML of `Score.cpp` an id that says pattern, channel, step and column, find it again in Verovio's SVG, and change the grid with `roll::take` and `roll::put`, as the piano roll does. A place in a pattern that repeats is the same steps, so all its repeats change. First step: moving, deleting and undo; then adding and lengths. Tab could follow the same way.

**Go live (asked for on 30 December; later, after 508 unless he says sooner):** a **Go live** button that makes a VDO.Ninja room, or joins any room by its name or a pasted link (with its password), and sends Twinlane's picture and sound, a microphone, and the screen if wanted. Copy the guest link; mute people, or open the room's own page for that. **OBS stays as it is**, and both can run at once. No new engine inside: open the room in the browser (WebRTC is there already), and find out first how Twinlane's sound and picture reach that page best: sharing the screen with system sound, or a small local page fed by Twinlane, as other programs get its picture ("live to other programs" in the leftovers is the same work). Decided (30 December): **not a direct feed of Twinlane alone, but the sound of the whole computer**, so that people hear him sampling from the internet (browser, videos) as well as Twinlane. Trap: the voices of the room come out of the same computer and would be sent back to them as an echo. Windows can record everything but one program (process loopback, Windows 10 2004 and later): leave out the one that plays the room. Test it with two machines. Read docs.vdo.ninja for the link's settings; do not guess them. Accept only links to vdo.ninja, or to a server he has set. Say in the window that others may see your IP address, and that each viewer costs upload and processor. Soulseek was looked at and left out: files and chat only, with a closed server.

**The phone app as an input and a mixer (asked for on 30 December; both in the camera APK, `Camera/`, and the portable Twinlane an APK of its own):** proposed for 508, right after 507's phone microphone, which is its first half.
- *Jam:* a phone's sound live into a channel of its own, through its effects, so that two people are heard through one computer; several phones at once. The microphone, or a guitar through a USB interface on the phone. Delay is what decides it: measure it from pluck to speaker, show it, raw PCM or Opus in small packets over UDP on the same network, the smallest steady buffer, USB tethering as the quick way. Below about 20 ms it can be played, above 40 it feels late. Clocks drift apart: resample slightly, do not drop. When recorded, a take is moved back by the measured delay. Both phone and computer keep hearing themselves dry.
- *What he means above all (30 December):* somebody runs **the portable Twinlane on a phone and is heard through the speakers of a nearby computer** that runs Twinlane. So the way in (find the computer, pair, a channel of its own, measured delay) is built once in 508 with the microphone as its first source, and the portable Twinlane uses the same thing as an output, **Play through a computer**. Tempo, start and bar are shared: what is sequenced on the phone is computed ahead by the delay and lands on the computer's beat; only what is tapped live is late. The phone's own speaker is off meanwhile. If the network goes, the phone plays on by itself.
- *Mixer:* a fader, mute, solo and meter for each channel, group, send track and the master, play and stop, and stop all sound. A button keeps the screen on (`FLAG_KEEP_SCREEN_ON`); a second one, a hold to unlock, for the buttons but not the faders. Follows what is changed on the computer and the other way round, writes automation while recording like a knob does, and works with two phones. Paired as the camera is: nobody else on the network may move a fader.

**After the DAW is done (his note, 30 December): a smaller Twinlane for Android.** JUCE builds for Android, and the engine (`Engine`, `Model`, `ProjectIO`) has no window in it, so it is a new touch interface over the same engine and the same song files. Proposed: clips, pads, sampler with the phone's microphone, a simple grid, piano roll, mixer, main effects, export. Left out: VSTs, SuperCollider, the video editor, sheet music. What it cannot play in a song it keeps and says so, and never loses on saving. The lighter drawing of 507 helps here. `Camera/` is an Android app that is already built on GitHub, so signing and the APK are known.

**For much later (his note, 29 December):** Twinlane translated into all major spoken languages: the interface, the built-in help and the manual. Today all its text is written straight into the code in English, so the first step would be to gather it in one place.

Not yet known from him: whether the crash while exporting a long video is gone; whether the looper works with a real pedal.

## Working here

Build (Linux, about 15 minutes for everything; a change in `Model.h` rebuilds everything):

```
git clone https://github.com/mcc10/twinlane && cd twinlane
cmake -B ../tb -DCMAKE_BUILD_TYPE=Release -DTWINLANE_LTO=OFF -DTWINLANE_TESTS=ON
make -C ../tb Twinlane_Standalone TwinlaneTests TwinlaneAppTests
```

Run long builds detached with `setsid` and look in on them. JUCE needs the usual X11, ALSA, freetype, fontconfig and GTK/WebKit packages; the interface needs Xvfb to be looked at.

Before a push, all four must say "All passed", and with nothing else running, because the code tests measure real time:

```
DISPLAY=:77 TwinlaneTests --guides
DISPLAY=:77 TwinlaneTests --code
env -u DISPLAY TwinlaneAppTests
env -u DISPLAY TwinlaneTests          # one part: --looper, --roll, --sidechain
```

Push to `main` starts the Windows build (about an hour; changes to `.md` files alone do not). `gh run list -R mcc10/twinlane -b main -L 1`. When it passes, the program is on the branch `twinlane-build`. For the zip: `git archive` that branch into a folder `Twinlane`, leave out `.gitattributes`, `*.map`, `*.lib`, `*.exp` and `maps`, zip it as `Twinlane-<number>.zip`, check that both manuals and `Games` are in it.

The manual is made from the README: `python3 Manual/make.py 506 Manual`. New chapters go in the list in `make.py`, pictures in `Manual/pictures` with a line in `where.txt`.

Traps: the audio thread must not allocate. MSVC has a 1 MB stack and does not take mixed braced lists. Columns of notes that effects make go up to `kNoteLive + 32`, not 512. Csound: `kr` is reserved. ChucK: no indexing of array literals. In SuperCollider blocks the language key is `""`.

## His web page

`twinlane.html` for zamluxio.neocities.org was sent to him on 29 December. When the SoundFont player is out, take away the line that says it is still being built.
