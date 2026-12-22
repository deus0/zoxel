# Generate steps: modules adding their step without knowing each other

Proposal (2026-12-21), for review before code. GenerateRegion first (the pilot), then GenerateTunk and the chunks.

## Decided (2026-12-22)

- Modules use the generic `Generate` tag where it can be generic, to keep components few:
  each module's system queries `Generate` with the entity's kind (Region, Tunk). A module's own tag
  (i.e. GenerateTowns) only where its step must wait on another's or run apart.
- `Generating` by a counter, `GenerateCounter`, not by order: an observer in each module adds 1 to the entity's
  counter as its work starts and takes 1 off when it's done; `Generating` (and `Generate`) go when the counter is 0.
  No module knows the order or which step is last, and a game's step joins with its own observer.
  Why the counter: several modules work on one entity at once, and the first to finish must not remove
  `Generating` while others still run; the counter is what lets the last one take it off.
- Module order fixed to the step order: towns after mountains in src/modules.h (towns loads at 69, mountains at 70
  now), so a later step can name an earlier module's own tag where it must wait on it.
- The sections below are the proposal this replaces, kept for the reasoning.

## Built for regions (2026-12-22)

Done: `GenerateRegion` and its step values are gone (done.md). tst region_generate checks it as data.

- **The generic tag is core `Generating`** (non fragmenting): the terrain's stream adds it to a region it spawns
  (terrains/voxel/sys/stream.c), last. Core `Generate` is still a `zoxc_state` byte read by value in ~30 files
  (textures, nodes, biomes, maps): making it a tag is a core change of its own, not made. `Generating` already means
  busy, so one tag is both the start (its OnAdd) and the busy state readers check.
- **Observers start the work**: mountains, towns, dungeons and npcs each `zox_on_add(.., [out] regions.GenerateCounter,
  [none] regions.Region, [none] core.Generating)`, calling `generate_steps_begin(it, zox_id(GenerateX))`: its work tag
  added, 1 on the counter.
- **Systems end it**: each queries its own tag with Region and calls `generate_step_end(world, e, tag, counter)`: the
  tag gone, 1 off, `Generating` gone at 0. No module knows the order or the last.
- **Waits** by queries alone: towns `!GenerateMountains`, dungeons `!GenerateTowns`, population `!GenerateTowns` (it
  reads only the towns; it was after dungeons before, now beside them). Towns moved after mountains in the module
  order (src/modules.h, derived from towns naming the tag); no other module moved.
- **Caves** (2026-12-22) wait by the counter: `GenerateCaves` runs once it's 1, the last of the region's work, as their mouths
  keep off the mountains, towns and dungeons. Those modules load after caves (vegetation waits on caves), so their tags
  can't be in its query. A region has room for one step that waits like this.
- **`GenerateCounter`** (a byte) and the helpers are core's (src/_/com, src/_/fun/generate.c, moved from regions
  2026-12-22), generic for any kind.
- **Readers** of a done region check `!Generating` (regions/fun/tunk.c, dungeons/sys/chunks.c, town_placer.c, tests);
  highways wait on `GenerateTowns`. Tests start a fixture region from one module's work with `zox_tst_generate_from`
  (src/_/fun/generate.c), the earlier modules' tags ended as done.
- Then tunks and chunks (below).

## Built for tunks (2026-12-22)

Done: `GenerateTunk` and its step values are gone. tst tunk_generate checks it as data.

- The stream adds core `Generating` to a tunk it spawns, or when its lod goes up. Biomes, heights, vegetation,
  mountains and towns each add their tag (`GenerateBiomes`, `GenerateHeights`, `GenerateVegetation`,
  `GenerateMountains`, `GenerateTowns`) as regions do. Heights and vegetation wait on `!GenerateBiomes`, mountains on
  both, towns on `!GenerateMountains`. The biome link is made as its biome map is done (biomes/sys/average.c).
- `tunk_generated_event` (tunks/sys/stack_trigger.c, OnRemove of `Generating`) tells its chunks (`UpdateBlockScale`).
- A lod raised while it generates is held: the stream adds `TunkLodPending` (its new lod in RenderDepth), and
  `tunk_lod_pending_system` starts it again at that lod once `Generating` is gone. Landfill waits on both.
