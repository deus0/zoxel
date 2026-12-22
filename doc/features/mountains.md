# Mountains

Where mountains stand and what shape they are (src/mountains). A mountain is a landmark: an entity of its own under its
region, with its middle (`BlockPosition2`), `Radius`, `Height`, `MountainType` and `Seed`.

- `region_mountain_system` (sys/spawn.c) places them as their region generates, each a circle apart from the region's
  other places and its lakes
- Where the continent's plates close (its `UpliftMap`) a range starts: 3 or more tall peaks a region. Elsewhere on land
  about a third of the regions have a lone hill or peak
- `Height` is blocks over the ground at its middle, never past the world's top (block 47), so none is cut flat
- Its shape is worked out a column at a time, `mountain_ground_at` (fun/_.c): a hill is a smooth rise, a peak comes to a
  point with ridges and gullies down its sides. It raises the tunks' height maps after their ground and plants (sys/maps.c)
- To see them: `bash bsh/tools/maps.sh --regions 16`, `regions_mountain` (doc/engine/tools.md)
- tst: mountain_shape, mountain_vegetation, region_generate
