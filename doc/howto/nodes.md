# Nodes and blueprints

How to use the engine's execution graphs, model blueprints, and shape nodes. For implementation history and detailed WFC
rules, see [nodes.md](../modules/nodes.md).

The design direction is similar to Unreal Blueprints: shared graph assets, execution connections, typed data producers,
and a visual editor. The current engine is code-first. Do not assume visual-editor features exist already.

## Execution graphs

A graph is made of shared node entities. A separate process entity walks them, so two processes can use the same graph
without sharing runtime state.

| Data | Purpose |
|---|---|
| `Node`, `Nodeleaf`, `Nodetree` | Structural node roles |
| `NodeRun` | A process currently walking a graph |
| `NodeLink` | Many execution links to following nodes; also links a process to its first node |
| `CurrentNodeLink` | The process's current node |
| `NextNodeLink` | The branch selected for the next step |
| `NodeTrue`, `NodeFalse` | Labels for branch choices |
| `NodeBegin`, `NodeEnd`, `NodeExit` | Pending lifecycle state consumed by the node systems |

A process starts at its first `NodeLink`. Adding `Begin` to the process runs the current node's observers. Finish work
on the process, not the shared node, normally with `delayed_node_end`. With no following node, the process exits.

Use `new_link_single_node` for an ordinary owned link. It adds `NodeLink` and parents the next node without fragmenting
its table. Branch graphs must set `NextNodeLink`; otherwise advancing without an explicit choice is not deterministic
behaviour to rely on.

### Dialogue nodes

| Node | Behaviour |
|---|---|
| `SpeechNode` | Displays `DialogueText` and waits for the dialogue flow to advance |
| `DialogueOptionNode` | Declared, but has no implemented option behaviour yet |

### Quest nodes

| Node | Behaviour |
|---|---|
| `NodeGiveQuest` | Gives the node's `QuestLink` quest; also tagged `NodeActionQuest` |
| `NodeHandinQuest` | Hands in the linked quest; also tagged `NodeActionQuest` |
| `NodeHasQuestStarted` | Branches on whether the linked quest is started |
| `NodeHasQuestDone` | Branches on whether its objectives are done |
| `NodeHasQuestHandedin` | Branches on whether it has already been handed in |

The condition nodes also carry `NodeHasQuest`. `NodeTrue` and `NodeFalse` identify their outgoing choices.

## Model blueprint nodes

A model process carries `ModelLink`, its seed, and optional `ModelSize`. Operations run in execution order against that
model. `NodeType` identifies these operations.

| Type | Data and behaviour |
|---|---|
| `none` | Unset/invalid; not an operation |
| `colors` | Adds `NodeColors` palette entries from a fixed `Color`, `ColorHSV` range, or seed; `HueComplement` derives a contrasting colour |
| `fill` | Fills an ellipsoid using `Shape3Position`, `Shape3Size`, and `NodeVoxel` |
| `paint` | Paints existing solid voxels in a box; cannot paint air or add voxels |
| `size` | Chooses a seeded `ModelRatio` size; `SameXZ` or `SameXY` constrains axes |
| `box` | Fills a box from a corner; voxel 0 cuts air |
| `fill shape` | Fills every box produced by its `Shape3Link`, including a union or scaled output |
| `sprinkle` | Adds seeded raised dots to a surface |
| `speckle` | Adds seeded spots within the existing surface |
| `wfc` | Generates from a source model with `WfcRules`, using wave function collapse |
| `end` | Computes bounds, finishes and reduces `MaskOctree`, marks voxels dirty, and removes `Generating` |
| `mutate` | Mutates palette colours from the model seed using `ColorMutation` |
| `traces` | Places seeded circuit traces over the surface |
| `leds` | Places lights along box edges, advancing them by `ModelFrame` |
| `rune` | Places a seeded rune on active `ModelActive` frames |
| `hollow` | Writes the outer volume to `MaskOctree` and cuts an inner volume from `VoxelNode` |

A graph normally runs size/colours first, shape operations next, and `end` last. One process runs per model variant or
animation frame. Nodes are shared; per-run values belong on the process or its model.

## Shape nodes

Shapes are separate data entities. Unlike a model operation, a shape operation produces another shape entity rather
than changing the model immediately.

