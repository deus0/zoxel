# World generation

## Height and vertical range

Terrain height is expressed in block coordinates, while cameras and characters use world units; multiply by the terrain's `BlockScale` when comparing them. The available height grows with `render_distance_y`: `terrain_heights_begin` caps it at `render_distance_y * (chunk_length - 1)`, with `chunk_length = 1 << NodeDepth`.

Flatlands use half that maximum: `render_distance_y * (chunk_length - 1) / 2` blocks. A fixed camera height therefore stops being above ground when a fixture's vertical range grows. Place such cameras relative to the computed surface instead. For example, `xr_multiview`'s land (src/xr/tst/sim.c) uses `(flat_height + 12) * BlockScale`, putting its level camera six world units above the surface rather than assuming a fixed `y = 6`.

This also applies to spawn fixtures, terrain smoke views and screenshot assertions. A view below the surface can show only the sky or distant scenery even when the terrain and meshes are valid.
