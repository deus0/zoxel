# Models

How voxel model data is generated and owned. See [Nodes](nodes.md) for execution details, [Shapes](shapes.md) for shape
entities, and [Voxel Meshing](../features/voxel_meshing.md) for turning the resulting voxels into meshes.

## Model data

A model owns its `VoxelNode`, palette (`ColorRGBs` and optional glow), `NodeDepth`, `ChunkSize`, and generation state.
`prefab_vox_data` is the data-only base; other prefabs add LOD meshes, rendering, animation, or block behaviour.
`Generating` remains on the model while its blueprint runs. The end node computes bounds, reduces any `MaskOctree`
and marks `VoxelNodeDirty`; `Generating` goes when the run ends.

A model's run is a component on the model (`ModelRun`): its graph, its next step, its seed, its palette range, its
size node's box; its create shape nodes' boxes are an array beside it (`ModelRunShapes`, any number, removed
with it). Both are made and read in the same run, so not entities (made in a
system they'd only be found next frame). A model's own values of its graph's variables are its own `NodeVariable`
children, as a process's (`model_run_set`, nodes' `node_variable_own`, deleted with it), any number; its runs read
them in place of the graph's (`StackRun.own`). Shared blueprint nodes must not hold per-run state. One run per variant
or animation frame, no process entity (a model isn't a `NodeRun`: its graph runs by its stack all at once, not walked
node by node by the nodes module's systems).

## Node architecture

How a model graph is built and run, from the graph down (nodes module: [nodes.md](nodes.md), "Graphs and variables").

```text
NodeGraph "head"  (spawn_model_graph: a "size" variable, Byte3Value zero)
├── NodeVariable "size"                     graph defaults; a model has its own (model_run_set)
├── NodeVariable "box" → ValueLink / value  more variables a game adds: values, or references (a shape)
└── start: size node → colors → shape node → fill node → ... → end   (NodeLink chain, each the last one's child)
                              │  NodeOutput "shape"      ▲ NodeInput "shape" wired to it (wire_node_input)
                              └──────────────────────────┘
```

- **The graph** (`spawn_model_graph(world, parent, name, first)`): a `NodeGraph` root owning its nodes and variables,
  named (`ZoxName`) for the editor. Every model blueprint is one: slime, cookie, critters (wfc), the gravity cube, body
  parts and clothes. `model_graph_run(world, graph, model)` runs it on a model: its stack (`GraphStack`, nodes/fun/stack.c,
  compiled once per graph, again after an edit) runs its nodes in order, all at once (sys/stack.c), within a frame
  budget (4 ms, 30 in debug builds); a run past it goes on next frame from its next step.
- **Pins**: a node's `NodeInput` and `NodeOutput` children, tagged by role (`PinShape`, `PinSize`; models' own
  `PinSource`, `PinDetail`, `PinCutout`), found by `find_node_pin` (architecture.md "Types are tags"). An input is wired (`VariableLink`) to a graph
  variable or a node's output, or holds its own value (a value component, or `ValueLink` to an entity), like an
  unwired Unreal pin with a default. A step reads an input (`stack_input`) as the run's own value by the variable's name, else the graph's
  variable, else the input itself.
