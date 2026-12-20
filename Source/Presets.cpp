// LOWFLOW factory sounds: all original, synthesised by LOWFLOW's own engine.
// Nine categories; each sound is tagged with the LOWROLL styles it suits.
// What each sound is modelled on, and the sources, are in docs/SOUNDS.md.

#include "Presets.h"
#include <functional>
#include <map>

namespace lowflow
{
namespace
{
    enum : uint32_t
    {
        TH = 1u << 0, LTH = 1u << 1, MDT = 1u << 2, MB = 1u << 3, FDH = 1u << 4,
        UKG = 1u << 5, AMA = 1u << 6, AFRO = 1u << 7, MIAMI = 1u << 8, PROG = 1u << 9,
        HOUSE = TH | LTH | MDT | MB | PROG
    };
    enum Cat { Sustain = 0, Pluck, Acid, Reese, OrganC, Knock, FM, Fifth, Reso };

    Preset make (const char* name, int cat, uint32_t genres, const char* note,
                 const std::function<void (Engine&)>& e, const std::function<void (Shape&)>& s)
    {
        Preset p { name, cat, genres, {}, {}, note };
        e (p.engine);
        s (p.shape);
        return p;
    }

    // Loudness match, measured by tools/levels (a weighted RMS of a test bassline; see docs/SOUNDS.md).
    // Regenerate after changing any sound.
    const std::map<std::string, float>& levelTable()
    {
        static const std::map<std::string, float> t = {
#include "PresetLevels.inc"
        };
        return t;
    }

