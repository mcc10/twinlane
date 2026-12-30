# twin‖lane

A **Digital Artist Workstation**: music, live code and video on one clock. It is a tracker in C++ (JUCE) that builds as a standalone app and a VST3 instrument. Every track pairs a trigger lane with a **twinlane**, the audio channel beside it. Every track has its own clock, and can run SuperCollider code.

## Build on Windows

1. Install Visual Studio (2022 or newer) with "Desktop development with C++", and Git.
2. Open "x64 Native Tools Command Prompt for VS" and run `build-windows.bat`. The first run downloads JUCE.

Or let GitHub build it: every change to this folder starts a build. Open the Actions tab, pick the latest "Twinlane Windows build", and download `Twinlane-Windows` at the bottom of the page.

In the standalone, pick your interface under Options > Audio/MIDI Settings. For low latency choose "Windows Audio (Exclusive Mode)". ASIO needs Steinberg's SDK and is not included.

## First minute

A new project holds one modular synth: play it with the Z and Q rows of the keyboard. For something busier, pick one under File > Load a demo, then press Space:

- **Four Minds.** ChucK picks the chords and the tune, Pure Data walks under it, Csound answers every note, and SuperCollider hangs the sky. They only know what they tell each other: open **Clips** to read how.
- **Glass Teeth**, breakcore. The grid cuts up the break, and each language gets a bar of its own. The kick in the grid also fires a kick in Pure Data.
- **Thirteen Stairs**, a prog band in 7/8, 5/4, 13/8 and 6/4, with two guitars, bass, piano and drums. See Windows > Sheet music for the score and the tab.
- **Peace Love Music**, ambient, with pictures in the sound. To see them, go to Windows > **Eyes**, remove the layer that is there, add **+ Layer > Pictures in the sound**, and switch the open eye on.

## Games

Five mini games come as project files, in the **Games** folder beside the program. They are not built in.

1. File > **Open...**, and choose a game. Press **Allow** when it asks about the code. The picture comes up by itself.
2. Press Space, then Z for easy, X for medium or C for hard. If nothing happens, click the picture once and try again.
3. Play with the computer keys or a MIDI keyboard. The rules and your points are in the picture.

- **Bell or Duck:** press a key the moment you hear the bell, and only then. At the gong the rule changes.
- **Follow Me:** listen to the tune, then play it back. It grows by a note each time.
- **Keep the Beat:** the clicks stop, and you go on without them.
- **Higher or Lower:** two notes. Was the second higher or lower? They come closer together.
- **Spirit Sound:** find the hidden note. The nearer you are, the faster its heart beats.

A game is an ordinary song. The rules are ChucK code on the channel called Game, and the picture is a project in the video editor. Change either, and it is your own game.

Any song can do the same: File > **This song opens with its picture, and the keys play notes there**. It is saved with the song.

## The window

Three colours, each with one job. **Blue** is what is chosen or switched on. **Green** is what is playing or sounding. **Red** is recording, muted, wrong, or an effect command in the grid.

- **Grid**: steps run down, tracks run across, and the playing step is green. Green numbers are beats. The blue bar is the cursor, and the thin blue line under a note is its velocity.
- **Track header**: name, mute, solo and menu; tempo and what the twinlane does with long audio; then where recording goes, hear in, fx and code.
- **Master**: always at the right, with its level in dB. Everything goes through it: its effects, its code, then its volume.
- **Right side**: the selected track's **Channel**, **Sound** and **Effects**, and your **Files**. Drag its left edge to resize it.
- **Bottom**: the settings of the step under the cursor.
- **CPU**, bottom right: how much of the time available the sound uses, SuperCollider included. Near 100% it starts to break up; a larger buffer in Options helps.
- **song**: the order of patterns as text. `1x4 2 1` plays pattern 1 four times, then 2, then 1. Press Enter to use it, or use the blocks beside it.

### Blocks of the song

The numbered blocks at the top are the song. Drag across them or Shift+click to select several, Ctrl+click to add one.

- **The box above a block** (x1, x2, x4) is how many times it plays before the song goes on: x1 is once, x4 is four times. Click it for a list, scroll over it, or drag it up and down. With several blocks chosen, all of them change. While the song plays it counts, such as 2/4. It is the same as writing `2x4` in the song box, and it needs **Song**, not **Pattern**, on.
- **Duplicate** copies the selection right after itself, as new patterns. **Delete** takes it out, along with patterns that nothing else uses. Undo brings them back.
- With more blocks than fit, use the arrows at the ends or the mouse wheel. **All** opens the whole song at once.
- **M on the Master** silences every channel and all code at once, while the sound of the video goes on. Use it once you have recorded your song into the Video view, to hear only the recording. An exported video then has only the recording too.
- **Loop:** the round arrow over a pattern keeps the song there. Drag across several arrows to loop them together. Click it off while it plays, and the song goes on when the loop reaches its end. Exports take no notice of loops.
- Right-click for **Repeat** (the same patterns again, so a change to one changes both), moving and changing.

Every setting shows its real value and unit, with its range on the bar. Drag the bar, click the number to type a value such as `-6`, `2k` or `120 ms`, double-click the bar to reset it, and hold Shift for fine moves. Alt+click to automate it.

## Step settings

Velocity, chance, length, cutoff, decay, pan, bend, speed and late by, for one note at a time. **Speed** makes the whole track run faster or slower from that step on, until its pattern restarts. In the grid, `70%` is a chance, `x1.5` a speed, and `*` means something else is set.

## Updates
**Windows > Check for updates** shows every language and engine inside Twinlane with its version: SuperCollider, sc3-plugins, Csound, ChucK, Pure Data, Hydra and Verovio. Press **Check for updates** to see the newest ones beside them.

- **Download and install** puts the new Twinlane in place of this one, the program and the plug-in. Save your song first. Close Twinlane, and your DAW if it runs there, and open it again.
- The languages are built into the program, so they arrive with a new Twinlane, not one by one.
- Every download is compared with its checksum before anything changes. If Windows does not allow a folder to be changed, Twinlane says which one and shows the new files, so you can copy them.
- Nothing is checked or downloaded until you press the button.

New releases of the languages are looked for every week. One goes into Twinlane only after the whole program was built with it and passed its tests.

## SuperCollider

SuperCollider is inside Twinlane: its language, its classes, its help and its sound engine. Nothing has to be installed, and no second audio device opens.

- **If you have SuperCollider installed**, Twinlane uses that one's language, because it can also open windows. **Alt+click** the button with SuperCollider's state on the code page to use the one inside Twinlane instead.
- **The one inside has no windows of its own.** Code that opens a window, such as **Workstation** or anything with `Window` and `Slider`, needs the full SuperCollider (free, supercollider.github.io).

Press **Clips**, or **clips** on any track. Each track is a stack of blocks that you build yourself, and so is the master.

- **+ Block** adds an **instrument**, which makes sound, or an **effect**, which changes the channel's sound. A channel holds up to 12 instruments and 8 effects.
- One instrument plays at a time. Any number of effects can be on: the sound goes through them from the top down.
- Drag a block to move it, in its own stack or to another channel. Hold Ctrl to copy it. Right-click for more. The x on the chosen block deletes it, and Undo brings it back.
- An instrument keeps its number wherever it stands. That number starts it from the grid's code column.

### MIDI and audio clips

The same stacks hold clips of notes and of sound. **+ Block > MIDI clip** or **Audio clip** adds one. They start, stop, drag, copy and rename like code clips, a scene starts them too, and a number in the grid's code column starts one from its step. They need no SuperCollider.

- **A MIDI clip** is a piano roll of its own that plays the channel's instruments. **Steps** is its length, 1 to 512, and it goes round by itself: 7 steps against a pattern of 16 is fine. **From the grid** takes the notes of the pattern you see, with their commands. **To the grid** writes them back, once or over the whole pattern.
- **An audio clip** is a sound on the channel. Drop a file on it, **Load** one, press **Record** to record the input, or take one from the twinlane. It follows the tempo the way that channel's twinlane does. **Fit** stretches it to fill the clip; **Level** and **Pitch** are its own.
- **Loops / Plays once**: round and round until something else starts, or one time.
- **Start** begins on the bar chosen beside it. While the song stands still, a clip starts at once.
- One clip plays per channel, whether code, notes or sound. **While a MIDI clip plays, the notes in that channel's grid rest**; they come back when it stops. The twinlane plays on beside both.
- Clips are saved with the song, and those that play with it are heard in exported sound files. A MIDI file or sheet music has only what is in the grid, so press **To the grid** first.
- Recording while the song plays begins on the next beat and ends on a whole number of beats.
- **Play notes into a clip:** open a clip of notes and press **Record**. Twinlane starts it, and what you play on your keys or pads goes in, round after round, on top of what is there. Press again to stop. One undo takes the whole take back. How long the clip is stays as **Steps** says, and the grid's quantise setting counts here too.
- **Start clips from your controller:** right-click a clip, a channel's **Stop** or a **Scene**, choose **MIDI learn**, and hit a pad, key or button. Its name then stands there. A pad that is learned no longer plays an instrument. The same menu forgets it. It is saved with the song, and the MIDI channel counts, so both decks of a controller can have their own.

### Knobs, faders and jog wheels
Right-click any slider, fader or knob and choose **MIDI learn**, then move something on your controller for a second. Turn a wheel both ways. Twinlane works out what it is: a knob or fader, a wheel without an end (three kinds are in use), a fine fader of 14 bits, or a pitch strip. It works with any controller that sends MIDI. DJ decks do too, unless they only talk to their own program.

- With **Rec** on and the song playing, what you turn is recorded as automation: a jog wheel on the cutoff of an acid bass, for example.
- The MIDI channel counts, so the two decks of a controller can each have their own.
- **How the controller is read**, in the same menu, is for when the guess was wrong. It also has **Turn it round**, slow and fast for wheels, and **Pick up** for knobs: nothing moves until the knob reaches the setting.
- **Windows > MIDI mappings** lists everything that is learned, also clips, scenes and Stop all. Move something and its line lights up. The cross removes one. **Clear all mappings...** stands apart and asks first, and Undo brings them back.
- In the grid, a right-click on a twinlane clip has **Make a clip in the Clips view**.

- **Out**, at the top of each strip, chooses the track its clips play through: they get that track's effect blocks, effects and volume, and keep their own strip's clock. It can be changed while they play.
- **Drag a clip** to another cell to move it, or onto another clip to swap them. Hold Ctrl to copy. Steps in the clip lane that play it go along.
- **A clip** ends in a pattern, `Pbind(...)`, or a sound, `{ SinOsc.ar(220, 0, 0.1) }`. One clip plays per track. It starts on the next bar of that track's own clock, so a track at 3:2 plays its code at 3:2.
- **An effect block** holds `{ |in| ... }` and changes the track's whole sound: notes, twinlane and clips together. On the master it changes everything.
- **Load** opens a SuperCollider, Csound, ChucK or Pure Data file as a block, or one of your own patches. It goes into the selected block if that is empty, otherwise into a new one after it. **Save** writes the selected block to a file among your patches.
- **+**, after the last channel, adds a track, and **-** takes away the one you are on. If there is something in it, it asks first. The three dots on a channel, or a right-click on its name, have the rest: add one to the right, duplicate, move, rename, delete. A channel is a track of the grid, so its notes and audio go with it; Undo brings them back.
- **Guide** explains how to write the kind of block you have chosen, with code to hear and copy: instruments, with every ready-made one and over a hundred from the library, and effects. The same code is under **Examples**.
- `{ Saw.ar(440) }.play`, `Pbind(...).play` and a bare `Saw.ar(440)` work too: Twinlane leaves the `.play` off and starts it on the beat.
- **Code that plays by itself**, such as a patch that makes its own synths, runs too, but not on the beat. Its sound goes through its channel and ends with the clip and with the song. **Stop** also ends anything else it started, by stopping everything and then bringing the other clips back; what a terminal was playing has to be run again.
- **Ctrl+Enter** runs the cell. **Shift+Enter** runs just the selection, block or line. **Ctrl+.** stops all code. A mistake never stops what is already playing.
- **Scenes** start the first, second or third instrument of every channel together. **Examples** has clips to start from, and one made for each of your samples.
- Clips that are on start and stop with Play and Stop, and are saved with the song. **Code level** on the Channel tab sets how loud they are, and can be automated.
- `~track`, `~bus`, `~clock`, `~master` and `~song` work as in codeclips.scd. So do `cc_kick`, `cc_snare`, `cc_hat`, `cc_bass` and `cc_pad`.
- Your sample instruments are there by name: `Pbind(\type, \sample, \sample, \amen, \slice, Pseq((0..7), inf), \dur, 0.5)`, with `\loopBeats`, `\rate`, `\pitch`, `\offset`, `\cut`, `\amp` and `\pan`.
- `SoundIn.ar([0, 1])` is your audio input.

**Windows > Code terminal** is a full editor for anything else. Ordinary SuperCollider code runs there as it is, without `s.boot`: the server is already running. It plays into the master, and its text is saved with the song.

Its documents are tabs: + or Ctrl+N for a new one, Ctrl+O to open files, Ctrl+S to save, Ctrl+Shift+S to save under a new name, Ctrl+W to close, Ctrl+Tab to move between them. Double-click a tab to rename it, drag to reorder. All of them are kept in the song. One that belongs to a file shows a dot until it is saved, and is read again if another program, such as the SuperCollider IDE, changes the file.

**Workstation**, in that window, opens `workstation.scd`: seven instruments with sliders, presets, morphing between sounds, modulation and a step sequencer. It is plain SuperCollider, so it also runs outside Twinlane. Twinlane keeps its copy beside its settings; change it as you like, or delete it to get the original back.

