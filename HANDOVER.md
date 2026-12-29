# Handover: start here in a new chat

Written 29 December 2026, after version 505. Twinlane is Matt's **Digital Artist Workstation**: a tracker in C++ (JUCE 8.0.8) for Windows, standalone and VST3. Claude writes it, Matt decides. He writes from a phone.

## Rules Matt has set

- Only this public repo is built and pushed (`mcc10/twinlane`). Nothing that could cost money. Never build or push in the private `mcc10/SCSS`.
- Send him the new zip in the chat each time a build passes on Windows, with a short, plain, honest note.
- Builds are numbered: 505, 506 ... (`VERSION 0.506.0` in `CMakeLists.txt`, zip `Twinlane-506.zip`).
- No features beyond what he has asked for. No more big programs or languages inside; extras are optional downloads.
- Usage is tight: he wants **the rest in one Windows build**, 506. Make the parts one after another, each finished, tested here and committed before the next, and push to `main` once at the end. If usage runs out, push what is finished.

## What is left, in this order

1. **SoundFont player (SF2 and SFZ).** An instrument already can be a multisample: `Instrument::zones` (`Zone` in `Source/Model.h`), used by the built-in piano (`Kits.cpp`) and played in `Engine.cpp`. But a `Zone` only has low key, high key, root and a sample, and one note plays one zone (`Engine.cpp`, search `ip->zones`). It needs velocity ranges, tuning, loop, volume, pan, envelope, round robin, choke groups, and several zones for one note (stereo pairs and layers). SF2: list its presets by bank and number, load only the one that is chosen. SFZ: `#include`, `#define`, `<global>`, `<master>`, `<group>`, `<region>`, `default_path`, relative WAV and FLAC files. A song keeps the path of the file and the preset, never the samples. If the file is gone, say so and let him find it. Add it to New (`InstFinder`), to dropping files on the window, to the Files tab, README and manual. SF3 is SF2 with Ogg samples: libsndfile is there, see whether its Vorbis is built in. Test with files made in the test, not with downloads.
2. **Orchestra and exotic instruments**, as separate downloads, never in the zip. VSCO 2 CE (about 2 GB, CC0, github.com/sgossner/VSCO-2-CE release 1.1.0), VCSL (CC0, github.com/sgossner/VCSL), MuseScore_General.sf2 (208 MB, MIT, ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/). They come from the add-ons window.
3. **Add-ons window:** install and remove, with sizes and licenses: the sounds above, SuperCollider quarks, and the Pure Data libraries ELSE, cyclone and Zexy. Quarks already work by hand: `Quarks.install("Name")` in the terminal, with Git.
4. **MIDI clips:** a stack of note clips per channel, like the code clips. Each has its own length. Started by hand on the beat or by a step in the grid, played on the channel's instrument, edited in the piano roll (`Roll.h`, `RollView.cpp`). Grid to clip and clip to grid. Saved with the song, heard in exports.
5. **A demo that runs on MIDI clips**, built in under File > Load a demo: hard IDM with Aphex-style acid, original music. A 303-like line with slides, accents and resonance, slightly out of tune, the filter moving over bars. Chopped, distorted drums with ratchets, clips of 7, 11 and 13 steps against 16, cold detuned chords and 16-note clusters, a lead that breaks up. Demos are written by `Tests/Songs.cpp` (`TwinlaneTests --demos Demos`).
6. **Up to 128 channels** (`kTracks` in `Model.h`, now 32). Watch: `1u << t` masks (`ghosts`, `PatternRecord`, `TrackEars::used`), `kMaster == kTracks` in saved songs (old files mean 32), channel numbers in `SuperCollider/twinlane.scd` (33 channels, master 32), at most 64 stereo outputs as a VST. Empty channels should cost no memory in patterns.
7. **Leftovers:** WarpBuf, GVerb and PitchTrack for ChucK; channel knobs as shared events; chords from the guitar and rough notes while playing; pictures and movement of video or webcam making sound; Twinlane's picture live to other programs. "Follow this channel" in the video view needs his yes.
8. **Measure guitar to MIDI** when he sends a WAV with what he played. The live tracking got 12 of 12 made-up plucks, at most 27 ms late. Real guitar and Mercy Suite are not measured. Do not promise a number before that.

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
