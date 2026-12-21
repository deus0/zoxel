# Octrees: audit and refine

The first step of "Trees" (doc/todo/current.md, [tunk_quadtrees.md](tunk_quadtrees.md)): make the octrees
(src/collections/octrees) less code, fewer macros, easier to debug, so a quadtrees module can copy the same patterns
and tunk maps can sit on it. How the trees work and cost: [doc/modules/octrees.md](../modules/octrees.md).

Audited 2026-12-14. Steps 1 to 7 below are done (behaviour and data layout the same); the proposals at the end need
the user.

## What there is

### Node types

| Type | Layout | Declared | Extras |
|---|---|---|---|
| `VoxelNode` | linked `{ ptr, value, type }` | chunks3/com/voxels.c | optimizer (skip air), links |
| `LightOctree`, `BlockLightOctree` (a typedef of it) | basic `{ ptr, value }` | lights3/dat/_.c, lights3/com/_.c | optimizer (no skip) |
| `BoneNode`, `MaskOctree` | basic | chunks3/com/bones.c | optimizer (skip air) |
| `ActiveOctree` | basic | chunks3/com/_.c | none |
| `GravityOctree` | basic | terrains/voxel/gravity/com.c | none |
| `TstNode` (linked), `TstBasicNode`, `TstOctree` (component) | | collections/octrees/tst | tests |
| flat nodes (`uint`: value 8 bits, first child 24) | | fun/flatten.c | the gpu's layout |

Every node is 16 bytes (ptr 8, value 1, padding), `value` always at offset 8: now a `_Static_assert` per type.

### Files

- dat/nodes.c: `octree_length`, `node_type_*`, `OctreeBasic` (unused), `OctreeLink`, `octree_positions`,
  `byte3_octree_array_index`, `side_infos`, `side_offsets` (unused), `side_child_indices`, `dbg_log_octree_errors` (unused)
- fun/base.c: `octree_value`, `octree_set_value`, `octree_child_position(_int3)` (new), `octree_is_linked`,
  `octree_children`, `octree_child`, `octree_unlink`, `octree_create`, `octree_open`, `octree_collapse`,
  `octree_close`, `octree_clone`, `octree_move`, `is_on_edge_octree` (tests only)
- fun/root.c: `walk_octree`, `get_octree`, `open_octree_node`, `set_octree_value`, `get_octree_value`,
  `byte3_offset_wrap`, `octree_leaf_min`, `octree_leaf_sum_above`, `octree_lit_leaf_mean`, `octree_max_leaf_value`
  (unused), `octree_fill_grid(_stop)`, `octree_getv_nearby`, `octree_get_adjacent_leaf`
- fun/tree.c: `get_octree_max_value`, `collapse_octree_branch`, `reduce_octree_node`, `is_in_octree`,
  `octree_children_mode`, `optimize_octree_node`, `optimize_reduce_octree_node`, `reduce_to_max_octree_node`,
  `get_octree_bounds(_node)`, `octree_clone_at_depth` (new, was a VoxelNode macro)
