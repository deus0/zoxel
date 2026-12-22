# Meshing

Meshing2 builds textured meshes from Chunk2's tile quadtrees. Zixel supplies the chunk parent, a realm-owned Block2 atlas and a world-unit tile scale.

Each chunk owns a mesh child. A TileNode set event queues GenerateTileMesh2 on that child when a tile changes. The worker counts visible leaves, then emits tightly sized vertex, UV and index arrays. Empty leaves emit zero geometry. A solid leaf emits one quad regardless of its dimensions. The shader repeats the atlas cell in integer tile space and clamps sampling inside the cell's outer texel centers.

Block2 uses the shared tilemap pixel packer. Its UV pass stores one atlas origin per tile index. The 3D UV pass retains its six-face layout. The mesh waits for atlas generation, then Rendering2 uploads the mesh buffers. The renderer uses the current atlas and material GPU handles, which the resource lifecycle recreates on restoration. Realm deletion removes the atlas, terrain, mesh children and their shader and material.

The tile_mesh2 test checks empty, uniform and edited mixed trees and reports checkerboard build time, vertex count and mesh data size. The Zixel integration tests check chunk ownership, edit invalidation, deterministic restart and captured terrain pixels.

## Verification

The debug checkerboard benchmark averaged 0.034 ms per build on the test machine. Its 1,024 occupied leaves yielded 4,096 vertices and 90,112 bytes of CPU mesh payload. A uniform occupied chunk needs four vertices and six indices. Seed 666 used 1,692 vertices, 2,538 indices and 37,224 bytes of CPU mesh data across its four chunks. Over 14 settled OpenGL frames, the mesher accounted for 0.1 ms in total and terrain draws for 1.3 ms. Settled chunks carry no generator work tag, and a border edit queues only its owning chunk.

The OpenGL and Vulkan software renderers produced pixel-identical seed 666 overview captures. Their restore tests rendered the terrain and character after disposing and recreating the GPU resources. The existing OpenGL 3D tilemap test passed 39,273 checks, and Vulkan's 3D GPU UV test passed against the CPU mesh.

The Bash code report counted 277 implementation lines and 66 test lines for Meshing across nine files. This excludes GLSL and the Zixel integration tests.

Capture the overview and restored player view with
`bash bsh/tools/zixel_capture.sh 666 opengl` or `bash bsh/tools/zixel_capture.sh 666 vulkan`.
The tool writes both BMP files under `out/zixel-previews/<seed>/<renderer>/`.
