// tst: camera_rays, a camera's ray (camera_ray_system) leaves the middle of its near plane towards what it looks at
//  - 3 cameras turned to a target each (camera_look_at): straight ahead, along +x, down and across
//  - after a frame: RaycastNormal points at its target, RaycastOrigin is its position plus its near distance along it
//  - its frustum's edge (camera_point_to_ray_d3 at the top middle) is half its field of view from the middle ray
#define zox_tst_rays_count 3
static entity zox_tst_rays_cameras[zox_tst_rays_count];
static const float3 zox_tst_rays_positions[zox_tst_rays_count] = { { 0, 0, 0 }, { 3, 4, 5 }, { 1, 2, 3 } };
static const float3 zox_tst_rays_targets[zox_tst_rays_count] = { { 0, 0, -10 }, { 13, 4, 5 }, { 4, -1, 9 } };
static const float zox_tst_rays_fov = 60;
static const float zox_tst_rays_near = 0.25f;

static float3 zox_tst_rays_direction(int i) {
    return float3_normalize(float3_subtract(zox_tst_rays_targets[i], zox_tst_rays_positions[i]));
}

// a camera at a place, looking at another
static entity zox_tst_rays_camera(ecs* world, float3 position, float3 target) {
    const entity e = zox_new();
    zox_setv(e, TransformMatrix, float4x4_transform(position, camera_look_at(position, target)));
    zox_setv(e, FieldOfView, zox_tst_rays_fov);
    zox_setv(e, CameraNearDistance, zox_tst_rays_near);
    zox_setv(e, PixelSize, ((int2) { 1280, 720 }));
    zox_setv(e, RaycastOrigin, float3_zero);
    zox_setv(e, RaycastNormal, float3_zero);
    return e;
}

static byte zox_tst_camera_rays_ready(ecs* world) {
    if (zox_tst_rays_cameras[0]) {
        return 1;   // a frame for camera_ray_system
    }
    for (int i = 0; i < zox_tst_rays_count; i++) {
        zox_tst_rays_cameras[i] = zox_tst_rays_camera(world, zox_tst_rays_positions[i], zox_tst_rays_targets[i]);
    }
    return 0;
}

static void zox_tst_camera_rays_check(ecs* world) {
    for (int i = 0; i < zox_tst_rays_count; i++) {
        const entity e = zox_tst_rays_cameras[i];
        const float3 direction = zox_tst_rays_direction(i);
        const float3 normal = zox_getv(e, RaycastNormal);
        const float3 origin = zox_getv(e, RaycastOrigin);
        const float3 near_middle = float3_add(zox_tst_rays_positions[i], float3_scale(direction, zox_tst_rays_near));
        zox_tst_check(float3_dot(normal, direction) > 0.9999f, "camera [%i]'s ray [%.3f %.3f %.3f], it looks along [%.3f %.3f %.3f]",
            i, normal.x, normal.y, normal.z, direction.x, direction.y, direction.z);
        zox_tst_check(float3_distance(origin, near_middle) < 0.001f, "camera [%i]'s ray starts at [%.3f %.3f %.3f], its near plane's middle is [%.3f %.3f %.3f]",
            i, origin.x, origin.y, origin.z, near_middle.x, near_middle.y, near_middle.z);
        // the top edge's ray, half the (vertical) field of view from the middle one
        double3 corners[8];
        calculate_new_frustum(world, e, 1, corners);
        const Ray edge = camera_point_to_ray_d3(corners, (double2) { 0.5, 0 });
        const float angle = acosf(fminf(1, fmaxf(-1, float3_dot(edge.normal, direction)))) * 57.29578f;
        zox_tst_check(fabsf(angle - zox_tst_rays_fov / 2) < 0.1f, "camera [%i]'s frustum edge is [%.2f] degrees from its middle, not [%.1f]",
            i, angle, zox_tst_rays_fov / 2);
        zox_delete(e);
    }
}

#include "perf_camera_rays.c"

void zox_tsts_raycasts() {
    zox_tst_add("camera_rays", zox_tst_camera_rays_ready, zox_tst_camera_rays_check, 10);
    zox_tst_set_setup("camera_rays", NULL, 1);
    zox_tst_add("perf_camera_rays", zox_tst_perf_camera_rays_ready, zox_tst_perf_camera_rays_check, 60);
    zox_tst_set_setup("perf_camera_rays", NULL, 1);
    zox_tst_set_perf("perf_camera_rays");
}