    std::vector<Preset> build()
    {
        std::vector<Preset> v;
        auto add = [&v] (Preset p) { v.push_back (std::move (p)); };

        // ---------------- SUSTAIN: held, round, sits under the kick ----------------
        add (make ("Deep Floor", Sustain, HOUSE | AFRO, "Low-passed saw over a sine sub; the all-rounder",
                   [] (Engine& e) { e.osc1 = Saw; e.sub = 0.8f; e.filterEnv = 1.2f; e.filterDecay = 0.4f; },
                   [] (Shape& s) { s.cutoff = 380; s.reso = 0.15f; s.decay = 0.8f; s.sustain = 0.8f; s.release = 0.12f; }));
        add (make ("Velvet Sub", Sustain, HOUSE | UKG | AFRO, "Sine with a soft octave on top; pure weight",
                   [] (Engine& e) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.35f; e.osc2Semi = 12; e.drive = 0.15f; },
                   [] (Shape& s) { s.cutoff = 900; s.reso = 0.05f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.15f; }));
        add (make ("Juno Floor", Sustain, TH | MDT | PROG | FDH, "One oscillator mixing saw and square plus a sub: the classic Juno house bass",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.6f; e.sub = 0.6f; e.filterEnv = 1.6f; e.filterDecay = 0.35f; },
                   [] (Shape& s) { s.cutoff = 420; s.reso = 0.2f; s.decay = 0.5f; s.sustain = 0.75f; s.release = 0.08f; }));
        add (make ("Ladder Hold", Sustain, AFRO | MDT | TH, "Warm transistor-ladder saw pair with a little analog drift",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.6f; e.osc2Semi = -12; e.osc2Detune = 4; e.filterType = Ladder;
                                    e.filterEnv = 1.4f; e.filterDecay = 0.45f; e.drift = 0.3f; },
                   [] (Shape& s) { s.cutoff = 300; s.reso = 0.3f; s.decay = 0.7f; s.sustain = 0.8f; s.release = 0.1f; }));
        add (make ("808 Boom", Sustain, MIAMI | UKG, "Sine with the 808's short pitch drop and a long tail",
                   [] (Engine& e) { e.osc1 = Sine; e.pitchEnv = 5; e.pitchDecay = 0.025f; e.drive = 0.3f; e.filterType = LP12; e.keytrack = 0.0f; },
                   [] (Shape& s) { s.cutoff = 6000; s.reso = 0.0f; s.decay = 1.6f; s.sustain = 0.0f; s.release = 0.25f; s.curve = 0.4f; s.glide = 80; }));
        add (make ("Miami Boom", Sustain, MIAMI, "Extended-decay 808, driven, for kick-and-bass in one",
                   [] (Engine& e) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.15f; e.pitchEnv = 7; e.pitchDecay = 0.03f; e.drive = 0.55f;
                                    e.filterType = LP12; e.keytrack = 0.0f; },
                   [] (Shape& s) { s.cutoff = 3500; s.decay = 3.0f; s.sustain = 0.0f; s.release = 0.5f; s.curve = 0.2f; s.glide = 120; }));
        add (make ("Dub Pressure", Sustain, MDT | AFRO | UKG, "Saw and square under a dark filter, slow glide",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.5f; e.osc2Detune = 6; e.sub = 0.6f; e.filterEnv = 0.8f; e.filterDecay = 0.6f; },
                   [] (Shape& s) { s.cutoff = 300; s.reso = 0.3f; s.decay = 1.0f; s.sustain = 0.85f; s.release = 0.2f; s.glide = 70; }));

        // ---------------- PLUCK: short, punchy, groove-driven ----------------
        add (make ("Roller", Pluck, TH | MDT | MB, "Sine + 35% saw + sine sub, LP24 at 200 Hz: the rolling minimal / tech house bass",
                   [] (Engine& e) { e.osc1 = Sine; e.osc2 = Saw; e.osc2Level = 0.35f; e.osc2Detune = 6; e.sub = 0.7f; e.filterEnv = 2.2f; e.filterDecay = 0.09f; },
                   [] (Shape& s) { s.cutoff = 240; s.reso = 0.08f; s.attack = 0.001f; s.decay = 0.2f; s.sustain = 0.6f; s.release = 0.08f; s.glide = 1; s.legato = false; }));
        add (make ("Roller Dark", Pluck, MDT | MB, "The rolling bass, darker and shorter for stripped-back grooves",
                   [] (Engine& e) { e.osc1 = Sine; e.osc2 = Saw; e.osc2Level = 0.2f; e.osc2Detune = 5; e.sub = 0.8f; e.filterEnv = 2.0f; e.filterDecay = 0.07f; },
                   [] (Shape& s) { s.cutoff = 160; s.reso = 0.1f; s.attack = 0.001f; s.decay = 0.16f; s.sustain = 0.5f; s.release = 0.07f; s.glide = 1; s.legato = false; }));
        add (make ("Rubber Pluck", Pluck, TH | LTH | MB, "Saw pluck with a punchy decay bend",
                   [] (Engine& e) { e.osc1 = Saw; e.sub = 0.6f; e.filterEnv = 3.0f; e.filterDecay = 0.12f; },
                   [] (Shape& s) { s.cutoff = 260; s.reso = 0.3f; s.decay = 0.22f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.4f; }));
        add (make ("Tight Bounce", Pluck, TH | MB | PROG, "Narrow pulse, quick filter snap",
                   [] (Engine& e) { e.osc1 = Pulse; e.pulseWidth = 0.35f; e.sub = 0.7f; e.filterEnv = 2.5f; e.filterDecay = 0.08f; },
                   [] (Shape& s) { s.cutoff = 320; s.reso = 0.2f; s.decay = 0.16f; s.sustain = 0.0f; s.release = 0.04f; s.curve = 0.6f; }));
        add (make ("Wooden Thump", Pluck, LTH | AFRO | MB, "Triangle with a tiny pitch knock; percussive and round",
                   [] (Engine& e) { e.osc1 = Triangle; e.sub = 0.5f; e.pitchEnv = 5; e.pitchDecay = 0.015f; e.filterEnv = 2.0f; e.filterDecay = 0.06f; },
                   [] (Shape& s) { s.cutoff = 700; s.reso = 0.1f; s.decay = 0.18f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.5f; }));
        add (make ("Juno Pluck", Pluck, PROG | TH | FDH, "Saw + square pluck, filter envelope with no sustain: melodic / progressive",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.5f; e.sub = 0.5f; e.filterEnv = 3.0f; e.filterDecay = 0.22f; },
                   [] (Shape& s) { s.cutoff = 260; s.reso = 0.25f; s.decay = 0.3f; s.sustain = 0.25f; s.release = 0.08f; }));
        add (make ("Prog Roll", Pluck, PROG | MDT, "Plucky amp for the roll, a slightly longer filter for the breathe: 16th-note progressive",
                   [] (Engine& e) { e.osc1 = Saw; e.sub = 0.5f; e.filterEnv = 2.4f; e.filterDecay = 0.16f; },
                   [] (Shape& s) { s.cutoff = 300; s.reso = 0.2f; s.decay = 0.12f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.3f; s.legato = false; s.glide = 1; }));
        add (make ("Disco Octave", Pluck, FDH | LTH, "Sequenced ladder saw for octave disco lines",
                   [] (Engine& e) { e.osc1 = Saw; e.filterType = Ladder; e.filterEnv = 2.2f; e.filterDecay = 0.12f; e.sub = 0.3f; e.drift = 0.25f; },
                   [] (Shape& s) { s.cutoff = 320; s.reso = 0.35f; s.decay = 0.18f; s.sustain = 0.1f; s.release = 0.05f; s.legato = false; s.glide = 1; }));
        add (make ("Click Track", Pluck, MDT | MB, "Thin pulse click over a big sub",
                   [] (Engine& e) { e.osc1 = Pulse; e.pulseWidth = 0.2f; e.sub = 0.8f; e.noise = 0.05f; e.filterEnv = 4.0f; e.filterDecay = 0.04f; },
                   [] (Shape& s) { s.cutoff = 240; s.reso = 0.15f; s.decay = 0.12f; s.sustain = 0.0f; s.release = 0.03f; s.curve = 0.8f; }));
        add (make ("Muted Finger", Pluck, FDH | UKG, "Soft, finger-played feel; velocity opens the tone",
                   [] (Engine& e) { e.osc1 = Triangle; e.osc2 = Saw; e.osc2Level = 0.25f; e.filterEnv = 1.8f; e.filterDecay = 0.1f; e.velToFilter = 0.6f; },
                   [] (Shape& s) { s.cutoff = 600; s.reso = 0.1f; s.decay = 0.35f; s.sustain = 0.1f; s.release = 0.06f; s.curve = 0.3f; }));

        // ---------------- ACID: 303-style diode filter; velocity 100+ is an accent ----------------
        add (make ("Squelch Line", Acid, TH | PROG, "Saw through the diode filter; accents shorten the decay and open the filter",
                   [] (Engine& e) { e.osc1 = Saw; e.filterType = Diode; e.filterEnv = 1.8f; e.filterDecay = 0.6f; e.velToFilter = 0.2f; e.drive = 0.25f; },
                   [] (Shape& s) { s.cutoff = 320; s.reso = 0.75f; s.attack = 0.003f; s.decay = 1.2f; s.sustain = 0.15f; s.release = 0.012f; s.glide = 60; s.accent = 0.85f; }));
        add (make ("Square Acid", Acid, TH | MB, "The 303's square side, a little hollower",
                   [] (Engine& e) { e.osc1 = Square; e.filterType = Diode; e.filterEnv = 1.7f; e.filterDecay = 0.5f; e.velToFilter = 0.2f; e.drive = 0.35f; },
                   [] (Shape& s) { s.cutoff = 360; s.reso = 0.7f; s.attack = 0.003f; s.decay = 1.2f; s.sustain = 0.15f; s.release = 0.012f; s.glide = 60; s.accent = 0.8f; }));
        add (make ("Rubber Acid", Acid, LTH | TH, "Acid with a sub under it, rounder for Latin tech grooves",
                   [] (Engine& e) { e.osc1 = Saw; e.sub = 0.4f; e.filterType = Diode; e.filterEnv = 1.6f; e.filterDecay = 0.9f; e.velToFilter = 0.2f; e.drive = 0.2f; },
                   [] (Shape& s) { s.cutoff = 260; s.reso = 0.6f; s.attack = 0.003f; s.decay = 1.0f; s.sustain = 0.25f; s.release = 0.015f; s.glide = 70; s.accent = 0.6f; }));
        add (make ("Screamer", Acid, PROG | TH, "High resonance and drive; full accent",
                   [] (Engine& e) { e.osc1 = Saw; e.filterType = Diode; e.filterEnv = 2.4f; e.filterDecay = 0.8f; e.velToFilter = 0.2f; e.drive = 0.7f; },
                   [] (Shape& s) { s.cutoff = 420; s.reso = 0.88f; s.attack = 0.003f; s.decay = 1.2f; s.sustain = 0.2f; s.release = 0.015f; s.glide = 55; s.accent = 1.0f; }));
        add (make ("Low Acid", Acid, MDT | MB, "Low, short acid for minimal",
                   [] (Engine& e) { e.osc1 = Saw; e.sub = 0.7f; e.filterType = Diode; e.filterEnv = 1.4f; e.filterDecay = 0.35f; e.velToFilter = 0.2f; },
                   [] (Shape& s) { s.cutoff = 200; s.reso = 0.65f; s.attack = 0.003f; s.decay = 0.6f; s.sustain = 0.15f; s.release = 0.015f; s.glide = 70; s.accent = 0.7f; }));
        add (make ("Melted Acid", Acid, TH | AFRO, "Detuned saw and square, slow decay, warm drive",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.4f; e.osc2Detune = -7; e.filterType = Diode; e.filterEnv = 1.6f; e.filterDecay = 1.2f; e.velToFilter = 0.2f; e.drive = 0.5f; },
                   [] (Shape& s) { s.cutoff = 280; s.reso = 0.7f; s.attack = 0.003f; s.decay = 1.4f; s.sustain = 0.3f; s.release = 0.02f; s.glide = 90; s.accent = 0.6f; }));

        // ---------------- REESE: detuned, moving, dark ----------------
        add (make ("Classic Reese", Reese, UKG | PROG | MDT, "Two detuned saws over a sub, the 1988 Detroit original idea",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 18; e.sub = 0.5f; },
                   [] (Shape& s) { s.cutoff = 700; s.reso = 0.15f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.12f; s.width = 0.6f; }));
        add (make ("Wide Reese", Reese, PROG | UKG, "Four saws spread wide; the sub stays mono",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 4; e.uniDetune = 26; e.sub = 0.6f; e.drive = 0.2f; },
                   [] (Shape& s) { s.cutoff = 900; s.reso = 0.1f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.15f; s.width = 0.85f; }));
        add (make ("Pedal Reese", Reese, UKG | MDT, "Reese pushed through overdrive for mid-range bite",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 16; e.sub = 0.55f; e.drive = 0.55f; },
                   [] (Shape& s) { s.cutoff = 900; s.reso = 0.2f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.12f; s.width = 0.55f; }));
        add (make ("Dark Garage", Reese, UKG | MIAMI | MDT, "Sweeping speed-garage bass that drops into each note",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 20; e.sub = 0.7f; e.filterEnv = 2.0f; e.filterDecay = 0.9f; e.pitchEnv = 5; e.pitchDecay = 0.06f; },
                   [] (Shape& s) { s.cutoff = 220; s.reso = 0.35f; s.decay = 1.0f; s.sustain = 0.85f; s.release = 0.15f; s.width = 0.6f; s.glide = 90; }));
        add (make ("Sub Reese", Reese, MDT | TH, "Gentle detune, mostly sub",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 12; e.sub = 0.9f; e.filterEnv = 0.6f; e.filterDecay = 0.5f; },
                   [] (Shape& s) { s.cutoff = 350; s.reso = 0.2f; s.decay = 0.9f; s.sustain = 0.85f; s.width = 0.5f; }));
        add (make ("Square Reese", Reese, UKG | MB, "Detuned squares, hollow and moving",
                   [] (Engine& e) { e.osc1 = Square; e.unison = 2; e.uniDetune = 15; e.sub = 0.5f; e.drive = 0.3f; },
                   [] (Shape& s) { s.cutoff = 550; s.reso = 0.2f; s.decay = 1.0f; s.sustain = 0.85f; s.width = 0.6f; }));
        add (make ("Plucked Reese", Reese, TH | PROG, "Reese with a pluck envelope",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 20; e.sub = 0.5f; e.filterEnv = 2.5f; e.filterDecay = 0.15f; },
                   [] (Shape& s) { s.cutoff = 300; s.reso = 0.25f; s.decay = 0.35f; s.sustain = 0.2f; s.width = 0.7f; s.curve = 0.3f; }));

        // ---------------- ORGAN: drawbar house organ bass (1, 2, 3, 4, 6, 8) ----------------
        add (make ("Ninety Organ", OrganC, UKG | TH | LTH | FDH, "The 90s house/garage organ bass: weight plus a flutey 4' and 2', played staccato",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[2] = 0.35f; e.organ[3] = 0.55f; e.organ[4] = 0.35f; e.organ[5] = 0.45f;
                                    e.noise = 0.05f; e.filterDecay = 0.015f; e.sub = 0.3f; e.filterType = LP12; e.keytrack = 0.0f; },
                   [] (Shape& s) { s.cutoff = 3500; s.reso = 0.0f; s.attack = 0.001f; s.decay = 0.35f; s.sustain = 0.35f; s.release = 0.06f; }));
        add (make ("Garage Organ", OrganC, UKG | TH | LTH, "Rounder organ bass with a sub",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.6f; e.organ[2] = 0.35f; e.organ[3] = 0.3f; e.organ[5] = 0.2f; e.sub = 0.7f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 3000; s.reso = 0.0f; s.decay = 0.4f; s.sustain = 0.6f; s.release = 0.05f; }));
        add (make ("Organ Stab", OrganC, TH | LTH | FDH, "Short, bright organ hits",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.8f; e.organ[2] = 0.5f; e.organ[3] = 0.3f; e.organ[4] = 0.2f; e.sub = 0.5f;
                                    e.filterType = LP12; e.filterEnv = 1.0f; e.filterDecay = 0.08f; },
                   [] (Shape& s) { s.cutoff = 2200; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.4f; }));
        add (make ("Hollow Organ", OrganC, MDT | MB, "Fundamental and fifth only; hollow",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[2] = 0.6f; e.sub = 0.6f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 1800; s.decay = 0.5f; s.sustain = 0.4f; s.release = 0.05f; }));
        add (make ("Church Low", OrganC, PROG | AFRO, "Full drawbars, held",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 1.0f; e.organ[2] = 0.7f; e.organ[3] = 0.5f; e.organ[4] = 0.25f; e.sub = 0.8f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 2500; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.12f; s.attack = 0.006f; }));
        add (make ("Click Organ", OrganC, TH | UKG, "Organ with a key click",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.5f; e.organ[3] = 0.4f; e.organ[5] = 0.25f; e.noise = 0.05f; e.sub = 0.5f;
                                    e.filterType = LP12; e.filterEnv = 1.5f; e.filterDecay = 0.02f; },
                   [] (Shape& s) { s.cutoff = 2000; s.decay = 0.3f; s.sustain = 0.3f; s.release = 0.05f; }));
        add (make ("Soft Drawbar", OrganC, AFRO | FDH, "Two drawbars, gentle",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.3f; e.sub = 0.6f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 1400; s.decay = 0.6f; s.sustain = 0.7f; s.release = 0.08f; s.attack = 0.004f; }));

        // ---------------- KNOCK: log drums, 808s, percussive thump ----------------
        add (make ("Log Knock", Knock, AMA, "2:1 FM, index 9 falling to 1.2 in ~5 ms, exponential decay: the amapiano log drum, with glide",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 1.2f; e.fmEnv = 9.0f; e.filterDecay = 0.0045f; e.drive = 0.12f;
                                    e.filterType = LP12; e.keytrack = 0.0f; e.velToFilter = 0.0f; },
                   [] (Shape& s) { s.cutoff = 9000; s.reso = 0.0f; s.attack = 0.0005f; s.decay = 0.56f; s.sustain = 0.0f; s.release = 0.12f; s.curve = 1.0f; s.glide = 90; s.drive = 0.0f; }));
        add (make ("Deep Log", Knock, AMA | AFRO, "Softer, longer log drum for deep amapiano",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.9f; e.fmEnv = 7.0f; e.filterDecay = 0.006f; e.drive = 0.25f;
                                    e.filterType = LP12; e.keytrack = 0.0f; e.velToFilter = 0.0f; },
                   [] (Shape& s) { s.cutoff = 7000; s.reso = 0.0f; s.attack = 0.0005f; s.decay = 0.8f; s.sustain = 0.0f; s.release = 0.15f; s.curve = 0.8f; s.glide = 120; }));
        add (make ("Clunk Log", Knock, AMA, "1:1 FM with feedback: a harsher knock and thicker mids",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.5f; e.fmEnv = 6.0f; e.fmFeedback = 0.6f; e.filterDecay = 0.012f; e.drive = 0.5f;
                                    e.filterType = LP12; e.keytrack = 0.0f; e.velToFilter = 0.0f; },
                   [] (Shape& s) { s.cutoff = 8000; s.reso = 0.0f; s.attack = 0.0005f; s.decay = 0.45f; s.sustain = 0.0f; s.release = 0.1f; s.curve = 0.7f; s.glide = 90; }));
        add (make ("Bique Log", Knock, AMA | AFRO, "Log drum with long, swaying glides",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 1.1f; e.fmEnv = 8.0f; e.filterDecay = 0.005f; e.drive = 0.3f;
                                    e.filterType = LP12; e.keytrack = 0.0f; e.velToFilter = 0.0f; },
                   [] (Shape& s) { s.cutoff = 8000; s.reso = 0.0f; s.attack = 0.0005f; s.decay = 0.9f; s.sustain = 0.0f; s.release = 0.15f; s.curve = 0.8f; s.glide = 220; }));
        add (make ("808 Knock", Knock, MIAMI | TH | MB, "Short 808 with click, for kick-locked basslines",
                   [] (Engine& e) { e.osc1 = Sine; e.pitchEnv = 9; e.pitchDecay = 0.02f; e.noise = 0.03f; e.filterDecay = 0.01f; e.drive = 0.3f; e.filterType = LP12; e.keytrack = 0.0f; },
                   [] (Shape& s) { s.cutoff = 5000; s.decay = 0.25f; s.sustain = 0.0f; s.release = 0.06f; s.curve = 0.4f; }));
        add (make ("Knock Knock", Knock, TH | MB, "Sine and octave triangle with a pitch snap",
                   [] (Engine& e) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.4f; e.osc2Semi = 12; e.pitchEnv = 9; e.pitchDecay = 0.02f; e.noise = 0.03f; e.drive = 0.3f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 3000; s.decay = 0.18f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.6f; }));
        add (make ("Tom Bass", Knock, LTH | AFRO, "Pitched tom-like thump",
                   [] (Engine& e) { e.osc1 = Sine; e.pitchEnv = 12; e.pitchDecay = 0.04f; e.drive = 0.25f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 5000; s.decay = 0.35f; s.sustain = 0.0f; s.release = 0.06f; s.curve = 0.3f; }));
        add (make ("Body Hit", Knock, MDT | MB, "Triangle hit with a filter snap",
                   [] (Engine& e) { e.osc1 = Triangle; e.sub = 0.6f; e.pitchEnv = 4; e.pitchDecay = 0.01f; e.filterEnv = 2.0f; e.filterDecay = 0.03f; },
                   [] (Shape& s) { s.cutoff = 500; s.reso = 0.1f; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.7f; }));
        add (make ("Electro Knock", Knock, MIAMI | TH, "Driven sine and square with a deep pitch drop",
                   [] (Engine& e) { e.osc1 = Sine; e.osc2 = Square; e.osc2Level = 0.2f; e.pitchEnv = 14; e.pitchDecay = 0.025f; e.drive = 0.7f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 2500; s.decay = 0.3f; s.sustain = 0.1f; s.release = 0.08f; s.curve = 0.4f; }));

        // ---------------- FM: rubbery, glassy, digital bite ----------------
        add (make ("Garage FM", FM, UKG, "Sine carrier, modulator an octave below and slightly detuned, phase-mod envelope: the garage FM bass",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 0.4914f; e.fmIndex = 0.4f; e.fmEnv = 3.5f; e.filterEnv = 2.5f; e.filterDecay = 0.12f; e.drive = 0.2f; e.filterType = LP24; },
                   [] (Shape& s) { s.cutoff = 500; s.reso = 0.0f; s.decay = 0.45f; s.sustain = 0.3f; s.release = 0.2f; s.glide = 30; }));
        add (make ("Rubber Solid", FM, PROG | TH | FDH | UKG, "Two-operator FM with modulator feedback: the rubbery 4-op house bass",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 1.0f; e.fmEnv = 3.0f; e.fmFeedback = 0.9f; e.filterDecay = 0.18f; e.sub = 0.3f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 4000; s.decay = 0.5f; s.sustain = 0.3f; s.release = 0.1f; }));
        add (make ("Glass Bass", FM, PROG | TH, "Bright 1:1 FM with a sub",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 1.2f; e.fmEnv = 2.0f; e.filterDecay = 0.2f; e.sub = 0.4f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 5000; s.decay = 0.4f; s.sustain = 0.3f; s.release = 0.08f; }));
        add (make ("FM Growl", FM, UKG | TH, "Sub-octave FM growl",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 0.5f; e.fmIndex = 2.5f; e.fmEnv = 1.5f; e.filterDecay = 0.3f; e.drive = 0.4f; e.filterType = LP24; },
                   [] (Shape& s) { s.cutoff = 1500; s.reso = 0.2f; s.decay = 0.8f; s.sustain = 0.7f; }));
        add (make ("Bell Low", FM, AFRO | MDT, "Inharmonic bell tone in the low end",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 3.5f; e.fmIndex = 0.3f; e.fmEnv = 2.5f; e.filterDecay = 0.15f; e.sub = 0.6f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 6000; s.decay = 0.6f; s.sustain = 0.1f; s.release = 0.12f; }));
        add (make ("Digital Pluck", FM, TH | MB, "Fast FM pluck",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.5f; e.fmEnv = 4.0f; e.filterDecay = 0.05f; e.sub = 0.5f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 4000; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.5f; }));
        add (make ("Rubber FM", FM, FDH | LTH, "Bouncy FM with a small pitch knock",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.8f; e.fmEnv = 1.5f; e.fmFeedback = 0.3f; e.filterDecay = 0.1f; e.pitchEnv = 2; e.pitchDecay = 0.02f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 3000; s.decay = 0.35f; s.sustain = 0.25f; s.release = 0.06f; s.glide = 60; }));
        add (make ("Steel Wire", FM, PROG, "3:2 FM, metallic",
                   [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.5f; e.fmIndex = 1.8f; e.fmEnv = 1.0f; e.filterDecay = 0.25f; e.drive = 0.3f; e.filterType = LP24; },
                   [] (Shape& s) { s.cutoff = 2200; s.reso = 0.25f; s.decay = 0.6f; s.sustain = 0.5f; }));

        // ---------------- 5TH: root + fifth stacks ----------------
        add (make ("Power Fifth", Fifth, PROG | TH, "Saw root and fifth",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.7f; e.osc2Semi = 7; e.sub = 0.6f; e.filterEnv = 1.5f; e.filterDecay = 0.2f; },
                   [] (Shape& s) { s.cutoff = 500; s.reso = 0.2f; s.decay = 0.5f; s.sustain = 0.5f; }));
        add (make ("Fifth Pluck", Fifth, TH | MB, "Square fifths, plucked",
                   [] (Engine& e) { e.osc1 = Square; e.osc2 = Square; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.6f; e.filterEnv = 3.0f; e.filterDecay = 0.1f; },
                   [] (Shape& s) { s.cutoff = 300; s.reso = 0.25f; s.decay = 0.22f; s.sustain = 0.0f; s.curve = 0.4f; }));
        add (make ("Organ Fifth", Fifth, UKG | LTH, "Organ with a sine fifth",
                   [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.5f; e.osc2 = Sine; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.6f; e.filterType = LP12; },
                   [] (Shape& s) { s.cutoff = 2500; s.decay = 0.4f; s.sustain = 0.5f; }));
        add (make ("Dark Fifth", Fifth, MDT | AFRO, "Soft triangle fifths",
                   [] (Engine& e) { e.osc1 = Triangle; e.osc2 = Triangle; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.8f; e.filterEnv = 0.8f; e.filterDecay = 0.3f; },
                   [] (Shape& s) { s.cutoff = 600; s.decay = 0.8f; s.sustain = 0.7f; }));
        add (make ("Octave Fifth", Fifth, PROG | FDH, "Root and the fifth an octave up",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Semi = 19; e.sub = 0.7f; e.filterEnv = 2.0f; e.filterDecay = 0.15f; },
                   [] (Shape& s) { s.cutoff = 450; s.reso = 0.2f; s.decay = 0.3f; s.sustain = 0.2f; s.curve = 0.2f; }));
        add (make ("Detuned Fifth", Fifth, UKG | PROG, "Detuned saws with a detuned fifth",
                   [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 14; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Semi = 7; e.osc2Detune = 10; e.sub = 0.5f; },
                   [] (Shape& s) { s.cutoff = 650; s.reso = 0.15f; s.decay = 0.9f; s.sustain = 0.85f; s.width = 0.65f; }));

        // ---------------- RESO: resonant filter character ----------------
        add (make ("Wowp Funk", Reso, FDH | LTH, "Ladder saws at 32' and 16' with a resonant 'wowp' on every note: funk Minimoog style",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Semi = 12; e.osc2Detune = 3; e.filterType = Ladder; e.filterEnv = 2.6f; e.filterDecay = 0.18f; e.drift = 0.35f; },
                   [] (Shape& s) { s.cutoff = 280; s.reso = 0.7f; s.decay = 0.4f; s.sustain = 0.5f; s.release = 0.06f; s.glide = 30; }));
        add (make ("Ladder Funk", Reso, FDH | TH, "Smooth ladder bass, low cutoff, 32' + 16'",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Semi = 12; e.filterType = Ladder; e.filterEnv = 1.5f; e.filterDecay = 0.25f; e.drift = 0.25f; },
                   [] (Shape& s) { s.cutoff = 260; s.reso = 0.2f; s.decay = 0.5f; s.sustain = 0.6f; s.release = 0.07f; s.glide = 25; }));
        add (make ("Filter House", Reso, FDH | TH, "Compressed, filtered, slap-tipped: French touch. Pairs with a deep sidechain",
                   [] (Engine& e) { e.osc1 = Pulse; e.pulseWidth = 0.4f; e.osc2 = Saw; e.osc2Level = 0.4f; e.noise = 0.04f; e.filterEnv = 2.0f; e.filterDecay = 0.1f; e.drive = 0.3f; e.sub = 0.4f; },
                   [] (Shape& s) { s.cutoff = 500; s.reso = 0.5f; s.decay = 0.3f; s.sustain = 0.4f; s.release = 0.05f; }));
        add (make ("Reso Sweep", Reso, TH | PROG, "Slow resonant sweep",
                   [] (Engine& e) { e.osc1 = Saw; e.sub = 0.4f; e.filterEnv = 2.5f; e.filterDecay = 0.5f; },
                   [] (Shape& s) { s.cutoff = 250; s.reso = 0.8f; s.decay = 0.7f; s.sustain = 0.6f; }));
        add (make ("Wah Bass", Reso, FDH | LTH, "Band-pass wah, velocity-driven",
                   [] (Engine& e) { e.osc1 = Saw; e.filterType = BP; e.filterEnv = 2.0f; e.filterDecay = 0.2f; e.sub = 0.6f; e.velToFilter = 0.7f; },
                   [] (Shape& s) { s.cutoff = 400; s.reso = 0.6f; s.decay = 0.4f; s.sustain = 0.5f; }));
        add (make ("Ring Low", Reso, MDT | MB, "Ringing pulse resonance",
                   [] (Engine& e) { e.osc1 = Pulse; e.pulseWidth = 0.3f; e.sub = 0.7f; e.filterEnv = 1.0f; e.filterDecay = 0.1f; },
                   [] (Shape& s) { s.cutoff = 350; s.reso = 0.85f; s.decay = 0.3f; s.sustain = 0.2f; s.curve = 0.3f; }));
        add (make ("Talkbox Lo", Reso, FDH | TH, "Vocal-ish band-pass",
                   [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.5f; e.filterType = BP; e.filterEnv = 1.5f; e.filterDecay = 0.35f; e.sub = 0.5f; },
                   [] (Shape& s) { s.cutoff = 600; s.reso = 0.7f; s.decay = 0.6f; s.sustain = 0.6f; }));
        add (make ("Laser Pluck", Reso, PROG | TH, "Fast resonant zap",
                   [] (Engine& e) { e.osc1 = Saw; e.filterEnv = 4.0f; e.filterDecay = 0.08f; e.sub = 0.6f; },
                   [] (Shape& s) { s.cutoff = 200; s.reso = 0.9f; s.decay = 0.2f; s.sustain = 0.0f; s.curve = 0.5f; }));
        add (make ("Bubble Reso", Reso, AMA | AFRO, "Bubbling triangle resonance with glide",
                   [] (Engine& e) { e.osc1 = Triangle; e.filterEnv = 2.0f; e.filterDecay = 0.12f; e.sub = 0.6f; e.velToFilter = 0.6f; },
                   [] (Shape& s) { s.cutoff = 300; s.reso = 0.75f; s.decay = 0.3f; s.sustain = 0.1f; s.glide = 70; }));

        // level matching
        const auto& lv = levelTable();
        for (auto& p : v)
        {
            const auto it = lv.find (p.name);
            if (it != lv.end()) p.engine.gain *= it->second;
        }
        return v;
    }
}

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = build();
    return p;
}

const std::vector<std::string>& categoryNames()
{
    static const std::vector<std::string> v = { "Sustain", "Pluck", "Acid", "Reese", "Organ", "Knock", "FM", "5th", "Reso" };
    return v;
}

const std::vector<std::string>& genreNames()
{
    static const std::vector<std::string> v = { "Tech House", "Latin Tech House", "Minimal Deep Tech", "Minimal Bass",
                                                "Funk / Disco House", "UK Garage", "Amapiano", "Afro House",
                                                "Miami Bass", "Progressive House" };
    return v;
}
}
