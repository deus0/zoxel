# Audio

How sound works in Zoxel: from an effect, a voice or a song's note to your speakers.

## The path of a sound

```text
spawn_sound_effect / spawn_voice_syllable / a music note
→ a Sound entity (SoundData: mono samples, 44100hz)
→ generated from its instrument (sound_generate_system) or loaded (sound_process_system)
→ Dirty → sound_play_event: it plays (SoundPlaying), linked to its mixer (MixerLink)
→ every frame: sound_read_system → its effects → sound_gain_system → mixer_sum_system (src/sounds/sys/mix.c)
→ sdl's audio device copies the finished samples out (src/apps/sdl/wrp/audio.c)
```

- There's no sdl_mixer. Audio is sdl's own device, and the engine mixes.
- All sound data is **mono, 44100hz** (wavs are downmixed when loaded). Its pan makes it stereo.
- A playing sound is its Sound entity, deleted once the device has played its last sample. One that never starts (sounds
  off) goes after `sound_play_death_delay` seconds.

## The mixers

[src/sounds/sys/mix.c](../../src/sounds/sys/mix.c), [src/sounds/mix](../../src/sounds/mix), [src/sounds/pre/mixer.c](../../src/sounds/pre/mixer.c)

```text
music notes → mixer_music ─┐
                           ├→ mixer_master → its MixerOutput → the device
effects, voices, ui → mixer_effects ─┘
```

All of the mixing is in ecs, multi threaded. SDL's audio thread only copies finished samples (`zox_mixer_stream`).

| System | What it does |
|---|---|
| `sound_read_system` | moves a sound with its source, works out its speed (doppler), reads its next samples at it |
| `sound_gain_system` | its volume, its song's fade, distance and pan, into stereo |
| `mixer_sum_system` | the master sums what links to it (each mixer first sums its own), each at its level, then the muffle and a soft limiter |

- **Every frame makes the next 100ms again** (`mixer_ahead_seconds`), from the device's play position on, over what hasn't
  been played. So a new sound starts with the device's next block, and a slow frame still has samples to play.
- What a stretch moves on (a sound's position, its gains, the muffle's filter) is kept as the last used stretch began, so
  the next is made from exactly where the device is. If the device takes a block while a stretch is made, that one isn't
  used and the next frame makes it again (`mix_settle`, [mix/ease.c](../../src/sounds/mix/ease.c)).
- Speed, gains and levels ease to their newest over 1024 samples (`mixer_ease_frames`), so nothing clicks.
- A frame over 100ms runs it dry: the last sample fades to silence, the next ones fade in, from the sample after the last
  one played. `MixerStream.dry` counts it, logged as the mixer goes.
- 64 sounds a mixer (`mixer_sounds_max`). Over it the ones closest to finishing make way.
- The device's samples are memory of their own (`MixerStream`), held only under `mixer_lock`, for a copy or a pointer swap.

### Effects on the samples

An effect is a component on a sound, and a system over its samples (`SoundRead`'s, mono) between `sound_read_system` and
`sound_gain_system`, in their phase. On a mixer it runs over everything in it, as `MixerMuffle` does on the master.

- A stretch is made many times before it's played, so an effect must give the same samples each time: random ones come
  from the sound's own seed and the sample's index, and a filter keeps its state at the play position.

## 3D sounds

[src/sounds/fun/spatial.c](../../src/sounds/fun/spatial.c)

- A sound with a `SoundPosition` is 3D. Without one (ui, music) it plays in the middle.
- The listener is the entity tagged `SoundListener`, the game camera. Playing sounds follow it as you move and turn.
- A sound moves with its source (`SoundSourceLink`, set by `set_sound_source`). Once its source is gone it stays there.
- **Doppler** ([mix/doppler.c](../../src/sounds/mix/doppler.c)): one coming closer is read faster, one leaving slower, whichever of them
  moves. `doppler_strength` tunes it. Faster than 60m/s in a frame is a teleport, and has none.
- Volume falls with distance like unity's logarithmic rolloff: full within `sound_min_distance` (3),
  then min / distance, silent by `sound_max_distance` (48).
- Pan is equal power, never fully into one ear, and barely pans close by (your own footsteps).
- Give a sound a place with `set_sound_source(world, sound, entity)` or `spawn_sound_effect_at(world, type, position)`.

## Sound effects

[src/sounds/fun/effects.c](../../src/sounds/fun/effects.c)

Every world effect is a row in `sound_effects`: an instrument, a range of notes, lengths and volumes.

```c
spawn_sound_effect(world, sound_effect_jump, character);   // from the character (3D)
spawn_sound_effect(world, sound_effect_click, 0);          // ui, in the middle
```

- To add one, add a `SoundEffectType` and its row. `tst sound_balance` checks it straight away.
- **Small speakers barely play under ~150hz.** Laptops and most headphones lose anything lower, so an effect
  at 50hz is silent for most players however loud it is. Keep an effect's body above ~90hz.
- Hits are `instrument_impact` (flesh on flesh: a falling thump, a dull smack, a muffled slap), swings
  `instrument_whoosh` ([impacts.c](../../src/sounds/bop/impacts.c)). `tst sound_balance` keeps attacks duller than a 1khz tone.
- Hits on blocks and characters sound like what they hit (stone knocks, dirt thuds, bodies grunt), see [Sounds](sounds.md).
- Spiky instruments (violin) hit their clip limit before they get loud. Fuller ones (square piano, flute,
  guitar, edm) carry better.

## Instruments

[src/sounds/bop/instruments.c](../../src/sounds/bop/instruments.c), [src/sounds/pre/instrument.c](../../src/sounds/pre/instrument.c)

A realm spawns its instruments as entities at its music step, and a note is made from its instrument, not synthesised.

```text
realm
└ instruments (spawn_instruments, sound_instruments is the playing realm's)
  └ instrument (InstrumentType), one a type
    └ its base sound: a Sound, generated once (GenerateInstrument, instrument_generate_system)
generated sound → InstrumentLink → its instrument
```

- The base sound is raw, at one pitch, made by the instrument's C function. A steady tone (`.steady`: piano, organ,
  guitar..) keeps one period and loops it. One that changes over time keeps a whole note (`.base_seconds`), at the
  middle of the notes it plays (`.base_note`).
