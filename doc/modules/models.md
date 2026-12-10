# Models

How voxel model data is generated and owned. See [Nodes](nodes.md) for execution details, [Shapes](shapes.md) for shape
entities, and [Voxel Meshing](../features/voxel_meshing.md) for turning the resulting voxels into meshes.

## Model data

A model owns its `VoxelNode`, palette (`ColorRGBs` and optional glow), `NodeDepth`, `ChunkSize`, and generation state.
`prefab_vox_data` is the data-only base; other prefabs add LOD meshes, rendering, animation, or block behaviour.
`Generating` remains on the model while its blueprint runs. The end node computes bounds, reduces any `MaskOctree`,
marks `VoxelNodeDirty`, and removes `Generating`.

A model process is a separate entity with `ModelLink`, its current execution node, seed, and optional `ModelSize`.
Shared blueprint nodes must not hold per-process state. One process runs per variant or animation frame.

## Operations

Model `NodeType` operations include colours, ellipsoid fill, box fill/cut, paint, size, sprinkle/speckle, WFC, palette
mutation, traces, LEDs, runes, hollow, Fill Shape, and end. Their data and catalogue are in
[howto/nodes.md](../howto/nodes.md).

Operations run in execution order and normally mutate the model's voxel or palette data. Shape operations are the
exception: union and scale nodes produce separate shape entities, which Fill Shape and Hollow consume.

- `spawn_node_model_fill_shape(world, outer, voxel, depth)` fills every box produced by `outer` and owns that shape.
- `spawn_node_model_hollow_shape(world, outer, inner, depth)` writes every outer box into `MaskOctree`, cuts every box
  produced by `inner`, and owns `inner`. It shares rather than owns `outer`.
- The unlinked box and hollow operations remain for existing single-box blueprints.

The shirt uses one outer union for its torso and sleeves and one centred scaled output for its inner cutout. This avoids
cutting each overlapping piece independently. Its outer mask still covers shell and enclosed empty cells for bone
fitting; it is not a rendered surface and is not replaced by the inner cutout.

## Scaling and writes

A model-size node can scale blueprint coordinates to a variant's bounds. The model writer then shifts them from the
blueprint depth to the model depth. Linked shape boxes receive the same transforms per leaf. Octree writes hold the
model's write lock, matching other generation paths.

## Ownership and tests

Node links own the operation graph through non-fragmenting parents. Shape ownership is described in
[Shapes](shapes.md). Model processes are owned by their model and are cleaned up with it.

Useful checks:

```sh
bash bsh/tst.sh model_nodes
bash bsh/tst.sh model_process_cleanup
bash bsh/tst.sh all --module shapes
bash bsh/tst.sh model_views
bash bsh/tst.sh clothes
```
