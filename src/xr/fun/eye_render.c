// One eye's 3D render, the same for a headset and the simulator
//  - eye: the eye in the head's space (a headset's located pose, or the simulator's), fov: its four angles
//  - body: the roam's transform, the eye on top of it (eye, then body: tst camera_xr_eyes)
//  - draws into whatever is bound (a swapchain image, or the window) at the viewport given, its post processing
//    blended over its world (eye_post.c)
//  - y up, triangles counter clockwise, as every other camera (tst xr_sim_eyes: the ground under the horizon)
//  - flip_y: a headset's swapchain images are read top down, y flipped, its triangles' fronts clockwise
//      (zox_gpu_front_clockwise); without it the headset showed the world upside down, its turning and the eyes'
//      skew opposite; without the winding a vulkan eye drawn straight (post processing off) culled every 3D ui's
//      front and drew the world's backs (tst xr_ui_over_nopost on vulkan)
#define xr_near_distance 0.01f
#define xr_far_distance 800.0f
const color xr_clear_color = (color) { 33, 38, 38, 255 };

// one eye this frame (a runtime's locate, fun/runtime.c): in the head's space (the room's), its four angles, where it draws
typedef struct {
    float4x4 matrix;
    float4 fov;
    float2 viewport_position;
    float2 viewport_size;
} xr_eye_view;
// - the eyes closing (its camera's CameraLids: loading, sleeping): dark lids from the top and the bottom over the world, their edges
//   curved (the corners shut first, an eye's almond opening: xr_eye_lids); shut, only the 3D uis are drawn (the "Loading" label, fading in:
//   huds3_label_fade), not the world as it loads; the 3D uis drawn over the lids (the player's own over the world
//   too: xr_eye_uis)
//   - the fog fading the world to black didn't blacken a headset's view (play test)
#define xr_lid_columns 96               // the lids' edges, in this many steps across an eye
#define xr_lid_top 0.6f                 // of the eye's height, the top lid's share closing (the bottom's the rest)
#define xr_lid_curve 0.8f               // the lids' edges curved: the corners this much further in
// - the lids' curve across by view angle (its tangent over the view's up), the same for both eyes: by each eye's
//   viewport, a headset's views off centre (each sees more to its own side), the curves didn't line up, two lids
//   seen (play test)
// the eyes inside a solid block close them too (doc/design/vr.md Heads in walls: the view fades to black, the body
//  isn't pushed, the view isn't moved), easing 0 to 1 (fun/body.c xr_wall_lids_update)
float xr_wall_lids = 0;

// how far a lid comes in at u (its view's tangent across over the view's up, 0 ahead), of the eye's height, closed by
//  closure (0 to 1)
static inline float xr_lid_depth(float share, float closure, float u) {
    return float_min(1, share * closure * (1 + xr_lid_curve * u * u));
}

// the eye's lids, black, closed by closure: columns cleared from each edge in to the lid's curve, by view angle
//  - flip_y: a headset's images are read top down, the top lid at the bottom of the buffer
static void xr_eye_lids(float2 position, float2 size, float4 fov, float closure, byte flip_y) {
    if (closure <= 0) {
        return;
    }
    const float left = tanf(fov.x);
    const float right = tanf(fov.y);
    const float up = tanf(fov.w);
    zox_gpu_set_clear_color(float4_from_float3((float3) { 0, 0, 0 }, 1));
    for (int i = 0; i < xr_lid_columns; i++) {
        const float x0 = floorf(position.x + size.x * i / xr_lid_columns);
        const float x1 = floorf(position.x + size.x * (i + 1) / xr_lid_columns);
        const float u = (left + (right - left) * (i + 0.5f) / xr_lid_columns) / up;
        const float top = ceilf(size.y * xr_lid_depth(xr_lid_top, closure, u));
        const float bottom = ceilf(size.y * xr_lid_depth(1 - xr_lid_top, closure, u));
        const float upper = flip_y ? bottom : top;      // the buffer's top (y up)
        const float lower = flip_y ? top : bottom;
        if (upper > 0) {
            zox_gpu_clear_rect((float2) { x0, position.y + size.y - upper }, (float2) { x1 - x0, upper });
        }
        if (lower > 0) {
            zox_gpu_clear_rect((float2) { x0, position.y }, (float2) { x1 - x0, lower });
        }
    }
}

// multiview, an eye drawn alone: its layer of the views target, or 2 for both (gl's programs draw 2 views: the eye into
//  both layers, its overlays into layer 0, which is shown); a headset's vulkan eyes are each bound at their own layer
//  (openxr/vulkan.c), their overlays kept there
byte xr_eye_alone_layer = 2;
uint xr_views_drawn = 0;    // both eyes drawn in one pass (xr_render_views), counted: a headset's fps log says if it ran

// an eye's overlays into its layer (i of count), or every layer again (2)
static inline void xr_eye_layer(byte count, byte i) {
    zox_gpu_views_layer(count == 1 && xr_eye_alone_layer < 2 ? xr_eye_alone_layer : i);
}

