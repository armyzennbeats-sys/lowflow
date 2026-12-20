# LOWFLOW 2 — sound research notes

Every factory sound is original and made by LOWFLOW's own engine. No samples or presets were
copied from any other instrument. Where a sound is modelled on how a classic instrument behaves,
the behaviour comes from published circuit facts, manuals, open-source emulations used only as
references, and producer guides. The sources are listed in each section.

What I could and couldn't do: I can't play audio here, so I couldn't listen to YouTube, Spotify
or Beatport. Instead I:
- read the published behaviour of the original instruments;
- read the parameter maps of open-source reference synths, and measured their output in an
  analysis-only harness (the log drum, below);
- worked from producer tutorials that give exact settings;
- checked LOWFLOW's renders against those numbers (spectrum, decay times and level).

## Instruments behind the genres

### Log drum (Amapiano)
- Origin: the log drum is the "Log Drum" preset of FL Studio's Fruity DX10, popularised by
  MDU aka TRP. Some producers use DX10's "Clunk Bass" for a harsher knock.
  Sources: Mixmag "Amapiano's Second Wave", Splice/Kooldrink, KVR threads, and the
  plugins4free note that mda DX10 is the same engine.
- DX10 is a 3-operator FM synth with a fixed algorithm: one carrier and two modulators
  (Steinberg forum).
- Measured from the open-source mda DX10 maths in an analysis-only harness (`lfresearch/dx.c`;
  not shipped):
  - The modulator runs at 2x the carrier.
  - The modulation index starts near 10 rad and falls to about 1.2 rad with a ~4 ms time
    constant. That gives a woody click, then a hollow body made of mostly odd harmonics.
  - The amp has a near-instant attack and a pure exponential decay: -6 dB at ~50 ms, -18 dB at
    ~150 ms, -32 dB at ~270 ms.
  - It plays one octave below the written note.
  - Producers add glide and saturation (Fruity WaveShaper, Decap's KNOCK).
- LOWFLOW: Log drums use a 2:1 FM ratio, an index envelope of 9 rad decaying in 4–6 ms onto
  about 1.2 rad, an exponential amp decay, glide on overlaps and optional drive. "Clunk" is a
  1:1 ratio variant with more mid.

### TB-303 (acid)
- Accent:
  - Accented notes are louder.
  - The filter-envelope decay jumps to its minimum (~200 ms).
  - A second, smoothed envelope opens the filter more: the "wow".
  - Repeated accents stack because of the accent-sweep capacitor, which interacts with
    resonance.
  - Sources: Robin Whittle via Learning Modular, the Open303 constants (normal decay 1000 ms,
    accent decay 200 ms, accent RC 15 ms, amp decay 1230 ms) and MusicRadar's producer's guide.
- Slide: about 60 ms, constant time, only between overlapping (tied) notes (Open303).
- Filter: 4-pole (Whittle). The filter envelope has a slightly soft attack of ~3 ms (KVR).
- LOWFLOW: a new ACCENT control.
  - Velocity 100 and above counts as an accent.
  - An accent forces the short decay, adds a 15 ms-smoothed accent envelope that stacks on
    repeated accents (more with resonance), and lifts the level.
  - A new DIODE filter mode models 303-style behaviour. Slides only on overlaps (Legato).

### Minimoog / ladder (funk, disco, French/filter house, tech house)
- The Minimoog's ladder filter is central to the "funky bass blurps" (Wikipedia, citing Analog
  Days).
- Funk Minimoog bass: one oscillator at 32' and one at 16', low cutoff, filter envelope
  (MusicRadar "brief history of synth bass").
- Disco: sequenced Moog bass in octaves, e.g. I Feel Love (The Conversation; Moog Foundation).
- Breakbot-style funk Minimoog bass: high resonance, moderate attack and short decay on the
  filter envelope ("wowp") (Attack Magazine).
- LOWFLOW: a new LADDER filter mode. It is a 4-pole, saturating, zero-delay-feedback ladder in
  which resonance thins the low end, as on the original. Disco and funk sounds use it with light
  pitch drift.

### Juno-106 (house, deep house, French touch)
- A staple house bass: one oscillator mixing saw and square plus a sub, a short filter envelope,
  and a high-pass stage whose lowest setting boosts bass (Attack Magazine; Roland; MusicRadar).
- LOWFLOW: Juno-style sounds use saw plus square plus sub through a clean 24 dB filter.

