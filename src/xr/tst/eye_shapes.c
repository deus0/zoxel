// tst: xr_quad, xr_corners and xr_distances, the XR simulator's two eyes (sim/_.c, fun/eye_render.c) on plain unlit shapes
//  in the void: no land, sky, light or post processing, a small window
//  - xr_quad: a quad ahead fills its place in each eye and nothing else, all round it the clear colour
//  - xr_corners: a quad in each corner of the view, a colour each: the picture's perspective, the right way up and round
//  - xr_distances: the same cube nearby and further off, each its size for its distance
//  - each shape's box in an eye's half of the picture is where its corners land, worked out here from the simulator's own
//    numbers (the eyes 64mm apart, their angles), not by the engine's matrices: so the eyes' distance is checked by each
//  - on vulkan too: upside down there once (its flip_y 0, 2026-12-19)
//  - run: bash bsh/tst.sh xr_quad
extern char zox_screenshot_request[256];
#define zox_tst_xr_shapes_max 4
#define zox_tst_xr_shapes_window "--window 480x240"
#define zox_tst_xr_shapes_slack 0.75f       // pixels, an edge's rounding (half of one) and a little
typedef struct {
    float3 position;        // its middle, from between the eyes (ahead is -z)
    float size;
    color fill;
    byte cube;              // else a quad facing the eyes
    entity e;
} zox_tst_xr_shape;
static zox_tst_xr_shape zox_tst_xr_shapes[zox_tst_xr_shapes_max];
static byte zox_tst_xr_shapes_count, zox_tst_xr_shapes_stage;
static int zox_tst_xr_shapes_frames;
static const float3 zox_tst_xr_shapes_eyes = { 0, 1000, 0 };    // away from the menu's scene

static void zox_tst_xr_shapes_setup(void) {
    zox_tst_xr_sim_setup();
    zox_disable_post_processing = 1;
}

static void zox_tst_xr_shape_add(float3 position, float size, color fill, byte cube) {
    zox_tst_xr_shapes[zox_tst_xr_shapes_count++] = (zox_tst_xr_shape) { position, size, fill, cube, 0 };
}

static entity zox_tst_xr_shape_spawn(ecs* world, const zox_tst_xr_shape* shape) {
    const entity e = spawn_cube(world, prefab_cube, float3_add(zox_tst_xr_shapes_eyes, shape->position), shape->size);
    zox_setv(e, Color, shape->fill);
    if (!shape->cube) {
        const float h = default_cube_size;
        const float3 vertices[] = { { -h, -h, 0 }, { h, -h, 0 }, { h, h, 0 }, { -h, h, 0 } };
        const int indicies[] = { 0, 1, 2, 2, 3, 0 };
        prefab_set_mesh_vertices_float3(world, e, vertices, 4);
        prefab_set_mesh_indicies(world, e, indicies, 6);
    }
    return e;
}

static byte zox_tst_xr_shapes_ready(ecs* world) {
    zox_tst_progress(zox_tst_xr_shapes_stage);
    zox_tst_waiting = "the xr camera";
    if (!zox_valid(xr_camera) || !zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
        return 0;
    }
    if (zox_tst_xr_shapes_stage == 0) {
        fog_density = 0;
        xr_sim_script_lost = 1;         // no hands nor their rays, and no start menu
        zox_delete(zox_get_link(world, zox_players[0], CanvasLink));
        zox_tst_xr_sim_stand(world, zox_tst_xr_shapes_eyes);
        for (byte i = 0; i < zox_tst_xr_shapes_count; i++) {
            zox_tst_xr_shapes[i].e = zox_tst_xr_shape_spawn(world, &zox_tst_xr_shapes[i]);
        }
        zox_tst_xr_shapes_stage = 1;
        return 0;
    }
    if (zox_tst_xr_shapes_stage == 1) {
        zox_tst_waiting = "the shapes uploaded and drawn";
        for (byte i = 0; i < zox_tst_xr_shapes_count; i++) {
            if (!zox_getv(zox_tst_xr_shapes[i].e, MeshRenderCount)) {
                return 0;
            }
        }
        if (++zox_tst_xr_shapes_frames < 3) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_shapes.bmp"));
        zox_tst_xr_shapes_stage = 2;
        return 0;
    }
    return !zox_screenshot_request[0];
}

// a box in an eye's half of the picture, from its bottom left: least x and y, most x and y
static float4 zox_tst_xr_shape_expected(const zox_tst_xr_shape* shape, byte eye, float2 half) {
    float4 box = { 99999, 99999, -99999, -99999 };
    const float up = tanf(0.8f);                    // the simulator's eyes: 0.8 radians up and down
    const float side = up * half.x / half.y;        // as wide by the picture's shape, a tenth more to its outer side
    const float shift = side * (eye ? -0.1f : 0.1f);
    for (byte i = 0; i < 8; i++) {
        const float r = shape->size * default_cube_size;
        const float x = shape->position.x + (i & 1 ? r : -r) - (eye ? 0.032f : -0.032f);
        const float y = shape->position.y + (i & 2 ? r : -r);
        const float ahead = -shape->position.z + (shape->cube ? (i & 4 ? r : -r) : 0);
        const float2 at = { (x / ahead + side + shift) / (2 * side) * half.x, (y / ahead + up) / (2 * up) * half.y };
        box = (float4) { fminf(box.x, at.x), fminf(box.y, at.y), fmaxf(box.z, at.x), fmaxf(box.w, at.y) };
    }
    return box;
}

