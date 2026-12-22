#include "camera_sky.c"
#include "colors.c"

void zox_systems_sky(ecs* world) {
    zox_system_1(sky_colors_upload_system, zoxp_gpu_upload,
        [in] rendering.MaterialGPULink,
        [in] sky.MaterialSky,
        [in] colorz.ColorRGB,
        [in] colorz.SecondaryColorRGB,
        [none] sky.SkyColorsDirty,
        [none] !rendering.MaterialRequest);

    zox_system(
        camera_sky_system,
        zoxp_update,
        [out] cameras.SkyTint,
        [out] cameras.SunDirection,
        [out] cameras.SunColor,
        [none] cameras.Camera
    );
}