Code can do anything a program can. When you open a song with code that has never been run on this computer, Twinlane asks you once. Until you press **Allow**, or Run on a cell, the code waits.

Code plays live, so MIDI and WAV export leave it out. To keep it, record it in the Clips view:

- **Rec** under a channel records that channel's code alone into its twinlane, from before the effects, so you can still change those. Press it again to finish; the clip stops and the recording takes over.
- **Rec all clips** does the same for every channel with a clip playing.
- The two thin meters under a channel's name show what it plays: green for the grid (its notes and audio), red for its code. A code effect counts as code. Clips played through another channel show there.
- **Solo** and **Mute** are at the foot of every channel. Solo leaves only the channels that have it on; Ctrl+click to hear one and no other, and right-click a channel's name for **No solo**. They are the same switches as in the grid and the mixer, so they take the track's notes and audio along. A channel played through another one (**Out**) is heard through it, together with whatever else that track plays. The master's own clips fall silent during a solo.
- **Rec** under the master records the whole mix to a new, muted track.

### More sound generators: sc3-plugins
More than 300 extra UGens are built in, with nothing to install: analog style filters (`MoogLadder`, `DFM1`, `BMoog`), distortions (`CrossoverDistortion`, `Disintegrator`, `SmoothDecimator`), strings and guitars (`DWGPlucked`, `StkPluck`, `StkMandolin`), a piano (`OteyPiano`), reverbs (`JPverb`, `Greyhole`, `NHHall`), and many more. If you have sc3-plugins installed already, Twinlane uses your classes and adds only what is missing. Some are very loud by themselves; start low.

    { JPverb.ar(DFM1.ar(Saw.ar([55, 55.3]), LFTri.kr(2).range(200, 1800), 0.8) * 0.2) }.play

`Quarks.install("Bjorklund")` works from the master terminal. Restart SuperCollider in Twinlane afterwards.

### Synth library
171 ready-made synths from SCLOrkSynths, SuperDirt and Sonic Pi. They play without SuperCollider installed. Add one from the instrument box, pick by kind or press Random, and turn its sliders. Alt+click a slider to automate it, as with everything else.

The first three banks, **Twinlane drums**, **Twinlane synths** and **Twinlane noise**, are Twinlane's own. **Merzsynth** is a harsh noise machine in one instrument: a noise wall, a mixer that feeds back into itself, scrap metal, bent oscillators, a screech and a blown speaker, each with its level, then cable pulls and an overloaded tape. The note tunes it.

**Didgeridoo** is there twice: in the synth library, made in SuperCollider, and under Csound instruments. Play low, around C2 to F2, and hold the note. **Mouth** goes from oo to ee, **Wobble** and **Speed** move it by themselves, **Growl** sings into the drone at the **Sung note**, and **Toot** at 1 jumps to the high horn note. Automate Mouth and Speed for a rhythm.

**Morph:** press **Set A**, change the sound, press **Set B**, and the slider moves every setting between the two. The ends are remembered for each synth.

### My synths
Every `SynthDef` in the `.scd` files of one folder becomes an instrument, under **My synths** in Sound > New > SuperCollider synth and on drum pads. **Open the folder** starts one with two examples. Save a file and the synth updates, also where the song already uses it.

The menu follows the folder: make folders such as Bass, Drums and Pads inside it and each is a submenu, to any depth. A file with several SynthDefs is a submenu too. **Move a file to a folder** sorts them without leaving Twinlane. Each name counts once: if two files define the same name, the one read last is used.

- `freq`, `amp`, `pan`, `gate` and `out` are looked after. Every other argument becomes a slider you can automate.
- They are saved inside the song. SuperCollider is needed to read a new or changed file, not to play it.
- Only the `SynthDef(...)` parts of a file are run, so a file with patterns and `.play` in it is fine.
- Code can use them by name anywhere. On a pad, `Synth(\myKick)` or just `\myKick` as its code is enough.

## Windows

The Windows menu has a **Scope**, a **Spectrum** with the loudest frequency and its note, a **Spectrogram**, and **Stereo and levels**. All show the master. Click one to freeze it.

## Lane clocks

Click the tempo under a track name.

- **Ratio**: follows the master BPM, for example 3:2 or 7:5.
- **Own BPM**: ignores the master.
- **Restart with master**: on, the lane restarts whenever the master pattern does. Off, it drifts across it.
- **Tempo**: x0.25 to x4 on top of either. Alt+click it to automate. Notes, audio and MIDI export all follow.

## The twinlane's time

**The switch:** **twin shifts** on a track's header, or **Shifts with track** on the Channel tab. On, the audio shifts with the track's tempo. Off (**twin fixed**), it plays at the speed it was recorded at, whatever the track or the song does; clips still begin on their steps, counted in the song's own tempo.

For everything between the two, right-click the switch or a twinlane and choose **Time**, or press the **Twinlane** button on the Channel tab.

- **Follows the tempo:** the audio gets faster and slower with the song. **Stays the same:** each clip begins on its line and then plays at its own speed, whatever the tempo does.
- **Speed of this twinlane:** along with the notes, or at a fraction of its own such as 1:2, 3:4 or 7:5. With its own fraction it has a playhead of its own, which goes back to the top with the pattern when the track restarts with the master.
- **When it plays faster or slower:** **Keep the pitch** suits voices, guitars and whole mixes. **Keep the pitch, for drums** leaves every hit as it was recorded and moves the hits. **Like tape** lets the pitch go along. New tracks keep the pitch. Songs from before 0.26 stay like tape until you change it.
- At the speed it was recorded at, audio is played untouched. Up to 16 clips can be stretched at the same moment; more than that play like tape.

## Editing audio in the twinlane

The bar right under the grid works on everything the track has in this pattern:

- **Send notes to...** puts its notes, with their settings and step commands, on another track, also in another pattern. The menu has the choices: replace what is there or add to it, and keep the notes here too or move them.
- **Clear grid** takes its notes and step commands out. Code clips, automation and audio stay. **Clear grid in all** does it in every pattern of the song.
- **Send audio to...** and **Clear twinlane** do the same with the audio. The audio keeps its speed when the other track runs on another clock.

- **Lock audio** holds each twinlane together over the patterns, and stays on until you press it again. Take any clip and all the audio of that channel comes along, in every pattern. With several patterns chosen in the song row (drag across them), it is only those. Drag it to another channel and everything keeps its time; up and down on its own channel moves it in time. Ctrl+drag copies it all. The arrow keys, Delete, Mute and the settings along the bottom reach all of it too. In a pattern where it cannot go so far, it goes as far as there is room.
- **Clear audio in all** takes the audio off this twinlane in every pattern.

Undo brings anything back.

Click a clip to choose it. Its settings appear along the bottom: volume, pitch, speed, fades and where it starts. Shift+click adds clips, and dragging over an empty part of the twinlane chooses everything it touches, across tracks too.

| Do this | With |
|---|---|
| Move, also to another track | drag; Alt leaves the grid |
| Copy | Ctrl+drag |
| Trim | drag the upper or lower edge. Nothing is lost: drag it back out to get it back |
| Stretch or squeeze | Ctrl+drag the lower edge |
| Fade in, fade out | drag the white dots at the right side of a chosen clip |
| Split at the cursor | S. Click in the clip first to set the line |
| Mute, reverse | M, R |
| Nudge | arrows: a step, with Shift a beat, with Alt a sixteenth of a step. Left and right change track |
| Cut, copy, paste, duplicate | Ctrl+X, C, V, D. Paste goes to the cursor's line |
| Choose all | Ctrl+A in this track, Ctrl+Shift+A in every track |
| Delete | Del |

Right-click for the rest: join pieces again, normalise, stretch to a number of beats, repeat, send to the sampler, save as a sound file. All of it can be undone, and none of it changes the recording.

## Tracks and groups

A new project opens with one track. **+ Track** adds more, up to 32. The **...** button on a track adds, duplicates, moves, groups or deletes it. Everything can be undone.

A group mixes its tracks together, then runs that mix through its own effects and volume. One compressor or reverb can then work on all your drums at once.

Each group has **its own lane**, right after its last track. At the top are its volume, mute and solo. Below are its effects, in the order the sound runs: **+ Effect** adds one, a click opens it, and the dot switches it off. **automate** shows a lane to draw in for any of those effects. **-** on the coloured strip folds the tracks away and leaves the group's lane; click the group's name for its colour and which tracks are in it.

To pick several tracks, Ctrl+click their headers, or Shift+click for a range. Then **Ctrl+G** groups them and **Ctrl+Shift+G** takes them out again; the same is on the right-click menu, with mute, solo and delete for all of them. Up to 8 groups.

## Track controls

- **Start**: where in the sample each note begins. 0% is the beginning, 50% is half way in. It works on samples, not synths. Automate it to chop through a break.
- **Width**: 0% is mono, 100% leaves the sound alone, 200% is extra wide. Above 100% it also widens mono sounds, and what it adds disappears again in mono.
- **Surround**: 0% in front, 100% behind you. Together with Pan it places a track around the listener. In a host that offers six channels, and in WAV export, the back is real 5.1. On two speakers or headphones it is simulated. WAV export adds a 5.1 mix whenever a track uses it. Effects on a group act on the front pair only in 5.1.

### Mutes for the notes, the twinlane and the code

Under each channel's name are three switches: **notes**, **twinlane** and **code**. Lit means it plays. The switch beside them says what a click reaches: **in song** mutes it everywhere, **in pattern** only in the pattern you are looking at. Mute in the header still silences the whole channel.

## Audio past the end of a pattern

Click **twin >** in a track's header, or use the switches on its Channel tab, to choose what its twinlane does with a clip that is longer than the pattern:

- **Stay**: it is cut off at the end.
- **Wrap**: the rest comes back round at the start of the same pattern.
- **Send**: the rest plays on somewhere else. **to next** is the next block in the song, across as many blocks as it needs. Or pick a pattern by number: the audio begins at the start of that pattern, or finishes exactly as it ends.

With **to next**, the audio carries on from whatever really played before, so while one pattern loops it runs on over the next time round. With **Wrap** or a pattern number it is part of that pattern, and plays every time the pattern does.

In the lane, green is audio placed in this pattern, blue is audio arriving from elsewhere, and the faded part is what lies past the end. New songs start on Send, to next. Songs from before 0.5 open on Stay.

## Modular synth

Select a synth in the **Sound** tab to see its patch. **New > Synth** puts another in an empty slot, and **Presets** replaces the one you are on.

- **Text**: the whole patch as text. It plays as you type; if a line is wrong it says which, and the last good patch keeps playing. Copy it to save or share a sound.
- **Boxes**: each input has a box. Type what feeds it, such as `env2 25% + lfo 5%`, and press Enter. The arrow gives you a list to pick from.
- **Cables** are off to begin with. Turn them on from the **...** button.

```
osc: shape saw, octave -1
env: attack 5 ms, decay 300 ms
filter: cutoff 400 hz, reso 30%
filter.in = osc
filter.cut1 = env 40%
out: level 60%
out.in = filter
```

A module you do not mention is removed, and a new name makes one. Names are keys, out, osc, noise, audio, string, mix, filter, shape, ring, env, lfo, vca and pll, numbered when there are several. Keys has .pitch, .gate, .vel and .rand; the audio input also has .level, and an lfo has .0to1. Amounts run from -100% to 100%.

- Sound sources: Osc (sine, triangle, saw, square, super), Noise, String, and **Audio in** for your guitar or any other input. Then Filter, VCA, Mixer, Shaper and Ring to shape it, Env and LFO to move it.
- An Osc follows the keys by itself; turn its **Keys** knob off for a fixed pitch, as the drum presets do.
- Any output can feed many inputs, and up to four can add up at one input. Loops are allowed.
- Every knob automates: right-click it, or Alt+click it. The menu also has **Delete automation in this pattern** and **Delete automation in every pattern**. The automation belongs to the track you have selected.
- Up to 24 modules in a patch, two of them Strings. Each track can hold 16 notes at once.
- The Guitar presets play your live input for as long as a note is held, so put a long note in the track.

In the Text view, put the cursor on a setting to see what it can be: its lowest and highest value, or the list of choices. A value past the end plays at the end and says so, and a wrong one tells you the range.

## Arp and repeat

Every instrument has three ways to answer the keys, chosen above its settings:

- **Normal** (**Drums** on a drum rack, which also has **Keys**: see the drum rack).
- **Repeat:** a held note plays over and over at the speed you pick, in steps of the track's clock or at a free speed. On a drum rack it rolls the pad you hold.
- **Arp:** held notes play one after another: up, down, both ways, as played or at random, over up to four octaves. A single key can stand for a chord. **Grid notes too** lets it work on notes in the pattern as well as the ones you play. **Latch** keeps it going after you let go, and **Length** sets how long each note lasts.

The speed follows the track, so an arp on a track at 3:2 runs at 3:2.

## Note effects

Each track has a chain for its notes, before its instrument: **Effects > Notes**, then **+ Add effect**. It works on the grid and on the keys you play, for every kind of instrument, from top to bottom. Every setting can be automated, moved by an LFO or a MIDI knob.

- **Transpose:** semitones and octaves.
- **Scale:** pulls notes into a key, or leaves out the ones outside it. **Move** shifts them along the scale, for harmonies that stay in key.
- **Chord:** one note plays a chord, built from a scale or chosen by name, with inversions, spread and strum. **Own chord:** up to four intervals of your own.
- **Arp:** eight orders, speeds from a quarter of a step to 32, one to four octaves, swing, and a rhythm you draw: a bar for each step, a click at its foot for a rest, right-click for ready-made ones.
- **Note echo:** repeats that can climb, fall, speed up or slow down.
- **Human**, **Loudness**, **Length**, **Range** and **Latch:** small differences and missing notes; velocity; a fixed length; a split of the keyboard; keys that stay down.