- fun/debug.c (new): `octree_count_nodes`, `octree_validate`, `octree_dump`
- fun/flatten.c: `flatten_octree`, `flat_octree_get`, `flat_node_value`, `flat_node_children`
- fun/size.c: `get_scaled_size` (models/ins, models/sys/size.c)
- com/octree.c: `zoxc_octree`, `zoxc_octree_basic(T, default)`, `zoxc_octree_linked(T, default)`, `zoxd_octree`
- com/typed.c: `zox_octree_functions(T, default, type_offset)` (every type's wrappers),
  `create_octree_optimizer(T, skip_air)`, `zox_node_add_link(T)`

### Users of the generic functions (outside collections)

- chunks3/sys/build_colored.c: `is_adjacent_all_solid` (`get_neighbor_VoxelNode`), `fill_vox_pyramid`,
  `build_voxel_mesh_dig` (child walks)
- chunks3/sys/sides.c `gpu_mesh_grid_sides`, bones/sys/generate.c `bone_parts_fill`, lights3/fun/emitters.c
  `emitters_light_node`, terrains/voxel/gravity/fun.c `gravity_sources_node`, vodes3/sys/spawn.c `spawn_vodes_dive`:
  their own recursive leaf walks
- chunks3/sys/build_grid.c, chunks3/fun/gpu_mesh.c, chunks3/sys/sides.c (`gpu_mesh_grid_fill`, terrain's and
  models'): `octree_fill_grid(_stop)`;
  smooth_grid.c also `octree_children`, `octree_child`, `byte3_offset_wrap`, `octree_lit_leaf_mean`
- chunks3/fun/flatten.c: `flatten_octree`, `flat_octree_get`; chunks3/sys/clone.c and models/tst/chest_mask.c:
  `clone_at_depth_VoxelNode`
- lights3/sys/editing.c, lights3/sys/flood.c, vrays/dbg/light.c: `get_neighbor_LightOctree`;
  terrains/voxel/collisions/sys/intersect.c and debug.c: `get_neighbor_VoxelNode`
- geometry/lines/lines3/fun/octree.c `debug_octree_node`: any type drawn as line cubes
- `OCTREE_INDEX` (maths/fun/sbyte3.c): the 27 neighbour index, in chunks3, lights3, rendering
- The typed wrappers are the real API: `getv_VoxelNode` 165 uses, `set_VoxelNode` 118, `set_LightOctree` 40,
  `getv_LightOctree` 35, `collapse_VoxelNode` 53, `close_VoxelNode` 27, `optimize_reduce_VoxelNode` 28

## Findings

Duplicates (the same thing written more than once), all removed:

1. `value_offset` passed to 14 functions and through every wrapper, always `sizeof(void*)`: dropped, the
   `_Static_assert` keeps it true. The raw `*(byte*)((char*) node + offset)` reads (20 places) are
   `octree_value` / `octree_set_value`.
2. `walk_octree` allocated children itself (malloc, memset, a hook function pointer to copy the parent's value),
   the same as `octree_open`: it calls `octree_open` with an `inherit` flag; `inherit_parent_value` is gone.
3. `get_octree_mut` was `get_octree`; `octree_getv_nearby` a one line wrapper of `octree_getv_nearby_ex`: one
   function each (`set_octree_value2` is now `set_octree_value`).
4. `get_adjacentn_VoxelNode` (in `zoxc_octree_fun2`) was `get_neighbor_VoxelNode` with another argument order:
   build_colored.c uses `get_neighbor_VoxelNode` (also safe with no neighbours). `clone_at_depth` became the
   generic `octree_clone_at_depth`, so `zoxc_octree_fun2` is gone.
5. `flatten_octree_count` and the tests' `zox_tst_octree_count_nodes` (which walked into links): `octree_count_nodes`.
6. A child's position (`parent * 2 + octree_positions[i]`) written in 9 walks: `octree_child_position(_int3)`.
7. Each type stamped 4 to 9 `create_*` macros (`create_octree_setters`, `_accessors`, `_reducer`, `_queries`,
   `create_node_neighbor`, `create_octree_get_nearby(_max)`, `create_optimize_by_max`): one set from
   `zox_octree_functions`, unused ones cost nothing (static inline). 16 octree macros are 7, 31 macro lines gone
   from the types' files; the unused `base`
   argument of `zoxc_octree_basic/linked` is gone.

Still written more than once (left, see the steps):

- Crossing a tree's edge, four ways: `octree_get_adjacent_leaf` (a byte3 step), `is_on_edge_octree`,
  `byte3_offset_wrap` (sbyte3 offsets, the 27 trees) and maths `move_position` / `reverse_position`.
- Recursive leaf walks with a position (the 7 users above), each with its own stop rule and payload. A generic
  visitor would be a call per leaf in hot paths (meshing, lights); only worth it for the cold ones.
- Three maxes: `get_octree_max_value` (open nodes' stale values count), `octree_max_leaf_value` (leaves only,
  unused), `reduce_to_max_octree_node` (writes parents).

Unclear names: `getv_nearby_max_T` gives the lit leaves' mean, not a max; `optimize_by_max_T` writes maxes up, it
doesn't optimize; `get_octree_max_value` vs `octree_max_leaf_value`; `node_type_children` is `node_type_closed` (0).
VoxelNode's type comment said "0 closed - 1 open - 2 node link" (only 0 and 255 are used): fixed.

Unused, kept (WIP rule): `OctreeBasic`, `dbg_log_octree_errors`, `side_offsets`, `node_type_children`,
`octree_max_leaf_value`, `is_on_edge_octree` (tests only).

Debug helpers were missing: no way to check a tree's shape or print one (the lines3 gizmo draws it). Added
`octree_validate` / `validate_T(node, depth)`: children only above the tree's depth, aligned, a type closed or linked,
a linked node holds its link; the count of broken ones, the first 8 logged. `octree_dump` / `dump_T` logs a tree a
node a line. The octree tests validate every tree they compare.

### The ptr / type reuse (doc/todo/refactors.md, Voxel Links Side Table)

VoxelNode's `ptr` is children, or an `OctreeLink` (an entity) when `type == 255`. So every function takes a
`type_offset` and reads children through `octree_children`; the basic types pass 0 and the compiler drops the check.
Links are made by `link_node_VoxelNode` (vodes3/sys/spawn.c, vodes3/sys/block_damage.c, skills/sys/melee.c) and read
by `get_entity_VoxelNode` (13 uses). That's the only reason for the type byte and the type offset. Proposal 1.

## Steps

Each step keeps behaviour, its test named. Done:

1. `value_offset` dropped, `octree_value` / `octree_set_value` (octree_* tests, all)
2. `walk_octree` opens with `octree_open`, `inherit` flag (octree_set_get, octree_basics: open_one inherits)
3. duplicates: `get_octree_mut`, `octree_getv_nearby_ex`, `get_adjacentn_T`, `flatten_octree_count`
   (octree_nearby, block_sides, chunk_sides, vox_see_through, octree_flatten)
4. `octree_clone_at_depth` generic (chest_mask, clone_vox)
5. one `zox_octree_functions` set a type, 7 macros (every user test builds)
6. `octree_child_position` (bone and light tests, gravity_cube, lod_lights, smooth_lights)
7. `octree_validate`, `octree_dump`, `octree_count_nodes`; tst octree_validate, and every octree test's compare validates

Next, safe (no layout change):

8. One edge step: `octree_step(byte3* pos, byte dir, byte depth)` returning whether it crossed, used by
   `octree_get_adjacent_leaf` and `is_on_edge_octree` (octree_neighbors, collisions tests)
9. Validate in the terrain tests: after a chunk generates (terrain_render, stream_seams), after block edits
   (edit_neighbours, block_break_player), after lights flood (water_light); a fixture helper over a terrain's chunks
10. Clearer names: `getv_nearby_max_T` to `getv_nearby_lit_T`, `optimize_by_max_T` to `raise_max_T` (a rename
    over lights3 only)

## Proposals for the user

1. **Links out of the tree** (refactors.md): a chunk's links in a table keyed by position and depth (a small
   hashmap, links are rare: block voxes, doors). Then `ptr` is always children, VoxelNode drops `type`
   (stays 16 bytes), `type_offset` and `octree_children`'s check vanish from every function. Touches the vodes
   spawn and damage, melee, the clone (links are dropped there today), the components' hooks. Layout change: ask.
2. **One node type** after 1: every tree is `{ ptr, value }`, stride always 16, so the generic functions take
   `OctreeNode*` and the per type wrappers (typed.c) shrink to the component macro; `getv_VoxelNode` and friends
   could stay as names for the 300+ call sites, or a sed renames them to `octree_getv`.
3. **Leaf visitor** for the cold walks (gravity sources, vodes spawn, emitters): `octree_visit(node, depth,
   target, fn, data)`; the hot ones (meshing, lights) keep their own loops.
4. From doc/modules/octrees.md: blocks of 8 from a pool, 8 byte nodes (a child index): unchanged, still research.

## Quadtrees by the same pattern

Tunk maps (tunk_quadtrees.md) need 2D byte trees: `{ ptr, value }` nodes with 4 children, depth = `TunkLod`.

- The node functions that don't care about position (create, open, collapse, close, clone, move, reduce, the mode
  optimize, count, validate, dump, flatten) only need the child count. Move them to a shared `collections/trees`
  file taking `children` (4 or 8), the octree ones one line each passing 8, the quadtree ones passing 4.
- The positional ones (walk, get, set, neighbours, fill_grid, child position) are written again for byte2 in
  quadtrees/fun, as short as root.c's: index `x | y << 1`, `quadtree_positions[4]`.
- The same `zox_quadtree_functions(T, default)` set and `zoxc_quadtree(T, default)` component macro, and tests
  copied from octrees/tst (a dense reference array, validate on every compare).
- With proposal 1 done first, no type offset in the shared code at all.

## Measured

- Code (bsh/stats/code.sh): 140870 to 140693 lines (-177): collections -140, chunks -22, lights -10, terrains -4;
  tests +10. The release binary is 52kb smaller.
- Perf, release builds, before and after binaries run in turns, the machine busy with other work (load 6 to 17):

| | before | after |
|---|---|---|
| perf_stream `--stress --far 10`, step average (s) | 40.96, (closed early), 37.73 | 35.16, 22.27, 38.04 |
| vox_instances_stress 16000, render system (ms a frame) | 34.91, 29.19, 23.83 | 26.82, 24.47, 26.25 |

  No change past the noise (the spread inside a column is bigger than between them).
