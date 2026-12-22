# Seeds

A realm has one seed. Everything it generates (biomes, blocks, ores, furniture, its colours) takes its own seed from
it, by its role:

```c
const lint dirt_seed = seed_of(realm_seed, "dirt", 0);
const lint ore_seed = seed_of(realm_seed, "ore", rank);
```

`seed_of(seed, key, index)` (src/maths/fun/seed.c) hashes the key (fnv-1a), mixes in the seed and index (splitmix64's
finish) and gives 0 to 2^31.

## Why

Seeds used to be a running offset: `seed + (offset += shift)`, one draw per block in spawn order. Adding a block early
in the list moved every seed after it: the stone, the wood, every ore changed colour, and saved chunks pointed at blocks
that looked nothing like before.

With `seed_of` each generator's seed depends only on the realm's seed and its own key:

- **Independent**: adding, removing or reordering a generator changes no other's seed
- **Still the realm's**: another realm seed gives another world; the same seed always gives the same one
- **Stable**: the values are pinned by `maths_seed_of`; changing the hash reseeds every realm

## Keys

- A key names a role (`"dirt"`, `"ore"`, `"chest"`, `"grass variant"`), never a display name: renaming a block for
  the player shouldn't reseed it
- Many of one role take an index (`"ore", rank`), not a key built from a counter
- A system's own randomness inside a generator (a dungeon's rooms) draws a stream from its seed: `seed_stream`,
  `seed_next` (same file)

Saves name blocks by their persistent ID, not their seed (doc/modules/saves.md, blocks.txt).
