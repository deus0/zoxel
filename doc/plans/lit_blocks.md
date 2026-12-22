# Lit blocks (proposal, 2026-12-14)

Blocks that change by the sky light on them, over time: grassy soil covered from the sky (a house built on it, a
roof, an overhang) turns back to soil, not at once but after a while. Built for streaming and load: no per frame
scans of the world, work only where light changed, and a budget a frame.

## The rule, as data

Any block can have one: it's a block property, components on the block entity (realm data, not code), and the
systems only read those, never a block by name; grassy soil is just the first block given it
(doc/design/blocks.md):
- `BlockNeedsSky`: the sky light it needs on its top face (the voxel above it), below which it changes
- `BlockDecayLink`: the block it turns into (grassy soil to soil)
- `BlockDecayTime`: its mean time in game seconds; each block's own time is spread round it (half to one and a half
  times), from a hash of its position and the realm's seed, so a covered field turns patchily, not in one frame

Sky light only (`LightOctree`, not `BlockLightOctree`): a lamp doesn't keep grass alive. Other blocks with the same
components: one that needs the dark (a cave moss or mushroom soil turning to stone in sunlight: a `BlockNeedsDark`
the same way), the reverse (soil beside grass in sunlight turning grassy), crops; each is data on its block.

## When it's checked: when light changes, not by scanning

1. Light already marks a chunk when its light changes (`LightOctreeDirty`, added by flood, dark, beam and edits). An
   observer on it adds the chunk to the lit blocks' queue, once (a tag, `LitBlocksDirty`), only if the chunk holds
   any block with a light rule (a per chunk count, kept by generation and edits: most chunks, sky and deep stone,
   never enter).
2. A system takes chunks off that queue within a budget a frame (time, ~0.3 ms, and a chunk cap), walks the chunk's
   octree for those blocks (whole nodes of air or stone skipped), and reads the sky light above each.
3. A block now under its need gets a due time (now plus its spread time) in its chunk's pending list
   (`LitBlocksPending`: position and due, small); one back in light is dropped from it.
4. A second pass, also budgeted, checks a chunk's pending list when its earliest due time passes (the chunk keeps
   that time, so it's one compare a chunk): still dark, the block changes; all of a chunk's changes go in one edit
   (`VoxelNodeQueue`, one remesh, saved as any edit).

Time is the realm's clock (`ClockTime`, doc/plans/realm_clock.md): paused, nothing decays; a test clock can run it.

## Under load

- Streaming: a chunk loading settles its light, so it enters the queue once; the budget spreads a burst of loads
  over frames, and the queue is low priority (it waits while the chunk's own meshing and light run).
- Only full detail chunks near players simulate (the lod's own chunks don't); a chunk leaving drops its pending
  list. Reloaded, its light settles again and its blocks get fresh due times: blocks change only while near a
  player, as other simulation.
- Changes batch per chunk: a covered field turns over a minute in patches, each chunk one edit at a time, not
  hundreds of single remeshes.
- Nothing saved but the edits themselves: pending lists are rebuilt from light.

## Tests

- `lit_blocks` (state, test clock, an air chunk with fixture blocks, no game data): grassy soil covered, the clock
  run past its longest time: soil; uncovered before its time: stays grassy; the realm paused: unchanged; a lamp
  beside it: still turns
- `lit_blocks_edges`: a slab across a chunk edge, both chunks' blocks turn, each chunk one edit
- `stress_lit_blocks` (a stress test, not a perf test: its own kind, `tst.sh stress`, out of `all`): a large world
  of grassy chunks (far 10 and more) streamed in, a roof over much of it and many processes running; checks every
  covered block turned, none uncovered did, each chunk's edits batched, and the frame budget kept; logs the system's
  ms a frame (median, p95, max), chunks queued and edits a second

## After: mossy dirt (for dungeons)

The second lit block, on the same components the other way round: mossy dirt needs the dark (`BlockNeedsDark`),
soil left long in the dark (a dungeon's floors and walls, a cave) turns mossy over time, and mossy dirt brought into
sunlight dries back to soil. Dungeons (doc/design/dungeons.md) get it at generation and grow more as they're left.

## To decide

- decided: under half sunlight turns it (the cutoff), about two minutes its mean time
- simulate only near players (proposed), or keep due times saved so a chunk away still turns on return
- the reverse (soil turning grassy in sunlight) now or later
