# Sounds by node graphs and realm instruments

Approved (2026-12-22): steps 1 and 2 first, then a review before the graphs.

## Today

- A sound is a `Sound` entity with `InstrumentType`, `SoundFrequency`, `SoundLength`, `SoundVolume` and `SoundData`
  (mono, 44100hz). `sound_generate_system` (src/sounds/sys/generate.c) makes it whole in one frame by calling one of
  37 C instrument functions (src/sounds/bop, ~1400 lines: piano, organ, violin, synths, voice, impacts, jingles..).
- Every note generates from scratch: nothing is shared between two notes of one instrument.
- Cost (refactors.md "Sounds and Music"): spikes up to 96ms. A 1.3s choir note is 290-670ms in debug, a 2.8s cello note
  60-100ms, and a 2.66s pad note 6-12ms in release. Music pads and jingles play the slowest ones.
- Music (src/musics) composes songs from the realm's seed (musics/sys/generate.c) at the realm's music step, playing
  them through the same instruments.

## Goals

1. **Realm instruments as entities.** The realm spawns its instruments once (its music step now, a work tag after
   current.md "realm generation by work tags"). Each instrument is an entity holding its settings, and one base sound,
   a `Sound` entity, its child, generated once at one pitch: a single cycle for steady tones (organ, flute, pads), a
   whole note for ones that change over time (struck and plucked: piano, harp, bell, impacts). Plain ecs: no
   tables or caches outside entities (decided 2026-12-22).
2. **Notes from the instrument.** A note links its instrument (`InstrumentLink`) and is made from its base sound
   (resampled to its frequency), shaped by its envelope and volume: a copy and a multiply, not a synthesis.
   Noise, vibrato and breath are a pass over the note, cheap per sample. Long notes generate over a few frames, the
   start first, under a frame budget (as model stacks do), so a note never holds a frame.
3. **Instruments as node graphs.** An instrument's base sound is a graph: oscillator (sine, saw, pulse, noise),
   harmonics, filter, envelope and mix nodes in the sounds module, math nodes from nodes reused. It compiles to a stack
   for speed (the optimised form of the graph). A realm's instruments are one graph each with seeded variables
   (brightness, detune, attack), so realms sound different without copies of graphs.
   The graph makes only the base sound, once; live changes (a note's envelope and vibrato, the world's echo and
   distance) are systems and the mixer at play time, never graph nodes.
4. **Modified on its way to the listener.** A sound is the instrument's base sound modified in steps: the note's pitch,
   envelope, vibrato and noise, then the world's own (distance and pan now, later a cave's echo, underwater, walls
   between), so what a resident hears is the base sound changed by where it plays.
5. **The C instruments move over one at a time.** A graph instrument replaces its C function once a test shows they
   match; the C function then goes as a duplicate. Voices (dialogue babble) and impacts move last.

## Steps (decided 2026-12-22)

1. Stats: audit what each instrument and sound costs now (ms per second of sound, debug and release, the spikes in
   play) and document it in doc/stats/sounds.md. Logged, never asserted.
2. Realm instruments: the realm spawns its instruments as entities, each with its base sound; generated sounds (notes
   and effects) use them. Then audit again into doc/stats/sounds.md, before and after.
3. A node graph that generates an instrument (its base sound); then its systems are profiled and optimised. A
   heavy system gets a frame budget the way others do (`zox_sys_budget` in src/_/flecs/mcr/systems.c: a time
   budget a thread a frame, the rest of its entities next frame, at least one each frame; as vox_mesh and
   light_flood), whole sounds an item each, not one sound split over frames.
4. A node graph that makes the notes for each music.
   An instrument keeps its notes (2026-12-22): under each Instrument, a Sound child for each frequency asked of it,
   beside its base sound. The first request spawns the note (the base sound resampled to that frequency, under the
   frame budget), later ones find it by its SoundFrequencyIndex, so every song, jingle and effect of the realm shares
   one "instrument at frequency". A request that can't wait is made from the base sound, as now; a song asks for its
   notes as it's composed, the soonest first.
   What differs between two plays stays out of it and is still processed for each: length, envelope, volume, noise,
   vibrato, a music's fade. So this saves only the resampling, until those move to play time (step 5).
   Log first: how much of a note's cost is resampling and how much the modifiers, the frequencies a realm asks for,
   and their memory (mono floats, 172kb a second; a steady instrument needs only its period).
5. Effects that change over time or by chance (vibrato, noise, breath) run as realtime effects while playing, not baked:
   components on the notes that have them now, below.
6. Each new instrument is tested against its old one: pitch (zero crossings or an FFT peak) and loudness within a
   tolerance, proven to fail. The old C instrument function then goes (37 in src/sounds/bop), one at a time.
7. Voices: today a `Voice` is a plain struct (pitch, formant, speed, breath, tilt, wobble, ring) made from a
   character's `Seed` each time it speaks (`voice_from_seed`, dialogues/fun/voice.c), never stored, and every syllable
   is synthesised from scratch as it spawns (`spawn_voice_syllable`: up to 48 harmonics for 0.11s, sounds/bop/voice.c).
   They become data like instruments: a character's voice an entity (its settings as components, linked from the
   character), its vowels' base sounds made once, syllables made from them.
   A voice graph could take curve entities as inputs (pitch or formant over a syllable, its inflection), linked into
   the graph the way a fill takes its shape; the exact data a voice needs is a report first.

## Decided

- Realms vary music first ([styles](../modules/audio.md#styles)); effects (`sound_effects` rows) keep their instrument and note ranges for now, realms can
  vary them later (2026-12-22).

### Playing sounds are mixed in ecs (2026-12-22)

- All of a playing sound is worked out in ecs, multi threaded, with no thread of our own. SDL's audio callback only copies
  finished stereo samples out of one buffer.
- Three mixer entities: music, effects (voices and ui too), and a master they feed. A sound links to its mixer. A mixer
  sums what links to it, sounds or mixers, times its level (the music, sfx and master volumes there were already).
- A sound's play position lives on its entity. each frame it makes its next stretch (about 250ms, more than the slowest
  frame) again from the device's play position: its speed, volume, fade, distance and pan, eased from its last values.
- If the buffer runs dry it fades to silence, never repeats or clicks, and is counted.
- Doppler is the first use of a playing sound's speed. Playing sounds move with their sources.
- A note is read from its instrument's base sound as it plays, at the note's speed, with no copy resampled first. So keeping
  an instrument's notes (step 4) has nothing left to save.

### Effects on the samples (2026-12-22)

- An effect is a component on a sound, or on a mixer for everything in it, and a system over its stretch of samples after
  it's read and before it's summed. The underwater muffle is one on the master.
- A stretch is made again every frame until it's played, so an effect gives the same samples each time: from the sound's
  seed and the sample's index, never a running random, and a filter keeps its state at the play position.
- Noise, vibrato and breath become these (step 5), on the notes that have them baked in now.
- Noise differs every time a sound plays. Each playing sound gets a new random seed as it's spawned, never one from its
  instrument, realm, frequency or entity id. Only making one sound's stretch again repeats its samples.
- Step 5's test checks both: two plays of one note have different noise, one play made again over several frames the same.

## Open questions

- One base sound resampled far from its pitch changes its timbre (a whole note's decay speeds up going higher, as
  real plucked strings do); check by ear and the pitch test over the notes music uses.
