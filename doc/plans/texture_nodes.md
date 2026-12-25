# Textures from node graphs

Generated textures (fills, frames, icons, arrows, pluses, water) are drawn by node graphs, as models run their
blueprints ([howto/nodes.md](../howto/nodes.md)): a graph shared by every texture of a kind, each texture run by a
process of its own. Done for every kind below; tests `texture_graph_fill`, `texture_nodes`, `texture_graphs`,
`shape2_depth`, `perf_texture_graphs`.

## The pieces

| Piece | Where | What |
|---|---|---|
| Shapes2 | src/shapes/shapes2 | a box, circle or triangle (`Shape2Position`, `Shape2Size` fractions of the texture), unions of them (children), scales of them (`Shape2InputLink`): as shapes3. `shape2_depth` draws one as each pixel's depth in from its edge, its corners cut by a pixel count as it's drawn |
| Graphs | textures/ins/graph.c | `texture_graph_fill`, `_frame`, `_icon`, `_arrow`, `_plus`, `_water`: their nodes, variables and shapes, built once |
| Linking | textures/pre/texture.c | `set_texture_graph(world, e, graph)`: `NodeGraphLinker`, `NodeGraphLink`, core `Generate` (a prefab's instances inherit it) |
| Variables | textures/ins/graph.c | `set_texture_graph_variables`: on `ProcessStart`, each variable its graph has ("fill", "outline", "thickness", "corner", "seed", ...) its process's own, from its texture's components, of its graph variable's type (else an error) |
| Nodes | textures/com, eve/_.c | a tag each; as its process reaches it (`Begin`), its observer adds its Draw tag to its "texture" input's texture, linking the process, and writes its "texture" output |
| Drawing | textures/sys/draw.c, gen/draw.c | a system per Draw tag: reads its node's pins (`node_input_typed`: `ColorValue`, `ByteValue`, `IntValue`, `FloatValue`), draws, adds core `End`: the node ends (nodes/eve) |
| Output | `TextureOutputNode` | its texture `TextureDirty`: uploaded |
| Waiting | textures/fun/generate.c | `texture_generate` (a graph's Generate), `texture_generating` (Generate pending, or core `Generating`: its process or its generator running): tilemaps, block uvs and bars wait on it |

## Nodes

| Node | Pins | Draws |
|---|---|---|
| fill | color | the whole texture, made its size (every graph's first: cleared) |
| fill shape2 | shape, color, inset, width, corner, gradient | its region: its shape's pixels (none: the whole texture) from inset deep, width deep; shaded lighter at its top by gradient |
| bevel | shape, inset, corner, light, dark | its region's first ring: lighter where outside is above or left, else darker |
| noise | shape, inset, width, amount, seed | its region brightened by up to amount a channel, a hash of seed and pixel (no shared random state) |
| outline | fill, color, thickness | its fill coloured pixels within thickness of another (or the side) |
| glow, shade, model bake | [modules/nodes.md](../modules/nodes.md#model-icons) | a model's icon |
| water | color, seed | ripple frames (`TextureFrames`), the first shown; `texture_animate_system` plays them |
| output | | `TextureDirty` |

## The graphs

| Graph | Nodes |
|---|---|
| fill | fill, output |
| frame | clear, fill shape2 "accent" (corner), fill shape2 "outline" (corner + thickness), fill shape2 "fill" (inset thickness, gradient), bevel, fill shape2 rule (inset thickness + 2, width 1 if big), output |
| icon | clear, fill shape2 circle "outline", fill shape2 circle "fill" (inset thickness + 1), output |
| arrow, plus | clear, fill shape2 (a union: a shaft and a triangle, two bars) "fill", outline, output |
| water | water, output |

## Before and after (tst texture_graphs)
15 cases (src/textures/tst/compare_cases.c), drawn by the old generators into src/textures/tst/ref/*.bmp (at 98e2cb72d,
before they were removed), compared with their graphs' drawings; each case's before, after and diff saved in
tst/textures/texture_graphs/.
- Arrows, pluses and water: the same pixels.
- Frames: the same, but for the bevel and rule now following the cut corners too (18 of 3072 pixels on a button) and
  shades within 1 (a gradient and bevel shaded one after the other).
- Icons: circles even about their centre now (from pixel centres, the old one's odd radius fix gone): a 48 pixel icon's
  ring a pixel off in places (108 of 2304), a 33 pixel one the same.
- Rechecked 2026-12-13: the old generators (98e2cb72d, a test drawing the 15 cases) match the refs exactly, 0 pixels
  in each; the graphs against them: arrows, pluses, water and icon_33 0 pixels, frames 0-18 pixels off by more than 1
  (frame_button 18 of 3072), icon_48 108 of 2304.
- Noise: no texture used it (`TextureAddNoise` was never added): the noise node is seeded now, tested on its own.

## Performance
`perf_texture_graphs` (300 button frames at once, 96x32, release, software gl, 2026-12-13; drawing: the time over idle
frames' 22ms, a texture):

| | frames | drawing a texture | slowest frame |
|---|---|---|---|
| old generator (98e2cb72d) | 1 | 0.056 ms | 39 ms |
| frame graph | 15 | 0.192 ms | 52 ms |

At 3000 textures (quiet machine, 3 runs each, 2026-12-13), where frame noise no longer dominates: the old generator
0.008-0.012 ms a texture in 1 frame, the frame graph 0.166-0.181 ms in 15 (merges ~390 ms, observers ~290 ms of
~840). Accepted as is: frames late are fine (modules wait on each other), and cutting it meant removing lifecycle
state the modules rely on (`Dirty`, see plans/nodes2.md on branch nodes2, not merged).

Per system (flecs' times, over each one's idle rate, the 300 textures):

| | old | graph |
|---|---|---|
| drawing systems | 13.5 ms (frame_texture) | 27.5 ms (fill_shape2 19.4, bevel 4.7, fill 3.4) |
| merges + observers | 0.1 ms | 76 ms |
| commands | 302 | 29254 |
| gpu uploads (app_gpu_end) | 17 ms | 68 ms |

Since: node_variable_override (a value only where it differs from the graph's) and outputs in place (a node drawing
on its input texture makes no value per run, `spawn_node_output_in_place`; one making a new texture, a combine, writes
its own): 23830 commands, merges + observers 55 ms. The rest is the node lifecycle, ~8 commands a node step.

Per texture now (perf_texture_graphs logs them): 48 adds, 27 removes, 7 sets, ~1040 observer runs. The observers
are flecs' own (links, relationships, non fragmenting tags), not modules': filtering texture observers on `TextureRun`
(as models' `ModelRun`) changed nothing measurable. Next: the node lifecycle's links and tags per step (nodes core).

The cost was entity churn: each run's process, its variables, outputs and Draw tags are ~100 commands a texture,
merged and observed. Then drawing: three fill shape passes where the old did one. Then uploads: a texture is
uploaded blank at spawn and again when drawn (the old drew before its first upload).
`stress_texture_graphs`: 200 frames regenerated every frame for 40 frames, a quarter
deleted mid storm: their last colours, 150 processes at most (one each), no processes or variables left.
A node costs about two frames (it ends one frame, the next begins
the next): a frame's 7 nodes ~14 frames from Generate to upload, where the old generator drew in its frame. Hovering a
button (its fill colour), a crosshair's colour and resizing a window redraw it so: the change shows ~14 frames later.
Since 2026-12-14 texture graphs run by their stacks (doc/howto/nodes.md: `NodeGraphStacked`), all their nodes at once,
no process: `perf_texture_graphs` (release, the same 300): texture_stack_system 13.5 ms (0.045 ms a texture), 2
commands a texture (620 from ~24950), merges and observers ~0, done in 10 frames by the budget (2 ms a frame of
drawing, `texture_stack_budget`: tst texture_stack_budget).

## Stays as is
- Cracks: drawn from a block's `VoxCracks` as it's hit, not a blueprint
- Tilemaps: packing other textures, then their uvs
- Noise textures (`NoiseTexture`, blocks' fallback): its "none" type is a debug diamond, not a generated look
- Noise (a block's plain texture, dirt): its fill varied by its seed (VaryNode), then its border (BorderNode), the old generator's
  pixels exactly (tst texture_noise_graph)
- Glyphs: one graph for every glyph (ui/glyphs/ins/graph.c), its glyph node drawing the character from its font, a
  mask coloured as it's drawn (TextureMask)
- Data drawn textures (maps from terrain, vox textures, the editor's): their data isn't a graph's
  yet; each has its own tag (`GenerateTilemap` then `GenerateTilemapUVs`, `GenerateVoxTexture`,
  `GenerateTunkTexture`), set with core `Generating` (`generate_begin`, `generate_end`)
