# ChopBloom

A sample slicer instrument for macOS (AU, VST3 + desktop app) by Hotwheelz Audio. Universal (Apple Silicon + Intel), macOS 10.13+.

**Download:** the latest `.pkg` is on the [Releases](https://github.com/hotwheelz3000/chopbloom/releases/latest) page. It's unsigned: right-click the .pkg > Open (or System Settings > Privacy & Security > Open Anyway). ChopBloom is an instrument, so look for it under instruments (Hotwheelz Audio) in your DAW.

![ChopBloom](docs/ChopBloom_UI.png)

- **Layout:** the top bar has **Drag Audio to DAW**, **Randomize** (with **Samples** and **Slices**), **PLAY**, the **Guide**, the **Key** and the **Pitch** and **Out** knobs. The middle shows your loops as orbs with their slices as dots, joined in the order the sequence plays them; the Feel knobs sit in its corner. Below are the **Sequence**, **Keyboard** and **Effects** tabs, and the bottom bar holds presets, Save, Share, Undo, Redo and Clear All.
- **Up to 4 of your own loops.** Click an empty orb, or drop WAV, AIFF, FLAC or MP3 files on the window (they go to the nearest orb). No loops come with it. Loops are capped at 60 seconds. Right-click an orb for its menu; double-click it to edit its slices.
- **Slicing** (in the loop editor): Transient (cuts at hits), Loudness (cuts where the sound swells back up), Grid (1/4 to 1/32 of the detected tempo) or Equal (2 to 64 slices). Drag markers to move them, double-click to add one, right-click to remove one. A loop whose markers you've edited is tagged **Edited**, and slicing changes leave it alone; **Re-slice this loop** in its menu goes back to automatic markers.
- **Tempo.** Each loop's tempo comes from a number followed by "bpm" in the file name, otherwise from its length; fix it with **Set loop tempo**, **Double** or **Half** in its menu. Loops are time-stretched to the song tempo (the DAW's, or the PLAY tempo in the desktop app) with their pitch kept, in the background, using [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (MIT, vendored in `source/third_party/signalsmith`). Stretching is limited to 2x faster or slower and the loop editor shows `!` when that limit is hit. Turn off **Stretch to song tempo** per loop to keep it as recorded.
- **Key and pitch.** **Key Match** shifts loops to the key picked in **Key** (or, on Auto, the first loop that has one) without changing their speed; drum loops are left alone. Picking a key turns Key Match on. **Pitch** moves everything up or down to 12 semitones, also without a speed change. The song key is shown above the Key box. Each loop's menu can also set its key by hand and add its own shift.
- **Randomize** makes a new rhythm and new slice choices; **Samples** only swaps which loop each step uses, **Slices** only picks new slices. The **Guide** (Kick, Boom Bap, Half-time, Trap, Breakbeat) steers it: its main hits always play and get your punchiest slices. Locked steps are never changed.
- **Sequence tab:** 8, 16 or 32 steps shown as coloured waveform blocks. The **Pattern** library has 16 rhythms (‹ › to step through them) that set on/off, ratchets, reverses and fades while keeping your slices. **✦** randomizes just the rhythm, and **Rnd / Clear** randomizes or clears one part (rhythm, slices, samples, pitch, ratchets, fades, sends, reverses). Per step: slice, on/off, lock, reverse, ratchet (1 to 4 hits), repitch (±12 semitones), fade in, fade out, send (Dry, Crush, Space) and **Split**.
- **Keyboard tab:** each key shows the slice it plays; click to hear it. **C5** (FL Studio naming, MIDI note 60) plays slice 1 of loop 1, and every key above it, black and white, plays the next slice in order, across loops. Key names follow FL Studio (middle C = C5). Keys you play from MIDI light up on the keyboard, on the loop's slice dots and in the loop editor's waveform while held.
- **Effects tab:** Swing, Crush (bits, sample rate, tone, level) and Space (tempo-synced ping-pong delay into a reverb).
- **Feel:** Gate (how long each slice rings), Nudge, Chance, Tight (skips the quiet bit before each hit) and Random Pitch. Random choices are seeded, so a pattern plays the same way every time.
- **Undo / Redo** for sequence changes (Cmd+Z, Cmd+Shift+Z). **Clear All** removes every loop and resets the sequence after asking.
- **Drag to DAW:** drag the handle onto a track to drop 1, 2, 4 or 8 bars (pick in the ▾ menu) as a 24-bit WAV, effects and tails included. A copy is kept in `~/Music/ChopBloom Renders`; **Save WAV** in the same menu shows it in Finder.
- **Presets:** 100 factory presets in 10 groups plus user presets (`.cbpreset`, saved in `~/Library/Application Support/Hotwheelz Audio/ChopBloom/Presets`), with a Factory / User filter. Presets hold slicing, feel, effects and step settings only and apply them to whatever loops are loaded; they never load audio. Your DAW project keeps your loops inside it (lossless FLAC), so moving or deleting the original files doesn't break it.
- **Share:** saves the whole kit, loops included, as one `.cbshare` file in `~/Music/ChopBloom Shared`. Open one from the preset menu (**Shared kits**) or drop it on the window.
- **SYNC** (in a DAW): on by default. ChopBloom follows the DAW's tempo and transport, shows the DAW tempo (for example `136 BPM · Host`) and stretches loops to it. Turn it off to use your own tempo from the box and play with **PLAY**. Under each loop, `92 → 136 BPM` shows the loop's own tempo and the tempo it's stretched to.
- In the desktop app, use **PLAY** and the tempo box.

## Building

```
cmake -S source -B build -DCHOPBLOOM_BUILD_TESTS=ON
cmake --build build --config Release
./build/ChopBloomTests_artefacts/Release/ChopBloomTests shots
```

JUCE 8.0.4 is downloaded automatically (or pass `-DCHOPBLOOM_JUCE_PATH=/path/to/JUCE`). Source is in `source/src/`, the shared look in `source/shared/`, tests in `source/tests/` (`TestLoops.h` synthesizes test audio for the test runner only), the icon generator is `source/tools/make_chop_icon.py`, and `source/installer/macos/build_pkg.sh <artefacts> <version> <out>` builds the installer. GitHub Actions builds, tests, validates (auval, pluginval) and publishes a release on every push to `main`.

ChopBloom used to live in [voxbloom](https://github.com/hotwheelz3000/voxbloom) next to BeatBloom.

