# Changelog

## 2.0.0

ChopBloom rebuilt as one cleaner screen, mixing the original ChopBloom with Serato Sample.

- **One screen.** The Simple / Advanced views and the Zones / Classic key layouts are gone. Loops on the left, the selected loop's waveform on the right, and Sequence, Pads and Effects tabs below.
- **One set of chops** per loop, shared by the sequence, the keys and the pads.
- **Chop ▾** above the waveform: chop every 1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars or 4 bars, at the hits (Auto), or an even number. It shows how the loop is chopped now.
- **Keys start at Q:** Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 play chops 1 to 16 (C5 to D#6). **Keys play ▾** picks the shown loop or a fixed loop.
- **Pads tab:** 16 pads with each chop's Volume, Pitch, Attack, Release, Filter, Reverse and Length, plus Hold / Trigger, Mono, Velocity and Keyboard.
- **Theme** button in the bottom bar (was Colors), so themes are always one click away.
- **Volume** per loop in the loop menu.
- Simpler toolbars: RANDOMIZE ▾, Feel and More menus hold what used to be rows of buttons. A tidier, more consistent look in every theme.
- Removed: the source Play button, Select all, Favorites and Chop length (each chop now has its own Length).
- Older projects open with their slices as chops; their steps play the same slices.

## 1.7.1

- Fixed: going from Simple back to Advanced left the Sequence / Keyboard / Effects tabs, RANDOMIZE, Guide, Key and the bottom bar hidden.
- Simple: a line moves across the big waveform while a pad or key plays, in the pad's colour.
- Simple: **Length** for pads (1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars, or to the end), for the selected pads or all of them after Select all.

## 1.7.0

- **The Simple view now works like Serato Sample:** 16 cue pads per sample played from Z to 3 on FL's typing keyboard, cues with draggable start and end flags, a playhead with Play/Pause, Hold / Trigger, Mono, Velocity, Quantize (1/8 beat), Keyboard mode, Pitch 'n Time, Autoset (Find samples, Find drums, Slice, Random) with Favorites, Select all, per-pad Volume, Pitch, Attack, Release, Filter, Reverse and Delete.
- **Freeze** and **Grid edit** (drag the beat grid, BPM - / + / 1/2 / 2x, metronome, Save / Cancel).
- Track name, key and BPM in the top bar; the tempo box shows again.
- RANDOMIZE, presets and Colors are in Advanced. Projects made before 1.6 open in Advanced with their keys as they were.

## 1.6.0

- **Simple view** (the new default), laid out like Serato Sample: orbs to pick a loop, an overview strip, a big zoomable waveform with coloured chops, 6 big pads per sample, and the selected pad's Volume, Pitch, Attack, Release, Filter and Reverse. Tools: Auto chop, 6 chops, Chop every, Chop length, Melody, Mono, zoom.
- **Advanced** (button in the bottom bar) is the full ChopBloom as before. The project remembers which view you used.
- **Preview** in the Drag Audio ▾ menu plays the exact dragged file once.
- **Reverse** per key. Each key's chop now has its own shade of the sample's colour, matching its pad.

## 1.5.2

- **Clearer loop editor in both key layouts:** every key's chop is an outlined block with a tab showing its key (Mac key in Zones, note name and key in Classic). Click a tab to hear the chop. The light/dark stripes are gone.
- The slice the selected step plays is outlined in white and labelled **STEP n**.
- **Zoom:** pinch or Cmd + scroll on the waveform, the + and - buttons, or Fit. Scroll moves along the loop while zoomed in.
- **Undo for chop edits:** moving, adding or removing cuts, Split, 6 chops, Chop every, key slice choices, Reset keys and per-key settings all go through Undo / Redo (Cmd+Z, Cmd+Shift+Z).

## 1.5.1

- **Key chops you can see:** in Zones the loop editor draws each key's chop as a coloured block with its Mac key on top. Drag an edge to move it, click the letter to hear it. Other slices are drawn faint.
- **6 chops** (one per key) and **Chop every** 1/16 to 2 bars in the loop editor.
- **Per-key settings** like Serato Sample's cue points: click a key in the Keyboard tab for Volume, Pitch, Attack, Release and Filter.
- **Mono** keys (a new key cuts off the last) and **Melody** mode (one chop played at a different pitch on every key).
- Clicking a key now plays its whole chop.
- Fixed: switches like Drum and Scale could fail to come back exactly when a host restores the plugin's state.

- **Chop length** in the Keyboard tab: 1 to 4 slices, To next key (the default) or To end of loop. Keys used to play only their own slice, which is very short on loops with many slices.
- **Delete step** (Delete or Backspace key, or the step menu): the rest slide left and the beat gets one step shorter.
- **Remove empty steps** (step menu or Rnd / Clear): takes out every off step and closes the gaps. The shorter beat is saved with the project, can be undone, and drags to your DAW as is.

## 1.5.0

- **Per-step gate and volume** in the step panel: how long each step rings, and −24 to +12 dB for ghost notes and accents.
- **Slide the beat:** ◀ ▶ in the Sequence toolbar move the whole pattern one step, wrapping round. Dragging steps and the step menu work as before.
- **More lengths:** 12 (3/4), 14 (7/8) and 24 (6/8) steps, next to 8, 16 and 32.
- **Pattern filter:** All, Straight, Dotted or Triplet, with patterns listed from fewest hits to most. 8 new dotted and triplet patterns (24 in all).
- **One Shot** slicing (the whole file is one slice) and a **Drum** option for Transient and Loudness.
- **Scale** button above Rnd Pitch: random pitch stays in the song key.
- **Solo and Mute** per loop (loop menu), shown as S or M on the orb. Replace audio keeps the loop's steps, mute and solo.
- **Extra effect slots** on Crush, Space and the Master: Filter, Distortion, Shaper, Dynamics, Glitch, Grains, Delay or Reverb, each with one Amount.
- Old projects, presets and Share files open as before; everything new starts off or neutral.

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
