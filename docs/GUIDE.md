# Menekşe user guide

This guide is for people who open Menekşe for the first time. Read it from start to finish, or jump to the part you need.

- [Install](#install)
- [The first five minutes](#the-first-five-minutes)
- [Finding your way around the panel](#finding-your-way-around-the-panel)
- [PLAY MODE: where do the notes come from?](#play-mode-where-do-the-notes-come-from)
- [Presets: SCENE or SYNTHESIS?](#presets-scene-or-synthesis)
- [Shaping the sound](#shaping-the-sound)
- [Sequencer](#sequencer)
- [Arpeggiator](#arpeggiator)
- [Distortion and effects](#distortion-and-effects)
- [MIDI, quality and other settings](#midi-quality-and-other-settings)
- [Your own files](#your-own-files)
- [Troubleshooting](#troubleshooting)
- [What has been tested and what has not](#what-has-been-tested-and-what-has-not)

---

## Install

[Download the latest version](https://github.com/vahaponur/Menekse/releases/latest) and follow the steps for your system.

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
2. The `Menekse` file is the standalone app and runs from any folder. If it does not open, a system library may be missing. The command that installs them on Ubuntu and Debian is in the `INSTALL.txt` of the download.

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

### What is it called in the list?

It is an instrument (synth) named **Menekse**, without the ş, by **Asynced Labs**.

### Removing it

On Windows, open **Settings > Apps** and uninstall Menekşe. On macOS, delete `Menekse.vst3` and `Menekse.component` from the two folders named under "Install by hand", and the app from the Applications folder in your home folder. If you installed by hand, delete the files you copied. To delete your own presets too, remove the folder listed under [Your own files](#your-own-files).

---

## The first five minutes

**If you want to hear something right away**

1. Load Menekşe on a MIDI track.
2. Click the **SCENE** display at the top left and pick a name from the list. It loads as soon as you click it.
3. Press play in your DAW, or the red **START/STOP** button at the bottom right. The scene plays its own line.
4. Turn **CUT OFF**, **RESONANCE** and **ENVMOD**. The acid sound lives between these three.

**If you want to play your own MIDI line**

1. Turn the large **PLAY MODE** knob on the left to **EXT**. The sequencer folds away and the window gets shorter.
2. Write your line in the DAW and play it.
3. Change sounds with the **SYNTHESIS** list, not with SCENE. SYNTHESIS changes only the sound. You stay in EXT and your line keeps playing.

Every new Menekşe opens in SEQ. If you want it to open in EXT, switch to EXT and choose **Default state → Save current** in the gear menu.

---

## Finding your way around the panel

![Menekşe with the sequencer](ui_sequencer.jpg)

| Action | Result |
|---|---|
| Drag a knob up or down | Changes the value |
| Drag with Cmd, Ctrl or Shift | Fine adjustment |
| Mouse wheel | Changes the knob or display under the pointer |
| Double-click | Back to the value in the loaded preset |
| Right-click | Type a value, or assign a MIDI controller |
| Click a display (LCD) | Opens the preset list of that section |
| Right-click a display | Init, Reload, Save |
| Bottom right corner of the window | Size |

The sections of the panel, from top to bottom:

- **Top strip:** gear menu, SCENE and SYNTHESIS displays, and the calibration cover that opens with **OPEN**.
- **Sound row:** waveform and 13 sound knobs.
- **Middle row:** PLAY MODE, distortion, the tabs of the five effects, main volume and output meter.
- **Lower part (in SEQ and ARP):** pattern display and pattern buttons.
- **KEYS:** opens a keyboard strip below the panel that you can play.

---

## PLAY MODE: where do the notes come from?

| Mode | Who plays the notes | When to use it |
|---|---|---|
| **EXT** | The MIDI line in your DAW, or your keyboard | You write your own line |
| **SEQ** | The sequencer inside Menekşe | You build patterns step by step, as on a 303 |
| **ARP** | The notes of the chord you hold, following an arpeggio pattern | You want a line from a chord |

**How do I write 303 phrasing in EXT?**

- **Slide:** overlap two notes. The second note is not struck, it slides up or down from the first.
- **Accent:** play the note hard. A velocity of 100 or more counts as an accent. Change the limit in the gear menu under **MIDI → Accent velocity threshold**.
- **Vibrato:** use the mod wheel.
- **Pitch bend:** 2 semitones to begin with, adjustable from 0 to 12.

![EXT mode](ui_external.jpg)

---

## Presets: SCENE or SYNTHESIS?

There are two main lists, and the difference matters:

| | Sound | PLAY MODE | Patterns | Randomizer settings | VOLUME |
|---|---|---|---|---|---|
| **SCENE** | changes | comes with the scene | 48 + 48 patterns are loaded | change | stays |
| **SYNTHESIS** | changes | stays | stay | stay | stays |
| Effect and calibration lists | only that section | stays | stay | stay | stays |

"Sound" means the knobs, the calibration, the distortion and all effects.

The sound of every scene is in the SYNTHESIS list under the same name. If you like how a scene sounds but play your own line, pick the same name under SYNTHESIS.

![Preset list](ui_browser.jpg)

**Using the list**

- A preset loads as soon as you click it. The **up and down arrow** keys work too.
- **OK** (or Enter, or a double-click) keeps your choice. **CANCEL** (or Esc) goes back to how things were before you opened the list.
- The tags on the left narrow the list: **Style** (Acid Techno, Hypnotic Techno, Psytrance, Dub Techno and more), **For** (Line, Bass, Lead, Pad, Stab, FX, Arp), Wave, Tone, Mode and Tempo. The **Any / All** button in the corner of a group decides whether a preset needs one of the chosen tags or all of them.
- The box at the bottom searches names, tags and authors.
- The **heart** marks a favorite that you see in every project. The **pin** marks a preset in this project only.
- Right-click to rename or delete a preset, or to show the preset folder. Deleted files go to the trash. Factory presets cannot be deleted.
- To share presets, drag them out of the list into a folder. To add a `.menekse` or `.mnk` file you received, drop it on the list.

**Saving:** **SAVE** under SCENE stores everything. **SAVE** under SYNTHESIS stores only the sound. Patterns and each effect have their own SAVE button.

---

## Shaping the sound

| Knob | What it does |
|---|---|
| **WAVE** | Saw or square wave |
| **TUNING** | Tuning, ±12 semitones. When the **EXT. MODE** light is on, **TRANS.** (semitones) and **FINE TUNE** (cents) take its place |
| **CUT OFF** | How far the filter is open |
| **RESONANCE** | How much the filter whistles |
| **ENVMOD** | How far the filter opens on each note |
| **DECAY** | How long the filter takes to close |
| **ACCENT** | How much accented notes stand out |
| **SLIDE TIME** | How long a slide takes |
| **SWEEP AMT.** | How much the filter builds up when accents follow each other |
| **ENV. ATTACK** | How fast the filter envelope opens |
| **ACC. DECAY** | The decay time of accented notes |
| **ACC. VOL.** | How much louder an accent is |
| **VIB. SPEED / DEPTH** | Speed and amount of the vibrato |

The colored lights above the knobs link two knobs: the red light links **RESONANCE** and **SWEEP AMT.**, the blue light links **ACCENT** and **ACC. VOL.** While they are linked, the knob that looks faded follows the other one, as in the original circuit. Click the light to unlink them and set each one yourself.

**The calibration cover.** Click **OPEN** at the top right. Below it are trimmers like the service settings of a real machine: CUTOFF, VCO HP, ACCENV, ACCAMP, SWEEP, V/OCT, SQR PW, VCA NOISE, DRIFT and VCA CLICKS. They change the character of the machine: cleaner, older or less stable. There are 15 calibration presets to start from.

---

## Sequencer

**The grid**

- Click a cell to place a note. Click the same note again, or right-click it, to remove it. Drag to paint several steps.
- The **OCT** rows at the top move a note by octaves (−1, +1, +2, +3).
- The rows at the bottom belong to the step: **SLIDE**, **ACCENT**, **VIBRATO** and **TIE** (holds the previous note). An empty step is a rest.
- Mouse wheel over a note: a semitone up or down.
- Patterns longer than 16 steps scroll with the bar at the bottom. Double-click it to see all steps at once.
- The arrows undo and redo.

**The EDIT page**

| Setting | What it does |
|---|---|
| **LENGTH** | 1 to 64 steps. Click the number for common lengths |
| **SHUFFLE** | Swing |
| **STEP LEN.** | Length of the notes |
| **SCALE** | Note value of a step: Full, Dot or Triplet |
| **KEY** | Moves everything that plays by semitones, without changing the pattern |
| **SHIFT** | Rotates the pattern to the right or left |
| **TRANSPOSE** | Moves the notes in the pattern |
| **LIVE OVERRIDE** | Hold it while playing: SET adds that property to every step, CLR removes it. When you let go, the pattern is as it was |

**Pattern buttons**

- There are 48 patterns: four banks (A to D) with 12 buttons each.
- **LIVE:** if you press another button while playing, the change happens when the current pattern ends.
- **HOST NOTE:** starts patterns with MIDI notes. The first key is MIDI note 12 to begin with (C‑1 in Live, C0 in Logic), and you can change it in the gear menu. With **FOLLOW** on, the display shows the pattern that is playing.
- **COPY / PASTE / CLEAR** work on the selected pattern.
- While the DAW plays, the sequencer plays too and takes its tempo from the DAW. While the DAW is stopped, set the tempo in the BPM display and play with START/STOP.

**The RANDOM page.** In the left column, choose which notes, octaves and properties may be used. Set the density with the knobs. **DRAW** makes a new pattern with every click. If you do not like it, undo it. There are 26 templates.

![Randomizer](ui_random.jpg)

**MIDI out and in.** Press **EXPORT** and drag the **Drag MIDI file** box onto a track in your DAW. The other way round, drop a `.mid` file on the grid or on a pattern button to import it.

---

## Arpeggiator

- Hold a chord. The numbers 1 to 10 in the pattern play the notes of the chord from low to high.
- If a number has no note, note 1 plays instead. If you choose **Continues an octave higher** in the gear menu of the pattern section, the chord goes on an octave higher.
- **LATCH:** the chord keeps playing after you let go. **CLR CHORD:** clears the chord.
- The slide, accent and vibrato rows work as in the sequencer.

![Arpeggiator](ui_arp.jpg)

---

## Distortion and effects

**DISTORTION.** Click the model display. There are 38 models in two families. *Acid Drive* has 19 differently filtered versions of the diode, overdrive and rodent pedals that people put behind a 303. *Pedals* covers a wider range: tube, tape, fuzz, wavefolder, bit crush and more.

- **DYNAMICS:** a compressor before or after the distortion. **ORDER** (PRE / POST) decides which.
- **DRIVE** is the amount, **COLOR** the tone, **MIX** the blend with the clean sound.

**Effects.** The light on a tab switches the effect on and off. Drag a tab sideways to change the order. **MORE** shows all settings.

| Effect | In short |
|---|---|
| **Reverb** | Separate size, brightness and diffusion for the early reflections and the tail |
| **EQ** | 4 bands, a width for each band, optional shelves |
| **Delay** | Separate note values for left and right, LP / BP / HP filter |
| **Chorus** | With a high-pass and adjustable stereo width |
| **Limiter** | Knee, ratio, soft clip and a gain reduction meter |

**BYPASS FX** skips all five effects at once, which is handy for comparing with the dry sound.

![All settings of the reverb](ui_fx_reverb.jpg)

---

## MIDI, quality and other settings

Everything is in the gear menu at the top left:

- **MIDI Learn:** right-click a control → **Learn** → move your controller → **OK**. Store your assignments in a file with **MIDI → Save CC map**.
- **MIDI → Enable MIDI out:** sends the notes of the sequencer out, so that it can play another instrument. Your DAW has to accept MIDI from a plugin for this.
- **GUI:** theme (Violet, Lilac, Night), size (60% to 175%, or fitted to the screen), and the look of the sequencer (Piano roll or Keyboard).
- **Quality:** Draft, Normal, High or Ultra, chosen separately for live playing and for bouncing. It starts with Normal live and High for a bounce. If your CPU struggles, lower only Real-time.
- **Default state:** how a new Menekşe opens.

| Lilac | Night |
|---|---|
| ![Lilac theme](ui_theme_lilac.jpg) | ![Night theme](ui_theme_night.jpg) |

---

## Your own files

Your presets, favorites and settings are here:

| System | Folder |
|---|---|
| macOS | `~/Library/Application Support/Asynced Labs/Menekse/` |
| Windows | `%APPDATA%\Asynced Labs\Menekse\` |
| Linux | `~/.config/Asynced Labs/Menekse/` |

Scenes end in `.menekse`, other presets and patterns in `.mnk`, and controller assignments in `.mnkcc`. To back them up, copy the folder. Menekşe does not connect to the internet and sends no data.

---

## Troubleshooting

| Problem | What to check |
|---|---|
| The DAW does not show it | Rescan plugins, and restart the DAW if needed. If you installed by hand: is the file in the right folder, and on macOS, did you run the `xattr` line? Search for **Menekse**. |
| macOS says it is "damaged" or "cannot be verified" | This is because the file is not signed. [Install](#install) shows how to open it anyway. |
| It is missing in Logic or GarageBand | Make sure that you copied `Menekse.component`. These programs do not open VST3. |
| Another line plays along with mine | PLAY MODE is still on SEQ. Turn it to EXT. |
| My line changed when I changed the sound | You used the SCENE list. Use SYNTHESIS to change only the sound. |
| No sound in EXT | Does the track receive MIDI? Is VOLUME up? |
| No sound in ARP | Hold a chord, or switch LATCH on. |
| High CPU load | Gear menu → **Quality → Real-time → Draft** (Normal is the default). |
| New scenes are missing from the DAW's own program list | In the VST3 that list is fixed at the first 173 scenes. The newer ones are in Menekşe's own SCENE list. |

Still stuck? Write to us under [Issues](https://github.com/vahaponur/Menekse/issues) with your operating system, your DAW and its version, the Menekşe version (at the bottom of the gear menu) and what you did when it happened.

---

## What has been tested and what has not

**Checked by automatic tests**

- On macOS, the VST3 and the Audio Unit are opened in a test program, and the lists are clicked while a MIDI line plays. SYNTHESIS keeps EXT and the line, SCENE brings its mode and patterns, CANCEL goes back, and a saved project comes back unchanged.
- All 208 scenes make sound, without overloads or invalid values. Projects saved with version 2 open with the same sound.
- No package is released before it has passed pluginval at its strictest level, and on macOS also Apple's `auval`.

**Not checked**

- **Real DAWs:** this version has not been tried one by one in Live, Logic, Cubase, FL Studio and others.
- **Windows and Linux:** built and tested only on GitHub's build machines, not tried by hand on a real computer. The fonts come from the system, so the panel can look slightly different from macOS.
- **The character of the sound:** the levels of the scenes and the timing of the engine were set by measurement. The sound has not been compared with a real TB-303 by listening side by side.
- **CPU load** has not been measured on different computers.
