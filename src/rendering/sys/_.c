#include "initialize.c"
#include "lod_instance_system.c"
#include "settings.c"
#include "mesh_fade.c"

void zox_systems_rendering(ecs *world) {
    zox_system_1(
        initialize_mesh_system,
        zoxp_gpu_upload,
        [out] rendering.MeshGPULink,
        [none] core.Initialize,
    );
    zox_system_1(
        initialize_mesh_uvs_system,
        zoxp_gpu_upload,
        [out] rendering.UvsGPULink,
        [none] core.Initialize,
    );
    zox_system_1(
        initialize_mesh_colors_system,
        zoxp_gpu_upload,
        [out] rendering.ColorsGPULink,
        [none] core.Initialize,
    );
    zox_system_1(
        initialize_mesh_texture_system,
        zoxp_gpu_upload,
        [out] rendering.TextureGPULink,
        [none] core.Initialize,
    );
    zox_system(
        lod_instance_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [none] rendering.RendererInstance,
        [none] rendering.UpdateInstanceLod
    );
    zox_observer(instance_depth_event, EcsOnSet, [in] rendering.RenderDepth);
    zox_system(
        mesh_fade_system,
        zoxp_update,
        [out] rendering.MeshFade,
        [in] ?rendering.MeshRenderCount,
        [none] rendering.MeshFading
    );
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    rendering_settings_events(world);
}
