// a ray at a canvas3's local quad, returning its canvas-pixel point and positive ray distance
//  - the quad is its height across (its scale) and its aspect wide (layout3_system places x by it): a wide window's
//      sides were past the hit's +-0.5, the ray stopped early sideways (Quest play test)
static inline byte ui3_ray_hit(float3 origin, float3 direction, const float4x4 model, int2 size, float* distance, float2* point) {
    const float aspect = size.y > 0 ? size.x / (float) size.y : 1;
    if (float3_length(float4_xyz(model.x)) < 0.000001f || float3_length(float4_xyz(model.y)) < 0.000001f ||
        float3_length(float4_xyz(model.z)) < 0.000001f) {
        return 0;
    }
    const float4x4 inverse = float4x4_inverse_safe(model);
    const float3 local_origin = float4x4_multiply_float3(inverse, origin);
    const float3 local_direction = float4x4_multiply_float3_without_translation(inverse, direction);
    if (fabsf(local_direction.z) < 0.000001f) {
        return 0;
    }
    const float t = -local_origin.z / local_direction.z;
    if (t < 0) {
        return 0;
    }
    const float3 hit = float3_add(local_origin, float3_scale(local_direction, t));
    if (fabsf(hit.x) > 0.5f * aspect || fabsf(hit.y) > 0.5f) {
        return 0;
    }
    *distance = t;
    if (point) {
        *point = (float2) { (hit.x / aspect + 0.5f) * size.x, (hit.y + 0.5f) * size.y };
    }
    return 1;
}

static inline byte ui3_hidden(ecs* world, entity e) {
    for (entity p = e; zox_valid(p); p = zox_get_parent(world, p)) {
        if (zox_has(p, UIClosing) || (zox_has(p, Invisible) && zox_getv(p, Invisible))) {
            return 1;
        }
        if (zox_has(p, Canvas3)) {
            break;
        }
    }
    return 0;
}

// a tracked device's ray hits a canvas3 first; its pointer gets the canvas-pixel point and CanvasLink, then the shared
// 2D element_raycast_system picks the element by its ordinary bounds and layers
//  - the player's own uis (canvas3_over_world) before those in the world, as they're drawn over them: an npc's marker
//    nearer than the menus took the ray off them (it stood beside the player after a talk)
void ui3_raycast_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    zox_sys_begin();
    zox_sys_out(ZevicePointerPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ZevicePointerPosition, pointer);
        const entity device = zox_get_parent(world, e);
        if (!zox_valid(device) || !zox_has(device, ElementRaycaster) || zox_has(device, Disabled) ||
            !zox_has(device, Position3D) || !zox_has(device, Rotation3D))
        {
            continue;
        }
        // a navigating device's ray is off (its stick selects): on nothing
        if (zox_has(device, Navigator)) {
            if (zox_get_link(world, e, CanvasLink)) {
                zox_set_link(world, e, CanvasLink, 0);
            }
            continue;
        }
        const float3 origin = zox_getv(device, Position3D);
        const float3 direction = float4_rotate_float3(zox_getv(device, Rotation3D), (float3) { 0, 0, -1 });
        entity closest = 0;
        float nearest = 0;
        byte closest_over = 0;
        float2 point = float2_zero;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(TransformMatrix);
            zox_sys_in_2(LayoutSize);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(TransformMatrix, model);
                zox_sys_i_2(LayoutSize, size);
                const entity canvas = it2.entities[j];
                if (ui3_hidden(world, canvas) || zox_has(canvas, RayThrough)) {
                    continue;
                }
                float distance;
                float2 hit;
                if (!ui3_ray_hit(origin, direction, model->value, size->value, &distance, &hit)) {
                    continue;
                }
                const byte over = canvas3_over_world(world, canvas);
                if (!closest || over > closest_over || (over == closest_over && distance < nearest)) {
                    closest = canvas;
                    closest_over = over;
                    nearest = distance;
                    point = hit;
                }
            }
        }
        zox_sys_query_end();
        // its one canvas: CanvasLink is a link of many, setting one adds it (the first, kept, was read: a ray moved
        //  from an npc's marker onto the menus stayed on the marker, its clicks lost)
        if (zox_get_link(world, e, CanvasLink) != closest) {
            zox_set_link(world, e, CanvasLink, 0);
            if (closest) {
                zox_link(world, e, CanvasLink, closest);
            }
        }
        if (closest) {
            pointer->value = float2_to_int2(point);
        } else if (zox_getv(e, Target)) {
            raycaster_select_element(world, e, 0);
        }
    }
    zox_sys_on_end();
} zoxd_system(ui3_raycast_system);