**Chance** on each one is how often it acts. **Ready-made** at the end of the list has whole chains. **Write into the grid** puts what you hear into the pattern as plain notes and turns the effects off; Undo brings them back. Random choices come out differently when written.

Sheet music and MIDI files contain the notes after these effects. Automation is included, LFOs are not. The Arp button beside an instrument is separate: it belongs to the instrument, on whichever track it plays.

On a drum rack, transposing moves notes to other pads. With a chord, arp, echo, Human, Length or Latch on, the sample command G starts a new note instead of gliding.

## Drum rack

**Sound > New > Drum rack.** 64 pads in four banks, laid out like an MPD226: pad 1 is at the bottom left.

- **Match pads**: teaches Twinlane which pad on your controller is which. Hit the pad it asks for and it moves on; or click a pad on screen first. If your pads count upwards, hit the first one and press **Fill the rest in order**. It belongs to the controller, so it works for every rack, and patterns you already recorded stay as they are.
- **+ Layer** puts up to four samples on a pad: all together, soft to hard, taking turns, or at random. Dropping a sound on a full pad asks whether to replace it or add it.
- **Kit** fills the pads from a folder of samples. You can also drop samples on a pad, or select a pad and load one from Files.
- **Out** sends a pad to any track. It then has that track's volume, effects and twinlane, while its notes stay on the rack's own track. Its button shows the number, and **A new track for this pad** makes one.
- **One-shot** plays to the end, **While held** stops when you let go, **On / off** starts and stops with each hit. Pads with the same **Choke** number cut each other off.
- Right-click a pad to copy, rename or clear it.

SuperCollider code can play it too. Pads count from 1 to 64:

```
Pbind(\type, \pad, \pad, Pseq([1, 5, 2, 5], inf), \velocity, 100, \dur, 0.5)
s.addr.sendMsg("/twinlane/pad", 1, 100)      // the same as an OSC message: pad, velocity
s.addr.sendMsg("/twinlane/pad", 1, 100, 3)   // on track 3
s.addr.sendMsg("/twinlane/padoff", 1)        // lets go of a While held pad
```

**Code plays on** sets the track used when the code names none. With several racks in a song, code plays the first.

Each pad can play its **sample**, a **synth**, or **both**. The synth is one from the library, or code of your own: press Code and write a function or a SynthDef that makes one hit. The file browser sits below the pads, so you can drag files onto them. **Keys** plays one pad's sound as notes.

The strip at the bottom of the window shows what your controller is playing.

**Kits:** a new rack has the starter kit or is empty (**Sound > New**). **Kit** puts the starter kit in the bank you are on, clears it, or fills it from a folder of samples.

**DrumGizmo kits** play in the DrumGizmo plug-in. Put its .dll in `C:\VSTs` or another plug-in folder, choose **Sound > New > VST instrument > Look for new plug-ins**, and load the kit and its midimap in its own window. Songs saved with a DrumGizmo kit on the rack's pads still play, because its sounds are in the song.

### Between the rack and the instruments

Drag an instrument by its name onto a pad, or a pad onto the instrument list. Its start and end, pitch, level, attack, release, loop and reverse come along. Hold it over the middle of a rack's name and the rack opens. A pad dragged onto another swaps with it or is copied. The right-click menus of both have the same: **Put it on a drum pad** and **Make an instrument from it**. Samples, library synths and plug-ins can go on a pad. For anything else, render a pattern of it first.

## Piano

**Sound > New > Piano.** A sampled Yamaha C5 grand for an MPK Mini or any other keyboard. It answers to how hard you play and to the sustain pedal.

## How long the song is

At the bottom right, beside the CPU meter: how much of the song has played, and how long it is. Click it for the time that is left. Right-click it for the biggest unit to show, from minutes to years, and for milliseconds. A month there is a twelfth of a year of 365.25 days.

## SoundFonts and SFZ

A SoundFont (`.sf2` or `.sf3`) is one file with many instruments in it. An SFZ (`.sfz`) is a text file beside a folder of WAV, FLAC or OGG files, usually one instrument. Twinlane plays both. None come with it.

- **To open one:** **Sound > New > SoundFont or SFZ file...**, or drop the file on the window or on a slot, or load it from the Files tab.
- **A file with several presets** shows them as a list, by bank and number. Click one to hear it, Enter to keep it. Type to find one. Only the preset you choose is loaded. Bank 128 is the drums.
- **Another preset...** under the name changes it later. Your notes, the channel and the knobs stay.
- **An SFZ that switches its way of playing with a key**, such as long and short notes, shows those as a list too. Each is an instrument of its own here, and the switch keys do nothing.
- **Gain** and **Fine** act on everything. **Attack** and **Release** are added to what the file says.
- **The song keeps where the file is, not its sounds**, so songs stay small. If the file has moved, Twinlane says so when you open the song, and that instrument is silent. Select it and click **Find the file...**. Others that lie in the same folder are found with it. A file beside the song is found by itself.
- **Big instruments play from disk.** Above 256 MB only the beginning of each sample stays in memory and the rest is read while it plays, so a piano of 800 MB takes about 70. An export waits for the disk, so it never has gaps. An SFZ that you open yourself loads in the background.

### Long samples: From disk
**From disk**, under a sampler's waveform, leaves the sound in its file and reads it while it plays. Use it for backing tracks, field recordings and anything long; it can be hours. The other knobs and buttons work as before: pitch, start and end, loop, ping-pong, reverse, one-shot and the envelope. Press it again to take the sound back into memory.

- It is for WAV, AIFF, FLAC and OGG files. A sound that you recorded or changed in Twinlane is written to `Documents/Twinlane/Samples` first.
- The song keeps where the file is, so keep the file.
- Slices, the wave editor and LFOs on the start and end need the sound in memory.
- A sound that is too long for memory goes on disk by itself.

### Add-ons: more sounds
**Windows > Add-ons: more sounds**, or **New > More instruments**. Everything there is free and nothing is downloaded until you press **Install**.

- **General MIDI set**: 128 instruments and drum kits. 36 MB, or 208 MB uncompressed.
- **Orchestra** (VSCO 2 Community Edition): 67 instruments. A download of 2.3 GB that takes 0.9 GB on disk.
- **Instruments of the world** (VCSL): 156 instruments, from kalimba to gongs. A download of 4 GB that takes 2.1 GB on disk.
- **SuperCollider quarks**: Bjorklund, miSCellaneous, ddwPatterns, JITLibExtensions, Vowel and MathLib. They need no Git. Restart SuperCollider in Twinlane afterwards.

Installed sounds are in the list under **New**: click to hear one, Enter to keep it. They are unpacked while they download and kept as FLAC, which is the same sound in less room. The window can be closed meanwhile. If a download stops, press **Continue**: it downloads again from the start, but does not unpack twice. **Another folder...** puts them on another disk; choose it before you install.

The add-on libraries of Pure Data (ELSE, cyclone, Zexy) are not there. They are made for the Pd program, and Twinlane has a Pd of its own inside.

What is played: velocity layers, what the strength of a note and its key do to its loudness and brightness, stereo pairs, tuning, loops, volume, pan, envelopes, a fixed low-pass, taking turns (round robin), random choice, and groups that cut each other off, like open and closed hats. What is not: vibrato and filter movement that the file itself makes, its own effects, what wheels and pedals would do, and SFZ sounds for letting go of a key.

## ChucK

ChucK is a language where time is part of the code: `1::second => now;` waits a second. Its engine is built in, so nothing needs installing.

- **Effects:** **Add effect**, then type a name or `chuck`. **Instruments:** Sound > New > ChucK instrument. There are 13 effects and 10 instruments to start from.
- An effect takes the sound from `adc` and gives it to `dac`. It has to keep going: `while (true) 1::ms => now;`
- An instrument has a function that plays one note: `fun void note (int key, float velocity, Event off)`. It is started for each note you play, and `off => now;` waits until the key is let go.
- **Every global is a slider:** `800 => global float cutoff;`. Its range or its choices go in a comment, as with SuperCollider: `// cutoff 50 12000 exp Hz`.
- **The song:** `TL.beat()` and `TL.bar()` are durations that follow its speed, `TL.sync(0.25)` waits for the next sixteenth, `TL.at()` is where it is in beats, `TL.bpm()` its speed, and `TL.on()` is 1 while it plays.
- A mistake is named with its line, and what worked before plays on. A loop that never lets time pass is stopped.
- Patches can read files but not write them, start programs or load extensions (chugins). ChucK's MIDI and keyboard classes are left out. Its OSC classes work, so a patch can send and receive messages over your network.
- **Suggestions** as you type know what each variable is: after `SinOsc s`, typing `s.` lists what a SinOsc can do. Inside brackets you see what goes there. **Ctrl+D** opens the page of the word at the cursor.
- What `<<< x >>>` prints shows in the terminal.

## Example songs

The **Examples** folder of the repository has whole songs made with grid and code together: chiptune, breakcore and trance. They are not in the download. Open them with File > Open. The code in a song asks for your permission the first time.

## Audio files

WAV, AIFF, MP3, FLAC and OGG load everywhere a sample can go: slots, pads, lanes, kits and the browser. So do AIFC, CAF, AU and SND, W64, RF64, VOC, IFF and 8SVX. M4A and AAC load on Windows, except on its N editions. Opus does not load.

**Pictures are sounds too.** Drop a PNG or JPG anywhere a sample can go. Time runs from left to right, high notes are at the top, and bright means loud, so a spectrogram of the sound shows the picture. A drawing on white paper is turned around first, so that the ink is what you hear. All of it is made of the harmonics of a low D, from 440 to 6900 Hz: play it on other keys to change the pitch. Wide pictures last longer. Strong shapes on a plain background work best.

## Finding an instrument

**New** and **Replace** on the Sound tab open one list of everything that can be an instrument: synths, the SuperCollider library and your own synths, Pure Data, Csound and ChucK instruments, VSTs, drum racks, the piano, SoundFonts and SFZ files, those already in the song, and the sounds in the folder of your Files tab. Type part of a name, or a kind such as `bass` or `VST`; several words narrow it further.

- **Click** one to try it. It goes into the slot and plays a note, and the list stays open, so you can play it on your keyboard and click the next.
- **Enter** takes the marked one and closes the list. **Done** or Esc keeps what was tried last. Undo brings back what was there.
- **Menu** has the same things as menus.

## Changing an instrument

**In the file browser**, on the Files tab, **Replace** beside the Load button switches what loading does. Off, the button says **Load**: the file goes into an empty slot, or onto an empty pad of a drum rack, and nothing is lost. On, it says **Replace 05**: the file takes the place of the selected instrument or pad, and your notes play it. Double-clicking a file follows the same switch.

**Replace** on the Sound tab puts something else in the selected slot: a sample, a synth, a drum rack, a VST, or a copy of another instrument in the song. The notes in your patterns stay and play the new one. Dropping a sound file on a name in the list does the same, and so does a right-click there or on a file in the Files tab. Undo brings the old one back.

**Hear** sets whether an instrument plays a note when you click it.

**No sound from the keys?** The line at the bottom says why when you press one: an empty slot, a muted track, a pad without a sound, or an instrument that waits for your guitar. A red **No audio device** at the top right means nothing can be heard at all, for example because the headphones or the interface were off when Twinlane started. Click it to choose where the sound goes.

### The channel an instrument plays on

The box beside each name in the instrument list says which channel it plays on. It starts as a dash: notes play on the channel they are written on, and your keyboard or pads play on the channel you have selected. Click the box and type a number, and from then on that instrument always plays on that channel, whether the notes come from the grid or from your hands. They go through that channel's volume, pan and effects. Empty the box to go back. Notes of a recording are still written on the channel you record on. A pad in a drum rack with an **Out** of its own keeps it.

An LFO can move the number: right-click the box, or press **+ Control to move** on the LFO tab and then click the box. Alt+click automates it. **Lowest** and **Highest** say between which channels it goes. Each note goes to the channel the LFO points at when it starts, and stays there until it ends, so nothing is cut off. A VST has a single output, so its ringing notes move along with the new one. A box that moves shows `~`.

### The order of the list

Drag a name up or down to put an instrument somewhere else. The ones between make room, and the numbers in your patterns change along with it, so the song sounds the same. Automation, LFOs, controllers and pads that use the instrument follow too. **Alt+Shift+Up** and **Alt+Shift+Down** do the same one place at a time, and **Alt+Up** and **Alt+Down** select the one above or below.

## Two controllers at once

**Sound > Controllers** lists your MIDI controllers and what each one plays. Point at one and pick:

- **The one I click in the list:** it plays whatever instrument is selected. This is how every controller starts.
- **Always 06 Drum rack** (or any other): it keeps playing that instrument, whatever you click.

So an MPD226 can stay on the drums while an MPK Mini plays the synth you are working on, or both can play one instrument. A controller kept on an instrument also stays on one track; **Through track** changes which. The song remembers it all.

An MPD226 shows up in Windows as four MIDI ports: the pads and knobs, a second set for controls assigned to USB B, the MIDI socket on its back, and one for remote control. They are not the pad banks, which are only different notes. Twinlane treats the four as one controller.

**fx** beside a pad's Out opens effects for that pad alone: built-in ones, Portals and VST3. After them the sound goes where Out points. Up to 24 pads can have their own. They do not work on pads that play your own SuperCollider code.