- Readers check `Generating`.

## Built for chunks (2026-12-22)

Done: `GenerateChunk` and its step values are gone. tst chunk_generate checks it as data.

- A streamed terrain chunk gets core `Generating` once it's initialized, its save loaded or not
  (`terrain_chunk_initialized_event`, terrains/voxel/sys/render_depth.c); `chunk_lod_system` adds it for a finer lod
  once a generation running ends. A prefab can't hold `Generating`.
- Voxel steps: `GenerateLandfill` (heights), `GenerateCaves` after it, `GenerateVegetation` after that, then `GenerateTowns` and
  `GenerateDungeons`. Each observer skips `saves.Loaded`, so a loaded chunk has its light alone.
- A step is a merge after the one before, so the steps run over frames (the byte ran them all in one). A tunk's lod can
  rise between them: vegetation and towns wait for its maps, then read them finer than the chunk, at its own depth
  (tst chunk_generate); `chunk_lod_system` makes the chunk again at the finer lod after.
- Light is counted like any step (lights3/sys/generated.c): `GenerateChunkLight`, and `GenerateChunkSunlit` on a
  sunny chunk (its mesh after its sunlight). Each light system waits until its tags are all that's left
  (`GenerateCounter` against `chunk_light_steps`), so it waits on every voxel step without naming any.
- `Generating` stays on until the light's done: every reader checks it alone. `chunk_unmade` (lights3/fun/fetch.c,
  no light into a chunk whose voxels aren't in) checks its steps left past its light's, and `Initialize` before them.
- Tests start a chunk's light alone with `zox_tst_chunk_light_stage` (as a loaded chunk), or from a step with
  `zox_tst_generate_from`.

## Today

`GenerateRegion` is a byte with steps, each module writing the next one's value:

| Value | Who runs it | Then writes |
|---|---|---|
| mountains (1) | mountains/sys/spawn.c | towns_trigger |
| towns_trigger, towns, towns_homes (2-4) | towns/sys/spawn.c | dungeons |
| dungeons (5) | dungeons/sys/spawn.c | population |
| population (6) | npcs/sys/population.c | end (0) |

Each module knows the order and the next module's step. `GenerateTunk` is the same (biomes, heights, vegetation,
mountains, towns, end; tunks/sys/stack_trigger.c ends it). Readers of "done" check the byte for 0 (regions/fun/tunk.c,
dungeons/sys/chunks.c, town_placer.c, about 15 tests).

The module order (src/modules.h) is not the step order. towns (69) loads before mountains (70), but the mountains
step runs before towns. dungeons (81) and npcs (87) load after both.

## The ways

Each way has a step tag per module (`GenerateMountains`, `GenerateTowns`, `GenerateDungeons`, `GeneratePopulation`).
A step's system matches `[none] GenerateX`, does its work and ends its step. Core `Generating` (non fragmenting) is
on while any step is left, which is what "done" readers check.

### 1. Relay observers

The later module observes the earlier module's tag. When that tag is removed (OnRemove), it adds its own:
`zox_on_remove(towns_after_mountains, [none] mountains.GenerateMountains, [none] regions.Region)` adds `GenerateTowns`.

- **What a module knows**: the tag of the step before it.
- **Joining in**: observe the step before you. To join between two steps, the step that followed must observe the
  new step instead. Otherwise both run after the same step (a fork, not an insert).