### Korg M1 "Organ 2" (house and garage organ bass)
- The organ bass of Show Me Love and countless 90s house and garage records is the M1's
  "Organ 2" preset: a nearly unprocessed organ waveform, played staccato (MusicRadar,
  ADSR Sounds, gijs substack).
- Subtractive recipe (MusicRadar/Future Music):
  - 32' triangle/saw for weight, a 4' square three octaves up for the flutey top, and an 8'
    triangle tuned a fifth up.
  - Filter envelope: no sustain, half decay. Amp: 3/4 decay, half sustain.
- LOWFLOW: drawbar organ mode (harmonics 1–4; the 3rd harmonic is the octave-and-fifth the recipe
  asks for), a short click, a sub and a staccato envelope.

### DX/TX FM bass (UK garage, 90s house, progressive)
- The DX27/DX100 "Solid Bass" and TX81Z "Lately Bass" are the rubbery FM house bass. The core is
  a two-operator setup; the classic patch has a self-modulating (feedback) operator
  (MusicTech/Dexed, KVR).
- Garage FM bass (Attack Magazine Synth Secrets):
  - A sine carrier with the modulator one octave below.
  - An envelope on the phase-mod amount: fast attack, medium-fast decay, no sustain.
  - Glide 10–15%, light tube drive.
  - For the classic detuned garage sound, detune the modulator to -12.30 semitones.
- LOWFLOW: FM gains modulator feedback. Garage FM uses a 0.5 ratio with a tiny detune
  (0.491) for the wonky beat.

### Reese (speed garage, deep tech, progressive)
- Kevin Saunderson's Reese ("Just Want Another Chance", 1988): detuned saws with moving
  harmonics (Native Instruments, Splice, Mixmag).
- In UK music it was married to overdrive (a Boss SD-1 on the bass) for mid range (Mixmag).
- Speed garage: sweeping, pitched-down bass, with Armand Van Helden's dark garage mixes as the
  template (Wikipedia, DJ Mag, The Vinyl Factory).
- LOWFLOW: Reeses use phase-locked detuned saws over a mono sub, with optional drive.

### TR-808 bass (Miami bass, UKG subs)
- A sine-like resonant circuit at about 56 Hz with a short downward pitch sweep (MusicRadar,
  Roland).
- Miami bass played the 808 kick as a chromatic bassline. Dynamix II layered 808 and 909 kicks
  for "Just Give the DJ a Break" (Roland Articles).
- The weight is in the decay tail. Many producers high-pass at 20–40 Hz and layer a short knock
  over a long boom (B&H Explora).
- LOWFLOW: 808s are a sine with a short pitch drop, long decay and drive. They now sit above a
  fixed sub-sonic filter, so tails don't build up useless energy below 20 Hz.

### Rolling tech house / minimal deep tech (Chris Stussy lane)
- The Producer School rolling bass:
  - Sine plus a saw at 30–40% (5–8 cents detune), with a sine sub one octave down at 70%.
  - LP24 at 200 Hz, 5–10% resonance.
  - Filter envelope: 1 ms / 80 ms / 30% / 100 ms, amount 40%.
  - Amp: 1 ms / 200 ms / 60% / 80 ms. Mono, no glide.
  - The movement lives at 80–250 Hz.
- LOWFLOW: "Roller" sounds follow this.

### Afro house
- Rolling, groovy bass locked to the kick, from a warm analog-style patch: a filtered saw or a
  Moog-style sound (Futureproof Music School).
- Afro tech: a simple, punchy saw sub kept understated, with a top layer for punch (Producer
  School).
- LOWFLOW: warm ladder saw sounds and round sub plucks.

### Progressive house
- Rubbery FM ("Lately"-type) basses, or square+saw through a decaying LP24, with occasional 303s
  (KVR).
- The pluck envelope: fast attack, slight decay, minimal sustain, mapped to cutoff (Kaiyan via
  Magnetic Mag).
- Rolling 16ths with a plucky amp envelope plus a slightly longer filter envelope (Production
  Music Live).

## What producers dislike in bass synths, and what LOWFLOW does about it