// the 3D uis: those in the world depth tested against it (name labels behind walls), then the player's own over it
//  (its menus, tooltips, actionbar: canvas3_over_world), sorted among themselves, the hand rays on them over them
static void xr_eye_uis(ecs* world, entity system, float2 viewport_position, float2 viewport_size, const float4* fovs,
    byte count, float closure, byte flip_y)
{
    canvas3_pass = 1;
    ecs_run(world, system, 0, NULL);
    // the lids over the world's uis (a label behind a wall showed on them, tst xr_ui_over), under the player's
    for (byte i = 0; i < count && closure > 0; i++) {
        xr_eye_layer(count, i);     // multiview: the eye's layer alone, else nothing
        xr_eye_lids(viewport_position, viewport_size, fovs[i], closure, flip_y);
    }
    xr_eye_layer(count, 2);
    zox_gpu_clear_depth_rect(viewport_position, viewport_size);
    canvas3_pass = 2;
    ecs_run(world, system, 0, NULL);
    canvas3_pass = 0;
    for (byte i = 0; i < 2; i++) {
        if (xr_hand_rays_over[i] && zox_valid(xr_hand_rays[i])) {
            line3D_draw(world, xr_hand_rays[i]);
        }
    }
}

// the eye's projection, y flipped into a headset's images
static float4x4 xr_eye_projection(float4 fov, byte flip_y) {
    float4x4 projection = camera_projection_from_angles(fov, xr_near_distance, xr_far_distance);
    if (flip_y) {
        projection.x.y = -projection.x.y;
        projection.y.y = -projection.y.y;
        projection.z.y = -projection.z.y;
        projection.w.y = -projection.w.y;
    }
    return projection;
}

// the eye's tracked place scaled to the body (fun/scale.c): its height, its distance from the other eye
static float4x4 xr_eye_scaled(float4x4 eye) {
    eye.w.x *= xr_view_scale;
    eye.w.y *= xr_view_scale;
    eye.w.z *= xr_view_scale;
    return eye;
}

// how closed the lids are: its camera's (CameraLids: loading, sleeping), or the eyes in a wall
static float xr_eye_closure(ecs* world) {
    return float_max(xr_wall_lids, zox_valid(xr_camera) && zox_has(xr_camera, CameraLids) ? zox_getv(xr_camera, CameraLids) : 0);
}

// an eye's or both eyes' start: cleared, the camera's state; returns how closed the lids are
static float xr_eye_begin(ecs* world, float2 viewport_position, float2 viewport_size) {
    zox_gpu_set_viewport(viewport_position, viewport_size);
    const float closure = xr_eye_closure(world);
    const color clear = closure >= 1 ? (color) { 0, 0, 0, 255 } : xr_clear_color;
    zox_gpu_set_clear_color(color_to_float4(clear));
    zox_gpu_clear_rect(viewport_position, viewport_size);
    zox_gpu_enable_depth_test();
    zox_gpu_enable_culling();
    zox_gpu_disable_blend();
    renderer_camera = 0;
    render_camera_fov = 90;
    render_viewport_height = viewport_size.y;
    // the camera's fog, the sky's colour (the clear colour's grey didn't blend the terrain into the sky)
    renderer_fog_color = zox_valid(xr_camera) && zox_has(xr_camera, FogColor) ? zox_getv(xr_camera, FogColor) : color_to_color_rgb(xr_clear_color);
    return closure;
}

// the 3D render systems by their order: the world's (ui 0), or the 3D uis' (ui 1)
static void xr_eye_systems(ecs* world, byte ui, float2 viewport_position, float2 viewport_size, const float4* fovs,
    byte count, float closure, byte flip_y)
{
    for (byte j = 0; j < max_render_loop_orders; j++) {
        for (size_t k = 0; k < render3D_systems->size; k++) {
            const entity system = render3D_systems->data[k];
            const byte order = zox_has(system, RenderOrder) ? zox_getv(system, RenderOrder) : 0;
            if ((system == zox_id(canvas3_render_system)) != ui || order != j) {
                continue;
            }
            if (ui) {
                xr_eye_uis(world, system, viewport_position, viewport_size, fovs, count, closure, flip_y);
            } else {
                ecs_run(world, system, 0, NULL);
            }
        }
    }
}

