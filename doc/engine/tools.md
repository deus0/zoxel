# Tools

Scripts in [bsh/tools](../../bsh/tools) for looking into the game, not testing it: each runs the game with a flag of its
own that does one job and quits, and writes what it found in `tst/<tool>/`. Run one with `bash bsh/tool.sh <name>`
([bsh/tool.sh](../../bsh/tool.sh)), `bash bsh/tool.sh list` for them all. They aren't tests (`tst.sh all` doesn't
run them, nothing passes or fails), but tests can call the same functions.

How a tool is made: it lives in its module's `dbg/`, never in `tst/`. A launch argument of its own (`--maps`, `spawn_launch_args`) turns on a main thread
system (its query needs a tag only that argument adds, so it costs nothing till then) that sets up what it needs, waits for it, writes its output and
calls `engine_end()`. The script builds, runs the dev binary with the flag (hidden: `--background --nosaves`) and turns
its `.bmp`s into `.png`s if imagemagick is there.

Its script sources bsh/devops/pictures.sh, which builds and runs the game with no display and leaves pngs (bsh/tools/color_themes.sh
with src/colors/dbg/themes_view.c is the shortest example).
Older captures still run through the test runner (`zox_tst_set_tool`, listed as `[tst] tool: <name>`, in no suite): screenshot,
flyby, view_town, view_particles, view_dungeon, view_chest and others. They move to `dbg/` ([refactors](../todo/refactors.md)).

## Finding a module or a system

```sh
bash bsh/find/module.sh chunk                   # a module: its name, folder and doc
bash bsh/find/system.sh lod --module chunks3    # a system: where it's written, where it's registered, its query
bash bsh/find/observer.sh Generating            # an observer, the same: what reacts to a change
```

The word can be in a query too, i.e. every system that uses `RenderDistance`. In a terminal they show a list to type into,
with a preview. In a pipe or a script they print every match and ask nothing.

## Documentation tools

Run these from the checkout. Pass files or directories to scope the command. The default scope is `doc/`.

```sh
bash bsh/docs/check.sh doc/patterns
bash bsh/docs/stats.sh --all doc/patterns
bash bsh/docs/find.sh --headings 'process|graph' doc
bash bsh/docs/find.sh --section '^## 9\. Git$' doc/howto/onboarding.md
```

- `check.sh` checks local Markdown destinations, heading anchors, explicit HTML anchors and concrete
  inline source paths under `src/`, `gam/`, `bsh/` and `res/`. It skips external URLs and fenced examples.
  Source links can use `:12` or `#L12` for a line. Any issue gives a nonzero exit status.
  The generated headers `src/modules.h` and `src/_/_.h` can be absent in a clean checkout when referenced without a line or anchor.
- `stats.sh` shows directory totals. `--all` adds individual documents. Estimated tokens are bytes
  divided by four, rounded up.
- `find.sh` takes a case-insensitive ripgrep expression and prints paths, line numbers and excerpts.
  `--headings` searches ATX heading lines. `--section` matches headings and prints the Markdown from each
  matching heading through its subsections, stopping at the next heading of equal or higher level.
  `--all` shows every match or issue in the search and checker.

## Screenshots

`bash bsh/tool.sh screenshot` captures what the player sees once spawned, to `tst/screenshot/<flags>_<time>.png`, so
runs never overwrite each other (`xr-sim_vulkan_20261211_093509.png`):

```bash
bash bsh/tool.sh screenshot                          # the player's view, a png
bash bsh/tool.sh screenshot --xr-sim                 # the XR simulator's two eyes side by side (1440x720)
bash bsh/tool.sh screenshot --xr-sim --vulkan        # the vulkan build
zox_tst_seed=666 bash bsh/tool.sh screenshot --bmp   # the same world each run, a bmp
```

It runs the screenshot capture through `bsh/tst.sh` (`zox_tst_screenshot=<file>` names it); its other flags are the
game's. A screenshot's format is its extension: `.png` to look at, `.bmp` for tests to read back
([graphics/fun/screenshot.c](../../src/graphics/fun/screenshot.c)).

## web_view: a page in a headless browser

`bash bsh/tool.sh web_view zixel --args "--autostart" --wait 30` opens a game's web build (made by `bsh/devops/web.sh`)
and saves a picture and the page's console to `out/web_view/`. It fails if the page had an error. It can press keys, run
javascript and take more pictures on the way, and opens any other page too, i.e. the site's. Its options are at the top
of [web_view.sh](../../bsh/tools/web_view.sh). Drawing is in software there, so give a game time.

## play: the game played from a shell

