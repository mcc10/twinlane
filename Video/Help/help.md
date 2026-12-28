# Start here

Twinlane Video puts layers of video, pictures, text, colour and moving shapes on a timeline that counts in beats, so everything lines up with your song.

## Your first video
1. Drop a video or a picture on the window, or press **+ Video**.
2. Press **+ Text** or **+ Synth** to put something over it.
3. Click a clip. Its settings appear on the right. Drag a setting's bar to change it.
4. Press **Space** to play.
5. Press **Export** for an MP4 file.

**File > Load the demo** shows most of it at work.

## Inside Twinlane
Press **Video** in Twinlane, or Tab + V. **Esc** goes back to the grid.

- The song and the video play together. Click in the timeline to play from there.
- Any channel can move anything in the picture. Nothing has to be added to it first.
- The video is saved in the song. **Ctrl+S** saves both.
- The sound of your videos is added to the song. It goes on when you leave the Video view.

## As a plug-in in another program
- Put **Twinlane Video** on the **master**, as an effect. Your sound goes through it unchanged.
- The video is saved in the song.
- The first eight knobs for it are fade to black, layers 1 to 4, hue, synth warp and synth colour. Automate them as you would any effect.

Hold the mouse over any setting for a moment to see what it does.

# Clips and layers

## Clips
- Drag a clip to move it, also to another layer. **Ctrl+drag** makes a copy.
- Drag its left or right end to trim it.
- Drag the small squares at its top corners to **fade** it in or out. For a crossfade, overlap two clips and fade both.
- **S** splits the chosen clip at the playhead. **Del** deletes it. **Ctrl+D** copies it right after itself.
- Right-click a clip for more, an empty place to add something there.
- Clips land on beats while **Snap** is on. Hold **Alt** to place one freely.

## Layers
- The top layer is in front.
- **M** hides a layer and **S** shows it alone.
- Drag **Opacity** to see through it. Double-click it for 100%.
- The next button is the **blend**. Screen and Add keep the light parts and suit bright shapes on black. Multiply keeps the dark parts. Difference turns colours over.
- Click the layer's name for all its settings, with LFOs. The round dot gives the whole layer a colour. Right-click the layer for how much, and to move or delete it. Double-click its name to change it.

## In the picture
Every video, picture, camera or text is a window that you can move and size:

- **Click** it to choose it, and **drag** it to move it. It catches at the middle and at the edges. Hold **Alt** to place it freely.
- **Drag a corner** to size it. With **Shift** it grows from its middle. The mouse wheel sizes it too.
- **Right-click** it for a small, medium or large window in a corner, the left or right half, the whole picture, and to bring it to the front.
- A double-click fills the screen.

**Full screen** also has **In a window you can move and size**: the finished picture in a window of its own, for a second monitor. Double-click that window for its whole screen.

## Video clips
- **Speed**, **Starts at** and **Playing** (once, again and again, backwards) are in the clip's settings.
- **Speed goes with the song's tempo** keeps a clip locked to the beat when the tempo changes.
- A video's own sound is at 0 inside Twinlane, because the song is the sound there. Turn up **Volume** to hear it.

# Automation

Automation moves a setting by itself over time, along a line that you draw.

1. Press **A** beside a setting. The clip grows, with a line in it.
2. Click in the clip to add a point. Drag points to move them.
3. Right-click a point to make its line **straight**, **smooth**, or **stay and jump**, or to delete it.

- Moving a setting that is automated puts a point at the playhead.
- A setting with a blue bar is automated. Press its **A** to see its line again.
- Right-click the setting, **Stop automating it**, to take the line away.

For something that goes round and round, an LFO is quicker.

# LFOs and tracks that move things

An LFO moves a setting up and down by itself, in time with the beat. A track in Twinlane can do the same with its loudness or its pitch.

## In a clip
1. Choose the clip. Under **LFOs**, press **+ LFO**. Or right-click a setting and choose **Move it with an LFO**.
2. **Moves** is the setting it moves.
3. **With** is what moves it.
4. **Every** is how long one turn takes, from a quarter of a beat to 16 bars.
5. **Amount** is how far it goes. Below 0% it goes the other way.
6. **Starts at** shifts it, so that two LFOs do not move together.