- **Shapes are inputs**: fill, box, fill shape, hollow, paint, sprinkle and speckle nodes read their box from their
  `PinShape` input (hollow also `PinCutout`). `spawn_node_model_at` gives a node its own box shape as that input's value;
  `spawn_node_model_fill_shape` / `_hollow_shape` reference a union or scaled shape. Fill draws an ellipsoid in each
  box (a cylinder or cone round its centre when it links a realm's cylinder or cone definition, `spawn_node_model_fit`),
  box and fill shape the box; paint and sprinkle use the shape's bounds.
- **Create shape node** (`spawn_node_model_shape(world, position, size)`, eve/shape.c): a box from its "position" and
  "size" inputs out of its "shape" output, the run's own box (`ModelRun` shapes). Wire a fill's "shape" to it, and
  its inputs to graph variables, and each run can have its own shape (tst model_shape_node). A graph made in a system
  (a realm's) can't find its new pins to wire till the merge: make its pins wired (`spawn_node_input` with the
  variable or output) as the potion's liquid does.
- **Run again with an input** (a potion, ins/potion.c): one graph, its liquid's box the graph's "liquid";
  `potion_model_run` runs it on a model at a level, again on the same model as it's drunk (its colours cleared first:
  colour nodes add theirs), no model per level (tst potion_level)
- **Size**: the size node sets the run's size (`ModelRun.size`), `model_run_size` reads it, and shapes scale to it
  before the depth shift. It replaced the `ModelSize` component.
- **Threads**: the stack runs on the main thread (a preview's snapshots are entities). A wfc step is the exception:
  it adds `GenerateWfc` and the run waits, `model_wfc_system` makes it on worker threads (a realm's critters together),
  then the run goes on from the step after.
- **Previews** (eve/snapshot.c, the editor's graph view): `spawn_model_preview(world, graph, holder)` runs a model
  graph on a model of its own, tagged `StackSnapshots`: as each step finishes it's copied to a `NodeSnapshot` with a
  baked icon; runs without the tag make none. Registered with `add_node_preview` (texture graphs have theirs), and
  "shape3" as a node kind (`add_node_kind`) for the editor's menu.

## Operations

Model node operations (a tag each: `ModelFillNode`, `ModelBoxNode`...) include colours, ellipsoid fill, box fill/cut, paint, size, sprinkle/speckle, WFC, palette
mutation, traces, LEDs, runes, hollow, Fill Shape, WFC2, and end. Their data and catalogue are in
[howto/nodes.md](../howto/nodes.md).

Operations run in execution order and normally mutate the model's voxel or palette data. Shape operations are the
exception: union and scale nodes produce separate shape entities, which Fill Shape and Hollow consume.

- `spawn_node_model_fill_shape(world, outer, voxel, depth)` fills the linked outer geometry.
- `spawn_node_model_hollow_shape(world, outer, inner, depth)` writes the linked outer geometry into
  `MaskOctree` and cuts the linked inner geometry from the model.
- Parent any private geometry explicitly. Realm geometry can be linked from multiple blueprints.
  See [Shapes ownership](shapes.md#ownership).
- A hollow with no "cutout" input cuts its box's inside `NodeThickness` voxels in, after scaling (the gear's hollows).

The shirt uses one outer union for its torso and sleeves and one centred scaled output for its inner cutout. This avoids
cutting each overlapping piece independently. Its outer mask still covers shell and enclosed empty cells for bone
fitting; it is not a rendered surface and is not replaced by the inner cutout.

### WFC submodule

[WFC](../../src/models/wfc/_.c) owns the WFC and WFC2 nodes, components, worker, solver, tests, and
benchmarks. Its node constructors build standard model graphs, and its components register under the
`models` ECS scope. The parent stack queues WFC work and resumes when the worker clears `GenerateWfc`.
The worker reads the source octrees and palettes, passes voxel grids to the solver, and writes the result
back to the model.

The [solver manifest](../../src/models/wfc/fun/_.c) separates patch extraction, overlap compatibility,
constraints, propagation, feature placement, collapse, and generation. Both nodes use the same collapse
and propagation code. WFC2 adds two-input guide and volume preparation.

### WFC shape inputs

Both WFC nodes accept four optional Shape3 inputs. Connect a graph variable's `ValueLink`
to a shape entity and wire the variable to the corresponding pin. The same realm-owned
shape can feed several graphs. Shapes is sampled on the worker into a private mask for
the output box. The input shape keeps its parent, bounds and transforms.

| Mode | Pin | Behaviour |
|---|---|---|
| Guide | `PinShape` | Favours solid cells inside and air outside. Target-volume WFC2 adjusts the body near its existing surface and can project donor relief beyond the guide. |
| Contain | `PinWfcContain` | Allows solid cells only inside the shape. |
| Exclude | `PinCutout` | Requires air inside the shape. |
| Fill | `PinWfcFill` | Requires solid cells inside the shape. The solver or target-volume body supplies their material. |

The inputs share the realm library's 16-unit authoring frame. For example, a box from
`(4, 4, 4)` to `(12, 12, 12)` spans the middle half of each output axis at every depth.
The output box clips the mask. Primitives, unions, translated or scaled shapes, and subtractions
use the Shapes occupancy evaluator. Use one composite per pin to combine several regions
with the same mode. For example, wire a shell volume to Fill and its inner cavity to Exclude.
The required volume can also be the result of subtracting the cavity from its outer shape.

Contain, Exclude, and Fill can act together. A voxel required both solid and air fails before
collapse. Hard requirements continue to apply when generation retries or relaxes its WFC rules.
With all four inputs disconnected, the node uses its existing generation path.

For example, attach a realm shape to an existing WFC node's Contain input.

```c
const entity allowed = child_named(world, realm, zox_id(Shape3), "head");
const entity volume = spawn_node_variable(world, graph, "allowed volume");
zox_link(world, volume, ValueLink, allowed);
wire_node_input(world, node, zox_id(PinWfcContain), volume);
```

If the blueprint is being built in a deferred system, give the variable to
`spawn_node_input` when creating the pin.

### WFC2

`ModelWfc2Node` takes two voxel models. Its `source` and `detail` input pins each resolve a `ValueLink`, normally
through separate graph variables. An optional box selects a region of the detail model. An empty box uses the
whole model. In the graph editor, select the `mode` variable and enter `0` for Blend or `1` for Shaped.

- **Blend** takes the mean of the two box sizes. It samples both models on that grid so they contribute equally to
  patch learning and occupancy votes. A seeded split provides transition patches between their palettes.
- **Shaped** uses the first model's box and silhouette. A colour guide carries the second model's materials and
  surface details onto that silhouette. Native-size, asymmetric runs retain guide accents and their exposed faces
  as the solver fills the remaining choices.

Both modes merge referenced palette entries by RGB and glow before patch extraction. Voxel zero is air and the
merged palette can represent up to 255 distinct materials. Material preferences and feature constraints are independent
of occupancy weights. Both modes use the existing collapse solver on the worker threads. The model seed controls the
result. Source models should be ready for reading before the graph runs.

Blueprints can set `wfc_rule_target_volume` to use the first input's box in either mode. WFC2 groups
face-connected non-body materials into surface features, retaining the buried parts of each connected
region when measuring its thickness. Its donor-facing support and exposed faces determine the direction
of projection. Occupied bounds align the donor to the target, and relief starts at the target surface.
Features detached from the donor body are excluded. When a supported feature would be clipped by the
fixed output box, the target reserves limited space along that axis. Small grids expose the largest clipped feature by
recessing adjacent supported body voxels on the outer layer.

WFC2 collapses on a lattice of at most 18 cells along the longest axis. The final projection
preserves connected feature footprints at the requested resolution. The seed varies relief by component,
and the collapsed grid limits optional extension. Blend allows more relief and mixes the dominant
materials. Shaped follows the target more closely and uses the donor's dominant material.
The worker logs failed generation and relaxed-rule fallbacks separately.

`spawn_blueprint_chicken_head` uses the target-volume rule in Shaped with a generated human head and the head
region of `chicken.vox`. Its Guide input borrows the realm's composite head shape. The donor eyes, beak
and comb keep their surface relief. Run `bash bsh/tst.sh chicken_head_views` to compare the modes. Each row starts with a source model followed by seeds
23, 24, and 25. The top row is Shaped and the bottom row is Blend. Set
`zox_tst_chicken_head_depth` to 4, 5, or 6 and `zox_tst_model_compare_angle=front` for the front view.
With `zox_tst_wfc2_metrics=1`, the fixture also benchmarks seeds 23–54 in each mode.
Set `zox_tst_wfc2_unconstrained=1` for the same comparison with the Guide input disconnected.

### Automatic WFC feature discovery

Enable `WfcAutoFeatures` on a WFC or WFC2 node to detect significant surface sites from its voxel input. The scan
uses face-connected material regions, exposed faces, and local solid spans to find small markings, thin bridges, and
protrusions. Sites record their material cluster, solid neighbours, and matching reflections around the occupied
bounds. Collapse gives higher priority to anchored sites and weights compatible patches by material and local
occupancy. Target-volume WFC2 can also restore selected source markings and extremities after projection, where a
face neighbour supports them and shape constraints allow them.

Select the WFC node in the editor inspector to change its byte properties. Use `--set node:STEP:PROPERTY=VALUE`
to change the same properties in the Nodegraph CLI.

| Property | Range | Default | Effect |
| --- | --- | ---: | --- |
| `WfcAutoFeatures` | 0 or 1 | 0 | Enables discovery and preservation. Existing WFC rules still apply. |
| `WfcFeatureStrength` | 0–100 | 65 | Increases the weight of matching features. At 0, generation uses the legacy path. |
| `WfcFeatureScale` | 1–8 voxels | 3 | Sets the radius of the local solid-span test. |
| `WfcFeatureSensitivity` | 0–100 | 55 | Higher values admit weaker surface signals. |
| `WfcAnchorStrength` | 0–100 | 65 | Prioritizes the feature's position relative to the input and controls full-resolution restoration. |
| `WfcVariationStrength` | 0–100 | 35 | Higher values give the solver more freedom to change a feature's neighbourhood and restore fewer exact protrusion sites. |

Start with the listed defaults after enabling discovery. In the chicken head run, strength 35, 65, and 90 put
62%, 71%, and 79% of feature sites at the mapped coordinates. All three strengths produced 24 distinct occupancy
grids. Keep strength 65 as a starting point across different inputs, or try 90 when exact placement is the priority.

#### Depth-4 comparison

Each off/on pair used identical inputs and seeds 666–697. Whole chicken, flower, and cavalier hat used the same
imported model on both inputs. The chicken head used a generated base head and the cropped chicken donor.
Retention counts mapped source sites with a matching feature class at the expected cell or one face-neighbour away.
Placement counts matches at the expected cell. Diversity counts distinct occupancy grids by hash, and connectivity
is the fraction of occupied voxels in the largest face-connected piece. Time is mean WFC time per seed, excluding
diagnostics, and RSS is process peak. The four model batches ran concurrently.

| Input | Retention off → on | Placement off → on | Distinct grids off → on | Connectivity off → on | WFC ms off → on | Peak RSS MiB off → on |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Chicken head | 50.0% → 86.3% | 50.0% → 71.1% | 24 → 24 | 100% → 100% | 70.7 → 45.9 | 36.8 → 38.2 |
| Whole chicken | 99.4% → 99.9% | 41.4% → 63.3% | 3 → 32 | 100% → 100% | 22.6 → 22.9 | 34.5 → 32.4 |
| Flower | 52.1% → 62.3% | 18.5% → 30.6% | 17 → 32 | 100% → 100% | 37.6 → 36.9 | 36.7 → 36.6 |
| Cavalier hat | 86.9% → 96.9% | 66.2% → 80.0% | 4 → 4 | 99.3% → 99.3% | 38.8 → 38.4 | 32.2 → 31.2 |

All 256 runs produced models. See [Nodegraph tooling](../engine/tools.md#nodegraph) for the command and feature exports.

### Hierarchical WFC

Set `WfcHierarchy` to 1 on a WFC or WFC2 node to solve successively finer lattices. Each coarse training cell
pools the occupancy and dominant occupied material of its corresponding input region. The existing WFC solver
solves the coarsest lattice first. Its occupancy then biases the next solve. Cells with competing patch
choices can still vary their material and surface detail. The original feature and hard shape constraints
continue to apply. Only unanimous hard shape constraints are transferred to coarse cells. The final pass
uses the complete mask. A failed coarse solve is skipped, and the finer solve can retry without the parent
preference. With target-volume WFC2, the finer solve refines the projected body while keeping the placement
of donor markings and enforcing the full-resolution mask.

| Property | Range | Default | Effect |
| --- | --- | ---: | --- |
| `WfcHierarchy` | 0 or 1 | 0 | Enables multi-scale generation. |
| `WfcHierarchyLevels` | 1–4 | 2 | Counts the final solver lattice and any coarser passes. Lattices shorter than four cells along their longest side are skipped. |
| `WfcPatternScale` | 2–4 | 2 | Sets the resolution step between passes. |
| `WfcStructureStrength` | 0–100 | 75 | Increases the occupancy bias inherited from the previous pass. |
| `WfcVariationStrength` | 0–100 | 35 | Reduces the inherited bias. At 100, there is no inherited bias. |
| `WfcFeatureStrength` | 0–100 | 65 | Weights detected local features when `WfcAutoFeatures` is enabled. |

Set the properties in the model node's inspector or pass them through
`bsh/tool.sh nodegraph --set node:STEP:PROPERTY=VALUE`.

#### Hierarchy comparison at depth 4

Each pair used target-volume Shaped WFC2, automatic features enabled, and seeds 666–697. Flower and cavalier hat
used the same model for both inputs. The chicken head used the generated base head and the cropped chicken donor.
The hierarchical run used two levels, pattern scale 2, structural strength 75, and variation 35. Occupancy
intersection-over-union measures similarity to the source in the output box. Retention counts source feature sites
matched by class at their mapped cell or a face neighbour. Connectivity measures the share of solid voxels in the
largest face-connected piece. WFC time excludes diagnostics. The three paired batches ran concurrently.

| Input | Occupancy IoU off → on | Feature retention off → on | Distinct grids off → on | Connectivity off → on | Failures off → on | Mean WFC ms off → on | Peak RSS MiB off → on |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Chicken head | 98.9% → 98.5% | 86.3% → 85.9% | 24 → 32 | 100% → 100% | 0 → 0 | 65.6 → 71.9 | 38.0 → 41.3 |
| Flower | 48.8% → 48.8% | 62.3% → 62.3% | 32 → 32 | 100% → 100% | 0 → 0 | 35.6 → 37.9 | 35.0 → 37.0 |
| Cavalier hat | 95.4% → 95.1% | 96.9% → 96.9% | 4 → 32 | 99.3% → 99.3% | 0 → 0 | 36.7 → 56.9 | 34.4 → 33.7 |

Use two levels at 75/35 when silhouette variety is the priority. Three levels at strength 90 and variation 15
kept the head closer to the source (98.7% IoU and 86.3% retention) while making 31 distinct grids. That configuration
produced 21 distinct hat grids at 95.3% IoU. Keep hierarchy off for the flower configuration above, where the
additional pass did not change the results.

## Poly models
`src/models/poly`: triangles from a seed, no voxels, each face its own colour for the lit material. `spawn_rock_mesh` makes a boulder that
fills a box (`rock_generate`, pure: a ball of 80 faces, its corners pushed in, its sides cut flat); the same seed is the same rock.
Tst: `rock_shape`.

## Scaling and writes

A model-size node can scale blueprint coordinates to a variant's bounds. The model writer then shifts them from the
blueprint depth to the model depth. Linked shape boxes receive the same transforms per leaf. Octree writes hold the
model's write lock, matching other generation paths.

## Ownership and tests

Node links own the operation graph through non-fragmenting parents. Shape ownership is described in
[Shapes](shapes.md). A model's run is its own component, gone with it.

Useful checks:

```sh
bash bsh/tst.sh model_nodes
bash bsh/tst.sh model_shape_node
bash bsh/tst.sh model_wfc_node
bash bsh/tst.sh model_wfc2_node
bash bsh/tst.sh perf_wfc
bash bsh/tst.sh model_snapshots
bash bsh/tst.sh all --module shapes
bash bsh/tst.sh model_views
bash bsh/tst.sh clothes
```