`bash bsh/tool.sh play start`, then `bash bsh/tool.sh play <shot> "click 230 230" "key f1" ..`: the game offscreen,
played through its control pipe (`--control`), a screenshot after each batch in `tst/play/`. It keeps running until
`play stop`. See [playtest.md](../howto/playtest.md).

## view_graph: a realm's graph in the editor

```bash
bash bsh/tool.sh view_graph                        # the biggest graph in a generated realm (seed 666)
bash bsh/tool.sh view_graph head                   # the first graph named "head"
bash bsh/tool.sh view_graph sound_organ            # the graph every realm's organ is made by
```

A zoxel realm generated on the menus, one of its graphs opened in the editor's nodegraph window
([editor/ins/nodegraph/](../../src/editor/ins/nodegraph/_.c)), saved to `out/graph_view/1_graph_view.png`: the
game's `--graph-view` (src/editor/dbg/graph_view.c). In the game itself: the inspector's "open graph" row.

## Nodegraph

Run a saved model or texture graph through its content module. The first run
builds a headless binary for that module. Later runs reuse it. Outputs default to
`out/<nodegraph_name>/` at the repository root, using the template name or input
filename stem. Use `--output` to keep separate runs for comparison.

```bash
bash bsh/tool.sh nodegraph --schema
bash bsh/tool.sh nodegraph --template coin
bash bsh/tool.sh nodegraph --template texture-noise --depth 6 --seed 42 --metrics
bash bsh/tool.sh nodegraph --template texture-noise --seed 42 --preview
bash bsh/tool.sh nodegraph --template gravity-cube --frames 4 --depth 4
bash bsh/tool.sh nodegraph --input head.graph --depth 6 --seed 666 --seeds 2 \
    --snapshots --views --metrics --output tst/nodegraph/head-baseline
bash bsh/tool.sh nodegraph --input head.graph --depth 6 --seed 666 --seeds 2 \
    --set node:1:Shape3Size=8,11,12 --snapshots --views --metrics --nobuild \
    --output tst/nodegraph/head-edited
```

Use an editable property on the specified step or target a named graph variable
with `--set var:NAME:PROPERTY=VALUE`. Model graphs accept MagicaVoxel (`.vox`),
native octree (`.zvox`), and Shape3 graph bindings. Texture graphs accept Shape2
graph bindings. Replay
bindings from `settings.txt` when reopening a resolved graph that uses external
assets.

Each run writes its resolved graph, settings, generation log, and JSONL metrics.
Model results include `.vox`, `.zvox`, and front-view `.png`. Use `--views` for
right and top previews. Texture results are RGBA PNGs with sides of `2^depth` pixels.

The final result uses `seed-N` and snapshots add `-step-NN` in execution order.
Use `--no-snapshots` for final results only. Model runs with `--frames N` use one
seed across all frames and add `-frame-NNN` in frame order, starting at zero.
Multi-seed model runs write a comparison of the front previews in seed order.

`--preview` writes `nodegraph.png` in the same output directory. An isolated
Editor build opens the resolved graph offscreen and restores its asset
bindings. The picture shows the first seed and frame in the editor's graph
layout, including its step images and final result. The tool sizes the canvas
for the graph at normal label size and hides the menu and window controls.
Execution reads left to right within each band. Inputs sit on the left and the
final result sits on the right. Ordinary exports run headlessly, and
`--preview` includes step images even when `--no-snapshots` skips individual
snapshot files.

The dotted canvas follows the graph as you pan and zoom. Green headers mark
entries, amber headers mark terminal nodes, and blue headers mark processing
steps. The white sockets beneath a header carry execution. Side sockets use
the data type's color. Editable values sit in inset fields next to their
labels, and snapshots sit in the darker wells below the properties.

Click **Start** or its output socket, then click a node's execution input to
set the entry. Repeat the connection to disconnect it. An execution output
can also insert a loose node into a model or texture chain. Use the canvas's
right-click menu to create nodes and typed variables. Right-click a node's
title and choose **Move node**, then right-click the destination.

Select a variable or data output, then select an input's socket or label to wire it.
The editor checks value types and execution order. Right-click a connected
input and choose **Disconnect** to restore its local value. Edit local
numbers, vectors, and colors in their fields, then press Enter. Booleans
use toggles and WFC mode uses a dropdown. Click **Properties** to fold away
node settings such as box dimensions, color ranges, and solver settings.

Edits affecting execution queue a fresh preview. The current run finishes
on its own copy while the editor accepts more changes. The next run uses
the latest values and wiring. Texture previews use the graph's color and
frame settings, with the random seed controlled by **Next seed**.
Step snapshots appear under the properties,
and the output connects to the final result. Use **Save graph** and
**Open saved** in the canvas menu to round-trip edits and authored positions.

