# Menekşe

**An acid bassline synthesizer in the style of the TB-303.**

[![Build](https://github.com/vahaponur/Menekse/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/vahaponur/Menekse/actions/workflows/build.yml)

Menekşe plays one note at a time through a filter that can be pushed until it whistles, with accents, sliding notes and bass lines written step by step. It also has distortion, five effects and hundreds of ready-made sounds. It comes as a **VST3**, an **Audio Unit** (macOS) and a **standalone app**, for macOS, Windows and Linux. Free for everyone and open source.

![Menekşe with its sequencer playing a pattern](docs/ui_sequencer.jpg)

## Highlights

- **Three ways to play.** EXT plays the MIDI line from your DAW, SEQ is a built-in sequencer with 48 patterns of up to 64 steps, and ARP turns the chord you hold into a line.
- **Change the sound, keep your line.** The SYNTHESIS list changes only the sound. Your play mode and your own MIDI line stay as they are.
- **208 scenes and 208 sounds.** Filter them by style (Acid Techno, Hypnotic Techno, Psytrance, Goa, Dub Techno, Electro and more) and by purpose (Line, Bass, Lead, Pad, Stab, FX, Arp), search them, and mark your favorites.
- **Deep sound controls.** Saw and square wave, diode ladder filter, accents that build up, slide, vibrato, and service trimmers under the cover.
- **Distortion and effects.** 38 distortion models, plus reverb, EQ, delay, chorus and limiter. Drag the effects to change their order.
- **Tools for new ideas.** A randomizer that follows your rules, and Live Override buttons that change the pattern while you hold them.
- **Works with your DAW.** Drag a pattern out as MIDI, drop a `.mid` file in, use MIDI Learn and automation, and follow the DAW's tempo and position.

## Screenshots

| Preset list | Synthesizer only (EXT) |
| --- | --- |
| ![Preset list with tags on the left](docs/ui_browser.jpg) | ![The shorter panel in EXT mode](docs/ui_external.jpg) |
| Tags on the left narrow the list. A click loads the preset. | The sequencer folds away when you play your own MIDI line. |

| Arpeggiator | Night theme |
| --- | --- |
| ![Arpeggiator with the calibration cover open](docs/ui_arp.jpg) | ![The panel in the Night theme](docs/ui_theme_night.jpg) |
| The cover at the top right is open and shows the service trimmers. | One of three themes: Violet, Lilac and Night. |

## Download

**[Download the latest version](https://github.com/vahaponur/Menekse/releases/latest)** and pick the file for your system.

| System | File | Status |
| --- | --- | --- |
| macOS 11 or newer, Apple Silicon and Intel | `Menekse-<version>-macOS-installer.pkg` | Passes the automatic tests on both kinds of Mac. Not tried by hand in a DAW |
| Windows 10 or newer, 64-bit | `Menekse-<version>-Windows-installer.exe` | Passes the automatic tests. Not tried on a real computer or in a DAW |
| Linux x86-64, glibc 2.35 or newer | `Menekse-<version>-Linux-x64.tar.gz` | Passes the automatic tests. Not tried on a real computer or in a DAW |

The installers put the plugin and the standalone app in the right place. The `.zip` files on the same page are for installing by hand.

There are no AAX (Pro Tools), VST2, CLAP or LV2 versions. Windows and Linux on ARM are not supported.

## Install

**macOS**

1. Download `Menekse-<version>-macOS-installer.pkg` and double-click it. macOS says that it was not opened. Click **Done** (not **Move to Trash**).
2. Open **System Settings > Privacy & Security**, scroll down and click **Open Anyway** next to the name of the file. Enter your Mac password.
3. In the installer, click **Continue** and **Install**.

**Windows**

1. Download `Menekse-<version>-Windows-installer.exe` and double-click it.
2. If you see "Windows protected your PC", click **More info** and **Run anyway**. Then allow the installer to make changes.
3. Click **Install**, then **Finish**.

**Linux**

1. Unpack `Menekse-<version>-Linux-x64.tar.gz` and copy the whole `Menekse.vst3` folder to `~/.vst3/`.
2. The `Menekse` file is the standalone app and runs from any folder.

Then open your music program and look for **Menekse** by **Asynced Labs**. If it is not in the list yet, rescan plugins in the settings of your music program.

> **Why does my system warn me?** The files are not signed with a paid Apple or Microsoft certificate. The warning appears once, when you open the installer. Nothing has to be typed into Terminal.

<details>
<summary><b>Install by hand, without the installer</b></summary>

**macOS:** unpack `Menekse-<version>-macOS-universal.zip`. In Finder, **Go > Go to Folder** opens a folder by its path.

1. Copy `Menekse.vst3` to `~/Library/Audio/Plug-Ins/VST3/`. For Logic Pro and GarageBand, copy `Menekse.component` to `~/Library/Audio/Plug-Ins/Components/`. `Menekse.app` is the standalone app and goes into Applications.
2. macOS blocks files that were downloaded and copied by hand. Run the line for each file you copied in Terminal:

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Menekse.vst3
   ```

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Menekse.component
   ```

   ```bash
   xattr -dr com.apple.quarantine /Applications/Menekse.app
   ```

**Windows:** unpack `Menekse-<version>-Windows-x64.zip` and copy the whole `Menekse.vst3` folder to `C:\Program Files\Common Files\VST3\`. `Menekse.exe` is the standalone app and runs from any folder.

</details>

## Where the downloads come from

Every download is compiled, tested and packed from the code in this repository by [GitHub Actions](https://github.com/vahaponur/Menekse/actions/workflows/build.yml), where anyone can read the steps and the logs.

- `BUILD-INFO.txt` in each download names the exact source code and the run that built it.
- `SHA256SUMS.txt` on the release page lists the checksums of the files.

To confirm that a file was built here and has not been changed since, use the [GitHub CLI](https://cli.github.com):

```bash
gh attestation verify <downloaded-file> --repo vahaponur/Menekse
```

## Quick start

1. Load Menekşe on a MIDI track.
2. Click the **SCENE** display at the top left and pick a name. It loads at once.
3. Press play in your DAW, or the red **START/STOP** button on the panel.
4. Turn **CUT OFF**, **RESONANCE** and **ENVMOD**. The acid sound lives between these three.
5. To play your own line, turn **PLAY MODE** to **EXT** and try sounds from the **SYNTHESIS** list.

## Using it

The **[user guide](docs/GUIDE.md)** explains the whole panel: sequencer, arpeggiator, randomizer, effects, settings and troubleshooting. These are the basics.

### SCENE or SYNTHESIS?

| List | Sound | Play mode | Patterns |
| --- | --- | --- | --- |
| **SCENE** | changes | comes with the scene | come with the scene |
| **SYNTHESIS** | changes | **stays** | **stay** |

### Playing your own line in EXT

- Overlap two notes to **slide** from one to the next.
- Notes with a velocity of 100 or more are **accented**.
- The mod wheel adds **vibrato**.

### Knobs

| Action | Result |
| --- | --- |
| Drag up or down | Change the value |
| Shift + drag | Fine adjustment |
| Double-click | Back to the value in the preset |
| Right-click | Type a value, or assign a MIDI controller |

## Good to know

| What | How far it has been tested |
| --- | --- |
| Sound engine, sequencer, presets and panel | Tested automatically on all three systems with every change |
| VST3 and Audio Unit formats | No release is prepared before pluginval (strictest level) and Apple's `auval` have passed |
| Projects made with version 2 | 173 recordings compared, they sound the same |
| Real DAWs such as Live, Logic, Cubase and FL Studio | **Not tried one by one with this version** |
| Windows and Linux | **Only run on GitHub's build machines, never on a real computer** |
| Likeness to a real TB-303 | **Not compared by listening side by side.** The timing follows published measurements |

If you try Menekşe in a DAW, please tell us how it went under [Issues](https://github.com/vahaponur/Menekse/issues), so that this table can be filled in.

## Build from source

You need CMake 3.22 or newer and a C++20 compiler, and on macOS the Xcode Command Line Tools. JUCE 8.0.15 is not part of this repository. If it is not in `libs/JUCE`, CMake downloads it from GitHub.

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

On macOS the finished plugins are also copied to your plugin folders. Add `-DMENEKSE_INSTALL=OFF` to the first command if you do not want that, and `-DMENEKSE_TESTS=OFF` to build only the plugin. Windows uses `-A x64 -T ClangCL` and Linux uses clang. The Linux packages you need are listed in [build.yml](.github/workflows/build.yml).

## Development

```
Source/
  PluginProcessor.*            MIDI, play modes, pattern bank, saving, projects from version 2
  PluginEditor.*               main window
  Presets.* PresetData.h       scenes (plain text)
  UnitPresets.h PresetStore.*  presets for single sections, user files, tags
  DSP/                         Params, AcidVoice, Pattern, Sequencer, Distortion, Effects
  UI/                          Theme, KnobRenderer, Widgets, PatternView, SeqPanel, FxPanel, Browser, Hood, ParamMenu, KeyStrip
Test/                          tests; Test/v2 is the sound engine of version 2, kept for comparison
tools/                         scripts for tests, packages and releases
```

**Run the tests.** The first run writes recordings of version 2 (128 MB) into the second folder:

```bash
tools/run-tests.sh /tmp/menekse-test /tmp/menekse-v2
```

| Test | What it checks |
| --- | --- |
| `MenekseFeatureTest` | Timing of the sound engine, sequencer, arpeggiator, randomizer, effects, distortion, MIDI Learn, preset files, what SCENE and SYNTHESIS change |
| `MenekseCompatTest` | Projects and presets from version 2 sound the same, parameter IDs |
| `MenekseUiTest` | Clicks, drags and drops on the panel |
| `MenekseAudioTest`, `MenekseTest` | The sound of every scene, sync with the host, saving, pictures of the panel |
| `MenekseHostTest` (macOS) | The VST3 and the Audio Unit inside a host, with clicks on the lists while a MIDI line plays |

**Add a scene.** Put it at the **end** of the list in `PresetData.h`, because DAWs remember scenes by their number. For the same reason the program list that the VST3 reports to the DAW stays at the first 173 scenes. Newer ones are in Menekşe's own list.

**Make a release.**

1. Raise the version number in `CMakeLists.txt` and add a section with the same number to `CHANGELOG.md`.
2. Push a tag with that number, such as `v3.0.1`.
3. GitHub Actions builds and tests on every system and prepares a **draft** release. A person has to publish it.

## Contributing

Bug reports, presets and patterns are welcome under [Issues](https://github.com/vahaponur/Menekse/issues). For a bug, please include your operating system, your DAW, the Menekşe version (at the bottom of the gear menu) and the steps that trigger it. Please run the tests before you send a code change.

## More free plugins

- [Cyberpsychosis](https://github.com/vahaponur/Cyberpsychosis): a loud synthesizer for industrial, cyberpunk and horror sounds
- [Terazi](https://github.com/vahaponur/Terazi): a 24-band equalizer
- [Ejder](https://github.com/vahaponur/Ejder): multiband saturation and distortion

## License

Copyright (C) 2026-2027 Asynced Labs

Menekşe is free software under the [GNU Affero General Public License, version 3](LICENSE) only. You may use, study, share and change it. It comes with no warranty. Music you make with Menekşe is yours. The license does not touch it.

Menekşe is built with [JUCE](https://juce.com), used here under the AGPLv3. The licenses of the other bundled components are in the `licenses` folder of each download.

## Disclaimer

Menekşe is an independent project. The manual of D16 Phoscyon 2 served as a reference for the panel layout and the functions. The code, the drawings and the presets belong to this project. Roland, TB-303, D16 and Phoscyon are trademarks of their owners, who have no connection with Menekşe and have not endorsed it. VST is a trademark of Steinberg Media Technologies GmbH.
