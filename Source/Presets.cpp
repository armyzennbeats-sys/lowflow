// LOWFLOW factory sounds: all original, synthesised by LOWFLOW's own engine.
// Nine categories; each sound is tagged with the LOWROLL styles it suits.

#include "Presets.h"
#include <functional>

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

    Preset make (const char* name, int cat, uint32_t genres,
                 const std::function<void (Engine&)>& e, const std::function<void (Shape&)>& s)
    {
        Preset p { name, cat, genres, {}, {} };
        e (p.engine);
        s (p.shape);
        return p;
    }

    std::vector<Preset> build()
    {
        std::vector<Preset> v;

        // ---------------- SUSTAIN: held, round, sits under the kick ----------------
        v.push_back (make ("Deep Floor", Sustain, HOUSE | AFRO, [] (Engine& e) { e.osc1 = Saw; e.sub = 0.8f; e.filterEnv = 1.2f; e.filterDecay = 0.4f; },
                          [] (Shape& s) { s.cutoff = 380; s.reso = 0.15f; s.decay = 0.8f; s.sustain = 0.8f; s.release = 0.12f; }));
        v.push_back (make ("Velvet Sub", Sustain, HOUSE | UKG | AFRO, [] (Engine& e) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.35f; e.osc2Semi = 12; e.drive = 0.15f; },
                          [] (Shape& s) { s.cutoff = 900; s.reso = 0.05f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.15f; }));
        v.push_back (make ("Warm Square", Sustain, TH | MB | PROG, [] (Engine& e) { e.osc1 = Square; e.sub = 0.5f; e.filterEnv = 1.5f; e.filterDecay = 0.3f; e.drive = 0.2f; },
                          [] (Shape& s) { s.cutoff = 450; s.reso = 0.25f; s.decay = 0.6f; s.sustain = 0.7f; }));
        v.push_back (make ("808 Boom", Sustain, MIAMI | UKG, [] (Engine& e) { e.osc1 = Sine; e.pitchEnv = 12; e.pitchDecay = 0.035f; e.drive = 0.35f; e.filterType = LP12; e.keytrack = 0.0f; },
                          [] (Shape& s) { s.cutoff = 6000; s.reso = 0.0f; s.decay = 1.2f; s.sustain = 0.5f; s.release = 0.3f; s.curve = 0.3f; s.glide = 80; }));
        v.push_back (make ("Long Tail 808", Sustain, MIAMI, [] (Engine& e) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.2f; e.pitchEnv = 7; e.pitchDecay = 0.05f; e.drive = 0.6f; e.filterType = LP12; e.keytrack = 0.0f; },
                          [] (Shape& s) { s.cutoff = 3500; s.decay = 2.5f; s.sustain = 0.65f; s.release = 0.6f; s.glide = 120; }));
        v.push_back (make ("Dub Pressure", Sustain, MDT | AFRO | UKG, [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.5f; e.osc2Detune = 6; e.sub = 0.6f; e.filterEnv = 0.8f; e.filterDecay = 0.6f; },
                          [] (Shape& s) { s.cutoff = 300; s.reso = 0.3f; s.decay = 1.0f; s.sustain = 0.85f; s.release = 0.2f; s.glide = 70; }));

        // ---------------- PLUCK: short, punchy, groove-driven ----------------
        v.push_back (make ("Rubber Pluck", Pluck, TH | LTH | MB, [] (Engine& e) { e.osc1 = Saw; e.sub = 0.6f; e.filterEnv = 3.0f; e.filterDecay = 0.12f; },
                          [] (Shape& s) { s.cutoff = 260; s.reso = 0.3f; s.decay = 0.22f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.4f; }));
        v.push_back (make ("Tight Bounce", Pluck, TH | MB | PROG, [] (Engine& e) { e.osc1 = Square; e.pulseWidth = 0.35f; e.osc1 = Pulse; e.sub = 0.7f; e.filterEnv = 2.5f; e.filterDecay = 0.08f; },
                          [] (Shape& s) { s.cutoff = 320; s.reso = 0.2f; s.decay = 0.16f; s.sustain = 0.0f; s.release = 0.04f; s.curve = 0.6f; }));
        v.push_back (make ("Wooden Thump", Pluck, LTH | AFRO | MB, [] (Engine& e) { e.osc1 = Triangle; e.sub = 0.5f; e.pitchEnv = 5; e.pitchDecay = 0.015f; e.filterEnv = 2.0f; e.filterDecay = 0.06f; },
                          [] (Shape& s) { s.cutoff = 700; s.reso = 0.1f; s.decay = 0.18f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.5f; }));
        v.push_back (make ("Gum Drop", Pluck, TH | FDH, [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.6f; e.osc2Detune = 8; e.filterEnv = 3.5f; e.filterDecay = 0.15f; e.drive = 0.25f; },
                          [] (Shape& s) { s.cutoff = 220; s.reso = 0.45f; s.decay = 0.3f; s.sustain = 0.05f; s.release = 0.06f; s.curve = 0.2f; }));
        v.push_back (make ("Muted Finger", Pluck, FDH | UKG, [] (Engine& e) { e.osc1 = Triangle; e.osc2 = Saw; e.osc2Level = 0.25f; e.filterEnv = 1.8f; e.filterDecay = 0.1f; e.velToFilter = 0.6f; },
                          [] (Shape& s) { s.cutoff = 600; s.reso = 0.1f; s.decay = 0.35f; s.sustain = 0.1f; s.release = 0.06f; s.curve = 0.3f; s.mono = true; }));
        v.push_back (make ("Click Track", Pluck, MDT | MB, [] (Engine& e) { e.osc1 = Pulse; e.pulseWidth = 0.2f; e.sub = 0.8f; e.noise = 0.05f; e.filterEnv = 4.0f; e.filterDecay = 0.04f; },
                          [] (Shape& s) { s.cutoff = 240; s.reso = 0.15f; s.decay = 0.12f; s.sustain = 0.0f; s.release = 0.03f; s.curve = 0.8f; }));

        // ---------------- ACID: 303-style squelch, accent from velocity ----------------
        v.push_back (make ("Squelch Line", Acid, TH | PROG, [] (Engine& e) { e.osc1 = Saw; e.filterType = LP24; e.filterEnv = 3.5f; e.filterDecay = 0.18f; e.velToFilter = 0.8f; e.drive = 0.3f; },
                          [] (Shape& s) { s.cutoff = 300; s.reso = 0.75f; s.decay = 0.3f; s.sustain = 0.4f; s.release = 0.04f; s.glide = 60; }));
        v.push_back (make ("Square Acid", Acid, TH | MB, [] (Engine& e) { e.osc1 = Square; e.filterEnv = 3.0f; e.filterDecay = 0.15f; e.velToFilter = 0.8f; e.drive = 0.4f; },
                          [] (Shape& s) { s.cutoff = 350; s.reso = 0.7f; s.decay = 0.25f; s.sustain = 0.35f; s.release = 0.04f; s.glide = 55; }));
        v.push_back (make ("Rubber Acid", Acid, LTH | TH, [] (Engine& e) { e.osc1 = Saw; e.sub = 0.4f; e.filterEnv = 2.5f; e.filterDecay = 0.25f; e.velToFilter = 0.7f; e.drive = 0.2f; },
                          [] (Shape& s) { s.cutoff = 260; s.reso = 0.6f; s.decay = 0.35f; s.sustain = 0.5f; s.glide = 80; }));
        v.push_back (make ("Screamer", Acid, PROG, [] (Engine& e) { e.osc1 = Saw; e.filterEnv = 4.5f; e.filterDecay = 0.3f; e.velToFilter = 0.9f; e.drive = 0.7f; },
                          [] (Shape& s) { s.cutoff = 420; s.reso = 0.85f; s.decay = 0.4f; s.sustain = 0.45f; s.glide = 50; }));
        v.push_back (make ("Low Acid", Acid, MDT | MB, [] (Engine& e) { e.osc1 = Saw; e.sub = 0.7f; e.filterEnv = 2.0f; e.filterDecay = 0.12f; e.velToFilter = 0.6f; },
                          [] (Shape& s) { s.cutoff = 200; s.reso = 0.65f; s.decay = 0.2f; s.sustain = 0.3f; s.glide = 70; }));
        v.push_back (make ("Melted Acid", Acid, TH | AFRO, [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.4f; e.osc2Detune = -7; e.filterEnv = 3.0f; e.filterDecay = 0.4f; e.velToFilter = 0.5f; e.drive = 0.5f; },
                          [] (Shape& s) { s.cutoff = 280; s.reso = 0.7f; s.decay = 0.5f; s.sustain = 0.5f; s.glide = 90; }));

        // ---------------- REESE: detuned, moving, dark ----------------
        v.push_back (make ("Classic Reese", Reese, UKG | PROG | MDT, [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 18; e.sub = 0.5f; },
                          [] (Shape& s) { s.cutoff = 700; s.reso = 0.15f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.12f; s.width = 0.6f; }));
        v.push_back (make ("Wide Reese", Reese, PROG | UKG, [] (Engine& e) { e.osc1 = Saw; e.unison = 4; e.uniDetune = 26; e.sub = 0.6f; e.drive = 0.2f; },
                          [] (Shape& s) { s.cutoff = 900; s.reso = 0.1f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.15f; s.width = 0.85f; }));
        v.push_back (make ("Growl Reese", Reese, UKG | MDT, [] (Engine& e) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 22; e.sub = 0.5f; e.drive = 0.6f; e.filterType = BP; },
                          [] (Shape& s) { s.cutoff = 600; s.reso = 0.4f; s.decay = 1.0f; s.sustain = 0.9f; s.width = 0.6f; }));
        v.push_back (make ("Sub Reese", Reese, MDT | TH, [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 12; e.sub = 0.9f; e.filterEnv = 0.6f; e.filterDecay = 0.5f; },
                          [] (Shape& s) { s.cutoff = 350; s.reso = 0.2f; s.decay = 0.9f; s.sustain = 0.85f; s.width = 0.5f; }));
        v.push_back (make ("Square Reese", Reese, UKG | MB, [] (Engine& e) { e.osc1 = Square; e.unison = 2; e.uniDetune = 15; e.sub = 0.5f; e.drive = 0.3f; },
                          [] (Shape& s) { s.cutoff = 550; s.reso = 0.2f; s.decay = 1.0f; s.sustain = 0.85f; s.width = 0.6f; }));
        v.push_back (make ("Plucked Reese", Reese, TH | PROG, [] (Engine& e) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 20; e.sub = 0.5f; e.filterEnv = 2.5f; e.filterDecay = 0.15f; },
                          [] (Shape& s) { s.cutoff = 300; s.reso = 0.25f; s.decay = 0.35f; s.sustain = 0.2f; s.width = 0.7f; s.curve = 0.3f; }));

        // ---------------- ORGAN: drawbar house organ bass ----------------
        v.push_back (make ("Garage Organ", OrganC, UKG | TH | LTH, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.6f; e.organ[2] = 0.35f; e.sub = 0.7f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 3000; s.reso = 0.0f; s.decay = 0.4f; s.sustain = 0.6f; s.release = 0.05f; s.mono = true; }));
        v.push_back (make ("Organ Stab", OrganC, TH | LTH | FDH, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.8f; e.organ[2] = 0.5f; e.organ[3] = 0.3f; e.sub = 0.5f; e.filterType = LP12; e.filterEnv = 1.0f; e.filterDecay = 0.08f; },
                          [] (Shape& s) { s.cutoff = 2200; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.4f; }));
        v.push_back (make ("Hollow Organ", OrganC, MDT | MB, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[2] = 0.6f; e.sub = 0.6f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 1800; s.decay = 0.5f; s.sustain = 0.4f; s.release = 0.05f; }));
        v.push_back (make ("Church Low", OrganC, PROG | AFRO, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 1.0f; e.organ[2] = 0.7f; e.organ[3] = 0.5f; e.sub = 0.8f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 2500; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.12f; s.attack = 0.006f; }));
        v.push_back (make ("Click Organ", OrganC, TH | UKG, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.5f; e.organ[3] = 0.4f; e.noise = 0.04f; e.sub = 0.5f; e.filterType = LP12; e.filterEnv = 1.5f; e.filterDecay = 0.02f; },
                          [] (Shape& s) { s.cutoff = 2000; s.decay = 0.3f; s.sustain = 0.3f; s.release = 0.05f; }));
        v.push_back (make ("Soft Drawbar", OrganC, AFRO | FDH, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.3f; e.sub = 0.6f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 1400; s.decay = 0.6f; s.sustain = 0.7f; s.release = 0.08f; s.attack = 0.004f; }));

        // ---------------- KNOCK: percussive thump, pitch snap, log drums ----------------
        v.push_back (make ("Log Drum", Knock, AMA, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.35f; e.fmEnv = 2.6f; e.filterDecay = 0.06f; e.pitchEnv = 5; e.pitchDecay = 0.012f; e.drive = 0.4f; e.filterType = LP12; e.keytrack = 0.0f; },
                          [] (Shape& s) { s.cutoff = 6000; s.decay = 0.45f; s.sustain = 0.15f; s.release = 0.1f; s.curve = 0.3f; s.glide = 90; }));
        v.push_back (make ("Deep Log", Knock, AMA | AFRO, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.2f; e.fmEnv = 1.8f; e.filterDecay = 0.08f; e.pitchEnv = 7; e.pitchDecay = 0.02f; e.drive = 0.3f; e.filterType = LP12; e.keytrack = 0.0f; },
                          [] (Shape& s) { s.cutoff = 4000; s.decay = 0.7f; s.sustain = 0.25f; s.release = 0.15f; s.glide = 120; }));
        v.push_back (make ("Knock Knock", Knock, TH | MB, [] (Engine& e) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.4f; e.osc2Semi = 12; e.pitchEnv = 9; e.pitchDecay = 0.02f; e.noise = 0.03f; e.drive = 0.3f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 3000; s.decay = 0.18f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.6f; }));
        v.push_back (make ("Tom Bass", Knock, LTH | AFRO, [] (Engine& e) { e.osc1 = Sine; e.pitchEnv = 12; e.pitchDecay = 0.04f; e.drive = 0.25f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 5000; s.decay = 0.35f; s.sustain = 0.0f; s.release = 0.06f; s.curve = 0.3f; }));
        v.push_back (make ("Body Hit", Knock, MDT | MB, [] (Engine& e) { e.osc1 = Triangle; e.sub = 0.6f; e.pitchEnv = 4; e.pitchDecay = 0.01f; e.filterEnv = 2.0f; e.filterDecay = 0.03f; },
                          [] (Shape& s) { s.cutoff = 500; s.reso = 0.1f; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.7f; }));
        v.push_back (make ("Electro Knock", Knock, MIAMI | TH, [] (Engine& e) { e.osc1 = Sine; e.osc2 = Square; e.osc2Level = 0.2f; e.pitchEnv = 14; e.pitchDecay = 0.025f; e.drive = 0.7f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 2500; s.decay = 0.3f; s.sustain = 0.1f; s.release = 0.08f; s.curve = 0.4f; }));

        // ---------------- FM: metallic, glassy, digital bite ----------------
        v.push_back (make ("Glass Bass", FM, PROG | TH, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 1.2f; e.fmEnv = 2.0f; e.filterDecay = 0.2f; e.sub = 0.4f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 5000; s.decay = 0.4f; s.sustain = 0.3f; s.release = 0.08f; }));
        v.push_back (make ("FM Growl", FM, UKG | TH, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 0.5f; e.fmIndex = 2.5f; e.fmEnv = 1.5f; e.filterDecay = 0.3f; e.drive = 0.4f; e.filterType = LP24; },
                          [] (Shape& s) { s.cutoff = 1500; s.reso = 0.2f; s.decay = 0.8f; s.sustain = 0.7f; }));
        v.push_back (make ("Bell Low", FM, AFRO | MDT, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 3.5f; e.fmIndex = 0.3f; e.fmEnv = 2.5f; e.filterDecay = 0.15f; e.sub = 0.6f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 6000; s.decay = 0.6f; s.sustain = 0.1f; s.release = 0.12f; }));
        v.push_back (make ("Digital Pluck", FM, TH | MB, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.5f; e.fmEnv = 4.0f; e.filterDecay = 0.05f; e.sub = 0.5f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 4000; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.05f; s.curve = 0.5f; }));
        v.push_back (make ("Rubber FM", FM, FDH | LTH, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.8f; e.fmEnv = 1.5f; e.filterDecay = 0.1f; e.pitchEnv = 2; e.pitchDecay = 0.02f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 3000; s.decay = 0.35f; s.sustain = 0.25f; s.release = 0.06f; s.glide = 60; }));
        v.push_back (make ("Steel Wire", FM, PROG, [] (Engine& e) { e.osc1 = Sine; e.fmRatio = 1.5f; e.fmIndex = 1.8f; e.fmEnv = 1.0f; e.filterDecay = 0.25f; e.drive = 0.3f; e.filterType = LP24; },
                          [] (Shape& s) { s.cutoff = 2200; s.reso = 0.25f; s.decay = 0.6f; s.sustain = 0.5f; }));

        // ---------------- 5TH: root + fifth stacks ----------------
        v.push_back (make ("Power Fifth", Fifth, PROG | TH, [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.7f; e.osc2Semi = 7; e.sub = 0.6f; e.filterEnv = 1.5f; e.filterDecay = 0.2f; },
                          [] (Shape& s) { s.cutoff = 500; s.reso = 0.2f; s.decay = 0.5f; s.sustain = 0.5f; }));
        v.push_back (make ("Fifth Pluck", Fifth, TH | MB, [] (Engine& e) { e.osc1 = Square; e.osc2 = Square; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.6f; e.filterEnv = 3.0f; e.filterDecay = 0.1f; },
                          [] (Shape& s) { s.cutoff = 300; s.reso = 0.25f; s.decay = 0.22f; s.sustain = 0.0f; s.curve = 0.4f; }));
        v.push_back (make ("Organ Fifth", Fifth, UKG | LTH, [] (Engine& e) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.5f; e.osc2 = Sine; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.6f; e.filterType = LP12; },
                          [] (Shape& s) { s.cutoff = 2500; s.decay = 0.4f; s.sustain = 0.5f; }));
        v.push_back (make ("Dark Fifth", Fifth, MDT | AFRO, [] (Engine& e) { e.osc1 = Triangle; e.osc2 = Triangle; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.8f; e.filterEnv = 0.8f; e.filterDecay = 0.3f; },
                          [] (Shape& s) { s.cutoff = 600; s.decay = 0.8f; s.sustain = 0.7f; }));
        v.push_back (make ("Octave Fifth", Fifth, PROG | FDH, [] (Engine& e) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Semi = 19; e.sub = 0.7f; e.filterEnv = 2.0f; e.filterDecay = 0.15f; },
                          [] (Shape& s) { s.cutoff = 450; s.reso = 0.2f; s.decay = 0.3f; s.sustain = 0.2f; s.curve = 0.2f; }));
        v.push_back (make ("Detuned Fifth", Fifth, UKG | PROG, [] (Engine& e) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 14; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Semi = 7; e.osc2Detune = 10; e.sub = 0.5f; },
                          [] (Shape& s) { s.cutoff = 650; s.reso = 0.15f; s.decay = 0.9f; s.sustain = 0.85f; s.width = 0.65f; }));

        // ---------------- RESO: resonant filter character ----------------
        v.push_back (make ("Reso Sweep", Reso, TH | PROG, [] (Engine& e) { e.osc1 = Saw; e.sub = 0.4f; e.filterEnv = 2.5f; e.filterDecay = 0.5f; },
                          [] (Shape& s) { s.cutoff = 250; s.reso = 0.8f; s.decay = 0.7f; s.sustain = 0.6f; }));
        v.push_back (make ("Wah Bass", Reso, FDH | LTH, [] (Engine& e) { e.osc1 = Saw; e.filterType = BP; e.filterEnv = 2.0f; e.filterDecay = 0.2f; e.sub = 0.6f; e.velToFilter = 0.7f; },
                          [] (Shape& s) { s.cutoff = 400; s.reso = 0.6f; s.decay = 0.4f; s.sustain = 0.5f; }));
        v.push_back (make ("Ring Low", Reso, MDT | MB, [] (Engine& e) { e.osc1 = Pulse; e.pulseWidth = 0.3f; e.sub = 0.7f; e.filterEnv = 1.0f; e.filterDecay = 0.1f; },
                          [] (Shape& s) { s.cutoff = 350; s.reso = 0.85f; s.decay = 0.3f; s.sustain = 0.2f; s.curve = 0.3f; }));
        v.push_back (make ("Talkbox Lo", Reso, FDH | TH, [] (Engine& e) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.5f; e.filterType = BP; e.filterEnv = 1.5f; e.filterDecay = 0.35f; e.sub = 0.5f; },
                          [] (Shape& s) { s.cutoff = 600; s.reso = 0.7f; s.decay = 0.6f; s.sustain = 0.6f; }));
        v.push_back (make ("Laser Pluck", Reso, PROG | TH, [] (Engine& e) { e.osc1 = Saw; e.filterEnv = 4.0f; e.filterDecay = 0.08f; e.sub = 0.6f; },
                          [] (Shape& s) { s.cutoff = 200; s.reso = 0.9f; s.decay = 0.2f; s.sustain = 0.0f; s.curve = 0.5f; }));
        v.push_back (make ("Bubble Reso", Reso, AMA | AFRO, [] (Engine& e) { e.osc1 = Triangle; e.filterEnv = 2.0f; e.filterDecay = 0.12f; e.sub = 0.6f; e.velToFilter = 0.6f; },
                          [] (Shape& s) { s.cutoff = 300; s.reso = 0.75f; s.decay = 0.3f; s.sustain = 0.1f; s.glide = 70; }));
        // Level matching (measured offline on a test bassline so every sound plays at a similar loudness)
        static const float levels[] = { 0.955f, 0.933f, 0.923f, 0.851f, 0.733f, 1.148f, 1.641f, 1.66f, 1.95f, 1.23f, 1.585f, 2.042f, 1.0f, 0.891f, 1.072f, 0.944f, 1.148f, 0.874f, 1.429f, 1.148f, 1.25f, 1.035f, 1.072f, 1.549f, 1.148f, 1.82f, 1.288f, 0.861f, 1.462f, 1.303f, 1.0f, 0.813f, 1.698f, 1.216f, 1.698f, 1.072f, 1.023f, 0.902f, 0.966f, 1.585f, 1.531f, 0.955f, 0.966f, 1.202f, 1.059f, 0.851f, 1.122f, 1.318f, 0.714f, 1.2f, 0.851f, 1.698f, 0.882f, 1.202f };
        for (size_t i = 0; i < v.size() && i < sizeof (levels) / sizeof (levels[0]); ++i)
            v[i].engine.gain *= levels[i];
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
