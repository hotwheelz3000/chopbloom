# Changelog

## 1.4.0

- **Rearrange the sequence.** Drag a step to move it (the steps between shift over); hold Option to copy it onto another step instead. A line shows where it lands. Right-click a step for Copy, Paste, Duplicate to next step, Move left/right, On/Off, Lock and Reset. All of it can be undone.
- **Loops that loop.** Drag Audio to DAW now gives exactly the bars you pick, so the clip snaps to FL's grid and loops cleanly. Effect tails and slices still ringing at the end wrap round to the start. **Add tail at the end** in the ▾ menu keeps the old one-off ending.
- **8 bars by default**, and a new **16 bars** option. The length is saved with your project and shown under the drag button.
- **More polished look** (theme colours work the same): header and footer bands with dividers, flatter controls with hairline borders and 6 px corners, a segmented tab control, thin-ring knobs with shadowed caps, soft panel shadows, letter-spaced section labels, chevron dropdowns, and the version under the logo.

## 1.3.0

- **Cleaner look on every theme.** Buttons, dropdowns, value bars, menus, tooltips and panels now take their colours from the theme instead of fixed navy and purple.
- **One highlight colour.** Anything switched on or selected (PLAY, SYNC, tabs, On, Lock, Reverse, ratchets, sends) and every knob uses Accent 1. Accent 2 is only used for the step colour fade. Sample colours stay on the orbs, slice dots, key zones and step waveforms.
- **Readable text on any colours.** Every label picks light or dark text from the colour behind it and keeps at least 4.5:1 contrast, checked by the tests for all 15 themes.
- Softer glows and borders. Bars that go both ways (step pitch) fill from zero.

## 1.2.2

- Keyboard tab in Zones now reads left to right from C5: sample 1 (Q), sample 2 (5), then sample 3 (Z) and sample 4 (G). Only the drawing changed; keys play the same slices.

## 1.2.1

- 11 new colour themes: Olive, Ocean, Forest, Neon, Vapor, Ember, Ice, Grape, Gold, Pastel and Lo-fi (15 in all).

## 1.2.0

- **Key layouts.** New **Zones** layout: each sample gets 6 keys laid out for FL Studio's typing keyboard (sample 1 from Q, sample 2 from 5, sample 3 from Z, sample 4 from G), so all 4 samples fit on the Mac keyboard at once. Choose which slice each key plays from the Keyboard tab; **Reset keys** goes back to automatic. **Classic** keeps the old layout (C5 up, every key the next slice). Projects saved before 1.2.0 open in Classic.
- **SYNC** now only means "follow the DAW's tempo". Off uses the tempo box.
- **The beat only plays from PLAY**, never from the DAW's play button, so Song mode plays only your clips. With PLAY on, SYNC on and the DAW playing, the beat locks to the DAW's beat grid.
- **Colour editor** (Colors button): background, stage, accents and sample colours, 4 themes and Reset, saved for every ChopBloom.
- Pointing at a step's slice number shows which key plays that slice.
- Fixed: the test runner crashed when started without a screenshots folder.

## 1.1.0

- Moved to its own repository (from voxbloom).
- Slices start at C5 (FL Studio naming), and keys are labelled the FL Studio way.
- SYNC button and host tempo display; `92 → 136 BPM` under each loop.
- Keys you play light up on the keyboard, the slice dots and the waveform.
- Full loop names under the orbs; round ▾ button.

## 1.0.0

- First release, built in the voxbloom repository alongside BeatBloom.
