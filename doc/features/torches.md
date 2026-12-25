# Torches

A stick with a burning head, stood on the ground or leaned from a block's side. It lights what's round it, day and night.

## The block

- Two blocks, `BlockTorch` (on the ground) and `BlockTorchMounted` (on a side), one item, placed as [signs](signs.md) are:
  the first links the second (`BlockSideLink`), the face aimed at picks (`item_place_plan`), none under a ceiling.
- `BlockMounted` marks a block held by a side, a hung sign's too: it has no item of its own, and digs into the one it was
  placed from. It stays when its wall is dug.
- Walked through, light passes. A standing one goes when its ground does.
- A game's look is its own: [gam/zoxel/blocks/ins/torch.c](../../gam/zoxel/blocks/ins/torch.c) has both models, their wood
  and flames the realm's colours.

## Light and fire

- `BlockLight` 210, a little under a lamp's: a block emitter as any ([lighting.md](lighting.md)).
- `BlockFire` on a block is where its flames are, in blocks from its middle, turned as the block is. `BlockFireColor` is
  their colour. Any block vox with them burns: as it spawns, a small particle streamer is made its child
  ([vodes3/eve/fire.c](../../src/vodes/vodes3/eve/fire.c)) and goes with it.

## Villages

A village's streets have torches where a town's or a city's have lamps ([towns](../design/towns.md#variety)). `Village` marks a town
that isn't its region's main one.

## Tests

| Test | Checks |
|---|---|
| `block_fire` | a block with fire has its streamer, at its place on each side it's turned to, in its colour |
| `street_lights` | a village's street places torches where a town's places lamps |
| `zoxel_block_graphs` | both models are made, of voxels |
| `town_furniture` | (game) a town's lamps or torches are drawn at full detail |
