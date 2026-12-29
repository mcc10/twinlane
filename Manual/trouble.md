# When something is wrong

| What happens | What to try |
| --- | --- |
| No sound at all | Look for a red **No audio device** at the top right and click it. Check that the Master is not muted (**M**). |
| One instrument is silent | Press a key and read the line at the bottom. It says why: an empty slot, a muted track, a pad without a sound. |
| The sound crackles | Look at **CPU** at the bottom right. Choose a larger buffer in Options > Audio/MIDI Settings, or render a heavy part to audio. |
| Notes come late | Choose Windows Audio (Exclusive Mode) and a smaller buffer. |
| The guitar is not heard | Windows > **Guitar input** > **Find my guitar**, and play. Then switch on **hear in**. |
| A MIDI controller does nothing | Close other programs that use it, then switch it on in Options > Audio/MIDI Settings. |
| Pads play the wrong sounds | **Match pads** on the drum rack. |
| Code does not play | Read the line under the code. Code in a song from somebody else waits until you allow it. |
| The song stays on one pattern | Switch from **Pattern** to **Song**, and switch off any loop arrow over the blocks. |
| The screen is black | The closed eye is on. Press Esc twice, quickly. |
| The colours are the wrong way round | The negative is on. Press Esc twice, quickly. |
| Twinlane closed by itself | Open it again and choose File > **Open recovered song**. A file called `crash.txt` in `%AppData%\Twinlane` says where it happened. |
