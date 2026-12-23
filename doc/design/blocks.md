# Blocks

## Solid Blocks
* They have all 6 sides
- Dirt
- Wood
- Stone

## Patterns
* A block's shape says what it is, the same in every realm; its colours say which one ([colors.md](colors.md))
* Soil crumbles: clods, pebbles, roots, scales. Speckled, ragged edges, soft gaps
* Stone is hard: slabs, columns, crystals, tiles, plates, a weave. Straight, deep dark gaps, lit edges
* Sand flows: ripples, zigzags, swirls. No gaps, a fine grain
* Ore is something set in plain rock: gems, cubes or seams. An ore's rarity is its colour, how much there is and its glow
* Snow lies in soft drifts with a few glints. Ice is clear with cracks through it
* No two kinds share a pattern, and it shows on every side, at half detail too
* A realm's soils each take another of soil's until all are used, its stones and sands too. The seed picks which, its
  size and its colours
* Named grounds keep theirs in every realm (basalt columns, slate flakes, limestone slabs), in the realm's colours

## Furniture
* Its material reads at a glance
- Wood: planks with dark seams, a grain along them, a knot here and there. A barrel's stand upright, a cut log shows rings
- Metal: a lit rim, a few scratches and dents, rivets along a hoop
- Cloth: a weave, a stitched hem
- Straw: short strands, light and dark
* All shades of the piece's own colour, so a realm's palette holds
* The grain follows the longer way of each piece, and is gentle enough that the shape still comes first
* What you read or see through stays plain: a sign's board, glass

## Smashing
* Crates, barrels and clay pots break open. Hollow inside, their shells thin
* A hit knocks small bits off where it lands, in the block's own colours. The gaps they leave are the cracks: you see in
  through them, never black lines (ordinary blocks keep those)
* Each hit opens the gaps wider and further. Left alone the block heals: the bits come back, the last gone first
* Broken, it falls apart along its gaps: the pieces drop, tumble, lie a while and shrink away
* Wood cracks and clatters, clay bursts and tinkles, each a little different every time
* It drops a coin, at times two or three, never itself
* A home has none to three of them by its side walls, clear of the door, the way in and the bed
* A pot breaks in fewer hits than a crate, a barrel takes the most

## Transparent Blocks
* Liquid blocks that render over the solids
* See-through: what's under them shows (water's sand bed, a fish in it)
- Water
- Blood
- Acid

## Lit Blocks
* Any block can change with the sky's light on it, over time: a block property (its need, what it turns into,
  how long); grassy soil out of the sky turns back to soil (doc/plans/lit_blocks.md)

## Vox Blocks
* Made up of vox models, spawned in world
* Not solid ground: see Placing
- Flowers
- Mushrooms

## Animated Vox Blocks
- Jump Pads
- Doors (swings open)
- Torches (fire coming out)
- Chests (opens up)

## Placing
* A held block is placed against the solid block you aim at, in the cell before its face, within reach
* Only solid ground: vox blocks (a bed, grass, flowers) aren't placed on and are never replaced; aimed at, nothing
  is placed. Exceptions where it makes sense (pipes onto pipes) later
* The cell must be air: grass in it blocks the place
* Big blocks (a bed, a door) are turned to face the way you look, their whole box must be air, and solid ground
  must be under each of their bottom cells
* The press starts the place swing; the block goes in at the swing's hit, where the preview was at the press (its
  cell kept, the rules checked again at the hit)
* The preview shows exactly where it would go, its size and turn, only where it would go in (the same rules as
  the place, never its own)
## Appearing and leaving
* No pop: what streams fades in and out over a short time, dithered, never a hole: terrain chunks (streamed in, a
  finer or coarser lod shown over the old one fading out), vox blocks (spawned) and npcs (streamed in, and out before
  they're removed); nothing else fades
* Placed blocks fade in too (later: particles with a block's animations)
* Vox blocks fade out as they stream out; loaded again while fading, they fade back in from where they were. Their
  chunk deleted outright (a teleport) deletes them at once