**Keys**, above the pads, turns the controller's pads into a keyboard. The first pad is the lowest key, each one after it a semitone higher, and Octave at the top moves them all. The rack stays in view and each pad shows its note. They play the pad you click there; click another to change the sound. A piano keyboard plays it too. **Drums** makes them drums again, and so does choosing another instrument.

A new project starts with every controller on the one you click, and a new drum rack does not change that. In a host this is up to the host, which sends all MIDI together.

## Effects

Open the **Effects** tab. Sound runs from top to bottom.

- **Add effect** puts one at the end. Move it with the arrows on its title, or drag the title. Click the dot to switch it off, the x to remove it. Right-click the title to duplicate it or move it to another chain.
- Every setting automates and takes MIDI learn: right-click it.
- **Master** holds the effects on everything.
- Crush lowers the bits and the sample rate, shown in Hz. Its menu has the common rates.
- Drive, Crush, Cab, Filter, EQ, EQ 10, Compressor, Chop, Chorus, Phaser, Delay, Reverb. Delay, Chop and the Filter's LFO are timed in lines of the track's own clock.
- **Mix** blends an effect with the sound going in. Delay and Reverb have **Send** instead: automate it up for one hit and back down, and only that hit echoes.

### For guitar, and for anything else
Eighteen effects, in the same list as the others. Their sliders can be automated and moved by an LFO like any other.

| | |
|---|---|
| **Guitar amp** | Tweed, Black, Plexi, Lead, Chime, Bass or Crunch voice, with bass, mid, treble and presence. It has no speaker: put a **Cab** after it |
| **Fuzz** | **Scoop** hollows out the middle, **Starve** makes notes sputter and die as they fade |
| **Tape** | drive, wow, flutter and hiss at three speeds |
| **Wah** | **Moves by**: Pedal (the slider, so automate it or give it a controller), Touch (how hard you play) or Itself. Classic or Vowel |
| **Analog filter** | six old synth filters, with an LFO and **Touch**, which opens or closes it as you play |
| **Noise gate** | set **Threshold** just above the hum |
| **Punch** | more or less of the hit, and of what follows it |
| **Multiband** | three compressors. With **Amount** at 0 it is a three-band level control |
| **Octaver** | one and two octaves down, one up. One note at a time |
| **Harmonizer** | two voices, up to two octaves either way |
| **Shifter** | moves everything by hertz: slow phasing near the middle, clangs further out, or a ring modulator |
| **Rotary speaker** | Stopped, Slow or Fast. **Ramp** is how long it takes to change |
| **Vibe**, **Flanger** | Flanger has **Through zero** |
| **Spring reverb**, **Plate reverb**, **Hall**, **Shimmer** | **Send** feeds them and **Dry** is the sound itself, as on Reverb |

**Ready-made stacks**, at the end of the list, has whole rigs: Clean, Crunch, Lead, Metal and Dream guitar, and a Bass rig. They work best on a guitar recorded straight in, without an amp.

The code of these effects is in the `Faust` folder. `make.py` turns it into the C++ that is built.

### EQ 10
Drag a numbered handle, or its fader. Below the graph are the selected band's kind of filter and one **Width** slider for it. **Right-click and drag** a band to change its width: up or right is wider, Shift is finer. **Right-click** without dragging for everything at once: bell, low or high shelf, low or high cut, notch, its width, and automation. Double-click resets a band's gain, frequency and width.

### Parallel effects

- **Inside a track**: put a **Send** in Main, pointed at Path B or C, and build a chain on that path. It joins back at the end, or wherever you put a **Return**. `Dry` on the Send sets how much stays in Main: at 0 the sound is moved instead of copied.
- **Shared by all tracks: send tracks.** They stand to the right of the master, in the grid and in the mixer; **+ Send track** adds one, up to four. Click its **fx** and put a reverb or a delay there. On any channel, add the effect **Send**: it goes to the first send track by itself, its button picks another, and its amount says how much is sent. Each send track has a fader, **M** and a level meter. Right-click it to rename or remove it, and right-click its fader to automate it. What is sent follows the channel's volume and mute. A send track can send onward to a later one.
- Any track can carry the automation for an effect on a send track.
- Add effect > Ready-made stacks has examples: a guitar chain, parallel crush, and a two-band split.

### Cab

Five built-in speaker cabinets with mic position and distance, or your own impulse response: press **Load file** and pick a WAV. It adds no delay. Mic and Distance only affect the built-in cabinets.

For guitar, put Drive before Cab, choose **In 1** or **In 2** under the instrument list, and turn on **hear in** for the track.

## Patchbay: a guitar synth with cables
A whole wall of modules, patched with cables, played by your guitar or by the notes in the grid. It is Matt's own SuperCollider guitar synth, made into an instrument.

- **As an instrument:** Sound > New > **Patchbay instrument**. It plays the notes of its track, and a keyboard. For your guitar, choose the track and press **Hear my guitar** in its window (or *hear in* on the track). The last pick or key wins.
- **As an effect:** Add effect > **Portal: Patchbay**, on the track with your guitar. It takes what is on the track, live or recorded, so you can record first and change the patch afterwards. Exports have it.
- **Patching:** drag from socket to socket. Drag a plug out to move it, or drop it in the open to unplug it. Click a plugged input to choose its cable, and set how much goes through at the top. Right-click a socket to empty it. Several cables may share a socket, and loops are allowed.
- **Knobs:** drag up and down, Shift for fine steps, double-click to reset, right-click to type a value.
- **As text** shows the patch as lines like `vco1.saw > mix.in1` and `vcf1.cutoff = 900`. Patches saved by the SuperCollider version open here too: drop the .txt on the window.
- **Beef**, on the output: more bottom, a compressor, soft saturation and width. At 0 the synth is as it was.
- **Your patches** has the nine of the original. **Beefed up** has seven new ones, with the saw stack, the amp and the ensemble.
- Your input settings (gain, gate, sensitivity, pick, master) stay when you choose another patch.
- It hears one note at a time. **Fuzz amp** and **Fuzz octaves** follow the string itself, so they take chords and have no delay.
- **Test string** plays a built-in string, to try patches without a guitar. SuperCollider does not have to be installed.

## Video
**Video**, at the top right, or Tab + V, opens a video editor in place of the grid: layers of videos, pictures, text, colours and phone cameras, and a video synth, on a timeline that counts in beats.

- **The song and the picture play together.** Space plays both. Click in the video's timeline to play from there.
- **Channels move the picture.** Press **+ LFO** on a clip and set **With** to a channel's loudness or pitch: a kick can push the size, a melody can choose the colour. A muted channel moves nothing, unless **Also while it is muted** is on in that same menu: then a sound you do not hear, your guitar with **Hear in** for one, still drives the picture. LFOs can move each other too.
- **+ Hydra** makes pictures from code while it plays, with the real Hydra language. A channel can move its knobs.
- **Saved with the song**, with Ctrl + S. Video files stay where they are on your disk, so keep them there.
- **Export > The whole song** makes an MP4 with your mix as its sound. Live code only exists while it plays: capture the song as it plays first, in the same menu.
- **OBS** shows the picture in OBS for streaming.
- **Record screen** records a whole screen, **Twinlane's window**, or the window of another program. A window is followed when you move it, and only it is in the film, also when something is in front of it. A minimised window stands still.
- **Arm layers to record several things at once.** The ring beside a layer's name arms it, and right-clicking it chooses what the layer records: what is live on it (a camera), a screen, a window, a camera, or the picture of another layer. The record button then says **Record 2 layers**. All begin at the same moment, and each take lands on its own layer, in time with the song. The sound of the mixer goes with the first; the others are silent.
- **Sync**, beside the record button, is for filming yourself while you play along. With it on, Record goes to the start of the song, starts the cameras, counts down, and plays. What was filmed before the first beat is trimmed off, so every take begins exactly with the song. When the song has more than one pattern, the recording stops by itself at its end. Right-click **Sync** for the countdown, and for **Camera is late by**: if your hands lag behind the sound, choose how much, and each new camera take is moved. To trim or move a take afterwards, drag its edges as with any clip.
- **Record the video synth as video:** right-click its layer > **Output: record its picture onto** > a layer or **A new layer**. That layer is armed. Press Record and play: knobs, LFOs and notes are all in the take. The synth may be muted meanwhile. The take is 720 lines high at most and has black where the synth is see-through; set the layer's blend to Screen to lay it over others.
- Every recording costs the processor a lot. If it says that pictures come late, record fewer layers at once.
- Songs without video are not slowed down: the editor is not loaded until you open it. Twinlane also keeps a copy of your song first, in case a video driver crashes.
- F1 in the Video view explains everything. The same editor is also a program and a plug-in of its own: see [Video](Video/README.md). The phone app is in [Camera](Camera/README.md).

## Mixer

**Mixer** on the master channel, or Tab + M, puts a fader for every track, group, send track and the master side by side, with meters, pan, mute, solo and a button to the effects. Shift drags in fine steps, double-click goes to 0 dB, and double-clicking the number lets you type it. A move while recording is written as automation, and Alt+click opens the automation menu, as on any other control.

## Side-chain

The **Compressor** and the **Noise gate** can listen to something else than the sound they work on. The **Listens to** button on the effect picks a channel, a group, or one pad of a drum rack. The usual use: a bass or a pad goes down each time the kick plays.

- Quickest: **+ Add effect** > **Side-chain duck** on the bass. It looks for a channel with kick, drum or beat in its name, and asks if there is none.
- **Thresh** and **Ratio** set how far it goes down, **Release** how fast it comes back.
- A channel counts from before its volume. Turn it all the way down and it still works, for a kick that is only felt. Muted, it does nothing.
- **Hears no lows** and **Hears no highs** leave out part of what it listens to. They also work when it listens to itself, so that a kick does not make a whole mix pump.
- **Hear only what it listens to**, at the end of the same menu, plays you that signal. The button is red meanwhile.
- It goes down on the very sample the other sound begins, wherever the channels stand. Only when two channels listen to each other, one of them is a moment late.

VST effects with a side-chain input of their own do not get one yet.

## Looper

The **Looper** is a loop pedal, as an effect: on any channel, group, pad or the Master, at any place in the chain. Before an amp, the loop goes through the amp; after it, you can change the amp while the loop goes on. A song can have several.

1. Choose the channel your guitar comes in on, and turn on **hear in**.
2. **+ Add effect** > **Looper**. Then **Looper window** on the effect, or **Loopers** in the Windows menu.
3. Press the big button. It records. Press again: the loop plays. Again: it overdubs. Again: it only plays.

- **Tap the big button twice** to stop. **Hold it** to take the last layer back. **Hold it while stopped** to clear.
- **Undo** and **Redo** go back up to eight layers. **Reverse**, **Half speed**, **Double speed** and **Once** can be switched while it plays, and you can overdub in all of them.
- **Stop** while it records keeps the loop. **Stop / start all** works every looper at once.

### What it keeps to

- **Bars of the song**: starts and ends on a bar. Press a little early or late and it still does. The song has to be playing; if it is not, the loop is free.
- **The first looper**: any other looper becomes as long as the first, or two, three, four times as long, and starts with it.
- **Free time**: exactly from press to press, with no tempo at all.

**Length** ends the recording by itself after 1 to 32 bars. **After recording** goes on to playing or straight to overdubbing. **Older layers** below 100% lets them fade a little each time round while you overdub. **Stop fades** sets how slowly it dies away, and **Live sound** is what you play yourself.

A loop does not follow a new tempo: it stays as you played it. It can be five minutes and 49 seconds long at 48 kHz. Loops are saved with the song, without their undo.

### Pedals and keys

Right-click a button in the Loopers window, choose **Learn a pedal or key**, and press it. Any note or control change works: a footswitch, an MPK Mini key, an MPD226 pad. It then works the looper and no longer plays a note. **For all loopers** lets one pedal stop everything. If the big button misses every second press, your pedal sends on and off in turn: learn it with the third choice. They are kept for every song, under **Pedals and keys**.

### Taking a loop out

A loop that you play by foot is not part of the song's file when you export it. To keep it in the song, take it out, or record the channel's output while you play.

**Take it out...** puts the loop on a new channel's twinlane, repeated to the end of the pattern, and stops the looper so that you do not hear it twice. Or it makes an instrument of it.

## Limiter and Maximizer

Both are under + Add effect > Tone, level and pitch, and look 1.5 ms ahead, so nothing gets past the ceiling, not even between the samples. The bar on the effect's title shows how far it is turning down, on the compressor too.

- **Limiter:** Input pushes the sound into the ceiling. Use it last on the master to stop clipping.
- **Maximizer:** makes it louder. Lows are held separately, so a kick does not duck everything else. **Rounding** shaves peaks off softly instead of turning down, which keeps drums punchy and adds warmth. **Same level** turns the output down by as much as you turned it up, so you can hear what it does without being fooled by the volume.

## Tune and Stereo

**Tune** (Effects > Add > Pitch) corrects the pitch of a voice. Pick a **Key** and **Scale**, and each note goes to the nearest one in it.

- **Retune:** *Hard* jumps straight to the note, for the robotic sound. Higher is slower and leaves vibrato and slides alone; 20 to 80 ms sounds natural.
- **Amount** goes part of the way. **Transpose** moves the voice by semitones, and the vowels stay the same. **Throat** changes the vowels instead, from a bigger to a smaller singer. **Tuning** sets the A.
- It follows one voice at a time, from about 70 to 1100 Hz. Chords, or a voice with a band behind it, will not work. Put it first, before reverb and distortion.
- It needs 25 ms. On a track's main path, a group or the master everything else waits, so it stays in time; on a side path or a return it does not, so put it on the track itself; singing live through it, you hear yourself that much later.

