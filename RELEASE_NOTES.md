Plugins are now listed under the vendor name **World Is Bond** in your DAW (Logic: AU Instruments > World Is Bond). Existing projects keep working.

## What's new in LowFlow 2.0

- **69 sounds, rebuilt from research.** Each genre's bass was checked against how its classic
  instrument actually behaves; the notes and sources are in `docs/SOUNDS.md`. Highlights:
  - The amapiano log drum is now measured against the original FM recipe: 2:1 ratio, a fast index
    drop and the same decay curve.
  - The acid sounds have a real 303-style accent: velocity 100+ gives a shorter, brighter "wow"
    filter snap and a level lift, and repeated accents stack.
  - Other new sounds: Garage FM with the classic detuned modulator, a 90s organ bass with 4' and 2'
    drawbars, rolling tech-house Rollers, warm ladder funk and disco basses, Juno-style house basses,
    a Miami 808 and Bique/Clunk log drums.
- **New filters:** LADDER (transistor-style, resonance thins the low end like the original) and
  DIODE (303-style).
- **Fixes for the classic bass-synth complaints:**
  - Notes start the same every time (LOCKED phase), so the low end and kick line up identically
    note to note. ANALOG switch for free-running phase.
  - MONO LOW keeps everything below 60–250 Hz mono.
  - Sub-sonic clean-up below 18 Hz.
  - FLOOR folds notes that drop too low back up an octave.
  - Loudness-matched sounds and a -0.3 dBFS safety clipper.
  - Fixed a 1.x bug where a new note could start from the last note's leftover filter state.
- **New controls:** DRIVE, ACCENT, VELOCITY, pitch-bend range, and the mod wheel opens the filter.
- **New look:** LOWROLL's family style in LOWFLOW ember, with subtle hydraulic lowrider hardware:
  - a pump piston that moves with the sidechain;
  - braided lines between the effects;
  - an output pressure gauge with an accent lamp;
  - a switch-box plate and chain-link knob rims;
  - a live waveform behind the sound name.
  - Window size options: 70–120%.
- Projects saved with 1.x open with the matching 2.0 sound.

## Install on Mac (recommended, no Apple warning)

Quit your DAW, open **Terminal** and paste:

```
curl -fsSL https://raw.githubusercontent.com/armyzennbeats-sys/lowflow/main/install.sh | bash
```

This installs or updates **LowRoll**, **LowFlow** and **Cordz**. Then rescan plugins in your DAW
(FL Studio: Options > Manage plugins > Find installed plugins).

## Manual download

If you download `LowFlow-macOS.zip` below with a web browser, macOS will say it
"can't be opened because Apple cannot check it for malicious software".
After copying `LowFlow.vst3` into `~/Library/Audio/Plug-Ins/VST3/`, run this in Terminal to allow it:

```
xattr -cr ~/Library/Audio/Plug-Ins/VST3/LowFlow.vst3
```