The green line in a setting's bar shows where it is at this moment. A clip can have six LFOs. They work on every kind of picture, not only on the synth, and they add to automation.

## On a whole layer
Click a layer's **name**. Its settings appear on the right, with LFOs of their own for its **Opacity** and **Tint**. They move everything on the layer together.

- A layer that flashes with the kick: put Twinlane Video Follow on the kick's track, set the layer's Opacity to 0%, and add an LFO with **Track A loudness** and Amount 100%.
- Two layers that take turns: the same LFO on both, one with Amount 100% and one with -100%, and both at Opacity 50%.
- An LFO moves both ways from where the setting is. At Opacity 100% you only see it go down.

## LFOs that move each other
**Moves** can also be another LFO's **amount** or **speed**.

- Set LFO 1's Amount to 0%, and let a slow LFO 2 move **LFO 1 amount**: the movement swells and dies away.
- Let LFO 2 move **LFO 1 speed**: it races and slows down, up to eight times as fast or as slow.
- A chain can go on, LFO 3 on 2 on 1, and two may move each other.
- In a clip, a track can move an LFO's amount, not its speed. In the Video Synth it can move both.

## The waves
- **Sine** and **Triangle** go smoothly up and down.
- **Rise** and **Fall** go one way and jump back.
- **Square** jumps between two places.
- **Steps** jumps to a new random place each turn. **Drift** glides between random places. Both are the same each time you play.

## A channel, in Twinlane's Video view
In an LFO of a clip or a layer, set **With** to one of your channels, and choose its **Loudness** or its **Pitch**. All channels are in the list, by name.

- It hears a channel after its effects and its fader, so a muted channel moves nothing.
- Pitch goes from the lowest E of a bass, 0%, to a high E on a guitar, 100%.
- An export has these movements by itself.

## A track, with the plug-in
1. Put **Twinlane Video Follow** on the track: **Add effect > VST plug-ins**. The track sounds the same.
2. Give it a letter with **Send as**. Each track needs its own letter, up to eight.
3. Turn up **Sensitivity** until loud parts reach the top of its meter.
4. In the clip's LFO, or in the Video Synth, set **With** to **Track A loudness** or **Track A pitch**.

- **Loudness** suits drums: a kick can push **Warp** or **Size**.
- **Pitch** suits bass, lead and single-note guitar: a melody can choose the **Colour**. It hears one note at a time, so chords confuse it. Between notes it stays where it was.
- **Lowest note** and **Highest note** set which notes are 0% and 100%. Set them close to what you play to get the most movement.
- **Release** and **Glide** smooth it.
- In a clip, a track cannot move **Rate** or **Volume**. In the Video Synth it can move Rate.
- With the plug-ins, for an exported video to have these movements, press **Capture song** first.

# The video synth

A **Synth** clip draws moving shapes, without any video file.

- **Shape** is the kind of picture: Bars, Rings, Plasma, Tunnel, Weave, Moire, Scope and Clouds. **Scope** draws the sound itself.
- **Shapes across** and **Shapes down** are how many there are.
- **Warp** bends them, **Fold** makes finer lines, **Mirrors** makes a kaleidoscope and **Pixels** makes blocks.
- **Rate** is how fast it moves, in turns a beat.
- **Colour**, **Colour spread** and **Colour depth** are its colours.
- **Pulse warp**, **Pulse size** and **Pulse light** follow the sound. **Listens to** chooses the bass, the middle, the treble or everything.

## Good starts
- Rings with Mirrors at 6, on a layer that blends with **Screen**.
- Weave with a Sine LFO on Warp, every 4 bars.
- Tunnel with Pulse light listening to the bass.
- Scope on black, over a video, with **Add**.

# The Video Synth plug-in

**Twinlane Video Synth** is an instrument: notes from a track in Twinlane play the picture.

