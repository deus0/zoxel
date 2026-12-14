# Nodes 2: a cheaper node lifecycle (proposal, needs approval)

Texture graphs cost ~100x the old generators' commands (29254 against 302 for 300 textures,
[texture_nodes.md](texture_nodes.md)) and a node takes 2 frames. Most of it is the node lifecycle (src/nodes), not
the texture nodes. Goal: fewer commands and frames, **no change to how modules use node events**. Tried in a branch,
measured with `perf_texture_graphs`, `stress_texture_graphs` and every nodes, models, quests and dialogue test.

## Today, a texture's process

- Spawn: a process (IsA `prefab_process`: `NodeRun`, `PreInitialize`, `NodeStart`), links `NodeGraphLink`,
  `NodeLink`, a target variable; ~8 variables more on `ProcessStart` (overrides): ~10 + 6 + 40 commands.
- A drawing step, 13 commands and 5 table moves:
  - process: `CurrentNodeLink`, `NodeBegin`, `Dirty` added and removed, `Begin` added and removed, `NodeEnd`
  - the texture: `ProcessLink` linked and unlinked, `DrawX` added and removed, `End` added and removed
- An instant step (the output node): 7. Exit and delete: ~9. A frame texture: ~150 commands.
- Frames: a step ended by a system sets `NodeEnd` at the merge after `next_node_system` ran, so the next node starts
  a frame later, its `Begin` at that frame's pre_end: 2 frames a node, a 7 node frame ~14.
- The command metric counts non fragmenting changes only; the `Begin`, `Draw`, `End`, `ProcessStart` and
  `Initialize` table moves cost too but aren't counted.

## The contract (unchanged)

- `Begin`: a fragmenting tag for one update phase; OnAdd observers (textures, models, quests) and update systems
  (7 model systems, dialogue speech) use it. `Exit`: fragmenting, through the next spawn phase.
- `ProcessStart` OnAdd with graph and target linked; `End` on the worked entity with `process_work_start`;
  `delayed_node_end`.
- Links read by modules: `CurrentNodeLink` (~20 reads), `NextNodeLink`, `NodeLink`, `NodeGraphLink`, `VariableLink`,
  `ValueLink`. `node_variable*` return entities. Snapshots: one `Begin` a node, the last node's result applied.

## Changes, cheapest risk first

| | Saves | Risk |
|---|---|---|
| 1. No `Dirty` on a process (start.c, next.c): nothing observes it there, a 2025 leftover | 2 a step, ~30 observers checked | low |
| 2. No `PreInitialize` on `prefab_process`: `NodeStart` replaced it | 3 and 2 table moves a process | low |
| 3. `next_node_system` in pre_end after core `begin_system`, adding `Begin` itself: no `NodeBegin` | 1 a step, **1 frame a node instead of 2** | medium: pre_end order |
| 4. `NodeEnd` written in place (`zox_setm`) | 1 a step | low-medium: audit callers |
| 5. `ProcessLink` kept for a whole run | 2 a drawing step | medium: a stray `End` |
| 6. Variables as data on the process, not entities | ~40 a texture | high: `node_variable*` API |
| 7. Reuse process entities | ~15 a run | medium-high |

Not proposed: chaining instant nodes in one merge (breaks update systems on `Begin`); flattening one texture graph
in the textures module is the safer way to that ([texture_nodes.md](texture_nodes.md)).

## Plan

1. A branch with 1, 2 and 4; measure; then 3 alone (frames), then 5. Each its own commit and numbers here.
2. 6 and 7 only if the rest isn't enough, each its own proposal.
3. Merge after the whole suite passes and the numbers are in this file.
