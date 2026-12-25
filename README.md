# D110 Editor

**An editor for the Roland D-110, by Transistor Labs.** Every tone, part and drum setting of the D-110 in one window, changed live over MIDI.

AU, VST3 and standalone app for Mac.

**[Download the latest version](https://github.com/Spunkmeyer77/D110-Editor/releases/latest)**

![TONE page: partials, structures and envelopes](docs/images/tone.png)

## What it does

- **All the synth parameters:** the 58 settings of each of the four partials, the 13 structures, and pitch, filter and volume envelopes you draw with the mouse.
- **RANDOM:** makes a new sound with one click. It can also change only the waves, only the envelopes, or a single partial. UNDO brings the old sound back.
- **Lists instead of menus:** choose any of the 258 waves, 256 tones or 64 patches from a drop-down list.
- **Your D-110 on your computer:** read its memory, save it to a file, and send it back.
- **.syx files:** opens and saves tones, patches and whole banks.
- **Saved with your project:** when you reopen it, the editor asks before it sends anything to the D-110.

## The pages

### TONE
Edit the tone in any of the 8 parts. Click a partial's name to see all the waves.

![Wave list](docs/images/wave-list.png)

### PARTS
The whole patch on one screen: tone, level, pan, tuning, outputs, key ranges, MIDI channels and reserved voices, plus reverb and master tune.

![PARTS page](docs/images/parts.png)

### RHYTHM
A sound, level, pan and output for each of the 85 drum keys.

![RHYTHM page](docs/images/rhythm.png)

### MEMORY
The 64 patches, 128 timbres and 64 tones inside your D-110.

![MEMORY page](docs/images/memory.png)

## What you need

- A Roland D-110
- A Mac with macOS 11 or later (Apple Silicon), or macOS 10.13 or later (Intel)
- A MIDI interface and two MIDI cables: one to the D-110's MIDI IN, and one back from its MIDI OUT

With only the first cable you can send sounds, but not read the D-110.

## Install

1. Download the `.pkg` from the [latest release](https://github.com/Spunkmeyer77/D110-Editor/releases/latest).
2. Right-click it, choose **Open**, then **Open** again. macOS shows a warning because the installer isn't notarised by Apple.

It installs the AU, the VST3 and the standalone app. The `plugins-only` zip has just the AU and VST3.

## First steps

1. On the D-110, press **SYSTEM** and find **Exclu Unit#**. Note the number.
2. In the editor, open **MEMORY**, choose both MIDI ports and set the same unit number. The status at the top right should change to **Online**.
3. Press **GET ALL**, then **SAVE FILE**. Keep that file as your backup.
4. Go to **TONE** and start editing.

Editing never changes the D-110's memory. Only **WRITE** and **SEND ALL** do, and both ask first. To store sounds, turn **Mem Protect** off in the D-110's SYSTEM menu. It turns itself on again at every power-up.

In a DAW, load the plugin on a MIDI track. The notes you send it play the selected part. The sound comes from the D-110's own outputs.

## Early version

This is a young project. It was written from the D-110 owner's manual and tested with a simulated D-110, so please **make a backup with GET ALL and SAVE FILE before you use WRITE or SEND ALL**. If something doesn't work with your unit, open an [issue](https://github.com/Spunkmeyer77/D110-Editor/issues).

What changed in each version: [update history (PDF)](docs/D110-Editor-Update-History.pdf)

## Build it yourself

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

You need CMake 3.22 or later and Xcode's command line tools. JUCE 8.0.6 is downloaded automatically.

## Links

- Store: [ticcoross.gumroad.com](https://ticcoross.gumroad.com/)
- Contact: ticcoross@gmail.com

---

Roland and D-110 are trademarks of Roland Corporation. This editor is not made or approved by Roland. It contains no Roland ROM data. The pictures show example sounds.
