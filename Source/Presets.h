#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace lowflow
{
    enum Wave { Off = 0, Sine, Triangle, Saw, Square, Pulse, Organ };
    // LP12/LP24/BP/HP are clean state-variable filters. LADDER is a saturating 4-pole transistor ladder
    // (resonance thins the low end, like the original). DIODE is a 303-style 4-pole with softer, asymmetric drive.
    enum FilterType { LP12 = 0, LP24, BP, HP, Ladder, Diode };

    // The sound engine settings a preset defines (not shown as knobs)
    struct Engine
    {
        int   osc1 = Saw;       float osc1Level = 1.0f;
        int   unison = 1;       float uniDetune = 0.0f;   // cents, spread across unison voices
        float pulseWidth = 0.5f;
        int   osc2 = Off;       float osc2Level = 0.0f;
        float osc2Semi = 0.0f;  float osc2Detune = 0.0f;  // semitones / cents
        float sub = 0.0f;       int   subOctave = 1;      // sine sub, 1 or 2 octaves down
        float noise = 0.0f;
        float fmRatio = 0.0f;   float fmIndex = 0.0f;     float fmEnv = 0.0f;  // FM on osc1 (sine); index in radians
        float fmFeedback = 0.0f;                          // modulator self-feedback (0..1.5), DX-style grit
        float organ[6] = { 0, 0, 0, 0, 0, 0 };            // drawbars: harmonics 1, 2, 3, 4, 6, 8
        int   filterType = LP24;
        float filterEnv = 0.0f;   // octaves of cutoff sweep at note start (also drives the FM index envelope)
        float filterDecay = 0.25f;
        float keytrack = 0.3f;
        float drive = 0.0f;
        float velToFilter = 0.3f;
        float pitchEnv = 0.0f;    // semitones, drops to 0
        float pitchDecay = 0.03f;
        float drift = 0.0f;       // analog-style per-note pitch/cutoff variation (0..1)
        float gain = 1.0f;
    };

    // The shape a preset starts with - these ARE the knobs ("Lock settings" keeps them)
    struct Shape
    {
        float cutoff = 1200.0f, reso = 0.2f, contour = 1.0f;
        float attack = 0.002f, decay = 0.3f, sustain = 0.6f, release = 0.08f, curve = 0.0f;
        float glide = 40.0f, width = 0.5f;
        float drive = 0.0f, accent = 0.25f;
        bool  mono = true, legato = true;
    };

    struct Preset
    {
        std::string name;
        int category;
        uint32_t genres; // bit per LOWROLL style
        Engine engine;
        Shape shape;
        std::string note; // one line: what it's modelled on / where it sits
    };

    const std::vector<Preset>& presets();
    const std::vector<std::string>& categoryNames();
    const std::vector<std::string>& genreNames();   // same order as LOWROLL's styles
}