- A note is the base sound resampled to its frequency (`instrument_note_samples`), then shaped by the same envelope
  and volume as before. Resampling higher also makes a struck note die faster, so `.base_decay` puts its decay back.
- `instrument_generate_system` has a frame budget (`zox_instrument_budget_ms`). Until a base sound is ready, without a
  realm (the main menu), or for a note longer than its base sound, the instrument's function makes the note.
- Resampled formants move with the note: the choir's vowel changes most, high notes up to 4db quieter and some low ones
  up to 4db louder than their old ones.
- What it costs, before and after: [stats](../stats/sounds.md).

### Sound graphs

[src/sounds/ins/graph.c](../../src/sounds/ins/graph.c), [src/sounds/sys/graph.c](../../src/sounds/sys/graph.c)

A base sound can be made by a node graph in place of its instrument's function. The organ is the first
(`sound_graph_organ`). One graph is shared by every realm's organ and never written.

- An instrument names its graph in its row (`.graph`). Its base sound links it (`NodeGraphLink`) and gets
  `GenerateInstrumentGraph` in place of `GenerateInstrument`. `instrument_graph_system` runs it whole on a worker, under
  the same frame budget.
- Each node makes a signal, a number a sample. An input holds one number, or is wired to a graph variable or to another
  node's "sound" output, so one oscillator can bend another's phase. The last node's signal is the sound.

| Node | Its signal |
|---|---|
| `OscillatorNode` | a sine of "amplitude", at "harmonic" times the base's pitch, its "phase" in radians |
| `SoundMixNode` | its a, b and c summed, times "amplitude" |

- The organ: three sines mixed, bending the phase of a fourth an octave up. Its "brightness" variable is how far they
  bend it (1, as `organ_sound` does).
- `organ_sound` stays: without a realm (the main menu) it makes the notes, and the test compares with it.

## Synths

[src/sounds/bop/synths.c](../../src/sounds/bop/synths.c)

Analog style instruments, written as whole notes (`instrument_note_function`): they keep oscillator phases and a
filter's state through the note.

| Instrument | Sound |
|---|---|
| `instrument_synth_pad` | three detuned saws, a filter slowly opening as it swells |
| `instrument_synth_glass` | a struck fm tone, bright then a pure ring, for arpeggios |
| `instrument_synth_bass` | a saw and a sine, a resonant filter plucked open then closing |
| `instrument_synth_lead` | a hollow pulse, its width moving, scooping into its note, vibrato fading in |
| `instrument_synth_wind` | noise whistling through a narrow band at its note |

- Saws and pulses are band limited (polyblep), the filter is a state variable one (`synth_filter`, low and band pass).
- A pulse's offset from its width is taken off: it put the whole mix off centre.

## Voices

[src/sounds/bop/voice.c](../../src/sounds/bop/voice.c), [src/dialogues/fun/voice.c](../../src/dialogues/fun/voice.c)

NPCs babble their dialogue, a syllable as each one appears, from where they stand.

- A `Voice` is a pitch, a formant size (throat), speed, breath and timbre. Some are alien: a vibrato
  wobble or a ring modulated buzz.
- Every npc's voice comes from its `Seed`: deep, normal, high or tiny.
- A syllable is a consonant's onset (a burst, a hiss, a hum or a glide) into a vowel. Vowels are shaped by
  their formants (mouth resonances). Each syllable falls in pitch, and a question rises.
- Syllables, not letters: "hello there" says he-llo the-re.

## Jingles

[src/sounds/bop/jingles.c](../../src/sounds/bop/jingles.c)

Short tunes for moments: `spawn_jingle(world, jingle_level_up)`. Level up, quest taken, quest handed in.

