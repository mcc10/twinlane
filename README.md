# Twinlane Video

A video editor and a video synthesizer for [Twinlane](../README.md). The editor is a part of Twinlane: press **Video** there. These are the same things as plug-ins and programs of their own, for other DAWs and for work without a song.

**Everything is explained in the program: press Help or F1.** The same text is in [Help/help.md](Help/help.md).

- **Twinlane Video**: layers of video, pictures, text, colour and video synth on a timeline in beats, with a colour, opacity and blend for every layer. It records the screen, takes phone cameras live, feeds OBS, and exports MP4.
- **Twinlane Video Synth**: an instrument. Notes from a track play its picture, and the editor can show it as a clip. Four LFOs, which can move each other.
- **Twinlane Video Follow**: an effect for any track. The sound goes through unchanged; how loud the track is and which note it plays can move anything in the video, on up to eight tracks.

Windows 10 or 11, 64-bit. Nothing else has to be installed: Windows itself reads and writes the video.

## As plug-ins

1. Copy the three `.vst3` folders to `C:\Program Files\Common Files\VST3`. In Twinlane, choose **Add effect > VST plug-ins > Look for new plug-ins**.
2. Put **Twinlane Video** on the **master**, as an effect. It passes the sound through unchanged and follows the song's tempo and position.
3. Its first 8 knobs in Twinlane are Fade to black, Layer 1 to 4 opacity, Hue, Synth warp and Synth colour. Automate them or put an LFO on them like any other knob.
4. For notes that play pictures: **Sound > New > VST instrument > Twinlane Video Synth** on a track. In the editor add a **Synth** clip and set **Played by** to its channel.
5. The project is saved inside the song.

**To export with sound:** press **Capture song**, play the song from the start, and let it stop. That keeps the sound, the tempo changes, the knobs you automated and what the Video Synth played. Then **Export**.

## The editor

- **+ Video, + Text, + Synth, + Colour, + Sound**, or drop files on the window. Drag a clip to move it, its ends to trim it, and the small squares at its top corners to fade it. Ctrl+drag copies.
- **Automation:** press **A** beside any setting. Its line appears in the clip: click to add a point, drag it, right-click it for smooth or stepped. Moving a setting that is automated adds a point at the playhead.
- **Layers:** each has opacity, a blend (Normal, Add, Screen, Multiply, Difference, Lighten) and a colour. The top one is in front. Overlap two clips and fade them for a crossfade.
- **Moves with the music:** any picture can pulse in size and light with the bass, middle, treble or everything.
- **Hydra**: pictures from code, written while they play. It is the real [Hydra](https://github.com/hydra-synth/hydra), drawn by the graphics card. Its four knobs can be automated or moved by LFOs and tracks, and `src(s0)` is everything on the layers below: videos, cameras, text.
- **LFOs** move any setting of a clip in time with the beat, and each other's amount and speed.
- **Bounce** mixes layers down to one and frees the others, as on a tape deck. See-through parts stay see-through, and **Unbounce** brings the layers back.
- The **mixer** under the picture has a level meter, fader and mute for the internal sound, each phone's microphone, the computer's microphone and everything the computer plays. What it mixes is what is recorded and what OBS gets; the speakers do not change.
- **Colour key** makes one colour see-through, for green screens.
- In the picture: drag moves the chosen clip, the wheel sizes it, double-click fills the screen.
- Keys: Space plays (program only), S splits, Del deletes, Ctrl+D duplicates, Ctrl+Z and Ctrl+Y, Ctrl+S saves, Ctrl+wheel zooms the timeline.

## Recording the screen

**Record screen**, choose the screen, press **Stop**. The recording appears as a clip on a layer named Screen, and is kept in `Videos\Twinlane Video\Recordings`. Its sound is what the mixer mixes: unmute **Computer** there for other programs, or **Microphone** for your voice.

## Webcams

Press **+ Camera** and choose the webcam. It is a live window in the picture: drag it to move it, drag its corners to size it, and press **Record this webcam** to keep a take.

## Phone cameras

With **Twinlane Camera** (in [Camera](../Camera/README.md)), an Android phone is a live layer.

1. Open Twinlane Camera on the phone, on the same Wi-Fi as the computer.
2. Press **+ Camera**, choose the phone and type its code. After that it connects by itself.
3. The clip shows the phone live, with colour, blend, key and automation like any other. The camera, zoom, light and size are in its settings.
4. A live clip is not exported. Press **Record this camera**, and the take lands on a layer of its own.

Each phone is a clip of its own, so you can use several.

## OBS

1. Press **OBS > Send the picture to OBS**. The address is copied.
2. In OBS: **Sources > + > Browser**, paste it as the URL, and set the width and height that the menu shows (1280 x 720 for full HD projects).

OBS then shows the finished picture, all layers and effects included, also when the editor's window is closed. The address stays the same and only works on this computer. The mixer's sound comes with it: tick **Control audio via OBS** in the source, and mute Desktop Audio in OBS so that the song is not in it twice.

## Known limits

- Screens larger than 2600 x 1700 are recorded at half size.
- "What the computer plays" cannot be recorded while a program has the sound card to itself (Windows Audio Exclusive Mode).
- Which videos open depends on Windows: MP4 and MOV with H.264, and WMV, always do. HEVC (many phones) needs Microsoft's HEVC Video Extensions.
- Export is MP4 (H.264 and AAC). Changing a clip's speed changes the pitch of its sound.
- The picture is made by the processor, not the graphics card. If the preview falls behind the music, an export still has every picture.

## Build

`cmake -S Video -B build-video` and `cmake --build build-video --config Release`, with Visual Studio 2022. Add `-DVIDEO_TESTS=ON` for the tests. On Linux it needs the `ffmpeg` program.

License: GNU AGPL version 3 or later, as Twinlane.