| Complaint | Evidence | LOWFLOW 2 |
|---|---|---|
| Presets jump wildly in level, or come out too hot | KVR: SynthMaster One "far too loud"; preset level fluctuation threads | 63 of the 69 sounds are loudness-matched on a test bassline to within 0.1 dB. Six resonant or band-pass sounds sit 0.3–4.8 dB lower so they never peak above -1 dBFS. A safety clipper holds the output at -0.3 dBFS. |
| Low end changes from note to note (random oscillator phase) | Xfer forum: "This is just phase cancellation, turn down the rand knob"; Steinberg/KVR on fixed phase for subs | Oscillators restart at the same phase on every new note (LOCKED). An ANALOG switch gives free-running phase when wanted. |
| Stereo or unison smearing the sub | Mixing guides; unison basses | MONO LOW folds everything below a crossover (default 120 Hz) to mono; width only acts above it. |
| Sub-sonic rumble eating headroom | KVR: Synth1 "EXTREME low-end... 15–25 Hz" | A fixed 18 Hz high-pass on the output. |
| Notes too low lose power on the system | KVR "Sub issue": too low loses power, an octave up is too high | FLOOR folds any note below a chosen pitch up an octave. |
| Filters that go thin and lifeless with resonance | Gearspace: BA-5 "thin and lame filters"; KVR on bass compensation | Choose per sound: LADDER (authentic bass drain), DIODE (303), or the clean 24 dB filter, which keeps the low end. |
| Presets buried in effects, unusable in a mix | KVR preset threads | Every sound is dry and mono-safe; the FX rack is off by default. |
| Menu diving | General | One page of macros: Cutoff, Reso, Contour, Drive, Accent, Glide, Width, Volume. |

## Sources
- Mixmag, Amapiano's Second Wave — mixmag.net/feature/amapiano-second-wave-black-south-africa-culture-innovation-townships
- Splice, What is amapiano (Kooldrink) — splice.com/blog/what-is-amapiano-music/
- Steinberg forum, log drum in FM Lab — forums.steinberg.net/t/…/834886
- plugins4free, mda DX10 — plugins4free.com/plugin/2787
- mda DX10 source (reference only) — github.com/elk-audio/mda-vst2
- Learning Modular, Patch Ideas I Learned While Studying the TB-303 — patreon.com/posts/41917616
- Open303 (reference only) — github.com/RobinSchmidt/Open303
- MusicRadar, Producer's guide to the TB-303 — musicradar.com/news/producers-guide-roland-tb-303
- KVR, Open303 thread — kvraudio.com/forum/viewtopic.php?p=3757177
- gijs substack, The legendary KORG M1 "Organ 2" preset — gijs.substack.com/p/the-legendary-korg-m1-organ-2-preset
- MusicRadar, How to create a Korg M1-style organ bass — musicradar.com/tuition/tech/how-to-create-a-korg-m1-style-organ-bass-sound-642650
- ADSR Sounds, Korg M1 Bass — adsrsounds.com/serum-tutorials/korg-m1-bass-robin-s-show-love-bass/
- Attack Magazine, Garage bass (Synth Secrets) — attackmagazine.com/technique/synth-secrets/garage-bass/
- MusicTech, Advanced FM with Dexed (Solid/Lately Bass) — musictech.net/tutorials/learn-advanced-fm-synthesis-with-dexed/
- KVR, Lately Bass thread — kvraudio.com/forum/viewtopic.php?p=7577102
- Native Instruments, Reese bass — native-instruments.com/blogs/blog/reese-bass
- Mixmag, How Kevin Saunderson's Reese bassline transformed UK dance music
- Wikipedia, Speed garage; DJ Mag, Double 99 "Ripgroove"; The Vinyl Factory, speed garage white labels
- MusicRadar, 808 kick guide; Roland Articles, Nothing Sounds Quite Like an 808; B&H Explora, Make Your 808s Bang
- The Producer School, Rolling bassline like Chris Stussy — theproducerschool.com/blogs/featured-blogs/building-a-rolling-bassline-like-chris-stussy-the-3-note-pattern-that-defines-modern-tech-house
- Futureproof Music School, Afro house production; The Producer School, Afro tech
- KVR, progressive house sound design thread — kvraudio.com/forum/viewtopic.php?p=8529492
- Magnetic Mag, Kaiyan "Never Felt Like This"; Production Music Live, rolling bassline in 4 levels
- Attack Magazine and Roland Articles on Juno-60/106 house bass; MusicRadar, 5 classic house bass sounds
- Wikipedia, Minimoog; MusicRadar, A brief history of synth bass; Attack Magazine, Breakbot "Another You"
- KVR, SynthMaster One preset volume; Xfer forum, phase posts 79447 and 78784; KVR, Synth1 low end; KVR, Sub bass issue; Gearspace BA-5 comment
