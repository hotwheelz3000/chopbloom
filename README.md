# ChopBloom

A sample slicer instrument for macOS (AU, VST3 and a desktop app) by Hotwheelz Audio. Load your own loops, chop them, build a new beat from the chops, play the chops from your keys and pads and drag the result into your DAW. Universal (Apple Silicon and Intel), macOS 10.13 or later.

**Download:** the latest `.pkg` is on the [Releases](https://github.com/hotwheelz3000/chopbloom/releases/latest) page. It's unsigned: right-click the .pkg > Open (or System Settings > Privacy & Security > Open Anyway). ChopBloom is an instrument, so look for it under instruments (Hotwheelz Audio) in your DAW. If you update while your DAW is open, quit and reopen the DAW so it loads the new version.

![ChopBloom](docs/ChopBloom_UI.png)

## Quick start (FL Studio)

1. Add ChopBloom as an instrument and click an empty orb (or drop audio files on the window) to load up to 4 loops.
2. Pick how to chop the selected loop from **Chop ▾** above the waveform: every 1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars or 4 bars, at the hits (Auto), or an even number of chops.
3. Play the chops from FL's typing keyboard: **Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0** are chops 1 to 16 (C5 to D#6).
4. Press **PLAY** to hear the beat. Press **RANDOMIZE** until you like it, then fine-tune steps in the **Sequence** tab.
5. Drag **Drag Audio to DAW** onto a Playlist track. The beat goes in as a normal audio clip.

## The screen

Everything is on one screen.

- **Top bar:** Drag Audio to DAW (the round ▾ sets the length and has Preview and Save WAV), the tempo box with **SYNC**, **PLAY**, **RANDOMIZE** (its ▾ has Randomize everything, Only which loop each step uses, Only which chop each step uses, and the Guide rhythm), **Key** with **MATCH**, and the **Pitch** and **Out** knobs.
- **Loops (left):** up to 4 loops as orbs, their chops as dots joined in the order the beat plays them. Click an orb to show it in the waveform, click an empty orb to load a sample, right-click for its menu (Replace, Volume, Solo, Mute, tempo, key, Clear).
- **Waveform (right):** the selected loop, chopped into coloured blocks. The first 16 chops have a tab with their key and match their pads. Click a chop to hear it, drag a cut to move it, double-click to add a cut, right-click a cut to remove it. The white box marked **STEP** is the chop the selected step plays. **Chop ▾** shows how the loop is chopped now. **More** has Quantize (cuts snap to 1/8 beat), Freeze, Grid edit (line up the beat grid and set the BPM, with a click) and the auto-chopping settings (mode, Tuned for drums, Sensitivity). Zoom with - / + / Fit, a pinch or Cmd + scroll. **Loop options** is the loop's menu.
- **Bottom tabs:** **Sequence**, **Pads** and **Effects**.
- **Bottom bar:** presets, Save, Share, Undo, Redo, **Theme** and Clear All.

## Chops, keys and pads

ChopBloom has one set of chops per loop. The sequence, your keys and the pads all use the same chops, so chop 3 is chop 3 everywhere.

- **Keys:** chops 1 to 16 are on **Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0** (C5 to D#6, FL Studio naming). If a loop has more than 16 chops, the keys play the first 16. By default the keys play the loop shown in the waveform; **Keys play ▾** in the Pads tab can fix them to loop 1, 2, 3 or 4 instead.
- **Pads tab:** 16 pads, in the same order as the keys (pad 1 = Q, top left). Click a pad to hear and select it. The panel next to them sets the selected chop's **Volume, Pitch, Attack, Release, Filter, Reverse** and **Length** (to the next chop, 1/16 to 2 bars, or to the end of the loop); **Reset** puts it back. Pads with their own settings show a *.
- **Pad tools:** **Hold / Trigger** (Hold stops when you let go, Trigger plays the chop through), **Mono** (a new chop cuts off the last one), **Velocity** (play harder for louder) and **Keyboard** (the selected chop on every key at a different pitch, like an instrument).
- Chop settings stay with their chop when you move a cut a little. Every chop edit can be undone.

![Pads tab](docs/ChopBloom_Pads.png)

## Mixing loops

Up to 4 loops play in one beat, stretched to the song tempo and (with **MATCH**) shifted to one key. **RANDOMIZE** picks which loop and chop each step uses. Each loop's menu has **Volume**, **Solo**, **Mute** and **Replace audio** (which keeps the steps).

## Features

- **Up to 4 of your own loops.** WAV, AIFF, FLAC or MP3, up to 60 seconds each. No loops come with ChopBloom.
- **Auto chopping** (**More** above the waveform): Transient (cuts at hits), Loudness (cuts where the sound swells back up), Grid (1/4 to 1/32 of the loop's tempo), Equal (2 to 64 slices) or One Shot (the whole file is one slice, for single hits). **Tuned for drums** sets Transient and Loudness for drum hits, so quiet hats and ghost snares get their own cut. A loop whose cuts you moved is tagged **Edited**, and slicing changes leave it alone; **Re-slice this loop** in its menu goes back to automatic markers.
- **Loop tempo.** Each loop's tempo comes from a number followed by "bpm" in the file name, otherwise from its length. Fix it with **Set loop tempo**, **Double** or **Half** in the loop's menu. The menu also has **Solo** and **Mute** for the beat (keys still play; the orb shows S or M) and **Replace audio**, which swaps the file but keeps the steps, mute and solo. Loops are time-stretched to the song tempo with their pitch kept, using [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (MIT, vendored in `source/third_party/signalsmith`). Stretching is limited to 2x faster or slower, and the tempo shows `!` when that limit is hit. Turn off **Stretch to song tempo** per loop to keep it as recorded.
- **Key and Pitch.** **Key Match** shifts loops to the key picked in **Key** (or, on Auto, the first loop that has one) without changing their speed; drum loops are left alone. Picking a key turns Key Match on. **Pitch** moves everything up to 12 semitones up or down, also without a speed change. Each loop's menu can set its key by hand and add its own shift.
- **Randomize** makes a new rhythm and new chop choices; its ▾ can instead change only which loop each step uses, or only which chop. The **Guide rhythm** (Kick, Boom Bap, Half-time, Trap, Breakbeat) steers it: its main hits always play and get your punchiest slices. Locked steps are never changed.
- **Sequence tab:** **Feel** (Gate, Nudge, Chance, Tight, Random Pitch and Scale) and **More** (the pattern list filter, slide the beat left or right, lock or unlock all steps, remove empty steps, put steps in chop order). 8, 12 (3/4), 14 (7/8), 16, 24 (6/8) or 32 steps shown as coloured waveform blocks. The **Pattern** library has 24 rhythms, listed from fewest hits to most, with a filter for **Straight**, **Dotted** and **Triplet** in **More > Pattern list** (‹ › steps through the ones shown) that set on/off, ratchets, reverses and fades while keeping your slices. **✦** randomizes just the rhythm, and **Rnd / Clear** randomizes or clears one part (rhythm, slices, samples, pitch, ratchets, fades, sends, reverses). Per step: slice, on/off, lock, reverse, ratchet (1 to 4 hits), repitch (±12 semitones), fade in, fade out, **gate** (how long the step rings), **volume** (−24 to +12 dB, for ghost notes and accents), send (Dry, Crush, Space) and **Split**. **More > Slide the beat** moves the whole beat one step, wrapping round. **Drag a step** left or right to move it (the steps between shift over), or hold **Option** while dragging to copy it onto another step. Right-click a step for Copy, Paste, Duplicate to next step, Move left/right, On/Off, Lock and Reset. **Delete** (or Backspace, or the step menu) removes the selected step: the rest slide left and the beat gets one step shorter. **Remove empty steps** (step menu or Rnd / Clear) takes out every off step at once, so only your chops are left to drag into your DAW; picking a length from the list goes back to a normal length. All of it can be undone.
- **Effects tab:** Swing, Crush (bits, sample rate, tone, level) and Space (tempo-synced ping-pong delay into a reverb). Crush and Space each have an **extra effect** slot, and **Master** has one on everything: pick Filter, Distortion, Shaper, Dynamics, Glitch, Grains, Delay or Reverb and set its Amount.
- **Feel** (Sequence tab): Gate (how long each chop rings), Nudge, Chance, Tight (skips the quiet bit before each hit) and Random Pitch. **Scale** keeps random pitch on notes of the song key; with no key it jumps in octaves, fourths and fifths as usual. Random choices are seeded, so a pattern plays the same way every time.
- **Undo / Redo** for sequence changes (Cmd+Z, Cmd+Shift+Z). **Clear All** removes every loop and resets the sequence after asking.
- **Drag Audio to DAW:** drop 1, 2, 4, 8 (the default) or 16 bars as a 24-bit WAV. The file is exactly that many bars, so it snaps to the grid and loops cleanly: effect tails and slices still ringing at the end wrap round to the start, the way a looping beat sounds. Turn on **Add tail at the end** in the ▾ menu for a one-off ending instead. The length is saved with your project and shown under the button. **Preview** in the ▾ menu plays the exact file once before you drag it. A copy is kept in `~/Music/ChopBloom Renders`; **Save WAV** in the ▾ menu shows it in Finder.
- **Presets:** 100 factory presets in 10 groups, plus your own (`.cbpreset`). Presets hold slicing, feel, effects and step settings only, and apply them to whatever loops are loaded; they never load audio.
- **Share:** saves the whole kit, loops included, as one `.cbshare` file in `~/Music/ChopBloom Shared`. Open one from the preset menu (**Shared kits**) or drop it on the window.
- **Projects:** your DAW project keeps your loops inside it (lossless FLAC), so moving or deleting the original files doesn't break it.

## Tempo, SYNC and PLAY

- **SYNC on** (in a DAW, the default): ChopBloom uses the DAW's tempo, shown as for example `136 BPM · Host`. Loops and the beat are stretched to it.
- **SYNC off:** ChopBloom uses the tempo you type in the box. In the desktop app there's no SYNC button; the box is always used.
- **The beat only plays from PLAY.** The DAW's play button never starts it, so in Song mode only your clips play, and muting ChopBloom's channel is never needed. When PLAY is on and the DAW is playing with SYNC on, the beat locks to the DAW's beat grid.
- Notes from the DAW's piano roll or your keyboard always play single chops (see [Chops, keys and pads](#chops-keys-and-pads)).

## Older projects

Projects from before 2.0 open with their slices as chops, and their steps play the same slices. Keys now start at Q (C5) for the loop shown in the waveform, so notes drawn for the old Zones or Classic layouts may play different chops.

## Theme

**Theme** in the bottom bar opens the colour editor: background, stage, the two accent colours and each sample's colour. Click a swatch to pick a colour (or type a hex value), choose one of 15 ready-made themes (Default, Midnight, Sunset, Mono, Olive, Ocean, Forest, Neon, Vapor, Ember, Ice, Grape, Gold, Pastel, Lo-fi), or **Reset**. Your colours are saved for every ChopBloom in `~/Library/Application Support/Hotwheelz Audio/ChopBloom/Theme.xml`. Buttons, boxes, menus and panels follow the theme, everything switched on lights up in Accent 1, and text always picks light or dark for at least 4.5:1 contrast, so any colours you choose stay readable.

![The 15 themes](docs/ChopBloom_Themes.png)

## Files ChopBloom uses

| What | Where |
|---|---|
| Your presets | `~/Library/Application Support/Hotwheelz Audio/ChopBloom/Presets` |
| Colours | `~/Library/Application Support/Hotwheelz Audio/ChopBloom/Theme.xml` |
| Dragged / saved audio | `~/Music/ChopBloom Renders` |
| Share files | `~/Music/ChopBloom Shared` |

## Building

```
cmake -S source -B build -DCHOPBLOOM_BUILD_TESTS=ON
cmake --build build --config Release
./build/ChopBloomTests_artefacts/Release/ChopBloomTests shots
```

JUCE 8.0.4 is downloaded automatically (or pass `-DCHOPBLOOM_JUCE_PATH=/path/to/JUCE`).

- `source/src/`: the plugin (Engine, ChopProcessor, ChopEditor, Presets)
- `source/shared/`: the look shared with BeatBloom
- `source/tests/`: the test runner. `TestLoops.h` makes synthetic test audio. `ChopBloomTests shots` runs every test and saves screenshots to `shots/`. `ChopBloomTests analyze <kit.cbshare> [bpm] [rate]` plays a Share file the way a DAW would and prints how loud each step is.
- `source/tools/make_chop_icon.py`: the icon generator
- `source/installer/macos/build_pkg.sh <artefacts> <version> <out>`: builds the installer

GitHub Actions builds, tests and validates (auval, pluginval at strictness 10) on every push, and publishes a release on every push to `main`. See [CHANGELOG.md](CHANGELOG.md) for what changed in each version.

ChopBloom used to live in [voxbloom](https://github.com/hotwheelz3000/voxbloom) next to BeatBloom.