**Stereo** (Effects > Add > Space and stereo) has the **Pan**, **Width** and **Surround** of a track's own strip, as an effect you can put anywhere in a chain, several times over, on groups, returns and the master too. With six outputs its surround goes to the back speakers and skips the effects after it. On a return it stays on the front pair.

## Blocks in four languages

In the Clips view, **+ Block** adds an instrument or an effect in **SuperCollider**, **Pure Data**, **Csound** or **ChucK**. A badge shows which: SC, Pd, Cs, Ck. One channel can hold all four. Each list starts with **Blank**, then examples.

- They work like SuperCollider's blocks: a click starts one on the next bar, one instrument at a time plays in a channel, effects switch on and off, steps in the clip lane start and stop them, **Rec** records them, and Play brings back the ones that were on. They land on the beat to the sample.
- **They need nothing installed**, only SuperCollider's do.
- **Pure Data** blocks are the patch itself, drawn in the editor. What you change plays at once while the block is on.
- Right-click a block to rename it, or to change its **Language**. The code stays as it is, so that is for a new block.
- **Order:** native effects above the first SuperCollider block come before SuperCollider's. All others come after SuperCollider's effects in that channel, even when one stands between two of them.
- A patch that plays notes is given one to hold when it is a block.
- **The song:** in ChucK `TL.sync(1)` waits for the next beat. In Csound the channels `beat`, `bpm` and `playing` say where it is. In Pd use `tl-clock`.
- A mistake is named in the log under the code, and what played before plays on.

**The code terminal** (Windows > Code terminal) has documents in all four languages: **+ New** beside the tabs, and pick one. Each tab says which language it is in. A ChucK, Csound or Pure Data document plays into the master, or the channel under **To**, whether or not the song plays. Up to twelve play at once; a green line marks them. **Run again** replaces what a document plays, **Stop** ends it alone. The ones under **Effects, for your audio input** change what comes in from your sound card.

**Blocks can talk to each other** through values with a name, up to 64 of them. Any block can set one and any block can read it, in any channel and language. Csound and Pd put @ in front of the name; patches in Sound and Effects can join in.

| | set | read |
|---|---|---|
| SuperCollider | `~send.(\sweep, value)` | `~get.(\sweep, 800)` |
| ChucK | `TL.send("sweep", value);` | `TL.get("sweep", 800)` |
| Csound | `chnset kvalue, "@sweep"` | `chnget:k("@sweep")` |
| Pure Data | `s @sweep` | `r @sweep` |

The number after the name is what you get before anybody has set it. Try **Conductor** (ChucK) on one channel and **Filter that listens to another block** (SuperCollider, under Examples) on another.

**Events between languages:** one piece of code fires a name, and any other code, in any language and channel, answers on that very sample.

| | fire | answer |
|---|---|---|
| ChucK | `TL.fire("hit");` or `TL.fire("hit", 0.8);` | `TL.on("hit") => now;`, then `TL.value("hit")` |
| Pure Data | `s !hit` | `r !hit` |
| Csound | `chnset k(0.8), "!hit"` | `instr on_hit`, with the value in `p4` |
| SuperCollider, in code or a pattern | `~fire.(\hit, 0.8)` | `~on.(\hit, { \|value\| ... })`, a few milliseconds late |
| SuperCollider, in a sound | `~fire.(\hit, Impulse.ar(4))` | `EnvGen.ar(Env.perc, ~on.(\hit))` |

Twinlane fires some itself: `beat` (1 to 4), `bar`, `play`, `stop`, `tempo` (BPM), `ch3` for every note or pad on the third channel (its value is how hard, up to 1), `note3` for the same with the note's number, and `cc74` for that knob of your MIDI controller. So a trigger lane can fire code in all four languages at once. When the one that answers runs before the one that fires, or fires in SuperCollider, the answer is 64 samples late (1.3 ms), and always by the same amount.

## Blender, Godot, Processing and ossia score

Off until you switch them on, both under **Windows**. They are links to programs you install yourself; Twinlane works the same without them.

**Blender** (tested with 5.3, made for 4.2 and later):

1. In Twinlane: Windows > Blender > **Let Blender connect**, then **Save the add-on for Blender**.
2. In Blender: Edit > Preferences > Add-ons, the arrow at the top right, **Install from Disk**, and choose that file.
3. Press N in the 3D view, open the **Twinlane** tab and press **Connect**.

Blender's timeline then follows Twinlane, or Twinlane follows Blender's Play. Select an object, tick **Twinlane moves it**, and pick a channel: its notes or its loudness make the object grow, jump, move or turn. **Write keyframes** puts the notes of the whole song on the selected objects, so that the finished render is in time without Twinlane. For the sound of the render, export the song as WAV and add it in Blender. Only programs on your own computer can connect.

**Godot, Processing, ossia score and anything else that takes OSC:** Windows > Godot, Processing and OSC > **Send and take OSC**. The same menu has a ready script for Godot (tested with 4.4) and a sketch for Processing (tested with 4.3, needs its oscP5 library); their first lines show how to use them. To send to several programs at once, choose **Send to** and give each a port of its own, with commas between.

**Their picture in your video:** in the Video view, **+ Program** adds the live picture of another program as a layer, to move, blend and record. The Processing sketch and the Godot script send theirs straight over; for ossia score and everything else, choose its window.

| Twinlane sends, to port 49318 | |
|---|---|
| `/twinlane/playing`, `/bpm`, `/seconds`, `/beat`, `/bar`, `/level` | the song |
| `/twinlane/channel/1/note` | note number, and how hard (0 to 1) |
| `/twinlane/channel/1/level`, `/name` | how loud the channel is, and its name |

| Twinlane takes, on port 49319 | |
|---|---|
| `/twinlane/play`, `/stop`, `/seek` (seconds) | |
| `/twinlane/fire/hit` (value) | the event `hit`, for code in any language |

## Patterns: code that plays the instruments

**Patterns**, under the grid (also under Windows, or Tab+P), is a code window whose patterns play the instruments of your song: samples, synths, drum racks, the piano and VSTs. Each tab is a pattern in **SuperCollider**, **Pure Data**, **Csound** or **ChucK**. The first button switches the language, and its menu has ready-made patterns in all four. Up to twelve play at once.

- **Run** (Ctrl+Enter) starts the pattern on the next bar, or at once when the song is stopped. Run it again after a change. A mistake never stops what plays. When the song stops, patterns stop with it, and Play brings them back on its first beat.
- **To** is the channel it plays on, and **Plays** the instrument. Arps, note effects and the channel's effects work on it as they do on your keyboard.
- **Sync** is whose tempo it follows: the master's, or that of any channel. **Own BPM** gives it a speed of its own, to drag while it plays. It stays tied to what it is synced to, so when that gets faster, so does the pattern. The button beside it has ratios such as 3:2.
- **BANG** (Ctrl+B) sends it a bang. The menu beside it says when: at once, on the next beat or bar, by itself every so many beats, or from every note of another channel, so that a trigger lane fires your code.
- **Record** writes what it plays onto its channel: **notes** into the grid, **audio** into the twinlane, or both. It begins at the start of a pattern of the song and ends on the end of one, then the pattern stops and the grid plays what was recorded. The menu has for how long, whether to keep the notes that are there, and recording all that play. Undo brings the old ones back. After recording both, the notes are muted there, so that you do not hear everything twice.

What a pattern looks like in each language:

| | Notes | A bang | Time |
|---|---|---|---|
| SuperCollider | An ordinary `Pbind(...)`, `Ppar`, `Pdef`: `\degree`, `\scale`, `\dur`, `\legato`, `\amp` or `\velocity`, chords, `\strum`. `\track` is another channel, `\inst` another instrument, by number. With an `\instrument` it is a SynthDef, which sounds on the channel | Runs `~bang = { \|n\| ... }`, and plays the pattern or event it gives back. Without one, the pattern starts again | The clock is the pattern's own |
| Pure Data | `[makenote]` into `[noteout]`. Channel 1 is the pattern's own, 2 to 16 are those channels of the song | `[r tl-bang]` | `[r tl-step]` counts sixteenths, `[r tl-beat]` beats, `[r tl-bpm]` |
| Csound | `noteondur2`, `noteondur`, `midion`, `moscil`. Channels as in Pure Data | Starts `instr bang` | `metro`, `trigseq`, `seqtime`, `schedkwhen`, or an instrument that schedules itself. The channels `bpm` and `beat` |
| ChucK | `Part`, or `TL.note(key, loudness, length, channel)` | `TL.bang() => now` | `Part`, `TL.goTo(beat)`, and any duration `=> now` |

**ChucK's Part** is a line of music with a place in time of its own. It adds up where each note belongs and goes to exactly there, so it never drifts, and it follows a tempo that is moving. Spork as many as you like: `Part p; 1.01 => p.speed; while (true) p.step(60, 0.8, 0.25);`

- `step (key, loudness, beats)` plays and moves on, `play` plays without moving, `rest` or `wait` moves without playing. `chord`, `ratchet (key, loudness, beats, hits)`.
- `join (4)` goes to the next bar. `bang()` sleeps until the next bang.
- `speed`, `gate` (how much of its time a note sounds), `swing`, `channel` and `inst` are numbers to set.

## Code lane