| Shape | Role |
|---|---|
| Box | `Shape3Position` and `Shape3Size` define a leaf box |
| `Shape3Union` | Combines its non-fragmenting child shapes into one outer shape |
| `Shape3Scale` | A scale node: reads `Shape3InputLink`, scales the input around its combined centre, and acts as the output entity |

| Link | Meaning |
|---|---|
| `Shape3Link` | A model fill or hollow node's outer/input shape |
| `Shape3InputLink` | A scale node's input shape |
| `Shape3CutoutLink` | A hollow node's inner shape to remove |

Use the helpers in `src/shapes/shapes3`:

```c
entity outer = spawn_shape3_union(world);
shape3_union_add(world, outer, spawn_shape3_box(world, corner_a, size_a));
shape3_union_add(world, outer, spawn_shape3_box(world, corner_b, size_b));

entity inner = spawn_shape3_scale(world, outer, (float3) { 0.8f, 0.8f, 0.8f });
```

`spawn_shape3_inset(world, outer, thickness)` is the centred scale helper used for a hollow shell. It computes the scale
from the union's total bounds and requested thickness on each axis.

The shirt blueprint links its fill node to `outer`, then links its hollow node to both `outer` and `inner`. This fills
and cuts each combined shape once instead of letting overlapping boxes cut one another independently. The outer shape
also generates the `MaskOctree` used to guide apparel bone fitting; the mask is not the rendered cutout.

Ownership must be explicit. Parent a union to its consuming model node and a derived shape to its own consumer with
`zox_set_parent_non_fragment`, so deleting the blueprint deletes its shapes. Input links are references, not ownership.

## Current limitations

- Execution is sequential: a process has one current node. Parallel visual execution and typed event pins are not built.
- Model operations still mutate one `VoxelNode` in execution order; they are not a general pure dataflow graph.
- Only box leaves are supported by the union visitor today. Ellipsoids, cylinders, rotation, Boolean subtraction, and
  intersection are not general shape-node operations yet.
- Shape links currently feed model Fill Shape and Hollow nodes. Paint, sprinkle, and other operations still read their own
  `Shape3Position` and `Shape3Size` directly.
- Scaling rounds back onto the byte-voxel grid. Very small boxes can disappear from a scaled output; large ratios can
  change shell thickness. Coordinates remain in the 0–255 byte range.
- A scale operation uses the input's combined bounds centre, not an independent origin per union member.
- The legacy single-box hollow path remains for gear not yet converted to shape links.
- There are no general graph variables, typed pin validation, automatic cycle detection, or graph serializer yet.
- Shared nodes must not store process-specific runtime state.
- The nodegraph editor is not implemented; graphs are constructed in C.

## Future nodegraph editor

The intended editor follows Unreal Blueprints' useful interaction model while preserving ECS ownership and deterministic
model generation:

1. A pannable/zoomable graph canvas with nodes, execution pins, and separate data pins.
2. Dragging between compatible pins creates links; invalid types, cycles, and missing required inputs are reported in
   the editor rather than producing a broken model.
3. Execution links remain distinct from shape/data outputs. Scale and union nodes display their output shape entity;
   fill, paint, and hollow nodes consume those outputs explicitly.
4. An inspector edits node components such as colour ranges, voxel type, scale, seed use, and per-process variables.
5. A model preview rebuilds the selected variants and animation frames, with the same seeds used by tests.
6. Blueprint assets need load/save support, ownership rules, undo/redo, copy/paste, and validation before the editor can
   replace code-authored graphs safely.

Shape groups are a related later simplification: group related fill, cutout, paint, and hollow operations around shared
shape inputs instead of repeating many independent fill nodes. See `doc/todo/refactors.md`.

## Adding and testing a node

1. Put execution state in Nodes, shape data/operations in Shapes, and model mutation in Models. Keep game-specific
   dialogue or quest behaviour in its owning module.
2. Register components and non-fragmenting links in the owning module.
3. Spawn a shared node from the appropriate prefab, or return a separate output shape entity for a shape operation.
4. Run execution behaviour from `Begin`, and end or branch through process-owned state.
5. Add a minimal deterministic graph test. Useful commands:

```sh
bash bsh/tst.sh all --module nodes
bash bsh/tst.sh all --module shapes
bash bsh/tst.sh model_nodes
bash bsh/tst.sh node_graphs
bash bsh/tst.sh quest_dialogue
bash bsh/tst.sh clothes
```
