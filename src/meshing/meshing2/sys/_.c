#include "build.c"
#include "render.c"

static void zox_systems_meshing2(ecs* world) {
    zox_system(tile_mesh2_build_system, zoxp_update,
        [out] rendering.MeshVertices2D,
        [out] rendering.MeshUVs,
        [out] rendering.MeshIndicies,
        [in] chunks2.TileNode(up),
        [none] meshing2.GenerateTileMesh2);
    zox_render3_system(0, tile_mesh2_render_system,
        [in] transforms2.Position2,
        [in] transforms.Scale1,
        [in] rendering.MeshGPULink,
        [in] rendering.UvsGPULink,
        [in] rendering.MeshRenderCount,
        [none] !core.Initialize,
        [none] !core.Invisible,
        [none] meshing2.TileMesh2);
}