1. In Twinlane: **Sound > New > VST instrument > Twinlane Video Synth**, and write or play notes. It makes no sound.
2. In Twinlane Video, add a **Synth** clip.
3. Set the clip's **Played by** to **Video Synth plug-in, channel 1**.

- Higher notes have more and smaller shapes, and other colours. An octave goes once around the colours. Up to four notes show at once.
- How hard a note is played is how bright it is. **Attack** and **Release** are how it comes and goes.
- With **Notes play it** off, the picture is always there.
- For a second one, set its **Channel** to 2, and the clip to channel 2.
- It has four **LFOs**. **With** can also be a track that has Twinlane Video Follow.
- All its settings can be automated in Twinlane.

The program of the same name works alone, with a MIDI keyboard or the keys on the screen.

# Hydra

**Hydra** (hydra.ojack.xyz) is a language for live visuals, by Olivia Jack and others. A line of code makes a picture, and you change it while it plays.

## The first picture
1. Press **+ Hydra**. A clip appears, and a window with its code.
2. Change a number, and press **Ctrl+Enter**. Shift+Enter works too.
3. **Examples** has more to start from.

A picture is a chain. It starts with a source, goes through changes, and ends with **.out()**:

osc(12, 0.1, 1).kaleid(5).rotate(0.3).out()

- **Sources:** osc, noise, voronoi, shape, gradient, solid, src.
- **Turn and bend:** rotate, scale, repeat, kaleid, pixelate, scrollX, scrollY.
- **Colour:** color, hue, saturate, contrast, brightness, invert, posterize, luma, thresh, colorama.
- **Mix two:** add, blend, mult, diff, layer, mask.
- **Bend one with another:** modulate, modulateRotate, modulateScale, modulateKaleid and more.

As you type, a list offers the names: **Tab** takes one. Inside the brackets, the line under the code says what goes there.

**With a mistake in it**, the line under the code says where and what. What played before goes on, so nothing goes black on stage.

## With your song
- **Four knobs:** the clip has **Knob 1** to **Knob 4**. In the code they are k1 to k4, from 0 to 1. Write them as a function: osc(() => k1 * 60).out()
- Automate a knob, or give it an LFO. The LFO can be a channel's loudness or pitch, so any channel can play your code.
- **The sound:** a.fft[0] is the bass and a.fft[3] the treble: shape(4, () => a.fft[0]).out()
- **The beat:** a list goes one step on with every beat: color([1, 0, 0.5]). With .fast(2) it goes twice as fast, and .smooth() makes it glide. There is also **beat**, the song's own count.
- **time** is in seconds from the start of the clip.

## With your videos and cameras
**s0** is everything on the layers below the clip. src(s0).kaleid(4).out() mirrors your video, text and phone cameras. The clip's **Opacity** mixes the plain picture back in.

s0.initCam() and the like are for web pages. Put a **Camera** or **Video** clip on a layer below instead.

## Feedback
**src(o0)** is the picture before this one. Mix a little of something new into it, and it leaves trails: src(o0).scale(1.02).blend(osc(9), 0.1).out()

There are four pictures, **o0** to **o3**: .out(o1) draws into the second. **render(o1)** shows it, and **render()** shows all four.

## Good to know
- With **Moves while the song is stopped** on, you see what you write without playing the song. When the song plays, the picture always follows it, and an export is the same every time.
- Dark parts are see-through, so the layers behind show there. Put a black **Colour** clip below to stop that.
- It needs a graphics card with OpenGL 3, which nearly every computer since 2010 has.
- Code from the Hydra web page works here, except for what needs a web page: other scripts, web cameras and the mouse.
- Every function, with examples: hydra.ojack.xyz/api

# Bounce

On a tape deck you mix some tracks down to one, to have the others free again. **Bounce** does that with layers.

1. Press **Bounce**, at the bottom right, or right-click a layer.
2. Tick the layers.
3. Press **Bounce**. The result is one clip on the topmost of them. The others are empty and keep their places.

