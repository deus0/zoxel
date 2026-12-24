#include "traverse.c"
#include "views.c"
#include "render.c"
#include "surface.c"
#include "stream.c"
#include "raycast.c"

void zox_systems_portals(ecs* world) {
    zox_filter(
        portals,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.Size2,
        [none] portals.Portal
    );
    zox_filter(
        portal_streamers,
        [in] transforms3.Position3D,
        [none] streaming.Streamer,
        [none] cameras.Camera3,
        [none] !cameras.CameraEarly
    );
    // after chunk3_raycast_system (vrays, imported before)
    zox_system(
        portal_raycast_system,
        zoxp_billboards,
        [in] vrays.RaycastRange,
        [out] vrays.RaycastVoxelData,
        [none] !raycasts.RaycastHanded
    );
    // main thread: closing one spawns its tween
    zox_system_1(
        portal_surface_system,
        zoxp_spawn,
        [out] portals.PortalAttached,
        [none] portals.Portal
    );
    zox_system_ctx(
        portal_stream_system,
        zoxp_update,
        portal_streamers,
        [in] transforms3.Position3D,
        [out] streaming.StreamSwept,
        [none] portals.Portal
    );
    // after terrain_collision_system: where the frame's move really left it
    zox_system_ctx(
        portal_traverse_system,
        zoxp_physics,
        portals,
        [in] transforms3.Bounds3D,
        [out] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [out] physics3.Velocity3D,
        [in] ?portals.PortalPoint,
        [none] !colliders.NoClip,
        [none] !portals.Portal
    );
    // main thread: it spawns
    zox_system_ctx_1(
        portal_views_spawn_system,
        zoxp_spawn,
        portals,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.PixelSize,
        [in] cameras.FieldOfView,
        [in] cameras.CameraNearDistance,
        [in] cameras.CameraFarDistance,
        [in] cameras.ProjectionMatrix,
        [in] colorz.FogColor,
        [none] cameras.Camera3,
        [none] !cameras.CameraEarly,
        [none] !cameras.CameraFilter,
        [none] !cameras.XrCamera
    );
    // after the cameras are where they'll draw from (zoxp_hierarchy, zoxp_follow), before their matrices
    zox_system_ctx(
        portal_views_system,
        zoxp_billboards,
        portals,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.PixelSize,
        [in] cameras.FieldOfView,
        [in] cameras.CameraNearDistance,
        [in] cameras.CameraFarDistance,
        [in] cameras.ProjectionMatrix,
        [in] colorz.FogColor,
        [none] cameras.Camera3,
        [none] !cameras.CameraEarly,
        [none] !cameras.CameraFilter,
        [none] !cameras.XrCamera
    );
    // past a sync: by then every camera's thread has said which it wants
    zox_system(
        portal_views_idle_system,
        zoxp_matrices,
        [in] portals.PortalSeen,
        [none] cameras.CameraEarly
    );
    zox_system_1(
        portal_picture_system,
        zoxp_gpu_upload,
        [in] core.PixelSize,
        [in] rendering.TextureGPULink,
        [in] render_cameras.FrameBufferLink,
        [in] render_cameras.RenderBufferLink,
        [out] portals.PortalPicture
    );
    zox_render3_system(
        0,
        portal_render3_system,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.Size2,
        [in] colorz.Color,
        [in] rendering.MeshGPULink,
        [in] rendering.MeshRenderCount,
        [in] portals.PortalOpened,      // a closing one isn't a Portal any more
        [none] !core.Initialize,
        [none] !core.Disabled
    );
}
