# Sounds: what generating them costs

`bash bsh/tst.sh sound_costs` (src/musics/tst/costs.c), `--release` for release. Logged, never asserted. Ryzen 9
7940HS, 2026-12-22. Every generated sound is made whole in one frame (`sound_generate_system`), so a note's time is a
held frame.

- **Before**: every note by its instrument's function. **After**: every note resampled from its instrument's base sound
  ([Instruments](../modules/audio.md#instruments)).
- Before and after are from the same run, with other builds running. Alone, before was up to twice as fast.

## A second of sound (A3, 220hz), ms

| Instrument | Before, debug | After, debug | Before, release | After, release |
|---|---|---|---|---|
| piano | 5.4 | 1.1 | 6.5 | 0.7 |
| piano_square | 4.2 | 1.1 | 5.0 | 0.7 |
| organ | 3.9 | 1.1 | 4.4 | 0.6 |
| edm | 11.7 | 1.1 | 14.3 | 0.7 |
| guitar | 11.7 | 1.1 | 13.8 | 0.8 |
| flute | 12.2 | 1.1 | 11.4 | 0.7 |
| violin | 9.0 | 1.1 | 9.5 | 0.7 |
| saxophone | 11.0 | 1.1 | 13.1 | 0.7 |
| trumpet | 11.0 | 1.1 | 13.2 | 0.7 |
| unique | 15.3 | 1.0 | 15.7 | 0.7 |
| soft_piano | 14.6 | 0.6 | 14.5 | 0.4 |
| harp | 18.2 | 0.6 | 19.6 | 0.4 |
| music_box | 2.1 | 0.6 | 2.3 | 0.4 |
| cello | 2.3 | 0.6 | 1.9 | 0.4 |
| choir | 4.2 | 0.6 | 3.3 | 0.4 |
| bell | 7.2 | 0.6 | 8.8 | 0.4 |
| impact | 5.0 | - | 4.8 | - |
| whoosh | 5.6 | - | 5.0 | - |
| knock | 5.3 | 0.7 | 4.8 | 0.4 |
| thud | 3.6 | - | 3.1 | - |
| crunch | 4.9 | 0.7 | 5.0 | 0.4 |
| tock | 4.3 | 0.7 | 3.5 | 0.4 |
| squelch | 3.5 | - | 3.9 | - |
| rustle | 4.6 | 0.7 | 3.9 | 0.4 |
| creak | 3.3 | - | 3.0 | - |
| shut | 6.3 | - | 6.5 | - |
| synth_pad | 6.1 | 0.7 | 4.2 | 0.4 |
| synth_glass | 2.3 | 0.7 | 2.8 | 0.4 |
| synth_bass | 3.8 | 0.7 | 2.7 | 0.4 |
| synth_lead | 5.3 | 0.6 | 4.6 | 0.4 |
| synth_wind | 3.6 | 0.7 | 2.7 | 0.4 |
| clink | 14.4 | 0.6 | 13.6 | 0.4 |
| gulp | 4.4 | - | 3.9 | - |
| ethereal | 5.6 | 0.6 | 4.5 | 0.4 |

- "-": its base sound is shorter than this second, as it only plays short effects (their times are below).
- Release is hardly faster than debug before: the time is libm's sin, exp and pow per sample, not the loops.

## Spikes in play, ms

A frame is the notes starting in one 1/60s. A jingle spawns all its notes in one frame.

| Sound | Before, debug | After, debug | Before, release | After, release |
|---|---|---|---|---|
| realm song (666), slowest frame | 41.1 | 7.1 | 41.0 | 2.9 |
| realm song (666), slowest note | 39.6 | 3.1 | 39.2 | 1.3 |
| realm song (666), all 369 notes | 2851.5 | 281.6 | 2820.4 | 172.9 |
| town song (4242), slowest frame | 41.2 | 4.8 | 38.0 | 3.4 |
| town song (4242), slowest note | 32.6 | 2.8 | 28.0 | 1.9 |
| town song (4242), all 353 notes | 1282.5 | 264.4 | 1106.6 | 168.6 |
| menu theme (1), slowest frame | 47.6 | 6.2 | 41.1 | 3.9 |
| menu theme (1), slowest note | 19.2 | 2.6 | 17.9 | 1.5 |
| menu theme (1), all 800 notes | 4173.4 | 600.4 | 3178.0 | 391.4 |
| jingle level up | 125.1 | 13.6 | 108.5 | 9.4 |
| jingle quest taken | 65.8 | 5.1 | 63.4 | 3.4 |
| jingle quest handed in | 123.3 | 12.3 | 112.9 | 7.9 |

- The spikes before were the jingles (a chord of choir and cello notes at once) and long music notes (soft piano and
  flute leads, 2-3s each).
- The menu theme plays from its instruments only while a realm exists. At the main menu there is none, so it still
  costs what it did before.

## Effects at their longest, ms

| Effect | Before, debug | After, debug | Before, release | After, release |
|---|---|---|---|---|
| jump | 2.8 | 0.3 | 2.8 | 0.2 |
| land | 4.6 | 0.4 | 4.1 | 0.2 |
| hit | 0.6 | 0.1 | 0.6 | 0.1 |
| swing | 1.2 | 0.2 | 1.0 | 0.1 |
| out of range | 3.8 | 0.3 | 2.7 | 0.4 |
| no resource | 3.0 | 0.6 | 3.1 | 0.7 |
| block hit | 0.6 | 0.1 | 0.6 | 0.1 |
| block hard | 1.0 | 0.3 | 0.9 | 0.2 |
| consume | 4.6 | 0.4 | 4.7 | 0.3 |
| place | 4.8 | 0.4 | 4.4 | 0.3 |
| aura | 0.7 | 0.1 | 0.8 | 0.1 |
| block damage | 0.6 | 0.1 | 0.7 | 0.1 |
| block break | 3.4 | 0.7 | 3.4 | 0.5 |
| level up | 13.7 | 3.1 | 14.3 | 1.9 |
| click | 5.1 | 0.5 | 4.2 | 0.3 |
| click rare | 9.8 | 0.3 | 9.0 | 0.2 |
| start | 18.7 | 3.0 | 13.8 | 1.9 |
| ui open | 6.1 | 0.2 | 5.3 | 0.1 |
| splash | 1.4 | 0.3 | 1.2 | 0.2 |
| door open | 1.8 | 0.4 | 1.5 | 0.2 |
| door close | 2.2 | 0.2 | 2.0 | 0.1 |

## The base sounds, once a realm

| | Debug | Release |
|---|---|---|
| all of them, ms | 606 | 564 |
| the slowest one, ms | 82 | 91 |
| memory, mb | 15.6 | 15.6 |

- Generated as the realm generates, about one a worker a frame (`zox_instrument_budget_ms`), so the slowest one holds
  one frame there.

The organ's, release, by its function and by its graph (2026-12-22), the same samples:

| | ms |
|---|---|
| `organ_sound` | 0.2 |
| its graph (`sound_graph_organ`) | 0.2 |

The instruments made by graphs (2026-12-24), `bash bsh/tst.sh perf_sound_graphs --release`, the quickest of 5 runs, some
other work running:

| | Its function, ms | Its graph, ms | Times as slow | Nodes | Memory as it runs, mb |
|---|---|---|---|---|---|
| organ | 0.36 | 0.36 | 1.0 | 6 | 0.1 |
| synth_pad | 25.3 | 31.2 | 1.2 | 11 | 9.3 |
| synth_glass | 16.5 | 32.6 | 2.0 | 7 | 8.8 |
| synth_bass | 15.5 | 24.9 | 1.6 | 7 | 5.9 |
| synth_lead | 32.1 | 45.3 | 1.4 | 13 | 12.0 |
| synth_wind | 15.6 | 18.5 | 1.2 | 6 | 5.0 |

- Every synth goes over the 3ms budget (`zox_instrument_budget_ms`) by itself, and did by its function: a base sound is
  made whole, so it holds its worker for one frame, 45ms at most. That's under the slowest one above. It's once a realm.
- All five add 48ms of work a realm, 105 to 153.
- A graph holds every node's samples until it's done, then frees them. The lead's take the most, 12mb. All five at once,
  each on its own worker, take 41mb.

## Instruments keeping their notes (2026-12-22, step 4 of [the plan](../plans/sounds.md)), before building it

A note is its base sound resampled to its frequency, then shaped (envelope, volume, clip guard or normalizing). A kept
note would save the resampling only. Release, no other builds running.

| | Resampling, ms | Shaping, ms | Resampling's share |
|---|---|---|---|
| the realm's two songs, 722 notes | 67 | 131 | 34% |
| every note of the effects, hits and jingles, once | 7 | 19 | 28% |
| a second of piano | 0.08 | 0.35 | 18% |
| a second of soft piano | 0.09 | 0.17 | 34% |

What the instruments would keep, a note a frequency (a steady one's period, a whole note as long as the longest asked for):

| Asked for by | Notes | Memory, mb |
|---|---|---|
| the realm's two songs | 74 | 20.0 |
| the effects, hits and jingles | 188 | 11.5 |
| all of them | 257 | 30.8 |

- The base sounds are 15.6mb, so keeping every note would triple the memory.
- Saved: about 0.09ms a song's note, after its first play. Shaping is twice that and would stay.

## Mixing 64 playing sounds (2026-12-22)

`bash bsh/tst.sh mixer_costs`, `--release` for release. Before, all of it was in SDL's callback, on its own thread: a
block of 1024 samples (23ms of sound).

| | Debug | Release |
|---|---|---|
| a block, ms | 0.23 | 0.07 |
| the slowest of 100, ms | 0.49 | 0.22 |

Now it's in ecs ([The mixers](../modules/audio.md#the-mixers)), a frame making 100ms of each sound again (250ms since, below). The
callback copies a block, under 0.001ms. In ms a frame, on one thread:

| | Debug, still | Debug, moving | Release, still | Release, moving |
|---|---|---|---|---|
| reading, 64 sounds | 0.15 | 2.46 | 0.08 | 0.72 |
| volume, fade and pan, 64 sounds | 1.70 | 1.81 | 0.26 | 0.28 |
| summing, muffle and limiter | 0.91 | 0.92 | 0.08 | 0.09 |
| all of it | 2.76 | 5.19 | 0.42 | 1.09 |
| most sounds a thread, 4 of 64 on 16 threads | 0.12 | 0.27 | 0.02 | 0.06 |

- Moving ones are 3D with a moving source, read at a speed (doppler). With no sounds it's 0.09 debug, 0.01 release.
- A frame waits for the slowest thread, then the sum on one: about 1.2ms debug and 0.15ms release at most.
- In all it's more work than before (100ms made for each 16ms played), but off the audio thread and split across workers.
  Making only the new part each frame wasn't needed at these costs, so it wasn't built.
- 250ms made ahead since (2026-12-22, a busy machine): at 100ms a new game ran dry 151 times in its first 25 seconds, frames of
  about 125ms while the world loads; at 250ms 12 times. All of it in release: 1.47 still, 2.61 moving, 0.15 at most on a
  thread.

## Notes read from their base sound as they play (2026-12-22)

Before, a note was copied whole as it started (resampled, then shaped), then the copy read a stretch a frame. Now it has
no copy: each frame reads its next 100ms from the base sound, with its envelope. The realm's two songs, 722 notes, 60
frames a second, release:

| | Copied whole, before | Read as it plays, now |
|---|---|---|
| starting the slowest note, ms | 1.16 | 0.04 |
| the slowest frame, all its notes, ms | 2.05 | 0.26 |
| an average frame, ms | 0.017 | 0.093 |
| all of both songs, ms | 216 | 1192 |

- The spikes go, but it's 5.5 times the work over a song: each part of a note is read about 6 times before it's played
  (100ms made again every 16ms). It's split across the workers, by note.
- The copy's 216ms are its 69ms resampling and 147ms shaping, read at a speed of exactly 1. With doppler it costs more.
- A note takes no memory of its own (a second of copied samples was 172kb).
- Its pitch and loudness match: tst instrument_notes and music_instruments, within 9% as loud as its copy.