- **Waiting** (towns after dungeons): the relay is the wait, written in the module that waits.
- **Cost**: none per frame. One observer call per step per region, at the merge.
- **Checks**:
  - A module can only name a tag from a module that loads before it. towns can't observe `GenerateMountains`
    (towns 69, mountains 70), so steps must follow the load order, or a module moves.
  - OnRemove fires in the merge that flushes a deferred remove, on the main thread. The add it makes is a command
    too, flushed in that merge or the next (to check with a test).
  - Deleting a region mid step fires OnRemove too, so the relay adds the next tag to a dying entity. flecs skips
    commands for an entity that isn't alive (flecs.c, the command flush: `!is_alive` makes it a skip). This needs a
    test (delete a region in each step).
  - Generating: the first step adds it, and only the last step removes it. But "last" is then known by whoever
    nothing observes, which no module can see. A game's step after population would run with Generating already
    off. So the end needs a rule of its own (a count of steps left, or way 2's list).
  - A game adds its step by observing the step before (population), with the same end problem.

### 2. An order owned by data, ended by a core function (recommended)

Each module registers its step tag with core and names the step it follows by its name (a string looked up when the
order is built, so load order doesn't matter):
`generate_step_add(world, zox_id(Region), zox_id(GenerateTowns), "mountains.GenerateMountains")`.
Core keeps an ordered list of step tags per kind (Region, Tunk, Chunk), sorted once after every module is imported.
A system ends its step with `generate_step_end(world, e, zox_id(Region), zox_id(GenerateTowns))`. That removes its
tag and adds the next one in the list, or removes `Generating` if it was the last. `generate_start(world, e, kind)`
adds the first tag and `Generating`.

- **What a module knows**: its own tag, and the name of the step it waits on (none for "any time").
- **Joining in**: register with the step you follow. A step registered after the same step goes after it in the
  list (insert, not fork). A game registers its own in its module, the same way.
- **Waiting**: the name in the registration. Several waits at once ("after dungeons and towns") are a list of names.
- **Cost**: none per frame, one list walk (a few entries) per step per region. Same commands as today.
- **Generating** stays on until the last step in the list ends, whoever registered it. A deleted region needs
  nothing: its commands are skipped.
- It's a function call in the step's own system, not an observer. Nothing runs at the merge, and the system that
  finished is the one that starts the next.

### 3. All step tags at once, each step's query excludes the earlier ones

Start adds every step's tag. Towns' system matches `[none] GenerateTowns, [none] !GenerateMountains`.

- **What a module knows**: the tags of every step before it, at compile time (load order again).
- **Joining in**: the steps after you must add your tag to their queries.
- **Cost**: a query term per earlier step, and steps waiting on nothing could run in parallel.
- No end problem: `Generating` goes when the last tag goes (an OnRemove on each step that checks the rest, or way 2's
  function).

### 4. The build order or the texture Draw tags

The module order doesn't follow the step order (towns before mountains), so it can't decide who goes next. The
texture Draw tags (`generate_begin`, `generate_end`, src/_/fun/generate.c) are one tag per generator, run apart and
in no order, so they don't chain. Way 2 extends them: the same `Generating`, with an order added.

## Recommendation

Way 2. A module knows only its own step and the one it waits on, and by name, so the load order doesn't constrain
the steps. One function ends a step, starts the next, and clears `Generating` at the end. A game's step joins the
same way. The relay (way 1) is close: way 2 is the same relay written as data, with the end known. If the
relays are wanted as observers, core can turn the list into them, but the function avoids the merge timing and the
deleted entity case.

**Regions**: `GenerateMountains` (start), `GenerateTowns` after mountains (its three sub steps stay inside towns as its
own byte or tags; nobody else reads them), `GenerateDungeons` after towns, `GeneratePopulation` after dungeons.
`GenerateRegion` goes. "Done" readers check `!Generating` (regions/fun/tunk.c, town_placer.c, dungeons/sys/chunks.c,
tests).

**Tunks**: the same list for kind Tunk: `GenerateBiomes`, `GenerateHeights` after biomes, `GenerateVegetation` after
heights, `GenerateTunkMountains` after vegetation, `GenerateTunkTowns` after mountains (it waits on its region's
towns, checked in its system as now). stack_trigger's end becomes the last `generate_step_end`.

**Chunks**: the chunk build (generate, sides, mesh) is a chain with lods and neighbours (ChunkLodDirty, BuildMesh),
not a fixed list per chunk; only its generate part (voxels, then decor, block spawns) would take the list, after
tunks prove it.

## Steps

1. Core: `generate_step_add`, `generate_start`, `generate_step_end`, and a test with three bare steps (one registered
   by name before its target module, one inserted between two, one entity deleted mid step).
2. Regions: the four tags, `GenerateRegion` gone, tests (dungeons spawn and states, town_maps, npc_attacks,
   town_villagers, home_ground) set or wait on tags.
3. Tunks, then the chunks' generate part, each measured (perf_stream, perf_terrain).
