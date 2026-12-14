# Node lifecycle: fewer commands and frames a step (proposal, needs approval)

Status: rejected (2026-12-13), the whole plan: proposed without researching how nodes are used. Variables found by
link, not by name, would remove the editor's abilities (it edits graph variables by name). The measurements stay;
a new plan needs the nodes' users researched first (editor, models, dialogues, quests). Measured by `perf_texture_graphs` (300 textures, release); see [texture_nodes.md](texture_nodes.md).

## The cost now

A texture's graph has ~5 nodes; per texture: 48 adds, 27 removes, 7 sets, ~1040 observer runs, 15 frames from
`Generate` to upload. The old generators: 1 command, 1 frame. Merges + observers: ~55 ms against 0.1 ms.

One step today, a draw node (as models' wfc nodes, which wait on work the same way):

| | on the process | on the worked entity (texture) |
|---|---|---|
| next_node_system (update) | `CurrentNodeLink` relinked (exclusive pair), `NodeBegin` set, `Dirty` added | |
| node_begin_system (pre_end) | `Begin` added | |
| its node's observer | | `ProcessLink` linked, `DrawX` + `Generating` added |
| its draw system | | `DrawX` + `Generating` removed, `End` added |
| process_work_end_event (End) | `NodeEnd` set | `ProcessLink` unlinked |
| core cleanup (remove) | `Begin`, `Dirty` removed | `End` removed |

~14 commands a step, each a table move and an observer pass, and 3 phase hops (update, pre_end, the draw, remove)
spread over 2-3 frames.

## Proposed changes, smallest first

Each is separate and measured on its own; any can be turned down.

1. **Measured** (done, perf_texture_graphs logs `moved`, the engine's `zox_count_ids_totals`): per texture, ids
   added + removed: `Dirty` 14, `Begin` 14, `End` 12, `DrawFillShape2` 8 (a step's tags: ~48), and its process's
   ~9 variable overrides, spawned as entities of ~6 ids each (`NodeVariable`, `ZoxName`, `Parent`, `ParentDepth`,
   the value, a name `Identifier`): ~54. The links don't show: they're non fragmenting. Of the ~1040 observer runs,
   ~180 were the counting tool's own (its two wildcard observers, on while profiling); the rest are flecs'.
2. **Pending bytes written in place, not set**: `NodeBegin`, `NodeEnd`, `NodeExit` are already byte fields read by
   their systems; `zox_setv` queues a set command each time. Writing them with `zox_getm` (as their systems already
   reset them) removes the sets: ~7 a texture. No new components, nothing renamed.
3. **No `Dirty` per step**: `next_node` adds `Dirty` to the process every step; only the editor reads `Dirty`, on
   its own entities. Drop it from processes (check the editor's graph preview first): 2 commands a step.
4. **Work ends without `End`**: a work system calls `process_work_end(world, e)` (unlink, `delayed_node_end`)
   instead of adding `End` for `process_work_end_event` to catch, then the core to remove: 2 commands a step and an
   observer. Every module's work systems change (models' wfc, textures' draws); the `End` path can stay for old
   callers until they're moved.
5. **Begin in the same frame**: `next_node_system` runs in update, `Begin` is added in pre_end and removed in
   remove, so a step waits a frame. Adding `Begin` straight from `next_node` (it already runs deferred, after the
   node's end) would halve the frames: 15 → ~8 a texture. This changes when node observers run (models, quests,
   dialogues, textures), so it's the riskiest: the whole suite, and models' and dialogues' tests, decide it.

6. **Overrides cheaper to spawn**: a process's override found by its graph variable (a link to it) rather than
   its name, spawned from one prefab per value type (`IsA`: one table, no per entity `ZoxName`/`Identifier`
   adds). `node_variable`, `node_variable_override` keep their signatures; their lookups change. ~half the id
   moves a texture, more than steps 2-4.

Not proposed: compiling a graph into one system call (instant nodes), a tag per node kind on the process (a table
move a step, worse), or changing `Begin`/`End` themselves (core events used everywhere).

## Expected

Steps 2-4: ~6 of ~14 commands a step gone. Step 6: ~30 of ~100 id moves a texture. Step 5: about half the frames.
The old generators' 1 command isn't reachable with a process per texture; the graph's cost stays per step.

## Checks

- nodes tests (cleanup, immutable, parallel, reentry, removed_choice, variables), models', dialogues', quests',
  textures' (graphs, nodes, stress, the pixel compares against the old shots), then the whole suite
- `perf_texture_graphs` before and after each step, its numbers into texture_nodes.md

## Research: what the nodes' users rely on (after the rejection, read only)

A new plan has to keep each of these:

| User | Relies on |
|---|---|
| editor (ins/nodegraph.c) | graph variables are `NodeVariable` children with a `ZoxName`: listed as "name value", spawned by name (`spawn_node_variable`), deleted as children |
| saves (nodes/fun/save.c) | each entity's `ZoxName` written as `name`, prefabs by name stem: a graph file is names, not ids |
| editor playtest, editor tests | `find_node_variable(graph, "size")`: lookups by name |
| dialogues (sys/ui.c, eve/layout.c) | `CurrentNodeLink` on the process, read every frame for the shown node; `Begin` for a new line |
| models, quests, textures | `[NodeRun, Begin]` observers as a process reaches a node (models also `ModelRun`, textures `TextureRun`); models' `Exit` on snapshots |
| models' wfc, textures' draws | `process_work_start` + `End` on the worked entity (`process_work_end_event`) |
| `Dirty` | no node user reads it on a process (editor, quests and the player's `Dirty` observers are on their own entities); not yet checked: flecs queries with `Dirty` and no tag |

| `Begin` timing | not only observers: systems filter on it in `zoxp_update` (dialogue_speech_system; models' fill, paint, sprinkle, colors, end nodes). `Begin` is added in pre_end and removed in remove, so those systems see it the frame after: a `Begin` added in update (the rejected step 5) would be merged after them and removed before they ran, they'd miss it |
| process overrides | the editor never spawns processes or overrides (no `spawn_process`, `node_variable_override`, `node_variable_write` in src/editor or the save format): they're runtime only, but by name too (`node_variable` resolves a process's own by name, then its graph's) |