static byte zox_tst_xr_shape_colour(const byte* p, color c, int slack) {
    return abs(p[0] - c.r) <= slack && abs(p[1] - c.g) <= slack && abs(p[2] - c.b) <= slack;
}

static void zox_tst_xr_shapes_check(ecs* world) {
    (void) world;
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("xr_shapes.bmp"), &size);
    zox_tst_check(pixels != NULL, "no screenshot xr_shapes.bmp");
    if (!pixels) {
        return;
    }
    const float2 half = { size.x / 2, size.y };
    for (byte eye = 0; eye < 2; eye++) {
        int others = 0;
        int counts[zox_tst_xr_shapes_max] = { 0 };
        float4 boxes[zox_tst_xr_shapes_max];
        for (byte i = 0; i < zox_tst_xr_shapes_count; i++) {
            boxes[i] = (float4) { 99999, 99999, -99999, -99999 };
        }
        for (int y = 0; y < size.y; y++) {
            for (int x = 0; x < half.x; x++) {
                const byte* p = zox_tst_pixel(pixels, size, x + eye * (int) half.x, y);
                const float up = size.y - 1 - y;    // the picture's rows from its top
                byte known = zox_tst_xr_shape_colour(p, xr_clear_color, 2);
                for (byte i = 0; i < zox_tst_xr_shapes_count && !known; i++) {
                    if (zox_tst_xr_shape_colour(p, zox_tst_xr_shapes[i].fill, 20)) {
                        float4* b = &boxes[i];
                        *b = (float4) { fminf(b->x, x), fminf(b->y, up), fmaxf(b->z, x + 1), fmaxf(b->w, up + 1) };
                        counts[i]++;
                        known = 1;
                    }
                }
                others += !known;
            }
        }
        const char* side = eye ? "right" : "left";
        zox_tst_check(!others, "the %s eye has [%i] pixels neither a shape's nor the clear colour", side, others);
        for (byte i = 0; i < zox_tst_xr_shapes_count; i++) {
            const float4 a = boxes[i], b = zox_tst_xr_shape_expected(&zox_tst_xr_shapes[i], eye, half);
            zox_log("[tst] [metric] xr shape [%i] %s eye: [%.0f %.0f] to [%.0f %.0f], worked out [%.1f %.1f] to [%.1f %.1f]", i, side,
                a.x, a.y, a.z, a.w, b.x, b.y, b.z, b.w);
            const float worst = fmaxf(fmaxf(fabsf(a.x - b.x), fabsf(a.y - b.y)), fmaxf(fabsf(a.z - b.z), fabsf(a.w - b.w)));
            zox_tst_check(worst <= zox_tst_xr_shapes_slack, "shape [%i] is [%.1f] pixels off its place in the %s eye", i, worst, side);
            const float area = (a.z - a.x) * (a.w - a.y);
            zox_tst_check(zox_tst_xr_shapes[i].cube || counts[i] == (int) area, "quad [%i] has holes in the %s eye, [%i] of [%.0f] pixels", i, side, counts[i], area);
        }
    }
    free(pixels);
}

static byte zox_tst_xr_quad_ready(ecs* world) {
    if (!zox_tst_xr_shapes_count) {
        zox_tst_xr_shape_add((float3) { 0, 0, -1 }, 0.8f, (color) { 220, 40, 40, 255 }, 0);
    }
    return zox_tst_xr_shapes_ready(world);
}

static byte zox_tst_xr_corners_ready(ecs* world) {
    if (!zox_tst_xr_shapes_count) {
        zox_tst_xr_shape_add((float3) { -0.7f, 0.7f, -1 }, 0.3f, (color) { 220, 40, 40, 255 }, 0);
        zox_tst_xr_shape_add((float3) { 0.7f, 0.7f, -1 }, 0.3f, (color) { 40, 220, 40, 255 }, 0);
        zox_tst_xr_shape_add((float3) { -0.7f, -0.7f, -1 }, 0.3f, (color) { 40, 40, 220, 255 }, 0);
        zox_tst_xr_shape_add((float3) { 0.7f, -0.7f, -1 }, 0.3f, (color) { 220, 220, 40, 255 }, 0);
    }
    return zox_tst_xr_shapes_ready(world);
}

static byte zox_tst_xr_distances_ready(ecs* world) {
    if (!zox_tst_xr_shapes_count) {
        zox_tst_xr_shape_add((float3) { -0.2f, 0, -0.5f }, 0.2f, (color) { 220, 40, 40, 255 }, 1);
        zox_tst_xr_shape_add((float3) { 0.1f, 0, -1 }, 0.2f, (color) { 40, 220, 40, 255 }, 1);
        zox_tst_xr_shape_add((float3) { 1, 0, -2 }, 0.2f, (color) { 40, 40, 220, 255 }, 1);
    }
    return zox_tst_xr_shapes_ready(world);
}

static void zox_tsts_xr_eye_shapes(ecs* world) {
    zox_tst_add("xr_quad", zox_tst_xr_quad_ready, zox_tst_xr_shapes_check, 30);
    zox_tst_add("xr_corners", zox_tst_xr_corners_ready, zox_tst_xr_shapes_check, 30);
    zox_tst_add("xr_distances", zox_tst_xr_distances_ready, zox_tst_xr_shapes_check, 30);
    static const char* names[] = { "xr_quad", "xr_corners", "xr_distances" };
    for (byte i = 0; i < 3; i++) {
        zox_tst_set_setup(names[i], zox_tst_xr_shapes_setup, 1);
        zox_tst_set_args(names[i], zox_tst_xr_shapes_window);
        zox_tst_set_vulkan(names[i]);
        zox_tst_set_app(names[i]);
    }
}
