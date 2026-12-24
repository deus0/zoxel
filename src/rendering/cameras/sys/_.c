#include "camera_renderer.c"
#include "render3.c"
#include "camera_render_ui_system.c"
#include "init.c"

void zox_systems_rendering_cameras(ecs *world) {
    zox_on_add(render_camera_on_add, [none] cameras.RenderCamera);
    // gpu buffer creation
    zox_system_1(
        render_camera_initialize_system,
        zoxp_gpu_upload,
        [in] core.PixelSize,
        [out] render_cameras.FrameBufferLink,
        [out] render_cameras.RenderBufferLink,
        [none] cameras.RenderCamera,
        [none] render_cameras.RenderCameraDirty,
    );
    // rendering
    zox_filter(
        early_cameras,
        [in] cameras.ViewProjectionMatrix,
        [in] transforms3.Position3D,
        [in] cameras.FieldOfView,
        [in] cameras.ScreenPosition,
        [in] core.PixelSize,
        [in] colorz.FogColor,
        [none] cameras.CameraEarly,
        [none] !cameras.CameraIdle,
        [none] !cameras.CameraUI,
        [none] !cameras.XrCamera
    );
    zox_system_ctx_1(camera_render3_early_system, zoxp_render, early_cameras, 0);
    zox_system_1(
        camera_render3_system,
        zoxp_render,
        [in] cameras.ViewProjectionMatrix,
        [in] transforms3.Position3D,
        [in] cameras.FieldOfView,
        [in] cameras.ScreenPosition,
        [in] core.PixelSize,
        [in] colorz.FogColor,
        [none] !cameras.CameraUI,
        [none] !cameras.CameraEarly,
        [none] !cameras.CameraIdle,
        [none] !cameras.XrCamera
    );
    zox_system_1(
        camera_render_ui_system,
        zoxp_render,
        [in] cameras.ViewProjectionMatrix,
        [in] transforms3.Position3D,
        [in] cameras.FieldOfView,
        [in] cameras.ScreenPosition,
        [in] core.PixelSize,
        [in] colorz.FogColor,
        [none] cameras.CameraUI
    );
}