- Zelda's lift, Metroid's mystery: a quick rising arpeggio landing on an open chord, a bell and choir over
  a low root, echoes of the bright notes.
- Each note is a sound with a `SoundDelay`, `sound_read_system` starts it on its exact sample.
- `tst jingles` checks they rise and land on a chord, and writes `tst/jingles.wav`.

## Music

[src/musics](../../src/musics)

- A music's notes are its ordered children. Each note has a start (`NoteStart`, seconds) and a length.
- `music_play_system` moves the playhead (`MusicTime`) and plays every note it passes, so chords and
  overlapping notes play as they come. It loops after `MusicLength`.
- The main menu plays its synth theme (below). The realm plays generated songs, and they crossfade
  (`crossfade_music`). The imported song (`res/music`, made with `make convert`) is kept: `menu_music_from_file`.

### The menu theme

[src/musics/fun/theme.c](../../src/musics/fun/theme.c)

A slow, dark synth piece (a lone planet's title screen), new each boot and each return to the menu, the same at heart.

- **The call**, two bars in every theme (`theme_call`): up a fifth, the octave, falling to a minor sixth that sinks
  back. It's what you remember.
- **From the seed**: the key, a dark mode (aeolian, phrygian, harmonic minor), the tempo, the chords under the call,
  the answer (two bars, left open, then turning home), the arpeggio's pattern, the floor plan.
- **Sections**: intro (wind, a pad, the arpeggio coming in), main (the lead's call and answer), echo (glass plays it
  over a choir), rise (all of it, a pulsing bass, a choir under the lead, bells), outro (thinning out, home).
- Bright notes echo a dotted eighth later, quieter, like a big empty room.
- A music tagged `MenuTheme` is composed by `compose_menu_theme`, others by `compose_song`. `play_menu_music` gives
  a stopped theme a new seed (`menu_theme_seed`), so it's recomposed as it fades in.

### Composing

[src/musics/fun/compose.c](../../src/musics/fun/compose.c)

Songs are composed like dungeons are generated:

| Dungeon | Song |
|---|---|
| floor plan | the form: sections in order (intro A A' B A' C outro) |
| room templates | motifs, reused and varied when they come back |
| corridors | chord progressions, a walk through a chord graph, each section ending on a cadence |
| decoration | layers: melody, bass, arpeggio and pad, by the section's role |

Then `perform_song` plays the grid like a player would, into timed notes: strummed chords, grace notes,
swing on some seeds, a few milliseconds of looseness. The same seed always composes the same song.

## Volumes

[src/sounds/set/volume.c](../../src/sounds/set/volume.c)

- `master_volume` is the master mixer's level, `volume_sfx` the effects mixer's (voices and ui too), `volume_music` the music's.
  A sound keeps its own `SoundVolume`, and a level is multiplied once, by its mixer, so one changed is heard at once.
- An instrument limits its note at the level it plays at (`instrument_gain`), from its loudest sample (`SoundPeak`).
- Effects sit about 2 to 6 times over the music on small speakers (`tst sound_balance`).
- The menu's song and the generated songs are kept as loud as each other.

## Tests

| Test | Checks |
|---|---|
| `sound_mixer` | panning, turning around, distance, voices finishing, the limiter |
| `sound_balance` | every effect and voice over the realm's song, through a small speaker filter |
| `sound_instruments` | every instrument generates, writes `tst/instruments/*.wav` |
| `instrument_notes` | every note of the effects, hits and jingles from its instrument's base sound: the pitch and loudness of the old one |
| `sound_graph_organ` | the organ's base sound by its graph is its function's, sample by sample, its notes too |
| `voice_sounds` | syllables, voices from seeds, pitch, vowels, consonants, writes `tst/voices.wav` |
| `music_compose` | 20 seeds: form, key, chords, performance, writes `tst/song.wav` |
| `music_theme` | 20 menu themes: the call in each, keys, modes, forms and answers vary, as loud as the realm's song, writes `tst/menu_theme.wav` |
| `music_instruments` | a realm spawns its instruments, every note of 40 songs and 20 menu themes from their base sounds: the pitch and loudness of the old one |
| `music_timing` | notes play on their starts, chords together, looping |
| `music_plays` | the menu theme on a holder of its own (`spawn_menu_music_on`) steps through its notes, spawning sounds |
| `sound_costs` | perf, logged: ms a second of each instrument, the slowest frames of songs and jingles, each effect, by function then from the base sounds ([stats](../stats/sounds.md)) |
| `menu_music` | zoxel's boot gives its game the menu music, playing (gam/zoxel/tst, app) |

- Tests run `--background`, which closes the audio device: they stay silent even when they turn sounds on.
- To listen to a test, or record what the game plays:

```bash
SDL_AUDIO_DRIVER=disk bash bsh/tst.sh resume_no_punch --sounds
# the mix is written to bin/zoxel_*_dev/sdlaudio.raw (stereo float32, 44100hz)
```
