# LowFlow

Deep synth bass for house (VST3 / AU / Standalone). Sister plugin to [LowRoll](https://github.com/armyzennbeats-sys/lowroll).

- 69 original synthesised bass sounds in 9 categories, each researched against its genre (see `docs/SOUNDS.md`)
- Every sound tagged with the LowRoll styles it suits; filter the browser by genre, star favourites
- Filters: 12/24 dB, band-pass, high-pass, LADDER (transistor) and DIODE (303-style)
- 303-style ACCENT on velocity 100+, DRIVE, glide/legato slides, pitch-bend range, mod wheel to filter
- Low-end safety: locked oscillator phase, MONO LOW crossover, sub-sonic filter, FLOOR fold, -0.3 dBFS clipper
- Draggable envelope with decay bend; Lock settings keeps your shape while flipping through sounds
- FX rack: erosion, distortion, delay, reverb, chorus, phaser, in any order
- Built-in beat-locked sidechain ("pump"): 8 shapes or draw your own, "bend" so only the lows duck
- BREAK: one knob for breakdowns (high-pass sweep + sidechain off)

## Install (Mac)

One command installs or updates LowRoll, LowFlow and Cordz with no Apple warning:

```
curl -fsSL https://raw.githubusercontent.com/armyzennbeats-sys/lowflow/main/install.sh | bash
```

## Download

Every push to `main` builds on GitHub's macOS machines and is checked with pluginval, auval and the
Steinberg VST3 validator. Get `LowFlow-macOS.zip` from **Releases** and follow `INSTALL.txt`.
