#include "animate_noise_system.c"
#include "upload.c"
#include "draw.c"
#include "tilemap.c"
#include "texture_animate.c"
#include "crack.c"
#include "mouse.c"

void zox_systems_textures(ecs *world) {
    zox_system(
        mouse_texture_system,
        zoxp_update,
        [in] inputs.MouseLock,
        [none] inputs.Mouse,
    );
    // texture graphs' runs, each all its nodes at once (sys/draw.c): before zoxp_spawn, whose systems recolour textures
    zox_system_1(texture_stack_system, zoxp_begin, [in] rendering.TextureSize,
        [out] textures.TextureData, [none] nodes.NodeGraphLinker, [none] core.Generate);
    zox_system(
        tilemap_generation_system,
        zoxp_update,
        [in] textures.TilemapSize,
        [out] rendering.TextureSize,
        [out] textures.TextureData,
        [none] textures.Tilemap,
        [none] textures.GenerateTilemap
    );
    zox_system(
        texture_animate_system,
        zoxp_update,
        [in] rendering.TextureSize,
        [in] textures.TextureFrames,
        [in] textures.TextureFrameRate,
        [out] textures.TextureFrame,
        [out] textures.TextureData,
        [none] !textures.CrackTexture,
    );
    zox_system(
        crack_texture_system,
        zoxp_update,
        [in] rendering.TextureSize,
        [in] textures.VoxCracks,
        [in] textures.TextureFrameTarget,
        [in] textures.TextureFrameRate,
        [in] core.Count,
        [out] textures.TextureFrames,
        [out] textures.TextureFrame,
        [out] textures.TextureData,
        [out] textures.AnimateTexture,
        [none] textures.CrackTexture,
    );
    zox_system_1(
        texture_rgb_upload_system,
        zoxp_gpu_upload,
        [in] textures.TextureData,
        [in] rendering.TextureSize,
        [in] rendering.TextureGPULink,
        [none] textures.TextureDirty,
        [none] textures.TextureRGB,
        [none] !core.Initialize,
    );
    zox_system_1(
        texture_rgba_upload_system,
        zoxp_gpu_upload,
        [in] textures.TextureData,
        [in] rendering.TextureSize,
        [in] rendering.TextureGPULink,
        [none] textures.TextureDirty,
        [none] !textures.TextureRGB,
        [none] !core.Initialize,
    );
}