(The lane shows by itself on tracks that have clips. To see it on others, or on every track, use the track's **...** menu > **Code column**.)

A track with clips has a third lane, to the right of its twinlane, that starts and stops them as the song plays: code, notes and sound alike, each step in the colour of its kind.

- Click an empty step to put a clip there. Click it again for the channel's next clip: 1, 2, 3 and round again. So one channel can start a different clip on every step.
- Right-click a step for the list of clips by name, **Stop the clip**, and clearing it. Shift-click repeats the last choice.
- Or type: with the cursor in the lane, **1** to **9** start that clip, **0** stops, and the cursor moves on by the edit step.
- Click a filled step to pick it. Then drag it up or down, or move it with the up and down keys; with Shift they go a beat at a time. Press Enter for the list, Delete to remove it, Esc to let go. It never lands on another step.
- A line runs down from a clip for as long as it plays; red means the clip is empty, broken, or came with the file and has not been run here yet.
- Clips start on the beat of their own track's clock, so they follow its tempo and ratio. A new clip takes over from the one before it.
- Starting the song in the middle does not start a clip whose step is already past. The lane starts the instruments of its own track; the master's blocks and effect blocks have no steps.

**Stopping:** the Master strip has three states, and the space bar and the Play button at the top left both follow the one that is lit.

- **Grid:** starts and stops the song. The clips follow it; code run from the terminal goes on. When you start the song again while such code is playing patterns, it waits for their next bar (the button reads *Waits*), so the two stay together.
- **Code:** while the song plays, silences the code, from clips and terminal alike, and the grid goes on. The code keeps running unheard, so once more brings it back exactly in its place. The button reads *Code off* and *Code on*. To stop the song itself, switch to Grid or Both.
- **Both:** stops the song and silences all code, the terminal's too. Once more brings all of it back, on the same bar.

**Stop all**, the red button beside Play, ends everything at once: the song, clips, code, terminal, previews, held notes, and the tails of delays and reverbs. **F12** does the same in every window of the program. Right-click the button to give it a pad, a key or a pedal of your controller. Clips that were playing come back with Play, and a looper keeps its loop.

**Audio only** (File menu) is for a computer that has enough to do with the sound. It switches off the video editor, both eyes and the small scope at the top, and draws the window half as often. A song that has a video keeps it, but you neither see nor hear it until you switch back. Twinlane remembers the setting.

**Terminal on/off**, on the Master strip and in the terminal's own window, silences what you ran there and leaves the clips alone. It keeps running unheard and comes back in its place. To end it for good use **Stop all** in the terminal.

**After Stop**, in the Clips view, decides about the clips that were on when the song stopped: **come back** starts the same ones again with Play, **reset** switches them all off. Clips started by steps in the code lane are not affected; the steps start them again.

**Run** in the terminal runs the selection, the ( block ) or the whole statement at the cursor. On a comment or an empty line it runs the next code below. What ran lights up for a moment.

## Text tracker

A SuperCollider block that begins with the word **tracks** is a tracker made of text. Every line is a lane that plays a synth, and all lanes play at once:

```
tracks
kick    x...x...x..x....
snare   ....X.......X..o
hat     x.x.xx.            x3/2  chance 80
acid    C2 . Eb2 - | G2 .  cutoff 300-2000
```

**Examples > Text tracker** on the code page has some to start from. It works in the terminal as well.

- **Steps:** `x` hit, `X` loud, `o` soft, `1` to `9` how loud, `.` nothing, `=` two quick ones, `#` three, `%` four, `?` maybe. `|` is only for the eye.
- **Notes:** `C2`, `Eb3`, `.` rest, `-` hold, `[C3 Eb3 G3]` a chord. `C3@60` is softer, `C3?30` plays three times in ten, `C3:3` plays three times quickly. With a key, numbers are steps of the scale: `0 2 4 7`.
- **Or a rule:** `every 3`, `euclid 5 16`, `random 40`.
- **Each lane has its own length and speed.** Seven steps against sixteen drift apart. `x2`, `x3/2` and `x1/2` set the speed.
- **Every lane knows:** `chance`, `vol`, `gate`, `steps` (to a beat), `swing`, `rotate`, `mutate`, `oct`, `note` and `key C minor`. On the first line, after `tracks`, they go for all lanes.
- **Anything else is a setting of the synth:** `decay 0.2`, a range for each hit `decay 0.05-0.3`, or a list to go through `cutoff 300,900,2000`.
- **Sounds:** kick, snare, hat, clap, tom, shaker, glitch, fmpercussion, brokenkick, brokenmetal, click, acid, bass, 808, wub, lead, pad, bell, blip, drone, didgeridoo, merzsynth and scrapmetal, most of the synth library by name, `pad1` to `pad64` of the drum rack, and `sample:name`.
- **Your own SynthDefs** go under a line of `---`, and their names are sounds for the lanes above.
- `#` in front of a lane switches it off. A mistake stops the block and says which line.

## LFO

The **LFO** tab moves controls for you: a trance gate on a volume, a wobble on a filter, a riser over eight bars. A song holds up to sixteen.

- **Shape:** the long button has trance gates, pumping, wobbles, waves, risers and stairs; `<` and `>` step through them while the song plays. Draw your own as **Steps** (drag across the cells) or as a **Line** (click to add a point, drag to move it, double-click to remove it, drag a line up or down to bend it). **... > Save this shape** keeps it for every song.
- **What it moves:** Alt+click any control and choose **LFO**, or press **+ Control to move** and then click the control. That can be a track, group, return or master fader, any effect setting, a synth setting, or a VST3 knob you have put in Twinlane. Each has a **Lowest** and **Highest** in its own units. Lowest may be above Highest, which turns the shape over.
- **Timing:** a length from 1/16 to 8 bars, any number of steps, or a free speed in Hz. It follows the master clock or one track's own clock, and restarts each pattern, on every note, or never. **Once** plays the shape one time per note, like an envelope you drew.
- **The start, end and loop of a sample:** press **LFO** on the waveform in the Sound tab or in the sample editor. **Start and end together** and **The whole loop** move a window along the sample. White lines show where it is. A moving start counts for each new note; a moving end and loop also change the notes that sound, blended so they do not click. In the sample editor it works on the pads of a drum rack too. Alt+click a marker in the Sound tab to automate it instead. With slices on, each slice keeps its own edges.
- A control you are holding wins over the LFO until you let go. An LFO wins over automation. A track's tempo is the one control an LFO cannot move. The shape runs while the song is stopped too, so sounds played by hand move with it.
- Volume, effect and synth controls follow it every 32 or 64 samples; library synths every 128, about three milliseconds.

## Files

Click a file to hear it (SoundFonts, SFZ and MIDI files only say what is in them), use the arrow keys to go through a folder, and double-click to load it into the selected instrument slot. Drag files onto a slot or a twinlane. Bookmark keeps a folder in Places. Browser playback skips the effects and is never recorded.

**The song's name, or a scope.** The button in the title bar changes what the top shows, one step with each click: **Name** is the song's name with the logo, **Scope** puts a scope where the logo is and takes the name away, **Both** has the scope and the name, and **Logo** has neither. That way you can listen without the name in mind. File > **At the top, show** has the same four, also in a DAW. Click the scope for the large one. The choice is kept.

**The two eyes** beside it lie over the screen while the music plays on. The **closed eye** makes every screen black, to hear a song without looking at it. The **open eye** covers the screen with what the sound looks like.

- **Opacity:** turn the mouse wheel over an eye, or right-click it. The line below the eye shows how much. At 50% the closed eye only dims the screen.
- **Tint:** right-click the closed eye to give it a colour instead of black, one from the list or your own. Amber at 30%, locked, makes a warm screen for the night.
- Both can be on together: the picture then lies over the dark or the tint.
- **Negative**, the half-filled circle after the eyes, turns the colours of the whole screen round, in every program. It is also in the menu of either eye. It is a switch of its own and does not end when the mouse moves. The wheel over it, or a right-click, sets its opacity: 60% is a soft negative, 40% and less only washes the colours out. It steps over 50%, where a picture and its negative add up to plain grey. (Windows only.)
- **Lock**, the padlock beside each: locked, the eye stays, and you can work through it as if it were not there. Not locked, moving the mouse or pressing a key ends it.
- To end a locked eye, click it again. A locked black screen leaves the two eyes in view. **Esc twice, quickly,** closes both and ends the negative, also from another program.
- **What the open eye shows:** right-click it and choose **What it shows**, or Windows > **Eyes**. It is made of layers, up to eight, one over another or in strips. The idea is that of [Sonic Visualiser](https://www.sonicvisualiser.org). **+ Layer** has a spectrogram, a melodic range, peak frequencies, a spectrum with note names, a waveform and a stereo picture.
- Each layer has its colours, opacity, place, gain, threshold, scale (decibels, meter, linear) and the time across. Spectrograms and spectra also have the window (256 to 32768), the lowest and highest frequency, a logarithmic, mel or linear axis, a ruler in Hz or piano keys, normalising, and whether they show everything, the peaks, or the exact pitch of the peaks.
- **Detail** sets how fine the picture is. Lower it if the computer has a lot to do. In a DAW both eyes are in the Windows menu.

## Sample editor

Press **Edit** on an instrument's waveform, or **Edit** next to Load on a drum rack pad. It is also under Windows, and follows whichever slot or pad you select. It works the same on recorded and loaded samples.

- Drag to select, click to place the cursor, Shift-click to stretch the selection, or drag its edges. Wheel zooms, Shift+wheel moves along.
- **Trim, Cut, Copy, Paste, Silence, Fade in, Fade out, Normalise, Level, Reverse, Mono.** Those that need no selection work on the whole sample when nothing is selected.
- **Start, end, loop** sets them from the selection. The flags along the top can be dragged. **Smooth loop** blends the loop's end into its start.
- **Slice here** adds a slice at the cursor. Double-click a slice to select it.
- **To new slot / To next pad** copies the selection to the next empty place, for chopping up a longer recording.
- **Snap to zero** puts edges where the sound crosses zero, which avoids clicks.
- Keys: Space plays, Delete removes, Ctrl+X, C, V, A, Z, Ctrl+T trims, + and - zoom.

Only the slot or pad you are editing changes. The file on disk is never touched; **Save WAV** writes a new one.

**Rate** changes the sample rate: 48000, 44100 (as on a CD), 32000, 22050, 16000, 11025, 8000 or 4000 Hz. Lower is darker. **Rough** leaves out the filter, so it rings like an old sampler. The pitch and length stay, and Undo brings the sound back.

## Sample commands

The last column of a track holds commands: a letter and two digits, for one step. **Commands**, at the top, is a guide to them. It says what the step under the cursor does, puts a command there with one click, and has sliders for its numbers.

| Command | What it does |
|---|---|
| `Rxy` | Retrigger: y hits in the step (0 is 16). x fades them: 1 to 7 out, 9 to F in. On an empty step it repeats the last note |
| `Sxx` | Starts the sample part of the way in |
| `B01` | Plays it backwards |
| `Cxx` | Cuts the sound part of the way through the step |
| `Yxx` | Plays the step only some of the time |
| `Axy` | Arp: the note, x semitones up and y semitones up |
| `Uxx`, `Dxx` | Slides the pitch up or down, in sixteenths of a semitone a step |
| `Gxx` | Glides to the note on this step instead of striking it |
| `Vxy`, `Txy` | Vibrato and tremolo: x is the speed, y the depth |
| `Ixx`, `Oxx` | Fades in or out |

- The digits count in sixteens: 40 is a quarter, 80 a half, C0 three quarters.
- **Two on a step:** right-click the notes of a track, then **Note columns** > **Second command column**, or **2nd command** in the guide. `R04` with `U40` is a roll that climbs.
- R, C and Y work with every instrument. S and B need a sample. A, U, D, V, T, I and O work on samples, drum pads and the modular synth. G works on samples and the modular synth.

## Slices

**Slice** cuts a sample at its hits or into equal parts. Slice 1 is on C and each one after it a semitone higher, in every octave (with more than 12 slices, in every second one, and so on). On pads, slice 1 is pad 1.

**Slice > Slices to drum rack** puts a copy of each slice on a pad of a new rack, so your pad matching applies and every slice has its own Out, level, pitch and choke. Each can be edited, or replaced with Load. The sliced sample stays in its own slot: move its slice points and send them to the same rack again, and only the sounds change.

**Finding the hits.** Load a break, press **Slice > At the hits**, then drag **Sensitivity**: to the right it takes in ghost notes and soft hats, to the left only the loud hits. Each slice has a key of its own from C2 (pad 1) up, up to 92 of them, and lights up while it plays. Drag a line to move a slice, right-click the waveform to add or remove one.

**Into the grid** writes the slices as notes on the selected track, each at its own moment, so the break plays as it was and you can move its hits around. Choose its own speed, or fit it to a number of steps; it repeats to the end of the pattern.

## Piano roll

**Piano roll**, under the grid or in the Windows menu, shows the notes of the chosen channel with pitch up and time across. They are the grid's own notes: change them in either, and the other follows.

- **Draw:** click an empty place. Drag as you click to set the length.
- **Move:** drag a note. Drag its right end to make it longer or shorter. Ctrl+drag makes a copy.
- **Delete:** right-click a note, or drag across several with the right button.
- **Choose several:** Shift+drag around them. Then drag one and all of them move.
- **Velocity:** drag up and down in the strip at the bottom. If notes are chosen, only those change.
- **Snap** sets what notes jump to: a bar, a beat, a step, parts of a step, or a beat in three, five or six. Hold Alt to be free of it. **Q** puts the chosen notes on it.
- **Scale** darkens the notes outside a key. **Fold** shows only the rows in use. **Others** shows the notes of the other channels in grey.
- Arrow keys move what is chosen; Shift+up or down is an octave. Ctrl+A, C, X, V, D and Z work as usual. Space plays, and pasted notes go to the cursor, or to the playhead while it plays.
- Wheel scrolls, Shift+wheel goes sideways, Ctrl+wheel zooms in time and Alt+wheel in pitch.

With a drum rack the rows are the pads, by name, and a note is a hit without a length.

A note that fades out at its right end has nothing that stops it: it sounds until the next note in its column, or until it is over by itself. A channel holds sixteen notes at a time. If a note finds no room, nothing changes and the line at the bottom says so.

## Recording code as a sample

The terminals and the code blocks have a **Record** button, so what you code can become an instrument.

1. Press **Record**. If the code is not playing yet, it runs, and the sample starts with the first sound.
2. Press **Stop**, or let it stop by itself: the button beside it sets the length, from 1 to 32 bars.
3. The sample is a new instrument, already selected. C-4 plays it as it was. If you have chosen a drum rack, the same button can send it to the selected drum pad instead.

If the code already plays and you chose a number of bars, the recording waits for the next bar and is exactly that long, so it loops. The code plays on afterwards; press **Stop** beside Run to end it.

It records all the code that plays into the same channel, before that channel's effects and fader, and nothing from the grid. To catch one document alone, give it a channel of its own with **To:**.

A pattern that plays Twinlane's instruments makes notes instead of sound. The Patterns window has its own Record for that.

## Recording a sample
Press **Record** on the Sound tab.

- The top line says where it will go: the selected pad, a slot, a new slot or the track's twinlane. **Change** picks another. Hitting a pad on your controller picks that pad.
- Choose the input (or Twinlane's own sound), how it starts (at once, when it hears a sound, or after a bar counted in) and whether it stops by itself after 1, 2, 4 or 8 bars.
- **A phone's microphone:** install Twinlane Camera on an Android phone and open it, on the same Wi-Fi. Press the input button, then **A phone's microphone...**, choose the phone and type the 6 numbers on its screen (only the first time). Now Record takes the phone, into a slot, a new slot, a pad or a layer on a pad. The sound arrives a moment late, so **Start when it hears a sound** gives the tightest start. It does not record onto a twinlane.
- **Record**, **Stop**, **Play**, then **Keep** or **Try again**. Nothing is replaced until you press Keep. On the twinlane, Stop puts the take where you played it.
- **Next pad after Keep** moves on by one, to fill a bank quickly. **Trim silence** moves the start point; nothing is cut away.

## Rendering a pattern

**Render...** under the grid turns the pattern into sound: the channel you are on, or the whole pattern, with its effects. It becomes a new instrument (C-4 plays it as it was), goes on an empty drum pad, or into the twinlane of a new channel. In the last case what it was made from is muted in that pattern.

It is exactly as long as the pattern. Echoes and notes that run over the end are at its start, so it loops without a seam. The master's effects are left out, because it goes through them again. Live code in blocks is not in it.

## Recording

**Notes at the same moment** each get a column, side by side, and the track adds columns as it needs them, up to sixteen. A track with more than one column shows only the note and velocity in each, with a star where more is set; the settings under the grid show the rest. The **+** and **−** on the track's header add and remove note columns, for putting in chords step by step; right-click **−** to remove every empty one. **... > Note columns** has *Show every setting in each column*, and *Only as many as are used* to drop empty ones. A pad with a track of its own (its **Out** button) is written on that track. For notes recorded earlier, choose **Move its notes there** under Out.

**Chord** is for putting notes in while the song is stopped. On: whatever you hold down together goes on one line, and the cursor moves on when you let go. Off: every note goes on a line of its own.

**Rec / edit** (Esc or /) turns on editing and recording. Then, while playing:

- Each track records to one place. Click **> notes** in its header to change it, or use the Rec buttons on the Channel tab.
  - **notes**: what you play on keys or pads is written in the note lane.
  - **twin**: the sound of the track is recorded in its twinlane as audio, whatever plays it: you, its notes or its code.
  - **input**: your audio input is recorded in its twinlane.
  - **in+notes**: the same, and the notes of the guitar in it are written in the grid. See below.
- Each loop is a new audio take, and Undo steps back through takes.
- A pad that is sent to another track is recorded as audio on that track.
- Moving any setting while it records writes automation. Right-click it for its lane, MIDI learn, or to delete it.

**hear in** lets you hear the input. It is off by default to avoid feedback.

### A guitar, and its notes

With **> in+notes** on a track's header (or **Rec: in+notes** on the Channel tab), playing your guitar records two things on one track: the sound in the twinlane, and the notes you played in the grid.

- It needs [Mercy Suite](https://github.com/LuckyCanary/mercy-suite), a free plug-in that listens for the notes of a guitar, chords too. Twinlane finds it among your VST3 plug-ins. It listens in a process of its own, so nothing it does can stop the song.
- The notes come when a take ends: when you stop, and at the end of every loop. The line at the bottom says when it is listening, and how many notes it wrote.
- Each note is where you played it, not moved to the step, with how hard you picked it and how long it rang. Strings that ring together get a column each.
- They are for the instrument that is selected, and take the place of the notes that were under the recording. Undo brings those back.
- What it hears is your guitar as it comes in, before the effects, so any sound you play through is fine. Tune up first.
- **Notes from a recording you already have:** right-click it in the twinlane > **Write its notes in the grid (guitar)**.
- To hear only the guitar or only the notes, use **Play: twinlane** and **Play: notes** on the Channel tab.

**Which notes are written.** Right-click a recording > **Guitar notes: rules**, or **Note rules...** on the guitar page:

- **Leave out what no hand can play** is on. It drops overtones and notes that cannot be fretted together in standard tuning. The low string may be tuned down.
- **Key** is off. If you set one, notes outside it are left out, or moved to the nearest one inside. It also goes for **Guitar plays notes**.

**No sound from the guitar?** Windows > **Guitar input** shows every input of your interface. Press **Find my guitar** and play: it takes the input that you are on. This is for the standalone; in a DAW the input comes from its track.

### Guitar as a keyboard

**Guitar plays notes** on the **Channel** tab turns each note that you pick into a note on an instrument, right away: a sampler, drum rack, piano, synth or VST. It plays the instrument that is selected, or one that you choose under **Plays**.

- With **Rec / edit** on it is recorded as from a keyboard: in the grid while the song plays, and a step at a time while it is stopped.
- One note at a time. It takes up to about 30 ms to be sure of a low note, less for high ones.
- **Sensitivity** sets how softly you can pick.
- Switch it off when you do not use it: then nothing listens, and it takes no CPU.

For chords, and for the notes of a finished take, use **in+notes** above.

### Guitar synth

Your guitar plays a synth, live. Select the track, open the **Channel** tab and press **Guitar synth**. It gets a patch of its own and your input is heard on the track. With a microphone, use headphones.

**Open guitar synth** (also under Windows) shows it step by step, from your guitar to the speakers: what comes in, the note it hears, its voices, the tone and the mix, each with a few settings in plain words. **Try it** at the bottom is a short lesson. **Set it for me** listens to your hum for two seconds and sets the sensitivity. Everything there is a setting of the patch itself; **Open the patch** shows all of it.

- **Bypass** leaves only your clean guitar, straight away. Every setting is kept.
- **Clean / synth** goes from the clean guitar to the synth, with both at full in the middle. Alt+click to automate it.
- **Patch** has new ones and the synths of your song:
  - *Guitar lead, sub, harmony*: one oscillator locks on to the string, and the other voices are exact multiples and divisions of it, so they stay in tune with each other: an octave below, one and two octaves below, or a fifth and an octave above.
  - *Guitar growl*: low and dirty, and it slides from note to note.
  - *Guitar machine*: a square fuzz with an octave above and one and two octaves below.
  - *Guitar siren*: your note and its octave with a vibrato, over a steady octave below.
  - *Guitar slide, pad*, and any other synth: take the note, its bends and how hard you pick.
- **Sensitivity**: how softly you can pick and still start a note.
- The button shows the note that it hears. It follows one note at a time. Damp the other strings; chords confuse it, except in patches made from **Audio in** alone, such as Guitar filter.

**To record it**, press **Rec: in+notes**, then Rec / edit and Play. The clean guitar goes into the twinlane, and Mercy Suite writes your notes in the grid for that patch. Then choose what plays it back:

- **Replay: guitar**: the recorded guitar plays the synth again, bends and all, so you can change the patch or bypass it afterwards. The notes in the grid are not heard a second time.
- **Replay: notes**: the notes in the grid play the patch. Move them, change them, or send them to another track. PLL patches still listen to the recording for their sound.

**The PLL module** (`pll` in Text) can be used in any patch:

| | |
|---|---|
| In | what it chases, usually `audio` |
| Pitch | where it starts looking. `keys` keeps it close to your note; empty lets it wander. With only this connected it just follows: wire another PLL's `.pitch` to it for a voice that is always in tune with that one |
| Ratio | its pitch against yours, from a quarter to eight times, with thirds, fourths and fifths |
| Speed, Damping | how fast it catches up, and how much it swings past. Slow and little damping: swoops and wobbles |
| Range | how far from its start it may go |
| Detector | Edge locks firmly. XOR is rougher and locks on to overtones too |
| Gives | `.out`, `.lock` (how well it holds), `.pitch`, `.error` (its struggle, good for a filter) |

## Keys

| Key | Does |
| --- | --- |
| Tab + 1 to 5 | Channel, Sound, Effects, Files, LFO |
| Tab + P | Patterns: code that plays the instruments |
| Tab + 6, 7, 8, 9, 0 | Clips, terminal, sample editor, sheet music, SuperCollider help |
| Tab + M | Mixer, and back to the grid |
| Tab + V | Video, and back to the grid |
| Alt + number | The same views, also while typing code |
| F1 | The list of keys |
| Space / Shift+Space | Play or stop / play from the cursor |
| Ctrl+Home, or **To start** beside Play | Go to the first step, of the song with Song on, otherwise of the pattern; if it is playing, it plays on from there |
| Esc or / | Rec on or off |
| Z row, Q row | Notes, two octaves |
| A | Note off (cursor in a note column, Rec on). Also the Note off button |
| Alt+Up / Alt+Down | Select the instrument above or below |
| Alt+Shift+Up / Alt+Shift+Down | Move the selected instrument up or down the list |
| [ and ] | Octave |
| , and . | Velocity down or up |
| ; and ' | Chance down or up |
| - and =, or **Advance** beside Rec / edit | How many steps the cursor moves on after each note you place, from 0 to 16 |
| Arrows, Tab, Page Up/Down | Move |
| Ctrl+left / right | Previous or next block of the song; add Shift to select |
| Ctrl+D | Duplicate the selected blocks |
| Ctrl+G / Ctrl+Shift+G | Group the picked tracks / take them out |
| Shift+arrows, Ctrl+C / X / V | Select, copy, cut, paste |
| Backspace or Delete | Clear and move on |
| Insert / Shift+Backspace | Push steps down / pull up |
| Ctrl+Z / Ctrl+Y | Undo / redo |

Each note has four fields: note, instrument, volume (00-7F), delay (00-FF of a line). The last field is an effect:

| Code | Effect |
| --- | --- |
| Rxx | xx hits in this line. On an empty line it repeats the last note |
| Yxx | Chance of playing (80 = half) |
| Sxx | Start partway into the sample |
| Cxx | Cut partway through the line |
| B00 | Play backwards |

Right-click a trigger lane for "Type pattern as text" (`x..xX.or`), bounce to audio, slices and note columns. For audio clips see Editing audio in the twinlane. Drop audio files on a twinlane or on the sampler.

## Pattern text

**Text**, under the grid (also under Windows), opens the pattern as text. What you type is on the grid a moment later, and what you change on the grid is in the text. It shows every channel, or with **Only this channel** the one you are on.

```
[1 Drums]
kick   x... x..x ..x. x...
snare  .... X... .... X..o
closedhat every 2 vel 60-100 fill last
[4 Bass]
notes  C2 - . C2 | Eb2 - - .
[5 Keys]
notes  Cm7 - - - - - - -  Fm9 - - - - - - -
```

- **[4 Bass]** begins a channel. The number counts.
- **Drums:** the name of a pad, or of a drum when a drum plug-in such as DrumGizmo plays the channel, then its steps. `x` is a hit, `X` loud, `o` soft, `1` to `9` set how loud, `.` is nothing. A pitch works the same way: `C3 x..x`.
- **Notes:** one word for each step. `C4`, `F#2`, `Eb3@80` with a velocity, `C4+E4+G4` together, or a chord by name: `Cm7`, `F4maj7`, `Gsus4`, `Adom7`. `-` holds the note, `.` is a rest.
- **Pitches counted from one:** `from C3  0 . +3 . +7 . -2 .` starts at C3 and says how many semitones above or below it each step is. `.` is a rest, and `-` alone holds the note. Name a scale and the numbers are steps of it: `from C3 minor  0 1 2 3` is C, D, Eb, F. `-2@80` and `0+3+7` work too.
- **Octave -**, **Down**, **Up** and **Octave +** move every note of the channel that the cursor is in. **Steps** beside them says how far one step is: a semitone, or the next note of a scale that you choose.
- Spaces and `|` are only there to read by. A line shorter than the pattern begins again until it is full.
- **Rules** work out the steps: `every 4`, `euclid 5 16`, `random` (with a key for notes: `random C minor every 2`). After them `vel 60-100`, `chance 70`, `shift 2`, `octave 2-4` and `fill last`. **Roll again** gives another. They write ordinary notes: once you change those on the grid, or go to another pattern and back, the text shows the notes.
- A mistake is underlined and explained at the bottom. That channel plays on as it was.
- Late notes, slides, pan and the other step settings stay with every step whose text you do not change. What you type in one go is one Undo.

## Generate notes

**Generate...** under the grid (also under Windows) writes notes for you: drums, and a bass, chords and a melody to go with them, each on a channel of its own.

1. Pick a way of drumming and a style. **Prog breakcore** runs a break and hats of different lengths against each other. **Learned grooves** knows rock, punk, funk, half time, metal, disco and breakbeats. **Chopped breakbeat**, **Nu metal**, **Euclid, changing** and **Broken machine** are the others.
2. Say where each part goes, and press **Generate**. Without a drum instrument in the song you get a drum rack. With DrumGizmo selected, the notes fit CrocellKit.
3. Turn the knobs, or press **Roll** for other notes of the same kind. What was written follows, until you change something in the grid. From then on it is yours, and **Generate** starts anew.

- The same dice and knobs give the same notes. **<** goes back to the roll before.
- **More like mine...** learns from drums that are already in the grid and writes more in that style. It reads kick, snare, hats and ride.
- **Whole song...** writes intro, verse, chorus and so on behind what you have. A part that comes back is the same pattern, and each part ends on a fill.
- **Hats** have a loop of their own in Prog breakcore, from 13 to 24 steps.
- DrumGizmo's snare, hats and toms only sound on the notes of its midimap. If a drum stays silent, look at the map of your kit.

**From your own SuperCollider code:** `~toGrid.("Drums", [[36, 110, 0], [38, 100, 1]])` writes notes on the channel of that name, as note, velocity, beat and, if you like, length. A pattern works too, with how many beats of it: `~toGrid.("Bass", Pbind(\degree, Pseq([0, 3, 5], inf), \dur, 0.5), 16)`. A generator that ends in a function `~writeMIDI.(name, events, channel)` with the same order of numbers can write here instead: run `~writeMIDI = { |name, events| ~toGrid.(name, events) }` after loading it.

**Chords, bars and themes** in the same window:

- **Where the chords go:** chords that lead on, four that go round, down in fifths, jazz (two, five, one), twelve-bar blues, borrowed from the other mode, thirds apart as in films, or over one bass note. Beside it: plain, sevenths, ninths, suspended, added ninths or mixed. Held chords move from one to the next with as little motion as a hand would.
- **Type chords:** `Em7 C G D/F#` is one to a bar, `Em7 A7 | Dmaj7 | %` has several in a bar. Bass, chords and melody follow them.
- **Bars of** 3/4, 5/4, 7/8, 13/16 and mixed ones such as 7/8 three times and then 4/4. **Whole song** then makes patterns of that length.
- **Bass:** also walking. **Chords:** also jazz guitar shells, stabs of five over sixteen, and a wide arpeggio.
- **Melody:** a theme that is repeated, moved, cut short, turned upside down and played backwards before it comes home; question and answer; a theme with a second voice; or more like a line of your own, with **More like mine**.

## MIDI files

Drop a `.mid` file on a channel, from the Files tab or from Windows, or use **File > Import MIDI onto this channel**.

- **Tempo:** the song takes the file's BPM. If the file changes tempo, it is the first one; the notes stay on their beats either way. Inside a DAW the tempo is the DAW's, and the line at the bottom says what to set.
- **Notes** start at the first step of the pattern you are on, in place of that channel's notes, with their exact timing, length and velocity. Chords and drums get columns side by side.
- **Long files** go on through the patterns that follow. Where there are none, or one repeats, new ones are made, and Song is switched on. Drop the bass on the next channel afterwards and it uses the same patterns.
- **Drums** go to the DrumGizmo plug-in or another drum plug-in in the song, with the numbers in the file, so DrumGizmo's own midimap decides which drum plays. A drum rack plays them on the pads with those names: kick on Kick, closed hat on Closed hat. With neither, you get the built-in drum rack.
- **Several parts:** choose a channel for each, all on one channel, or only one of them. Several files at once work the same way.

The channel goes onto the song's own clock, so that it stays with the rest. One Undo takes everything back, tempo included.

## Sheet music
**File > Sheet music** shows what your note lanes play as sheet music, and makes files of it for other musicians.

**Write on the page.** Press **Write** above the sheet music. What you write goes into the grid, and the grid stays the only place where the notes are kept.

- **Click an empty spot** on a staff for a new note. The blue head shows where it will go and what it is. The buttons **1/1** to **1/32** and **Dotted** set its length, or the keys 1 to 6 and the full stop.
- **Drag a note** up or down by lines and spaces, with the sharps and flats of the key, or sideways to another time. The up and down arrows move the chosen one by a semitone, with Ctrl by an octave. Left and right move it earlier or later.
- A length button changes the chosen note. **Delete** takes it out. Ctrl+Z undoes.
- A pattern that plays more than once changes everywhere. A new note uses the instrument of the note nearest to it.
- It works on every staff with five lines. In drums you can choose, move in time and delete, but not add. Tab only shows. A channel with a tempo of its own, and notes made by repeats or effects, can only be changed in the grid.

- **The pages** are on the right and change as you change the song. While it plays, a blue line goes along and **Follow** turns the pages. Click a note to go to its step in the grid.
- At the top left of the pages, choose the whole score or one part. **-**, **+** and **Fit** zoom, and so does Ctrl with the mouse wheel. **Size and paper** has the size of the notes, Letter or A4, and sideways. **Handwritten** looks like a jazz book.
- **Make a PDF** makes it as you see it. It needs no other program. With the whole score on view and **And separate parts** on, each part gets a PDF too. They go in Documents, under Twinlane, Sheet music. If you have LilyPond, it can engrave them instead.

- **MusicXML** opens in MuseScore, Guitar Pro, Sibelius, Finale and Dorico. **LilyPond** opens in Frescobaldi, which makes the PDF.
- Each track says how it is written: treble, bass, piano, viola, guitar with tab, bass guitar with tab, drums, or an instrument in Bb, Eb or F, which gets its part already transposed. Twinlane guesses; press the name to change it. All drum tracks share one staff.
- **Guitar** is written an octave up, as usual, with tab beneath it. Twinlane picks strings and frets that stay in one place on the neck. Choose a tuning or type your own.
- Notes are tidied into values people can read, including triplets and dotted notes. Lanes at 3:2 come out as triplets. **Swing eighths** writes swung notes as plain ones with Swing at the top.
- **Odd meters:** right-click a block at the top > **Bars in the sheet music** and choose 5/4, 7/8, 13/8 and so on for that pattern. It changes only the paper, not what plays.
- Each block of the song starts a new measure with its own letter, and the same block always has the same letter. A block that does not fill its last measure gets a shorter one.
- Up to two voices per staff. If more notes overlap, the oldest ends early on paper.
- Audio and live SuperCollider code are not written down.

**File > Export MIDI** makes one file for each track, one file with everything, or files for the selected tracks. The names match the WAV stems.

## Inside Reaper and other DAWs
- **Sound:** Twinlane follows the DAW's Play, Stop and tempo. Its first output pair is the mix. Each of the first 16 tracks also has a pair of its own, after its fader and effects: track 1 is on 3/4, track 2 on 5/6, and so on.
- **A Reaper track for every Twinlane track:** in the FX window, press the **+** menu (or right-click the plug-in) and choose **Build multichannel routing for output of selected FX**. Arm the new tracks to record them, or render them.
- A track with its own output is still in the mix. To take it out, use its **...** menu > **Only on ... output**.
- **MIDI:** arm the track, choose the controller as its MIDI input and turn monitoring on. Or use Sound > **Controllers** > **Open my controllers directly**: then each controller can play its own instrument, as in the program. The controller has to be switched off in the DAW's own MIDI settings, because Windows usually lends it to one program at a time.
- The line at the bottom right says what MIDI last arrived.

## Exporting files
**File > Export WAV mix and tracks** asks which tracks, the whole song or some patterns, and whether a track's grid and twinlane go in one file or two. It can leave out the effects and write MIDI files of the same parts. **Quality** sets the sample rate from 96000 down to 8000 Hz, or CD: 44100 Hz and 16 bit. Live code is not included: record it into a twinlane first.

## SuperCollider effects and instruments as code

- **Effects:** **Add effect**, then type a name, or `supercollider`; **New SuperCollider effect** starts your own. **Instruments:** Sound > New > SuperCollider instrument.
- There are 28 effects and 177 instruments to start from. All the synths of the library are among them, as code. A library synth you already use has a **Code** button: it opens its code with your settings, and what the lanes automate stays.
- An effect is a function that starts with `in`: `{ |in, cutoff = 800| LPF.ar(in, cutoff) }`. An instrument is one without: `{ |freq, gate, amp| ... }`. A SynthDef works too, for either. If a function has no envelope that ends the note, it gets a short one.
- **Every other argument is a slider.** A comment on a line of its own sets its range: `// cutoff 50 12000 exp Hz`. Or its choices: `// shape: sine, saw, square`. The first 15 can be automated in lanes, the window shows up to 32.
- `bpm`, `beat` and `playing` follow the song, if the function asks for them.
- **Run** (Ctrl+Enter) asks the SuperCollider inside Twinlane, because only it can read the language. What it makes is kept with the song, so patches play with SuperCollider off, or on a computer without it. After a mistake, what worked before plays on.
- Code that arrives in somebody else's song is not run by itself. Its compiled sound plays; the code runs when you press Run.
- The output is held to 12 dB over full scale, whatever the code does.

Seven of the Sonic Pi synths come from SuperCollider source. The others were written in another language; their code here was made from the compiled synth, so the names in it are plain.

## Pure Data, and Portal
Pure Data's engine is inside Twinlane, so patches play without installing anything. You can edit them here; Pd itself is only needed if you would rather work in it (https://puredata.info, free).

- **Instruments:** Sound > New > Pure Data instrument. **Effects:** **Add effect**, then type its name. It is a **Portal** there, next to the built-in effects, ready-made stacks and VST3 plug-ins, in any chain.
- The window lists 51 examples and **My patches**. Pick one and it loads. **Back** returns to the one before. **Save as new** keeps yours; folders you make there become groups in the list.
- **Change it right there.** Double-click an empty spot for a new box and type its name; suggestions say what each object does. Double-click a box to change it. Drag from the bottom edge of one box to the top of another to join them, and do it again to take the cord away. **Delete** removes what is selected, **Ctrl+Z** undoes, Ctrl+C, V and D copy, paste and duplicate, Ctrl+wheel zooms. With a box selected, **+ Object** joins the new one to it. A box in red has a name Pd does not know. You hear every change at once.
- Ctrl+click a message to send it, Ctrl+drag a number to change it. Double-click a `pd` box to go inside it, Esc to come back.
- **Open in Pd** makes a copy of your own if it is an example. Each time you save in Pd, the patch changes in Twinlane.
- **Knobs:** put `tl-knob cutoff 50 8000 800 log Hz` in a patch: name, lowest, highest, start. Add `log` for frequencies and times, `int` for whole numbers. `tl-knob~` gives a smooth signal. Sliders, number boxes, toggles and radios with a receive name become knobs too. The first 15 can be automated and moved by an LFO.
- **Notes** arrive at `notein`, sound leaves at `dac~`, and an effect gets its sound from `adc~`. The song's clock is at `r tl-bpm`, `r tl-beat` and `r tl-playing`; `tl-clock 4` counts sixteenths.
- The song holds the whole patch, and any abstractions beside it. Objects from Pd's add-on libraries (externals) do not work; the window names the first one that is missing.

## LFOs that switch, and move each other
**+ Control to move** lists everything an LFO can turn: this track's faders and each of its effects, then other tracks, instruments, drum pads, send tracks and the master. Every LFO also has three controls of its own: **On**, **Rate** (from an eighth to eight times as fast) and **Amount** (how far it goes). They can be the target of another LFO, and they can be automated: press **A** beside On for a lane on this track where up is on and down is off. Unless it restarts with each pattern, an LFO that is switched on starts from its beginning.

## Note columns
A chord needs a column for each note. Press **+** on a track for another; chords you play add them by themselves. A column closes when its last note is gone and the cursor has left it. The line above a column is green when it has notes in this pattern, dotted when only other patterns use it, and dark when it is empty.

### Columns that loop by themselves

Right-click a grid > **Loop this column by itself** and pick a number of steps. The column goes round after that many, while the others carry on, so a kick of 7 drifts against hats of 16. The repeats are shown faintly below the line where it turns. Notes written down there are kept but not played. It starts over with the pattern.

### Drums by name

A drum rack or a drum plug-in such as DrumGizmo shows its drums in the grid by name: Kck, Snr, HHc, CrL. The names for plug-ins follow CrocellKit's map. Right-click a grid > **Drums by name** to see notes instead.

## Csound
Csound 7 is inside Twinlane too. Nothing to install, and its code is written and run in Twinlane itself.

- **Instruments:** Sound > New > Csound instrument; **Blank** starts your own. **Effects:** **Add effect**, then type a name or `csound`; **New Csound effect** starts your own. There are 40 to start from, and **My patches** beside them.
- **Run** or Ctrl+Enter plays what is written now. If there is a mistake, the line above the code says what and where (click it to go there), and the last version that worked plays on.
- **Suggestions** as you type, a hint of what goes inside the brackets, and **Ctrl+D** for the page of the word at the cursor. Sound is red, controls are green, and what is set once per note is blue.
- **Knobs:** `chn_k "cutoff", 1, 3, 800, 50, 8000 ; Hz` at the top, then `chnget:k("cutoff")`. The numbers are 1, the kind (1 whole numbers, 2 even, 3 by octaves), start, lowest, highest. Sliders of Cabbage instruments become knobs as well.
- **Notes** reach `instr 1` by MIDI: `cpsmidi()` and `veloc:i(0, 1)`. An effect gets its sound with `ainL, ainR ins` and is started with `schedule(1, 0, -1)`. The song is in the channels `bpm`, `beat` and `playing`.
- `.csd` and `.orc` files open with Open a file. Stereo, `0dbfs = 1`, and `ksmps` up to 64. Csound plugins that come as separate files do not load.
- **Drum pads:** Synth > New Csound instrument, or An instrument of this song. Any Csound, Pd or VST3 instrument can be on any number of pads; **Pitch** sets which note a pad plays, from middle C.

## VST plug-ins
The Twinlane program can use VST3 plug-ins from other makers, and the older VST2 kind (64-bit .dll files). (Twinlane as a plug-in cannot; there the host does that.)

- **Instruments:** Sound > New > VST instrument. **Effects:** Add effect > VST plug-ins, in any chain: tracks, paths, returns, groups and the master.
- The first start looks for them in the usual folders: `C:\Program Files\Common Files\VST3`, and for VST2 `C:\VSTs`, `C:\Program Files\VSTPlugins` and `C:\Program Files\Steinberg\VstPlugins`. **Look for new plug-ins** in the same menu looks again. Each is opened in a separate helper first, so a broken one cannot stop Twinlane.
- A plug-in's first 8 parameters get knobs in Twinlane, which you can automate like any other. For others: move the control in its window, then **Knobs** > **Put what I just moved on a knob**. Up to 15 each.
- A plug-in follows the song's tempo and position, and its settings are saved with the song. Tracks are kept in time when a plug-in on one of them adds delay. Send tracks are not.
- One plug-in instrument plays into one track at a time: the one that last sent it a note. Use a second copy for a second track.
- Twinlane keeps a copy of your song every minute while it changes. If it ever closes by itself, File > Open recovered song brings that back. A plug-in that closed it is not opened again until you ask.

## Writing code
- **Suggestions** appear as you type: classes, methods, your samples and Twinlane's own names. Tab takes one. After a bracket you see what goes inside, with the current one in green.
- **Ctrl+D** on a word opens its help page, with examples you can run and change. Also under Windows > **Code help**, which has SuperCollider, Csound (1405 pages, nearly all with an example that plays there), Pure Data (232 objects) and ChucK (172 pages, ten of them about the language, 100 with examples that play there). Everything works without the internet.

## Known limits

- 32 tracks, 8 groups, 64 instruments.
- The engine has SuperCollider's own UGens and those of sc3-plugins, except HOAUGens, LadspaUGen, NovaDiskIO, PitchDetection, NCAnalysisUGens, AYUGens, BetablockerUGens and StkInst. Other extensions made of UGens do not load. Quarks and classes do. Buffer.read opens WAV and AIFF.
- In a host, the first beat of a clip can be a few hundredths of a second late when playback starts. The standalone waits 0.2 seconds instead, so it is on time.
- The standalone plays in stereo. Live 5.1 needs a host that offers six channels.
- As a VST3 it follows the host's tempo and position. Some hosts, Ableton Live included, do not send audio input to instruments; record the track itself or the standalone there.
- Track knobs are not yet exposed as host parameters.

## Roadmap

1. The guitar synth: several strings at once, and rough notes in the grid while you still play.

## Code

`Model.h` song data, `Guitar` the notes of a recorded guitar, `Engine` audio thread, `Effects` lane effects, `Synth` the modular synth, `SynthText` its text form, `Kits` the piano and starter drums, `Font` SoundFonts and SFZ files, `Stream` samples from disk, `AddOns` the downloads, `SongClock` the time of the song, `ProjectIO` files and export, `Processor` plugin and recording, `Code` the link to SuperCollider and `SuperCollider/` its built-in engine and start-up script, `Editor`, `SynthView`, `Rack`, `Pads`, `Browser`, `CodeView` and `Scopes` interface, `Tests` timing tests (`-DTWINLANE_TESTS=ON`; `--code` plays real SuperCollider code).

JUCE is AGPLv3 or commercial, and SuperCollider's engine is GPLv3 or later. If you give the built program to anyone else, it has to come with its source under those terms. libsndfile, also built in, is LGPL.

## License

Twinlane is free and open source under the GNU Affero General Public License, version 3 or later (see `LICENSE`). Use it, change it and share it; if you share a version of it, share its source code under the same license. Parts by others keep their own licenses, listed in `LICENSES.txt`. Music you make with Twinlane is yours.