- What was see-through stays see-through, so other layers can go on behind it.
- The clips' own sound is in it. The song is not, so it is never doubled.
- Everything that moved is in it: automation, LFOs, the Video Synth, and tracks with **Twinlane Video Follow**. Those letters are then free for other tracks.
- With the plug-in, press **Capture song** first if something moves with the song.
- It plays more easily than many layers do.
- **To go back:** right-click the clip and choose **Unbounce**. The layers come back as they were. **Ctrl+Z** works too.
- You can bounce a bounce.
- Live cameras stay where they are. Record a take first.
- A layer that lay between the ones you chose ends up behind the result.
- Difference and Lighten can look a little different over what is behind them.

The files are in your Videos folder, under **Twinlane Video > Bounces**. Each bounce has two, and needs both.

# Sound and the mixer

The **mixer** under the picture shows every sound that can be recorded or sent to OBS. **Mixer**, at the bottom right, hides and shows it.

- **Twinlane** (or **This program**) is the internal sound: what this window plays or passes on.
- Each **phone** that is connected has its own strip for its microphone.
- **Microphone** is the one your computer uses.
- **Computer** is everything the computer plays, other programs too. While it is on, the internal sound is not added a second time.
- **Mix** is all of it together.

## Using it
- Drag in a meter to set how loud that sound is. The white line is where it stands. Double-click it for 0 dB.
- **M** mutes a sound. **Microphone** and **Computer** start muted, and are closed while they are muted.
- Green is good. Aim for the top of the green on the loudest parts. A red light at the end means it was too loud: turn it down, then click the light.

The mixer changes what is **recorded** and what **OBS** gets. It does not change what you hear from your speakers, and it does not change the exported song.

A phone's microphone is not played through your speakers, so it cannot whistle.

# Webcams

1. Press **+ Camera** and choose the webcam. It is a live layer.
2. If something is in the picture already, it starts as a small window in the bottom right corner. Drag it where you like.
3. Press **Record this webcam** in the clip's settings, and press it again to stop. The take lands in front, in the same place and size.

- For your voice, turn on **Microphone** in the mixer first.
- **Mirror** shows you as in a mirror. **Webcam sends** sets the size it sends.
- Live webcams are not exported. Their takes are.
- Capture cards that Windows shows as a camera are in the list too.

# Other programs

**+ Program** puts the live picture of another program in yours, as a layer. You can move and size it, put text over it, blend it, and record it with **Record this program** or with the ring of its layer.

## Any program with a window

Choose it under **A window that is open**. This works with ossia score, a game, a browser. The window may be behind others, but not minimised. If the program is started again later, the layer finds its window by its title.

## Processing

Straight from the sketch, without its window. Twinlane has a ready sketch: Windows > Godot, Processing and OSC > **Save the sketch for Processing**. The part that sends is at its end: call **sendPicture()** as the last line of **draw()** in any sketch of yours. Run it, and it is in the list under **Sending now**. With the notes and beats that come over OSC, the sketch plays to your song and its picture lands in your video.

## Godot

The script from the same menu does it: **Twinlane.send_picture = true**.

## Good to know

A live program is not in an export: record it first, and the recording is. Pictures up to 8192 x 8192 can come in. Only programs on this computer can send.

# Phone cameras

An Android phone with **Twinlane Camera** is a live layer, with its microphone.

1. Open Twinlane Camera on the phone. The phone and the computer have to be on the same Wi-Fi.
2. Press **+ Camera** and choose the phone. If it is not in the list, type the address on its screen.
3. Type the six numbers on the phone. After this it connects by itself.

- The clip's settings have the phone's camera, zoom, light, picture size and microphone.
- It is **live**: nothing is kept until you press **Record this camera**. The take lands on a layer of its own, with the mixer's sound.
- Live cameras are not exported. Their takes are.
- When a take has the song in it, its Volume starts at 0, so that you do not hear the song twice. Mute the song in the mixer before you record to keep the microphone alone.
- Several phones can be connected. Each is a clip.
- The phone sends only while its app is on the screen.

# Recording the screen

1. Set the sound in the **mixer** first. To record other programs, unmute **Computer**.
2. Press **Record screen** and choose the screen.
3. Press **Stop**. The recording lands on a layer named Screen.

