# Meshing

Meshes built from chunks: [meshing2](../../src/meshing/meshing2) from tiles, [meshing3](../../src/meshing/meshing3) from voxels. The chunks modules hold the data and know nothing of meshes, a mesh reads its chunk and builds again when it changes.

## Meshing3

Voxel chunks and models as triangles, on the cpu or the gpu, a mesh a lod and a material. What it supports and how its meshers work is in [chunks3.md](chunks3.md), the face rules in [voxel_meshing.md](../features/voxel_meshing.md).

### Where it meets chunks3

| Stays in chunks3 | Is in meshing3 |
|---|---|
| Voxel octrees, their locks, edits, optimizing, cloning, combining, saving and network | Voxel grids, faces, ambient occlusion, greedy merging, the compute mesher (`fun`, `sys/build_*.c`, `sys/vox_gpu.c`) |
| Neighbour links, unloading (`chunk3_unload`), positions, bounds | What a neighbour hides and the depth it draws at (`sys/sides.c`, `fun/border.c`, `fun/state.c`) |
| A chunk's lod request (`ChunkLodDirty`, `fun/lods.c`) | The meshes a lod needs (`sys/mesh_spawn.c`), the depth shown (`ActiveDepth`), the swap's components |
| Block data, what's switched on, a model's `MaterialIDs` | A chunk's materials and their meshes (`fun/materials.c`), voxels drawn by an entity of their own (`fun/drawn.c`) |
| The chunk prefabs and spawning | What the prefabs need to be drawn (`pre/chunk_mesh.c`), mesh prefabs and spawning, the meshing settings |
| | A model's picture (`fun/model_bake.c`): its voxels drawn, on pixels, for icons (`pre/model_icon.c`, [nodes.md](nodes.md#model-icons)) and block faces (`sys/vox_texture.c`) |

Meshing3 reacts to what chunks3 already says:

- `ChunkUpdate`, the voxels changed: the chunk's meshes build again, its neighbours' on the sides edited (`ChunkEditSides`)
- `ChunkNeighbors` set, a neighbour linked or gone: the chunk's meshes build again. Chunks3 calls `zox_modified` when it changes a link in place
- `ChunkLodDirty` at its spawn step: meshes at the new depth

Two parts of meshing live in lights3 as they need the light octrees: terrain's gpu grids and smooth vertex light (`lights3/sys`), and the swap that shows a mesh only once its lights settle (`lights3/transitions`).

### Tests

`bash bsh/tst.sh all --module meshing` builds it with only the modules it uses. `vox_mesh_grid` and `vox_materials` check the cpu walks, `gpu_mesh` and `gpu_vox_colors` the compute mesher against them, `chunk_mesh_unique` and `chunk_mesh_priority` the chunk's meshes. `perf_meshing` times them all.

## Meshing2

Textured meshes from Chunk2's tile quadtrees. Zixel supplies the chunk parent, a realm-owned Block2 atlas and a world-unit tile scale.

Each chunk owns a mesh child. A TileNode set event queues GenerateTileMesh2 on that child when a tile changes. The worker counts visible leaves, then emits tightly sized vertex, UV and index arrays. Empty leaves emit zero geometry. A solid leaf emits one quad regardless of its dimensions. The shader repeats the atlas cell in integer tile space and clamps sampling inside the cell's outer texel centers.

Block2 uses the shared tilemap pixel packer. Its UV pass stores one atlas origin per tile index. The 3D UV pass retains its six-face layout. The mesh waits for atlas generation, then Rendering2 uploads the mesh buffers. The renderer uses the current atlas and material GPU handles, which the resource lifecycle recreates on restoration. Realm deletion removes the atlas, terrain, mesh children and their shader and material.

The tile_mesh2 test checks empty, uniform and edited mixed trees and reports checkerboard build time, vertex count and mesh data size. The Zixel integration tests check chunk ownership, edit invalidation, deterministic restart and captured terrain pixels.

### Verification

The debug checkerboard benchmark averaged 0.034 ms per build on the test machine. Its 1,024 occupied leaves yielded 4,096 vertices and 90,112 bytes of CPU mesh payload. A uniform occupied chunk needs four vertices and six indices. Seed 666 used 1,692 vertices, 2,538 indices and 37,224 bytes of CPU mesh data across its four chunks. Over 14 settled OpenGL frames, the mesher accounted for 0.1 ms in total and terrain draws for 1.3 ms. Settled chunks carry no generator work tag, and a border edit queues only its owning chunk.

The OpenGL and Vulkan software renderers produced pixel-identical seed 666 overview captures. Their restore tests rendered the terrain and character after disposing and recreating the GPU resources. The existing OpenGL 3D tilemap test passed 39,273 checks, and Vulkan's 3D GPU UV test passed against the CPU mesh.

The Bash code report counted 277 implementation lines and 66 test lines for Meshing across nine files. This excludes GLSL and the Zixel integration tests.

Capture the overview and restored player view with
`bash bsh/tools/zixel_capture.sh 666 opengl` or `bash bsh/tools/zixel_capture.sh 666 vulkan`.
The tool writes both BMP files under `out/zixel-previews/<seed>/<renderer>/`.