// the camera set (render_camera_matrix, its position): the world (shut, none of it), then its post processing (by each
//  eye's own angles: in a multiview pass each eye's layer alone), then the 3D uis: the world's, the lids, the player's
static void xr_eye_draw(ecs* world, const float4* fovs, byte count, float closure, float2 viewport_position, float2 viewport_size, byte flip_y) {
    const byte shut = closure >= 1;
    zox_gpu_front_clockwise(flip_y);
    render_underwater = terrain_water_at(world, local_terrain, render_camera_position);   // src/terrains/voxel/sys/water_view.c
    // both eyes: each one's projection comes after the head's view, nothing big left to round
    const float4 depth_from_w = count == 1 ? float4x4_depth_from_w(xr_eye_projection(fovs[0], flip_y)) : float4_zero;
    render_view_upload(world, xr_camera, depth_from_w, viewport_position, viewport_size);
    if (!shut) {
        xr_eye_systems(world, 0, viewport_position, viewport_size, fovs, count, closure, flip_y);
    }
    if (!shut && xr_eye_post_shows(world)) {
        // the world's post processing (eye_post.c): a views program, multiview's both eyes in one draw; an eye alone
        //  into both of gl's layers (layer 0 shown), on vulkan's its own layer
        const byte layer = count == 1 && xr_eye_alone_layer < 2;
        if (layer) {
            zox_gpu_views_layer(xr_eye_alone_layer);
        }
        xr_eye_post(world, fovs, count, flip_y);
        if (layer) {
            zox_gpu_views_layer(2);
        }
    }
    element3_brightness = shut ? huds3_label_fade : 1;
    xr_eye_systems(world, 1, viewport_position, viewport_size, fovs, count, closure, flip_y);
    element3_brightness = 1;
    render_underwater = 0;
    zox_gpu_front_clockwise(0);
}

// an eye's view and projection: the world to its clip space (eye: in the head's space, body: the roam's), as drawn
float4x4 xr_eye_view_projection(float4x4 eye, float4 fov, float4x4 body, byte flip_y) {
    const float4x4 world_eye = float4x4_multiply(xr_eye_scaled(eye), body);    // the eye, then the body
    return float4x4_multiply(float4x4_inverse(world_eye), xr_eye_projection(fov, flip_y));   // the view, then the projection
}

// an eye alone (index: 0 the left, 1 the right), into the viewport given
void xr_render_eye(ecs* world, byte index, const xr_eye_view* view, float4x4 body, float2 viewport_position, float2 viewport_size, byte flip_y) {
    const float4x4 eye = view->matrix;
    const float4 fov = view->fov;
    const float closure = xr_eye_begin(world, viewport_position, viewport_size);
    render_camera_position = float4x4_get_position(float4x4_multiply(xr_eye_scaled(eye), body));
    render_camera_matrix = xr_eye_view_projection(eye, fov, body, flip_y);
    render_eye = index;
    xr_eye_draw(world, &fov, 1, closure, viewport_position, viewport_size, flip_y);
    render_eye = 0;
}

// both eyes in one pass (multiview, doc/plans/multiview.md) into the bound 2 layer target, at its whole size
//  - render_camera_matrix the head's view (between the eyes, turned as the left), each eye's projection after it
//    (render_eyes, view.glsl zox_eye), the head to each eye worked out in the room (small numbers far out too)
//  - culled by one frustum holding both: their angles' union, its apex an eye distance behind the head (both eyes'
//    apexes inside it)
void xr_render_views(ecs* world, const xr_eye_view eyes[2], float4x4 body, byte flip_y) {
    const float2 size = eyes[0].viewport_size;
    const float closure = xr_eye_begin(world, float2_zero, size);
    const float4x4 room[2] = { xr_eye_scaled(eyes[0].matrix), xr_eye_scaled(eyes[1].matrix) };
    const float3 left = float4x4_get_position(room[0]), right = float4x4_get_position(room[1]);
    float4x4 head = room[0];
    head.w.x = (left.x + right.x) * 0.5f;
    head.w.y = (left.y + right.y) * 0.5f;
    head.w.z = (left.z + right.z) * 0.5f;
    const float4x4 world_head = float4x4_multiply(head, body);
    render_camera_position = float4x4_get_position(world_head);
    render_camera_matrix = float4x4_inverse(world_head);
    for (byte i = 0; i < 2; i++) {
        const float4x4 projection = xr_eye_projection(eyes[i].fov, flip_y);
        const float4x4 world_eye = float4x4_multiply(room[i], body);
        const float3 position = float4x4_get_position(world_eye);
        render_eyes.projections[i] = float4x4_multiply(float4x4_multiply(head, float4x4_inverse(room[i])), projection);
        render_eyes.clip_to_views[i] = render_clip_to_view(position, float4x4_multiply(float4x4_inverse(world_eye), projection));
        render_eyes.positions[i] = float4_from_float3(position, 1);
    }
    const float4 a = eyes[0].fov, b = eyes[1].fov;
    const float4 both = { float_min(a.x, b.x), float_max(a.y, b.y), float_min(a.z, b.z), float_max(a.w, b.w) };
    const float4x4 behind = float4x4_multiply(float4x4_position((float3) { 0, 0, float3_distance(left, right) }), head);
    render_cull_matrix = float4x4_multiply(float4x4_inverse(float4x4_multiply(behind, body)), xr_eye_projection(both, flip_y));
    render_eye = render_eyes_both;
    xr_views_drawn++;
    const float4 fovs[2] = { a, b };
    xr_eye_draw(world, fovs, 2, closure, float2_zero, size, flip_y);
    render_eye = 0;
}
