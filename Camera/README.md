# Twinlane Camera

An Android app that sends the phone's camera over Wi-Fi to [Twinlane Video](../Video/README.md), or to OBS. Android 8 or newer.

## Install

Open `Twinlane-Camera.apk` on the phone. It does not come from the Play Store, so Android asks whether to allow apps from there: allow it for the app you opened the file with. If a newer version does not install over an older one, remove the old one first.

## Use

- **Twinlane Video:** press **+ Camera**, choose the phone, type the 6 numbers on its screen. On the same Wi-Fi it is found by itself; if not, type the address on the phone.
- **OBS:** add a **Browser** source with the address on the phone's screen (tap it to send it to your computer). Width 1280, height 720. Its microphone comes with it: tick **Control audio via OBS** in the source. Without the editor.
- **Camera** (front, back), **Light**, **Mic** and **720p / 1080p** are on the phone and, with zoom, in the editor. **Dim** darkens the screen while it goes on sending.
- The camera runs only while the app is on the screen. Keep the phone on its charger for long takes.
- Up to six places can watch at once.

## Private

Nothing leaves your network. Nobody gets a picture without the code, and five wrong codes make the phone wait. **New code** throws everyone out. The pictures are not encrypted on their way, so use it on a network you trust.

The microphone is open only while **Mic on** shows and something is connected. The green bar is its level.

## Build

GitHub builds it (`.github/workflows/camera.yml`) and tries it in an emulator. By hand: `gradle assembleRelease` in this folder, with Gradle 8.11 and the Android SDK.

License: GNU AGPL version 3 or later, as Twinlane.
