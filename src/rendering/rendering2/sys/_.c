#include "upload_basic.c"
#include "upload_textured.c"
#include "render_basic.c"
#include "render_ui.c"

void zox_systems_basics2D(ecs *world) {
    // in zoxp_render (main thread already), before the cameras draw: a ui mesh resized this frame (zoxp_locals) is
    //  drawn this frame, with its position (ui layout_mesh_update_system)
    zox_system_1(
        mesh2_update_system,
        zoxp_render,
        [in] rendering.MeshIndicies,
        [in] rendering.MeshVertices2D,
        [in] rendering.MeshGPULink,
        [out] ?rendering.MeshRenderCount,
        [none] rendering.MeshDirty,
        [none] !rendering.MeshUVs,
        [none] !rendering.MeshColors,
        [none] !core.Initialize,
    );
    zox_system_1(
        mesh_uvs2_upload_system,
        zoxp_render,
        [in] rendering.MeshGPULink,
        [in] rendering.UvsGPULink,
        [in] rendering.MeshIndicies,
        [in] rendering.MeshVertices2D,
        [in] rendering.MeshUVs,
        [out] ?rendering.MeshRenderCount,
        [none] rendering.MeshDirty,
        [none] !core.Initialize,
    );
    // all ui
    // Render using Matrix instead of Position2 etc
    zox_render2D_system(
        element_render_system,
        [in] transforms.TransformMatrix,
        [in] layouts.Layer,
        [in] rendering.Brightness,
        [in] rendering.Alpha,
        [in] rendering.MeshGPULink,
        [in] rendering.UvsGPULink,
        [in] rendering.TextureGPULink,
        [none] rendering2.TexturedMesh2,
        [none] !core.Initialize,
        [none] !core.Invisible,
    );
    zox_render3_system(
        0,
        render_material2_system,
        [in] transforms2.Position2,
        [in] transforms2.Rotation2,
        [in] transforms.Scale1,
        [in] rendering2.FlipX,
        [in] rendering.Brightness,
        [in] rendering.MaterialGPULink,
        [in] rendering.TextureGPULink,
        [none] !rendering.MeshGPULink,
        [none] !core.Initialize,
    );
}