See the [nodegraph file format](../io/nodes.md) for saved values, links, layout
hints, and external bindings.

Run `bash bsh/tests/nodegraph_preview.sh` to verify model, texture, and large
graph captures. Use `--build` to refresh the binaries or `--nobuild` to reuse them.

Run the reusable examples in [raw/graphs](../../raw/graphs) with:

```bash
bash bsh/tool.sh nodegraph_examples --seed 666
```

Find the exports in `out/graph-examples/seed-666/`. The runner generates the
head and coin first, then binds their native voxel files to the WFC graphs.
WFC2 also loads the checked-in Shape3 guide. The branching texture graph
uses `--layout-only` to capture both branches and their shared variables.
Executable texture and model stacks run a single chain.

A sound graph (raw/graphs/sounds: organ, chord, square, tremolo, vibrato, bell) exports a second of its sound at a3 as
`seed-<n>.wav`, and each step's signal as `seed-<n>-step-<k>.wav`. `bsh/tools/wav_check.c` checks the sound (clipping,
holes, clicks) and draws each wav's waveform beside it, whole above and a hundredth of a second below. A slow oscillator
(a harmonic of 0.0227 is 5hz) wired to an amplitude or a phase makes a tremolo, a vibrato or a fade.

`timings.tsv` reports the elapsed generation and preview times separately,
including each process's startup and file export. Preview timings exclude
build time and include the editor replay, rendering, and PNG capture.
Each `preview.log` also records the canvas's UI entity count, time to settle,
and mean wall time across three settled frames. These readings include the
editor frame and software rendering.

`metrics.jsonl` records elapsed generation time before export. Model runs also
record WFC attempts, fallbacks, failures and peak solver workspace. The process
report records startup time and Linux peak RSS. The launcher records the
binary size in `binary-bytes.txt`.

Sample headless Linux release runs with snapshots enabled and seeds starting at
666. Generation time excludes file export.

| Template | Inputs | Startup | Mean generation per result | Peak RSS |
| --- | --- | ---: | ---: | ---: |
| Coin | Depth 6, two seeds | 39.3 ms | 3.19 ms | 28.7 MiB |
| Texture noise | 32 × 32, two seeds | 15.4 ms | 0.65 ms | 13.2 MiB |
| Gravity cube | Depth 4, one seed, three frames | 37.4 ms | 2.94 ms | 30.6 MiB |

An isolated Linux release run of the same depth-6 head graph across 16 seeds
used a 4,011,696-byte binary. These timings include graph scheduling.

| Snapshots | Startup | Mean generation per seed | Peak RSS |
| --- | ---: | ---: | ---: |
| Off | 40.8 ms | 4.73 ms | 31.5 MiB |
| On | 40.9 ms | 7.68 ms | 40.8 MiB |

Run `bash bsh/tests/nodegraph_cli.sh --build` for the focused CLI regression.
To check editor compatibility, run the existing editor save test with a CLI
export as an additional fixture:

```bash
zox_tst_cli_graph="$PWD/out/coin/resolved.graph" \
    bash bsh/tst.sh nodegraph_save --module editor
```

To generate a WFC2 chicken head, first export the base head graph at depth 4
to `tst/nodegraph/head-source`, then create a guide and bind both models.

```bash
bash bsh/tool.sh nodegraph --template shape-box --depth 4 --output tst/nodegraph/guide
bash bsh/tool.sh nodegraph --template wfc2 --depth 4 \
    --bind source=tst/nodegraph/head-source/seed-666.zvox \
    --bind detail=res/voxes/characters/chicken.vox \
    --bind guide=tst/nodegraph/guide/resolved.graph \
    --set node:1:Shape3Position=1,7,0 --set node:1:Shape3Size=8,11,12 \
    --snapshots --views --metrics --output tst/nodegraph/chicken-head
```

For a matched automatic discovery comparison, keep the graph, input bindings,
depth and seed range fixed and change only the enable byte.

```bash
for discovery in 0 1; do
    bash bsh/tool.sh nodegraph --template wfc2 --depth 4 --seed 666 --seeds 32 \
        --bind source=res/voxes/blocks/flower.vox --bind detail=res/voxes/blocks/flower.vox \
        --set "node:1:WfcAutoFeatures=$discovery" --nobuild \
        --output "tst/nodegraph/flower-features-$discovery"
done
```

