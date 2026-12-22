# ChopBloom

A sample slicer instrument for macOS (AU, VST3 and a desktop app) by Hotwheelz Audio. Load your own loops, slice them, build a new beat from the slices, play the slices from your keys and drag the result into your DAW. Universal (Apple Silicon and Intel), macOS 10.13 or later.

**Download:** the latest `.pkg` is on the [Releases](https://github.com/hotwheelz3000/chopbloom/releases/latest) page. It's unsigned: right-click the .pkg > Open (or System Settings > Privacy & Security > Open Anyway). ChopBloom is an instrument, so look for it under instruments (Hotwheelz Audio) in your DAW. If you update while your DAW is open, quit and reopen the DAW so it loads the new version.

![ChopBloom Simple view](docs/ChopBloom_Simple.png)

## Simple and Advanced views

ChopBloom opens in the **Simple** view, which works like Serato Sample:

- **Orbs** on the left: click one to work on that sample. Its name, key and BPM show at the top.
- **Waveform:** the overview strip shows the whole sample (click to jump); the main waveform shows the cues. Click or drag to move the **playhead**, **Play** plays the sample from there. **Freeze** keeps the view still while you edit (pads only select). **Grid** shows the beat grid: drag to line it up, set the BPM (- / + / 1/2 / 2x), turn on **Click** to hear it, then **Save** or **Cancel**. Zoom with - / + / Fit, a pinch or Cmd + scroll.
- **16 pads** (2 rows of 8, pad 1 bottom left), played by FL's typing keys Z S X D C V G B H N J M Q 2 W 3 (C4 to D#5). Click an empty pad to set a cue at the playhead; click a set pad to play it. Shift-click or **Select all** to pick several.
- **Cues:** drag a cue's top flag to move it, its bottom flag to set where it ends (otherwise it plays to the end of the sample).
- **Pad settings:** Volume, Pitch, Attack, Release, Filter, Reverse, **Length** (1/16 to 2 bars, or to the end), **Favorite** (Autoset leaves it alone) and Delete.
- **Pad tools:** **Hold / Trigger**, **Mono**, **Velocity**, **Quantize** (cues snap to 1/8 beat), **Keyboard** (the selected cue across all keys), **Pitch 'n Time** and **Autoset** (Find samples, Find drums, Slice, Random). A newly loaded sample gets its pads filled automatically.

**Advanced** (bottom bar) is the full ChopBloom: orbs with the sequence, keyboard (Zones / Classic) and effects tabs, presets, Save and Share. Both views share the same settings; projects made before 1.6 open in Advanced.

![ChopBloom Advanced view](docs/ChopBloom_UI.png)

## Quick start (FL Studio)

1. Add ChopBloom as an instrument and click an empty orb (or drop audio files on the window) to load up to 4 loops.
2. Press **PLAY** to hear the beat. Press **RANDOMIZE** until you like it, then fine-tune steps in the **Sequence** tab.
3. Drag **Drag Audio to DAW** onto a Playlist track. The beat goes in as a normal audio clip, so Song mode plays it like any other audio.
4. Play single slices from your keys: with FL's typing keyboard on, **Q** is sample 1's first slice (see [Keys](#keys)).

## The screen

- **Top bar:** Drag Audio to DAW (the round ▾ next to it sets the length and has Save WAV), the tempo box with **SYNC**, **PLAY**, **RANDOMIZE** with **Samples** and **Slices**, the **Guide**, the **Key** (with the song key above it), and the **Pitch** and **Out** knobs.
- **Middle:** your loops as orbs, their slices as dots, joined in the order the beat plays them. Under each orb: the file name, the tempo it's stretched to (for example `92 → 136 BPM`), its key and its number of slices. The Feel knobs sit in the corner. Click an empty orb to load a sample, double-click a loop to edit its slices, right-click for its menu.
- **Bottom tabs:** **Sequence**, **Keyboard** and **Effects**.
- **Bottom bar:** presets (with a Factory / User filter), Save, Share, Undo, Redo, **Colors** and Clear All.

## Features

- **Up to 4 of your own loops.** WAV, AIFF, FLAC or MP3, up to 60 seconds each. No loops come with ChopBloom.
- **Slicing** (in the loop editor): Transient (cuts at hits), Loudness (cuts where the sound swells back up), Grid (1/4 to 1/32 of the loop's tempo), Equal (2 to 64 slices) or One Shot (the whole file is one slice, for single hits). **Drum** tunes Transient and Loudness for drum hits, so quiet hats and ghost snares get their own cut. Drag markers to move them, double-click to add one, right-click to remove one. A loop whose markers you moved is tagged **Edited**, and slicing changes leave it alone; **Re-slice this loop** in its menu goes back to automatic markers.
- **Loop tempo.** Each loop's tempo comes from a number followed by "bpm" in the file name, otherwise from its length. Fix it with **Set loop tempo**, **Double** or **Half** in the loop's menu. The menu also has **Solo** and **Mute** for the beat (keys still play; the orb shows S or M) and **Replace audio**, which swaps the file but keeps the steps, mute and solo. Loops are time-stretched to the song tempo with their pitch kept, using [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (MIT, vendored in `source/third_party/signalsmith`). Stretching is limited to 2x faster or slower, and the tempo shows `!` when that limit is hit. Turn off **Stretch to song tempo** per loop to keep it as recorded.
- **Key and Pitch.** **Key Match** shifts loops to the key picked in **Key** (or, on Auto, the first loop that has one) without changing their speed; drum loops are left alone. Picking a key turns Key Match on. **Pitch** moves everything up to 12 semitones up or down, also without a speed change. Each loop's menu can set its key by hand and add its own shift.
- **Randomize** makes a new rhythm and new slice choices; **Samples** only swaps which loop each step uses, **Slices** only picks new slices from the same loops. The **Guide** (Kick, Boom Bap, Half-time, Trap, Breakbeat) steers it: its main hits always play and get your punchiest slices. Locked steps are never changed.
- **Sequence tab:** 8, 12 (3/4), 14 (7/8), 16, 24 (6/8) or 32 steps shown as coloured waveform blocks. The **Pattern** library has 24 rhythms, listed from fewest hits to most, with a filter for **Straight**, **Dotted** and **Triplet** (‹ › steps through the ones shown) that set on/off, ratchets, reverses and fades while keeping your slices. **✦** randomizes just the rhythm, and **Rnd / Clear** randomizes or clears one part (rhythm, slices, samples, pitch, ratchets, fades, sends, reverses). Per step: slice, on/off, lock, reverse, ratchet (1 to 4 hits), repitch (±12 semitones), fade in, fade out, **gate** (how long the step rings), **volume** (−24 to +12 dB, for ghost notes and accents), send (Dry, Crush, Space) and **Split**. The **◀ ▶** buttons slide the whole beat one step, wrapping round. **Drag a step** left or right to move it (the steps between shift over), or hold **Option** while dragging to copy it onto another step. Right-click a step for Copy, Paste, Duplicate to next step, Move left/right, On/Off, Lock and Reset. **Delete** (or Backspace, or the step menu) removes the selected step: the rest slide left and the beat gets one step shorter. **Remove empty steps** (step menu or Rnd / Clear) takes out every off step at once, so only your chops are left to drag into your DAW; picking a length from the list goes back to a normal length. All of it can be undone.
- **Effects tab:** Swing, Crush (bits, sample rate, tone, level) and Space (tempo-synced ping-pong delay into a reverb). Crush and Space each have an **extra effect** slot, and **Master** has one on everything: pick Filter, Distortion, Shaper, Dynamics, Glitch, Grains, Delay or Reverb and set its Amount.
- **Feel:** Gate (how long each slice rings), Nudge, Chance, Tight (skips the quiet bit before each hit) and Random Pitch. **Scale** (above Rnd Pitch) keeps random pitch on notes of the song key; with no key it jumps in octaves, fourths and fifths as usual. Random choices are seeded, so a pattern plays the same way every time.
- **Undo / Redo** for sequence changes (Cmd+Z, Cmd+Shift+Z). **Clear All** removes every loop and resets the sequence after asking.
- **Drag Audio to DAW:** drop 1, 2, 4, 8 (the default) or 16 bars as a 24-bit WAV. The file is exactly that many bars, so it snaps to the grid and loops cleanly: effect tails and slices still ringing at the end wrap round to the start, the way a looping beat sounds. Turn on **Add tail at the end** in the ▾ menu for a one-off ending instead. The length is saved with your project and shown under the button. **Preview** in the ▾ menu plays the exact file once before you drag it. A copy is kept in `~/Music/ChopBloom Renders`; **Save WAV** in the ▾ menu shows it in Finder.
- **Presets:** 100 factory presets in 10 groups, plus your own (`.cbpreset`). Presets hold slicing, feel, effects and step settings only, and apply them to whatever loops are loaded; they never load audio.
- **Share:** saves the whole kit, loops included, as one `.cbshare` file in `~/Music/ChopBloom Shared`. Open one from the preset menu (**Shared kits**) or drop it on the window.
- **Projects:** your DAW project keeps your loops inside it (lossless FLAC), so moving or deleting the original files doesn't break it.

## Tempo, SYNC and PLAY

- **SYNC on** (in a DAW, the default): ChopBloom uses the DAW's tempo, shown as for example `136 BPM · Host`. Loops and the beat are stretched to it.
- **SYNC off:** ChopBloom uses the tempo you type in the box. In the desktop app there's no SYNC button; the box is always used.
- **The beat only plays from PLAY.** The DAW's play button never starts it, so in Song mode only your clips play, and muting ChopBloom's channel is never needed. When PLAY is on and the DAW is playing with SYNC on, the beat locks to the DAW's beat grid.
- Notes from the DAW's piano roll or your keyboard always play single slices, in tempo.

## Keys

The **Keyboard** tab has a **Key layout** choice:

**Zones** (the default for new ChopBloom instances): each sample gets its own 6 keys, laid out for FL Studio's typing keyboard (Q = C5, Z = C4), so all 4 samples can be played at the same time without running out of keys.

| Sample | Mac keys | Notes |
|---|---|---|
| 1 | Q 2 W 3 E R | C5 to F5 |
| 2 | 5 T 6 Y 7 U | F#5 to B5 |
| 3 | Z S X D C V | C4 to F4 |
| 4 | G B H N J M | F#4 to B4 |

ChopBloom puts slices spread evenly through each loop on its keys. **In the loop editor** each key's chop is an outlined block with a tab showing its key (the Mac key in Zones, the note and Mac key in Classic): drag a block's edge to move where it starts or ends, click the tab to hear it. In Zones, faint lines are slices only the sequence uses. The white box marked **STEP** is the slice the selected step plays. Zoom with a pinch, Cmd + scroll, or the + / - / Fit buttons. Every chop edit can be undone. **6 chops** splits the sample into one chop per key; **Chop every** chops it on a grid (1/16 to 2 bars). Click a key in the Keyboard tab to set that key's **Volume, Pitch, Attack, Release and Filter** (**Reset key** puts it back). **Mono** makes a new key cut off the last one. **Melody** plays the chosen key's chop at a different pitch on every key, like an instrument. **Chop length** sets how long a key plays: 1 to 4 slices, **To next key** (the default: from the key's slice up to the next key's slice, so the 6 keys cover the whole sample) or to the end of the loop. To choose your own: click a key in the Keyboard tab, then click a slice dot on the orbs or a slice in the loop editor's waveform. **Reset keys** goes back to the automatic choice. The Keyboard tab draws the zones in sample order, starting at C5 (Q). Each key shows its Mac key and the slice it plays. Pointing at the slice number in the step panel shows which key (if any) plays that slice.

![Keyboard tab in Zones](docs/ChopBloom_Keyboard.png)

**Classic:** one run of keys from C5 (FL Studio naming, MIDI note 60), every key the next slice, across loops.

Projects and Share files saved before Zones existed open in **Classic**, so notes you already drew keep playing the same slices. You can switch any project either way.

Keys you play light up on the keyboard, on the slice dots and in the waveform while held. Key names follow FL Studio (middle C = C5).

## Colors

**Colors** in the bottom bar opens the colour editor: background, stage, the two accent colours and each sample's colour. Click a swatch to pick a colour (or type a hex value), choose one of 15 ready-made themes (Default, Midnight, Sunset, Mono, Olive, Ocean, Forest, Neon, Vapor, Ember, Ice, Grape, Gold, Pastel, Lo-fi), or **Reset**. Your colours are saved for every ChopBloom in `~/Library/Application Support/Hotwheelz Audio/ChopBloom/Theme.xml`. Buttons, boxes, menus and panels follow the theme, everything switched on lights up in Accent 1, and text always picks light or dark for at least 4.5:1 contrast, so any colours you choose stay readable.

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