The files are in your Videos folder, under **Twinlane Video > Recordings**.

It records whole screens. Screens larger than 2600 x 1700 are recorded at half size.

# OBS and streaming

1. Press **OBS > Send the picture to OBS**. The address is copied.
2. In OBS, under **Sources**, press **+**, then **Browser**.
3. Paste the address as the **URL**. Set the width and height that the OBS menu here shows.

OBS shows the finished picture, also while this window is closed. The address stays the same, and works on this computer only.

## Sound in OBS
The mixer's sound goes to OBS with the picture.

- In the Browser source, tick **Control audio via OBS**, so that it has its own level there.
- In OBS's Audio Mixer, **mute Desktop Audio**. Otherwise the song is in the stream twice.
- To send the picture only, switch off **Send the mixer's sound too** in the OBS menu here.

## A phone in OBS without this editor
The phone's app shows an address for OBS. Use it as the URL of a Browser source. Its microphone comes with it.

# Exporting

**Export** makes an MP4 file, from the start to the end of the last clip. Size and pictures a second are under **The video**: click an empty place in the timeline to see them.

## From Twinlane's Video view
**The whole song** makes a video with your mix as its sound. Twinlane plays the song through by itself first, faster than you would hear it.

Live code is the exception, because it only exists while it plays. For a song with code clips, choose **Capture the song as it plays**, press Play, and let it stop. Exports then use that, until you choose **Forget what was captured**.

## From the plug-in
The other program plays the song, so the video does not have it yet.

1. Press **Capture song**.
2. Play the song from its start, and let it stop.
3. Press **Export**.

The capture keeps the sound, the tempo, the knobs you automated in Twinlane, what the Video Synth played and what Twinlane Video Follow heard. Capture again when you change the song.

**This picture (PNG)** in the same menu saves one picture.

# Keys and mouse

- **Space**: play or stop (in the program)
- **Home**: to the start
- **S**: split the clip at the playhead
- **Del**: delete the clip
- **Ctrl+D**: copy the clip after itself
- **Ctrl+Z**, **Ctrl+Y**: undo, redo
- **Ctrl+S**, **Ctrl+Shift+S**: save, save as
- **Ctrl+O**: open
- **F1**: this help
- **Ctrl+wheel**: zoom the timeline
- **Shift+wheel**: move along it
- **Alt while dragging**: do not snap to beats
- **Ctrl while dragging a clip**: copy it
- **Shift while dragging a setting**: fine moves
- **Double-click a setting**: reset it
- **Right-click a setting**: type a value, automate it, give it an LFO

# When something is wrong

## A video does not open
Windows reads the videos. MP4 and MOV files with H.264 always work. Many phones record HEVC, which needs Microsoft's **HEVC Video Extensions** from the Microsoft Store. On Windows N, install the free **Media Feature Pack**.

## The preview is slower than the music
An export still has every picture. For a faster preview, make the window smaller, or have fewer synth layers at once.

## A webcam does not start
- Close other programs that use it, such as a video call.
- In Windows' Settings, open **Privacy > Camera** and allow desktop apps to use the camera.

## A phone is not found
- Is the app open on the phone, and is the phone on the same Wi-Fi? Guest networks often keep devices apart.
- Type the phone's address by hand.
- **The code has changed** means somebody pressed New code: press **Connect it again**.

## No sound from the phone
- Is **Mic** on in the app, and did you allow the microphone?
- Is its strip in the mixer muted, or its fader down?

## OBS shows nothing, or no sound
- Is **OBS** green here?
- Paste the address again, and press **Refresh** on the Browser source.
- For sound, look at the mixer's **Mix** meter first. If it moves here and not in OBS, tick **Control audio via OBS** and look in OBS's Audio Mixer.

## The computer's sound is silent
A program has the sound card to itself. In Twinlane choose **Windows Audio**, not Exclusive Mode, in Options.

## A track does not move the synth
- Does the meter in Twinlane Video Follow move? Turn up **Sensitivity**.
- Is the letter the same in both?
- Do two tracks have the same letter? Give each its own.
