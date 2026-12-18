# Research

Open questions to analyse before any plan or code: each a problem, what's known, the ideas so far and what to find out.

## Clothes fitting the body's shape (2026-12-19)

Problem: gear is a box sized from its part's numbers (src/parts/ins/plate.c, clothes.c), not from the part's voxels.
Seams show where pieces meet: the shorts between a cuirass and cuisses, fingers past gauntlets, and shorts sometimes
gapped on their own. Each new body shape (the art pass's tapered limbs, cylinders) widens the misfit.

Ideas so far:
- general node graph data that "fits" an item: its inputs read from the part it's worn on (sizes, a shape link)
  instead of numbers, so it follows the part's shape
- a shell from the body: the covered parts' voxels grown out a voxel or two, the body subtracted; it hugs the real
  shape, no gaps or poking through by construction
- a fitting algorithm, perhaps a WFC variant: the shell (or the body's surface) as its constraint, tiles for trim,
  rivets, folds and plate edges; Codex's WFC work (src/models/wfc, reusable shape constraints) the place to start

To find out:
- where pieces meet: does one shell cover several parts (a cuirass over chest and hips), or each piece its own part,
  overlapping at joints so a bend doesn't open a gap
- animation: a shell made at rest, skinned to the bones (clothes skinning exists, body_equips.md); joints bending
- cost: a shell per body per piece, made when worn (a body rebuild), its size in voxels; gpu meshing budget
- how a style (plate, cloth, leather) and its look (bevels, rims, a ridge) apply to a shell, not a box
- what WFC adds over plain rules here, and whether its output stays connected (model_shapes: one piece)
