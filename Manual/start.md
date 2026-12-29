# Start here

## What Twinlane is

Twinlane is a tracker and a DAW in one. Music is written in a grid that runs from top to bottom, one step a line. Every channel is a pair:

- the **notes**, in the grid
- the **twinlane** beside them, which holds audio

So a guitar take, the drums under it and the code that plays along can all sit side by side, on the same lines. Every channel also has a clock of its own, and can run code in SuperCollider, ChucK, Csound and Pure Data. All of that is inside the program. You need none of it to make a song.

Twinlane is a program of its own for Windows, and also a VST3 instrument for other DAWs. It is free and open source.

## Installing it

1. Unzip the download anywhere, such as Documents.
2. Open the **Standalone** folder and run **Twinlane.exe**. Windows may say that it does not know the program, because it is not signed by a company: **More info**, then **Run anyway**.
3. Choose your sound: **Options > Audio/MIDI Settings**. For low latency choose **Windows Audio (Exclusive Mode)** and your interface. Switch your MIDI keyboard on in the same window.
4. For the plug-in, copy **VST3/Twinlane.vst3** to `C:\Program Files\Common Files\VST3` and scan for plug-ins in your DAW.

## Hear something first

File > **Load a demo** > Glass Teeth, then press **Space**. Press Space again to stop.

## Your first song

A new project has one channel, and a modular synth to play on it.

1. **Play.** The computer keyboard is a piano: the row from Z is the lower octave, the row from Q the one above. `[` and `]` change the octave. A MIDI keyboard works too.
2. **Write notes.** Press **Esc**. The red **Rec / edit** is now on. Click in the grid, and every key you press is written there. **Advance** sets how many steps the cursor moves on. Backspace clears a note, and **A** writes a note off.
3. **Listen.** Press **Space**. The pattern goes round. Notes you play while it runs are recorded where you play them.
4. **Add drums.** Press **+ Track**. On the **Sound** tab choose **New**, click **Drum rack with the starter kit** and press **Done**. The keys now play its pads.
5. **Add a second pattern.** Click a block at the top and press **Duplicate**. Change the copy. The blocks play from left to right when **Song** is on, and the box above a block says how many times it plays.
6. **Add an effect.** On the **Effects** tab press **+ Add effect** and type what you want, such as `delay`.
7. **Record audio.** On the header of a new track, click **> notes** until it says **> input**. Switch Rec on and press Space. What comes in is written in the twinlane.
8. **Mix.** Tab + M shows the faders.
9. **Save** with Ctrl+S. To make a sound file, choose File > **Export WAV mix and tracks**.

**Undo** is Ctrl+Z, and it works for nearly everything.

## Finding your way

Hold **Tab** and the buttons show their numbers:

| Keys | View |
| --- | --- |
| Tab + 1 | Channel: volume, pan, recording, clock |
| Tab + 2 | Sound: instruments and samples |
| Tab + 3 | Effects |
| Tab + 4 | Files |
| Tab + 5 | LFO |
| Tab + 6 | Code |
| Tab + M | Mixer |
| Tab + V | Video |
| Tab + P | Patterns: code that plays the instruments |
| F1 | Every key |

Three colours have one meaning each. **Blue** is chosen or switched on, **green** is playing, and **red** is recording, muted or wrong.

Every setting works the same way. Drag its bar, or click its number and type. Double-click resets it, Shift makes fine moves, and Alt+click automates it.