An enabled node writes `features-STEP-source` and, for WFC2, `features-STEP-detail`
as CSV, JSON and a front projection PNG. The CSV gives each site's coordinates,
material, score, class flags, material-cluster ID, occupied-neighbour mask and
mirror-axis mask. Class flags are material 1, surface 2, protrusion 4, bridge 8,
and mirror 16. The neighbour mask uses −X, +X, −Y, +Y, −Z, +Z in bit order.
Red in the preview marks material sites, green marks thin structures, and blue
marks mirror matches. `metrics.jsonl` records the feature and connectivity counts,
occupancy hash, and WFC time per seed in both runs. See [Models](../modules/models.md#automatic-wfc-feature-discovery)
for property ranges and benchmark results.

Enable hierarchy on the WFC step and request snapshots to inspect its passes.

```bash
bash bsh/tool.sh nodegraph --template wfc2 --depth 4 --seed 666 \
    --bind source=res/voxes/blocks/flower.vox --bind detail=res/voxes/blocks/flower.vox \
    --set node:1:WfcHierarchy=1 --set node:1:WfcHierarchyLevels=3 \
    --snapshots --metrics --output tst/nodegraph/flower-hierarchy
```

Each `seed-N-step-STEP-scale-FACTOR.png` shows the front and right views of one solved lattice.
Scale 1 is the finest solver lattice. The usual final model previews also include WFC2's full-volume projection.
For an off/on comparison, hold all properties and the seed range fixed except for `WfcHierarchy`. Use
`structure_overlap / structure_union` from `metrics.jsonl` for the occupancy intersection-over-union
against the source sampled in the output box. The report also records solved and skipped coarse passes.

## portals: which towns lead where

```bash
bash bsh/tool.sh portals            # seed 1, 96 x 96 regions round the middle
bash bsh/tool.sh portals 666        # another world
```

The portals between towns ([portals](../modules/portals.md#between-towns)) as planned from the seed, over the continents' land, in
`out/portals/` (`src/towns/dbg/portals_map.c`): `<seed>_portals_map`, a dot a town and a bigger one a city, the two of a pair in the
same colour, grey for one without; `<seed>_portals_links`, the same with a line from each to its other. Pngs with
imagemagick, bmps without.

## maps: world generation as images

```bash
bash bsh/tools/maps.sh                 # seed 666, tunks only (~17s)
bash bsh/tools/maps.sh --seed 42       # another world
bash bsh/tools/maps.sh --chunks        # chunks too, for the top blocks map (~60s)
bash bsh/tools/maps.sh --nobuild       # the last build
```

The maps of the 3 x 3 regions round region 0, 0 (1536 x 1536 blocks with 16 block chunks), a pixel a block, x to the
right and z down from the regions' low corner, in `tst/maps/`:

| Map | Shows |
|---|---|
| `height` | the ground, dark low to light high, water blue over it |
| `biome` | a colour a biome |
| `vegetation` | dirt, grass, weeds, trees, flowers (what the tunk planted) |
| `town` | towns' maps: walls, gates, homes, roads, street lamps, highways |
| `blocks` | each column's top block's colour (`--chunks` only) |
| `lod` | each tunk's lod, dark coarse to light full: maps far from the middle are coarser |
| `overview` | heights with towns and highways over them, region borders white |

What the regions planned is written beside them (`src/towns/dbg/maps_plan.c`), as the data and not its pixels:

| File | Holds |
|---|---|
| `plan` | over the heights: mountains white circles, towns violet with their gates red, dungeons pink, tunnels brown with their mouths orange, nodes white; a road green on its ground, yellow filled, red cut, cyan over water; a link left out dashed dark red |
| `regions_mountain` | what mountains add to the land, brighter the more |
| `zones.tsv` | each town (its gate), mountain and dungeon: its middle, size (a mountain's radius) and ground |
| `caves.tsv` | each tunnel's segments, its radius, whether it's a mouth |
| `nodes.tsv` `highways.tsv` | the lattice's nodes, kept or left out; each road's ends, drawn or why it was left out |
| `along.tsv` | each road a block at a time (8 with `--regions`): ground before it, water, its deck, what its tunk drew (height, town map, lod), the highest tunnel under it |
| `dump.tsv` `legend.tsv` | the dump's facts (seed, blocks a pixel, the sea, its maps); what each map's colours are, by value and name |

```bash
bash bsh/tool.sh maps --full           # every tunk at full detail, so along.tsv compares blocks (~30s)
bash bsh/tool.sh maps --side 203       # a road of the last dump from the side, by its id: side_203.png
zox_maps_out=out/a bash bsh/tool.sh maps    # another folder, to compare two
bin/maps roads tst/maps --roads         # a line a road
bash bsh/tool.sh maps --regions 8      # 17 x 17 regions, 8704 blocks a side, no tunks (~30s with no build)
```

`--regions <n>` draws far past what tunks reach ([maps_regions.c](../../src/towns/dbg/maps_regions.c)): the regions alone
are loaded, out to `region_far`, and the land is worked out a pixel every 8 blocks, as tunks at full detail would have it.
It writes `regions_height`, `regions_biome`, `regions_lod` (each region's `SimulationLod`, white in full), `regions_plan`
(towns, mountains, dungeons and roads) and `regions.tsv` (a row a region: its lod and what was placed in it), and the
tables above.

The run ends with the roads summed up ([roads.c](../../bsh/tools/maps/roads.c)): blocks over water and dammed, filled
and cut, over a tunnel or a mouth, the biggest step, and the pieces the roads are in with the towns on the biggest. It
draws the six roads farthest off their ground from the side: deck orange, ground brown, water blue, a fill yellow (teal
in water), what a cut took pink, tunnels dark. Roads of nodes outside the 9 regions that reach in aren't listed.

- A world of its own, no player and no game: a realm and terrain made from the menus, a stream point in the middle of
  region 0, 0, streamed far 68 (streaming is a circle, 68 reaches the 9 regions' corners).
- Tunks only by default (`zox_terrain_no_chunks`): their maps, the regions' towns and the towns' roads generate, no
  chunks, no meshes.
- The same seed draws the same images, byte for byte: compare a change's maps before and after.
- Game flags: `--maps`, `--maps-chunks`, `--maps-regions <n>`, `--maps-slice <x,z,x,z>`, `--maps-seed <n>`, `--maps-out <folder>` ([commands.md](commands.md)).
- Code: [towns/dbg/maps_dump.c](../../src/towns/dbg/maps_dump.c).

### Its numbers

```bash
bash bsh/tool.sh maps --stats          # the last dump (under 1s), printed at the end of a dump too
bash bsh/tool.sh maps --stats out/a    # another folder
```

What the land is, from the files a dump left ([stats.c](../../bsh/tools/maps/stats.c)), kept there as `stats.tsv`:

- **repeats**: each map moved along itself, along x then z. `!!` where it lines up again, else where it's likest (0% is
  what chance gives). Only repeats shorter than 7/8 of the map can be seen, so look with `--regions 8`.
- each map: the share of each name in its legend. One of values (heights) has a histogram, others their patches: how far
  across the patch a place is in, and how far a straight walk goes before it changes.
- towns: how many, how far to the nearest other, and from the start (the middle of region 0, 0) to the nearest
- roads: their length, the share over water or a dip (a bridge or a causeway) and deep under the land (a tunnel or a
  cutting). Where tunks were drawn, how much of that is open under it or roofed.

Any `.bmp` the dump saved is read. One with no rows in `legend.tsv` is read by its colours, or its brightness past 32;
`maps_legend_row` ([maps_legend.c](../../src/towns/dbg/maps_legend.c)) names a new map's.

### Two dumps

```bash
bash bsh/tool.sh maps --compare tst/before tst/after      # two folders (5s for 1536 x 1536), into tst/maps_compare
```

What a change did ([compare.c](../../bsh/tools/maps/compare.c)): the share of each map that changed, `changed_<map>.png`
and the numbers of both side by side. The old map is dimmed under it. Heights are red where they rose and blue where
they fell, other maps are in their new colours (magenta where those are too dark to see).

### Many seeds

```bash
bash bsh/tool.sh maps --seeds 1-12                  # 5 x 5 regions each (~3.5s a seed, four at once), into tst/maps_seeds
bash bsh/tool.sh maps --seeds 7,42 --show height    # these seeds, other maps than biome,plan
```

`sheet.png` has each seed's maps under its numbers, `sheet.tsv` the numbers ([sheet.c](../../bsh/tools/maps/sheet.c)).
Odd worlds are named in orange: mostly sea, one biome, no town near the start, repeats. A seed's whole dump is kept in a
folder of its number, for `--stats` or `--compare`.

### From the side

```bash
bash bsh/tool.sh maps --slice -500,140,500,140      # from one point (x,z) to another (~45s for 1000 blocks), into tst/maps_slice
```

`slice.png` is what the chunks along a line really hold ([maps_slice.c](../../src/towns/dbg/maps_slice.c) reads them,
[slice.c](../../bsh/tools/maps/slice.c) draws them): blocks in their own colours, roads orange, caves dark, dungeon rooms
violet. The white line is the land before anything was built, bluer sky under it was dug out. What the line meets is named
over it and listed with its place: towns, roads, bridges (open under the road), tunnels (blocks over it), dungeons, caves,
water. The planned roads of a dump are drawn in the same view by `--side <road>`.

### What generation costs

```bash
zox_maps_out=tst/before bash bsh/tool.sh maps --slice 100,440,420,440    # each commit's dump, chunks' steps too (~12s)
zox_maps_out=tst/after bash bsh/tool.sh maps --slice 100,440,420,440
bash bsh/tool.sh maps --compare tst/before tst/after                     # their costs side by side
```

Every dump leaves what its steps took, at the end of its numbers: how many regions, tunks and chunks were made (at each
lod), each step's cpu time over every thread, and that for each one made. `cost.tsv` and `made.tsv` hold them, from the
profiler's spans ([maps_cost.c](../../src/towns/dbg/maps_cost.c)). A slice is the quick one with chunks, all at full
detail; a whole dump has every lod, `--full` all at the finest. The same build differs by about a tenth from run to run.
A step's time isn't split by lod: its system's span is only its whole.

## dungeon_map: dungeon layouts as an image

```bash
bash bsh/tools/dungeon_map.sh              # seeds 666 to 681 (~1s after the build)
bash bsh/tools/dungeon_map.sh --seed 42    # others
bash bsh/tools/dungeon_map.sh --nobuild    # the last build
```

`tst/dungeons/layouts.png`: 4 x 4 layouts, each zone sized by its seed (48 to 128 blocks a side, the spawner's range),
2 pixels a block, x right and z down, seen through the floor's first air layer. Each block is drawn as chunks carve it
(`dungeon_voxel_at`). Blue steps brighten toward the surface, shaft openings are red, and the placement zone is
outlined in yellow. The exits use a synthetic flat surface. The log lists each layout's rooms, corridors, loops
and exit type.

- Pure: the layout from its seed alone, no world, written at boot, then the game quits; png from graphics' own writer.
- The same seed draws the same image: compare a change to the generator before and after.
- Game flags: `--dungeon-map`, `--dungeon-seed <n>`, `--dungeon-out <folder>` ([commands.md](commands.md)).
- Code: [dungeons/dbg/map.c](../../src/dungeons/dbg/map.c), the module: [dungeons.md](../modules/dungeons.md).

## view_dungeon: a real dungeon from inside

`bash bsh/tools/view_dungeon.sh` (`zox_tst_seed=<n>` for one world) moves the player into the nearest generated
dungeon with stairs and looks up from the entrance room. If only shafts are available, the player drops in
through the nearest shaft. The tool saves `dungeon_view.png` and, when present, `dungeon_chest.png` under
`tst/dungeon/dungeon_view/`. It logs the exit, the room, where the player stood and the voxels inside.
Tool `dungeon_view`
([gam/zoxel/world/tst/dungeons](../../gam/zoxel/world/tst/dungeons/view.c)).

## view_cave: a cave's mouth and its tunnel

`bash bsh/tools/view_cave.sh` (`zox_tst_seed=<n>` for one world) stands the player in front of the nearest cave mouth,
then inside its tunnel with glow stones set in its walls. It saves `cave_mouth.png` and `cave_tunnel.png` under
`tst/cave/caves/cave_view/`. Tool `cave_view` ([gam/zoxel/world/tst/caves](../../gam/zoxel/world/tst/caves/view.c)).

## view_chest: a chest opening

`bash bsh/tools/view_chest.sh`: the test level, a chest placed in front of the player. Captures to
`tst/vodes/chests/chest_view/`: `chest_shut.png`, its lid alone half way (`chest_swing.png`) and open (`chest_lid.png`), then
opened by the player with its "Chest" window and the inventory's (`chest_open.png`). Tool `chest_view`
([gam/zoxel/blocks/tst/vodes](../../gam/zoxel/blocks/tst/vodes/chest_view.c)), the chests: [vodes.md](../modules/vodes.md).

## view_blocks: every block kind's vox

`bash bsh/tool.sh view_blocks` (one kind: `zox_tst_block=dirt bash bsh/tool.sh view_blocks`): each block kind's vox,
made by its node graph (models/ins/block_graphs.c), drawn by the game. A screenshot a kind,
`tst/debug/block_views/<kind>.png`, and all of them on one sheet, `blocks.png`. A shot is a grid of 12 views: a row a
depth (4, 5, 6: 16, 32, 64 voxels a side), a column an angle (4 corners, from above), a label in each view's bottom
right naming its kind and depth. The kinds are tst block_vox_graphs'. Tool `block_views`
([src/debug/tol](../../src/debug/tol/block_views.c)), the graphs: [block_vox_nodes.md](../plans/block_vox_nodes.md).

## view_realm_blocks: a realm's blocks or items

```bash
bash bsh/tool.sh view_realm_blocks                              # the ground's, from 4 realms
bash bsh/tool.sh view_realm_blocks all --realms 4               # every block, a picture a realm
bash bsh/tool.sh view_realm_blocks "crate,block_dirt_2,snow"    # these, a second of a name by its ID
bash bsh/tool.sh view_realm_blocks items --out out/items        # its items, into another folder
```

Each block as the game generates it, in its realm's colours, from a corner so three sides show, labelled with its name and
its realm's seed. Use it after a change to a block's graph, a motif or the colours: the shapes of a kind should stay the
same down the realms, the colours change ([blocks.md](../design/blocks.md)). Seeds are 1 to `--realms`, so a picture before
and one after a change compare.

- Writes `realm_<seed>.png`, 7 a row, into `tst/realm_blocks`, and `realms.png` with all of them when each is one row
- About 20 seconds a realm for all, `--nobuild` for the last build
- The game does it, hidden, with `--blocks` ([src/debug/dbg](../../src/debug/dbg/realm_blocks.c)) and quits

## view_smash: smashable blocks being broken

```bash
bash bsh/tool.sh view_smash --seed 7 --out out/seven    # out/smash and seed 1 unless told
```

A realm's first three smashable blocks (`BlockSmash`) on a floor over its player: whole, chips flying, three depths of
cracks, the break, falling, lying, as `<seed>_<picture>.png`. Use it after a change to how blocks smash
([vodes.md](../modules/vodes.md#smashable-blocks)). About a minute, the game's `--smash-view`, drawn in software.

## view_music: a realm's songs in the music editor

```bash
bash bsh/tool.sh view_music 7 --out out/seven    # out/music and seed 1 unless told
```

The [music editor](../editor/music.md) on a realm's overworld song at its start, then part way through playing, then on its
towns' zoomed out beside the inspector: `<seed>_1_start.png`, `_2_playing`, `_3_town`. It prints both songs: style, tempo,
mode, notes, length and instruments. Use it after a change to the editor or to the [styles](../modules/audio.md#styles).
About a minute, the game's `--view-music`, drawn in software.

## listen: the sounds of tests

```bash
bash bsh/tool.sh listen                             # the tests with sounds: songs, battles, voices, instruments, jingles
bash bsh/tool.sh listen music_styles music_battle   # out/listen/<test>/*.wav
```

The test runs as ever and also writes what it made, for you to hear. Without the tool no test writes a sound. In a test:
`zox_tst_listen_wav`, and `zox_tst_listening` around work that's only for it
([listen.c](../../src/sounds/tst/listen.c)).

## poly_terrain: a poly terrain's heights as an image

```bash
bash bsh/tools/poly_terrain.sh             # seed 666 (~2s after the build)
bash bsh/tools/poly_terrain.sh --seed 42   # another island
bash bsh/tools/poly_terrain.sh --nobuild   # the last zeland build
bash bsh/tools/poly_terrain.sh --player    # the game's view instead: round the character from its orbit camera
```

`tst/poly/views.png`: the island's mesh from 4 sides (yaw 45, 135, 225, 315, as far out as the island is wide), from tst
`poly_views` (`poly_view_1.png` to `_4`, a test build in tst/bin/tst_poly). `tst/poly/heights.png`: the island seen from above, 4 pixels a cell, x right and z down, coloured as the mesh will be
(sand, grass, rock on steep faces, snow on top, `poly_color_at`), lit from the north west, the sea blue over it.

- The map needs no world: the heights are pure (`poly_height_generate`), written at boot and the game quits. The
  views spawn the terrain in the menus, the ui hidden, and move the menu camera round it.
- `--player`: `tst/poly/player_views.png`, zeland played, its character at its start and the orbit camera turned
  0, 90, 180, 270 degrees round it, at the game's pitch, distance, fog and light, no hud (tst `zeland_player_views`,
  gam/zeland/tst/views.c). How walking it will look, where the map only shows its shape.
- The same seed draws the same image: compare a change to the generator before and after.
- Game flags: `--poly-map`, `--poly-seed <n>`, `--poly-out <folder>` ([commands.md](commands.md)).
- Code: [terrains/poly/dbg](../../src/terrains/poly/dbg/_.c), the plan: [poly terrains](../plans/poly_terrains.md).

## Town screenshots

`bash bsh/tools/view_town.sh` captures the wall, the town interior, and the surrounding
landscape in `tst/town/aesthetic/`. Pass `--readme` to publish resized screenshots to
`doc/screenshot/` with ImageMagick.

## Particle GIF

`bash bsh/tools/view_particles.sh` records the colored bursts over the player and saves
`tst/particles/particles.gif`. The capture uses tiny, flat terrain with UI and NPCs disabled.
Pass `--readme` to resize and publish it to
`doc/gifs/particles.gif` with ImageMagick. The capture uses its own build and logs through the
test runner. `tst.sh all` runs `spawn_particles` for particle behavior coverage.

## Glow views

Glowing things in the dark through the game's camera, in an all air chunk in the void, four views each as pngs
(`clamp`, `bloom`, `soft_bloom`, `filmic_bloom`, doc/plans/hdr.md):

```bash
bash bsh/tools/view_glow.sh          # a glow stone in a closed brick room (tst glow_views), tst/glow/glow_views/
bash bsh/tools/view_glow.sh --lamp   # a street lamp in a rough stone cave (tst lamp_views), tst/glow/lamp_views/
```

`--vulkan` for the vulkan backend (gpu meshed terrain and models), `--nobuild` to rerun. Both are sealed from the
sky, lit by their glow alone.

## Body and Parts comparison

```bash
bash bsh/tools/body_parts.sh           # seed 666 and the tests' default settings
bash bsh/tools/body_parts.sh --nobuild # reuse the current build
```

Runs `body_views`, then writes `tst/body_views/body_front.png` and a side-by-side
`tst/body_views/body_parts_compare.png` using ImageMagick. The comparison uses the generated character's actual 3D part
positions, not a fixed humanoid layout. The run also saves `parts_actual.png`, `parts_scrolled.png` and `gear_actual.png`
for reviewing the Body hierarchy, mirrored limb icons, empty Gear slots, both scroll extremes and tab visibility.

## Still in bsh, to move here

These look at the game through the test harness (they run a `*_views` test): [next.md](../todo/next.md) has moving them.

| Script | Runs | Saves |
|---|---|---|
| `bsh/tools/body.sh` | tst body_views | the player's character from 4 sides |
| `bsh/tools/poses.sh`, `bsh/tools/ik_poses.sh` | tst body_poses, ik_poses | its poses, for holes in its skin |
| `bsh/tools/walk.sh`, `bsh/tools/punch.sh` | tst walk_views, punch_views | the walk and the punch as gifs |
| `bsh/tools/model.sh` | tst model_views | a realm model from 4 sides |
| `bsh/tools/gpu_lights.sh`, `bsh/tools/gpu_mesh.sh` | tst gpu_light_views, gpu_mesh_views | gpu meshing's views |
| `bsh/tools/compare_backends.sh`, `bsh/tools/compare_meshing.sh` | screenshot tests on both | how alike opengl and vulkan, cpu and gpu meshing draw |
| `bsh/tools/sample_report.sh` | (a ZOX_SAMPLE file) | where slow frames go |
| `bsh/stats/code.sh` | (src) | each module's size |
| `bsh/stats/module.sh` | `_`, `rendering`, `collections` | one module's files, lines, functions, macros, ECS declarations and manual externs |
| `bsh/stats/zox.sh` | none | the whole C/H codebase, with per-module rows and totals |
| `bsh/tools/flyby.sh` | tst lod_flyby | a camera flying the terrain (`flyby.gif`) over a magenta background, its frames' blinks, holes and light pops, the worst as pngs. Frames are read back late, not stalling the game (`--release` for its real speed). Holes: `zox_tst_flyby_pitch=40 zox_tst_flyby_altitude=48 zox_tst_flyby_speed=1 bash bsh/tools/flyby.sh --vulkan --gpu --release`. A tool (`zox_tst_set_tool`), in no suite |
| `bsh/tools/holes.sh` | (a flyby's gif, or a video) | holes counted by a script, not looked at: one-frame magenta away from the background (a chunk blinking out), and magenta not joined to the background past the land (a chunk missing for long); the worst frame as a png. It found the fades' chunk blinks (`--nofades` to compare) |
| `bsh/tools/blinks.sh` | (a gif or video held still: `zox_tst_play_still_gif=1` tst play_still, or a flyby with `zox_tst_flyby_hold=10 zox_tst_flyby_speed=0`) | flicker counted by a script, any colour: a pixel that changes for one frame and comes back; the worst frame as a png with its blinks magenta. It found the house blinking out standing still (the culling race) |
| `tst occlusion_count` | `--vulkan --gpu --release --far 16 --vertical 3`, `zox_tst_occlusion_up` | of the chunks in view, how many a flood through their air and 9 rays a chunk would hide (and their drawn indices), at the spawn and above it; a dense ray grid counts the rays' holes (doc/plans/occlusion_culling.md step 0) |
