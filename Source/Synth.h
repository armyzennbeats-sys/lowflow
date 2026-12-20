#pragma once
// LOWFLOW synth engine: plain C++, no JUCE, so it can be tested on its own.
#include "Presets.h"
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace lowflow
{
    constexpr double kPi = 3.14159265358979323846;

    struct Controls // the knobs, read once per block
    {
        float cutoff = 1200, reso = 0.2f, contour = 1.0f;
        float attack = 0.002f, decay = 0.3f, sustain = 0.6f, release = 0.08f, curve = 0.0f;
        float glideMs = 40, width = 0.5f;
        float drive = 0.0f;       // added to the sound's own drive
        float accent = 0.25f;     // 303-style accent depth for notes at velocity >= 100
        float velSens = 0.45f;    // how much velocity changes the level
        float wheel = 0.0f;       // mod wheel: opens the filter up to 3 octaves
        int   floorNote = 0;      // fold notes below this MIDI note up an octave (0 = off)
        bool  analog = false;     // free-running oscillator phase instead of a locked restart
        bool  mono = true, legato = true;
        float pitchBend = 0.0f;   // semitones
    };

    constexpr float kAccentVelocity = 100.0f / 127.0f;

    inline int foldNote (int note, int floorNote)
    {
        if (floorNote <= 0) return note;
        while (note < floorNote) note += 12;
        return note;
    }

    class Voice
    {
    public:
        void prepare (double sampleRate) { sr = sampleRate; reset(); }

        void reset()
        {
            stage = Stage::Idle;
            amp = 0; fenv = 0; penv = 0; aenv = 0; accSm = 0;
            for (auto& p : uniPhase) p = 0;
            ph2 = phSub = phMod = 0; fb1 = fb2 = 0;
            for (auto& s : filt) s = {};
            for (auto& l : ladder) l = {};
            note = -1;
        }

        bool active() const { return stage != Stage::Idle; }
        int  currentNote() const { return note; }
        bool isAccented() const { return accented; }
        uint64_t age = 0;

        // midiNote is the key (for note-off matching); pitchNote is what sounds (after the floor fold)
        void start (int midiNote, int pitchNote, float velocity, bool glideFromCurrent, bool retrigger,
                    const Engine& e, const Controls& c)
        {
            const double target = pitchNote;
            if (! glideFromCurrent || note < 0 || stage == Stage::Idle)
                notePos = target;
            noteTarget = target;
            note = midiNote;
            if (retrigger || stage == Stage::Idle || stage == Stage::Release)
            {
                vel = velocity;
                if (stage == Stage::Idle)
                {
                    // the filters stopped running when the last note died; clear what they were holding
                    for (auto& st : filt) st = {};
                    for (auto& l : ladder) l = {};
                    accSm = 0;
                }
                if (amp < 0.02) restartPhases (e, c.analog);
                accented = velocity >= kAccentVelocity - 1.0e-4f && c.accent > 0.001f;
                if (accented) aenv = c.accent;
                stage = Stage::Attack;
                stageTime = 0;
                fenv = 1.0;
                penv = 1.0;
                if (e.drift > 0.0f)
                {
                    driftSemis = (rand01() - 0.5) * 2.0 * e.drift * 0.07;  // up to +/-7 cents
                    driftCut   = std::pow (2.0, (rand01() - 0.5) * 2.0 * e.drift * 0.15);
                }
                else { driftSemis = 0; driftCut = 1; }
            }
        }

        void stop()
        {
            if (stage != Stage::Idle) { stage = Stage::Release; }
        }

        void kill() { stage = Stage::Idle; amp = 0; note = -1; }

        // Adds this voice's stereo output into L/R
        void render (float* L, float* R, int n, const Engine& e, const Controls& c)
        {
            if (stage == Stage::Idle) return;

            const double attackInc = 1.0 / std::max (0.0005, (double) c.attack * sr);
            const double decayTime = std::max (0.005, (double) c.decay);
            const double relCoef   = std::exp (std::log (0.001) / (std::max (0.005, (double) c.release) * sr));
            const double sustain   = std::clamp ((double) c.sustain, 0.0, 1.0);
            const double curvePow  = std::pow (2.0, (double) c.curve * 2.5);       // >1 = punchier decay
            // accent shortens the filter decay to ~200 ms, like the 303
            const double fDecay    = accented ? std::min ((double) e.filterDecay, 0.2) : (double) e.filterDecay;
            const double fenvCoef  = std::exp (-1.0 / (std::max (0.002, fDecay) * sr));
            const double penvCoef  = std::exp (-1.0 / (std::max (0.002f, e.pitchDecay) * sr));
            const double glideCoef = std::exp (-1.0 / (std::max (1.0f, c.glideMs) * 0.001 * 0.35 * sr));
            const double reso      = std::clamp ((double) c.reso, 0.0, 1.0);
            const double aenvCoef  = std::exp (-1.0 / (0.2 * sr));
            const double accK      = 1.0 - std::exp (-1.0 / ((0.015 + 0.06 * reso) * sr)); // accent RC; slower with reso, so repeats stack
            const int    uni       = std::clamp (e.unison, 1, 8);
            const double velAmt    = 1.0 - std::clamp ((double) c.velSens, 0.0, 1.0) * (1.0 - vel);
            const double velFilt   = 1.0 + e.velToFilter * (vel - 0.6) * 1.5;
            const double k         = 2.0 - 1.96 * reso * (e.filterType == LP24 ? 0.92 : 1.0);
            const double driveTot  = std::clamp ((double) e.drive + c.drive, 0.0, 1.5);
            const double driveAmt  = 1.0 + driveTot * 6.0;
            const double driveNorm = driveTot > 0.001 ? 1.0 / std::tanh (driveAmt * 0.6) : 1.0;
            const double spread    = std::clamp ((double) c.width * 2.0, 0.0, 1.0);
            const bool   stereo    = uni > 1;
            const double wheelMul  = std::pow (2.0, 3.0 * std::clamp ((double) c.wheel, 0.0, 1.0));
            const double subRate   = e.subOctave >= 2 ? 0.25 : 0.5;
            const bool   isLadder  = e.filterType == Ladder || e.filterType == Diode;
            const double ladderK   = e.filterType == Diode ? reso * 3.3 : reso * 3.85;

            for (int i = 0; i < n; ++i)
            {
                // ---- envelopes
                switch (stage)
                {
                    case Stage::Attack:
                        amp += attackInc;
                        if (amp >= 1.0) { amp = 1.0; stage = Stage::Decay; stageTime = 0; }
                        break;
                    case Stage::Decay:
                    {
                        stageTime += 1.0 / sr;
                        const double x = std::min (1.0, stageTime / decayTime);
                        amp = sustain + (1.0 - sustain) * std::pow (1.0 - x, curvePow);
                        if (x >= 1.0) stage = Stage::Sustain;
                        break;
                    }
                    case Stage::Sustain: amp = sustain; break;
                    case Stage::Release:
                        amp *= relCoef;
                        if (amp < 1.0e-4) { kill(); return; }
                        break;
                    case Stage::Idle: return;
                }
                fenv *= fenvCoef;
                penv *= penvCoef;
                aenv *= aenvCoef;
                accSm += accK * (aenv - accSm);
                notePos = noteTarget + (notePos - noteTarget) * glideCoef;

                const double pitch = notePos + c.pitchBend + e.pitchEnv * penv + driftSemis;
                const double freq = 440.0 * std::pow (2.0, (pitch - 69.0) / 12.0);
                const double dt = std::min (0.45, freq / sr);

                // ---- oscillators
                double outL = 0, outR = 0;
                if (e.osc1 != Off && e.osc1Level > 0)
                {
                    if (e.osc1 == Sine && e.fmRatio > 0)
                    {
                        const double index = e.fmIndex + e.fmEnv * fenv;
                        const double m = std::sin (2.0 * kPi * phMod + e.fmFeedback * 0.5 * (fb1 + fb2));
                        fb2 = fb1; fb1 = m;
                        const double s = std::sin (2.0 * kPi * uniPhase[0] + m * index) * e.osc1Level;
                        outL += s; outR += s;
                        phMod += std::min (0.45, dt * e.fmRatio); phMod -= std::floor (phMod);
                        uniPhase[0] += dt; uniPhase[0] -= std::floor (uniPhase[0]);
                    }
                    else if (e.osc1 == Organ)
                    {
                        const double p = 2.0 * kPi * uniPhase[0];
                        static constexpr double harm[6] = { 1, 2, 3, 4, 6, 8 };
                        double s = 0;
                        for (int h = 0; h < 6; ++h)
                            if (e.organ[h] > 0 && dt * harm[h] < 0.45)
                                s += e.organ[h] * std::sin (p * harm[h]);
                        s *= 0.55 * e.osc1Level;
                        outL += s; outR += s;
                        uniPhase[0] += dt; uniPhase[0] -= std::floor (uniPhase[0]);
                    }
                    else
                    {
                        const double norm = e.osc1Level / std::sqrt ((double) uni);
                        for (int u = 0; u < uni; ++u)
                        {
                            const double pos = uni > 1 ? (double) u / (uni - 1) * 2.0 - 1.0 : 0.0;
                            const double udt = std::min (0.45, dt * std::pow (2.0, pos * e.uniDetune / 1200.0));
                            const double s = wave (e.osc1, uniPhase[(size_t) u], udt, e.pulseWidth) * norm;
                            const double pan = pos * spread;
                            outL += s * (1.0 - std::max (0.0, pan));
                            outR += s * (1.0 + std::min (0.0, pan));
                            uniPhase[(size_t) u] += udt; uniPhase[(size_t) u] -= std::floor (uniPhase[(size_t) u]);
                        }
                    }
                }
                if (e.osc2 != Off && e.osc2Level > 0)
                {
                    const double dt2 = std::min (0.45, dt * std::pow (2.0, (e.osc2Semi + e.osc2Detune / 100.0) / 12.0));
                    const double s = e.osc2 == Organ ? std::sin (2.0 * kPi * ph2) * e.osc2Level
                                                     : wave (e.osc2, ph2, dt2, e.pulseWidth) * e.osc2Level;
                    outL += s; outR += s;
                    ph2 += dt2; ph2 -= std::floor (ph2);
                }
                if (e.sub > 0)
                {
                    const double s = std::sin (2.0 * kPi * phSub) * e.sub;
                    outL += s; outR += s;
                    phSub += dt * subRate; phSub -= std::floor (phSub);
                }
                if (e.noise > 0)
                {
                    rng = rng * 1664525u + 1013904223u;
                    const double nz = ((double) (rng >> 8) / 8388608.0 - 1.0) * e.noise * (0.3 + 0.7 * fenv);
                    outL += nz; outR += nz;
                }

                // ---- drive and filter
                if (driveTot > 0.001)
                {
                    outL = std::tanh (outL * driveAmt * 0.6) * driveNorm;
                    outR = stereo ? std::tanh (outR * driveAmt * 0.6) * driveNorm : outL;
                }

                double fc = c.cutoff * driftCut * wheelMul
                          * std::pow (2.0, c.contour * e.filterEnv * fenv * velFilt + accSm * 3.5)
                          * std::pow (2.0, e.keytrack * (notePos - 48.0) / 12.0);
                fc = std::clamp (fc, 20.0, sr * (isLadder ? 0.42 : 0.45));
                const double g = std::tan (kPi * fc / sr);
                if (isLadder)
                {
                    outL = ladderSample (0, outL, g, ladderK, e.filterType == Diode);
                    outR = stereo ? ladderSample (1, outR, g, ladderK, e.filterType == Diode) : outL;
                }
                else
                {
                    outL = filterSample (0, outL, g, k, e.filterType);
                    outR = stereo ? filterSample (1, outR, g, k, e.filterType) : outL;
                }

                const double a = amp * velAmt * (1.0 + 0.5 * accSm) * e.gain * 0.35;
                L[i] += (float) (outL * a);
                R[i] += (float) (outR * a);
            }
        }

    private:
        enum class Stage { Idle, Attack, Decay, Sustain, Release };
        struct SVF { double ic1 = 0, ic2 = 0, ic3 = 0, ic4 = 0; };
        struct LadderState { double s[4] = { 0, 0, 0, 0 }; };

        double rand01()
        {
            rng = rng * 1664525u + 1013904223u;
            return (double) (rng >> 8) / 16777216.0;
        }

        // Locked: every oscillator restarts from the same point, so the low end and the kick line up the
        // same way on every note. Analog: free-running, slightly different each time.
        void restartPhases (const Engine& e, bool analog)
        {
            if (analog)
            {
                for (auto& p : uniPhase) p = rand01();
                ph2 = rand01(); phSub = rand01(); phMod = rand01();
            }
            else
            {
                for (int i = 0; i < 8; ++i)
                    uniPhase[(size_t) i] = i == 0 ? 0.0 : (double) (((unsigned) i * 2654435761u) % 1000u) / 1000.0;
                ph2 = 0; phSub = 0; phMod = 0.5;  // modulator starts inverted: matches true FM (integrated) phase
            }
            fb1 = fb2 = 0;
            (void) e;
        }

        static double polyBlep (double t, double dt)
        {
            if (t < dt)       { t /= dt; return t + t - t * t - 1.0; }
            if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
            return 0.0;
        }

        static double wave (int w, double ph, double dt, float pw)
        {
            switch (w)
            {
                case Sine:     return std::sin (2.0 * kPi * ph);
                case Triangle: return 4.0 * std::abs (ph - 0.5) - 1.0;
                case Square:
                {
                    double s = ph < 0.5 ? 1.0 : -1.0;
                    s += polyBlep (ph, dt);
                    s -= polyBlep (std::fmod (ph + 0.5, 1.0), dt);
                    return s * 0.75;
                }
                case Pulse:
                {
                    const double w2 = std::clamp ((double) pw, 0.05, 0.95);
                    double s = ph < w2 ? 1.0 : -1.0;
                    s += polyBlep (ph, dt);
                    s -= polyBlep (std::fmod (ph + 1.0 - w2, 1.0), dt);
                    return s * 0.75;
                }
                case Saw:
                default:       return (2.0 * ph - 1.0) - polyBlep (ph, dt);
            }
        }

        double filterSample (int ch, double x, double g, double k, int type)
        {
            auto& s = filt[(size_t) ch];
            auto stage1 = [&] (double in, double& ic1, double& ic2, double& lp, double& bp, double& hp)
            {
                const double a1 = 1.0 / (1.0 + g * (g + k));
                const double a2 = g * a1, a3 = g * a2;
                const double v3 = in - ic2;
                const double v1 = a1 * ic1 + a2 * v3;
                const double v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0 * v1 - ic1;
                ic2 = 2.0 * v2 - ic2;
                lp = v2; bp = v1; hp = in - k * v1 - v2;
            };
            double lp, bp, hp;
            stage1 (x, s.ic1, s.ic2, lp, bp, hp);
            switch (type)
            {
                case LP12: return lp;
                case BP:   return bp * 1.6;
                case HP:   return hp;
                case LP24:
                default:
                {
                    double lp2, bp2, hp2;
                    stage1 (lp, s.ic3, s.ic4, lp2, bp2, hp2);
                    return lp2;
                }
            }
        }

        // Zero-delay-feedback 4-pole ladder with a saturating input stage. The feedback loop is solved
        // exactly for the linear part, then the input is shaped, so it stays stable at any cutoff.
        double ladderSample (int ch, double x, double g, double kfb, bool diode)
        {
            auto& st = ladder[(size_t) ch].s;
            const double G = g / (1.0 + g), oneMinusG = 1.0 - G;
            const double G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            const double S = oneMinusG * (G3 * st[0] + G2 * st[1] + G * st[2] + st[3]);
            const double y4lin = (G4 * x + S) / (1.0 + kfb * G4);
            double u = x - kfb * y4lin;
            // the input stage saturates, but only on big signals, so the resonance survives normal levels
            if (diode)
                u = (std::tanh (u * 0.45 + 0.06) - std::tanh (0.06)) / 0.45;  // softer knee, slightly asymmetric
            else
                u = std::tanh (u * 0.35) / 0.35;
            double y = u;
            for (int i = 0; i < 4; ++i)
            {
                const double v = (y - st[i]) * G;
                const double out = v + st[i];
                st[i] = out + v;
                y = out;
            }
            // the ladder loses low end as resonance rises; give some of it back so the sound stays usable
            return y * (1.0 + kfb * (diode ? 0.45 : 0.3));
        }

        double sr = 44100;
        Stage stage = Stage::Idle;
        double stageTime = 0, amp = 0, fenv = 0, penv = 0, aenv = 0, accSm = 0;
        double notePos = 48, noteTarget = 48;
        double driftSemis = 0, driftCut = 1;
        float vel = 0.8f;
        bool accented = false;
        int note = -1;
        std::array<double, 8> uniPhase {};
        double ph2 = 0, phSub = 0, phMod = 0, fb1 = 0, fb2 = 0;
        std::array<SVF, 2> filt {};
        std::array<LadderState, 2> ladder {};
        uint32_t rng = 22222;
    };

    // Voice manager: mono (with legato + glide on overlapping notes) or 8-voice poly
    class Synth
    {
    public:
        static constexpr int numVoices = 8;

        void prepare (double sampleRate)
        {
            for (auto& v : voices) v.prepare (sampleRate);
            held.fill (-1); numHeld = 0;
        }

        void noteOn (int note, float velocity, const Engine& e, const Controls& c)
        {
            if (c.mono)
            {
                const bool overlapping = numHeld > 0 && voices[0].active();
                pushHeld (note);
                // glide only when notes overlap (rolling slides), retrigger unless legato
                voices[0].start (note, foldNote (note, c.floorNote), velocity, overlapping, ! (overlapping && c.legato), e, c);
                lastVel = velocity;
            }
            else
            {
                Voice* best = nullptr;
                for (auto& v : voices) if (! v.active()) { best = &v; break; }
                if (best == nullptr)
                {
                    best = &voices[0];
                    for (auto& v : voices) if (v.age < best->age) best = &v;
                }
                best->age = ++counter;
                best->start (note, foldNote (note, c.floorNote), velocity, false, true, e, c);
            }
        }

        void noteOff (int note, const Engine& e, const Controls& c)
        {
            if (c.mono)
            {
                const int top = numHeld > 0 ? held[(size_t) (numHeld - 1)] : -1;
                removeHeld (note);
                if (note != top) return;
                if (numHeld > 0)
                {
                    const int back = held[(size_t) (numHeld - 1)];
                    voices[0].start (back, foldNote (back, c.floorNote), lastVel, true, ! c.legato, e, c); // fall back to held note
                }
                else
                    voices[0].stop();
            }
            else
            {
                for (auto& v : voices) if (v.active() && v.currentNote() == note) v.stop();
            }
        }

        void allNotesOff()
        {
            for (auto& v : voices) v.stop();
            numHeld = 0;
        }

        void render (float* L, float* R, int n, const Engine& e, const Controls& c)
        {
            if (c.mono)
            {
                voices[0].render (L, R, n, e, c);
                for (int i = 1; i < numVoices; ++i) voices[(size_t) i].render (L, R, n, e, c); // let poly tails finish
            }
            else
                for (auto& v : voices) v.render (L, R, n, e, c);
        }

        int  soundingNote() const { return voices[0].active() ? voices[0].currentNote() : -1; }
        bool accentNow() const { return voices[0].active() && voices[0].isAccented(); }

    private:
        void pushHeld (int note)
        {
            removeHeld (note);
            if (numHeld < (int) held.size()) held[(size_t) numHeld++] = note;
        }
        void removeHeld (int note)
        {
            int j = 0;
            for (int i = 0; i < numHeld; ++i) if (held[(size_t) i] != note) held[(size_t) j++] = held[(size_t) i];
            numHeld = j;
        }

        std::array<Voice, numVoices> voices;
        std::array<int, 16> held {};
        int numHeld = 0;
        float lastVel = 0.8f;
        uint64_t counter = 0;
    };
}
