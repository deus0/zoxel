// tst: ui3_occlusion, a 3D ui behind the world is hidden by it, at a distance too
//  - on the flat one-column fixture, holds the player's character above ground, its head camera looking down
//  - a blue 3D frame past where the view meets ground has no blue; near the camera, in front of ground, it shows
//    (blue: the hud's crosshair is red on a block, the old red frame counted it once drawn)
//  - nested layer separation has its own no-game ui3_layers fixture (ui/elements3/tst/layers.c)
//  - run: bash bsh/tst.sh ui3_occlusion
#define zox_tst_u3_height 24
static inline int zox_tst_terrain_busy(ecs* world, entity terrain);
int zox_tst_u3_stage = 0;
int zox_tst_u3_frames = 0, zox_tst_u3_settled = 0;
byte zox_tst_u3_shot = 0;
entity zox_tst_u3_canvas = 0;
float3 zox_tst_u3_at;
int zox_tst_u3_hidden_red = -1, zox_tst_u3_shown_red = -1, zox_tst_u3_hidden_distance = 0;
int zox_tst_u3_ground = -1;     // the flat land's height (blocks)

// pixels of a pure colour (red 0, green 1, blue 2) in a screenshot (the frames; the land's are darker), -1 if none
static inline int zox_tst_u3_pixels(const char* path, int channel) {
    int2 size;
    byte* pixels = zox_load_bmp(path, &size);
    if (!pixels) {
        return -1;
    }
    int red = 0;
    for (int i = 0; i < size.x * size.y; i++) {
        const byte* rgb = &pixels[(size_t) i * 3];
        red += rgb[channel] > 220 && rgb[(channel + 1) % 3] < 40 && rgb[(channel + 2) % 3] < 40;
    }
    free(pixels);
    return red;
}

// the ground's height (blocks) at a block column, from its tunk's height map, -1 if it isn't there
static inline int zox_tst_u3_ground_at(ecs* world, entity terrain, int2 block) {
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int2 tunk_at = { (int) floorf((float) block.x / length), (int) floorf((float) block.y / length) };
    const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, tunk_at);
    if (!zox_valid(tunk) || !zox_has(tunk, HeightMap)) {
        return -1;
    }
    const HeightMap* heights = zox_get(tunk, HeightMap);
    if (!made_HeightMap(heights, zox_getv(terrain, NodeDepth))) {
        return -1;
    }
    const int2 local = { block.x - tunk_at.x * length, block.y - tunk_at.y * length };
    return getv_HeightMap(heights, zox_getv(terrain, NodeDepth), (byte2) { local.x, local.y });
}

// the head camera, looking down
static inline entity zox_tst_u3_camera(ecs* world, entity character) {
    const entity skeleton = get_skeleton(world, character);
    return zox_tst_head_camera(world, skeleton);
}

// a point along the camera's view (the way that looks down)
static inline float3 zox_tst_u3_along(ecs* world, entity camera, float distance) {
    float3 view = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
    if (view.y > 0) {
        view = float3_scale(view, -1);
    }
    return float3_add(zox_getv(camera, Position3D), float3_scale(view, distance));
}

// a canvas with a frame of a colour on it, its layer
static inline entity zox_tst_u3_frame_canvas(ecs* world, float3 at, color c, byte layer) {
    const entity canvas = spawn_canvas3(world, prefab_canvas3, at, 2, int2_single(64));
    const entity frame = spawn_element3(world, prefab_frame3, canvas, float2_centre, int2_zero, int2_single(64));
    zox_setv(frame, FillColor, c);
    zox_setv(frame, OutlineColor, c);
    zox_setv(frame, Layer, layer);
    return canvas;
}

// its frames drawn (their graphs done, nodes/texture_nodes.md: a few frames after they spawn)
static inline byte zox_tst_u3_drawn(ecs* world, entity canvas) {
    byte drawn = 1;
    iter it = zox_children(world, canvas);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            drawn &= !texture_generating(world, it.entities[i]) && !zox_has(it.entities[i], TextureDirty);
        }
    }
    return drawn;
}

static inline void zox_tst_u3_spawn(ecs* world, float3 at) {
    zox_tst_u3_canvas = zox_tst_u3_frame_canvas(world, at, (color) { 0, 0, 255, 255 }, 2);
}

static byte zox_tst_u3_capture(ecs* world, entity terrain, const char* name) {
    if (!zox_tst_u3_shot) {
        if (!zox_valid(zox_tst_u3_canvas) || zox_has(zox_tst_u3_canvas, Initialize) ||
            zox_has(zox_tst_u3_canvas, PreInitialize) || zox_tst_terrain_busy(world, terrain) ||
            !zox_tst_u3_drawn(world, zox_tst_u3_canvas)) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
        zox_tst_u3_shot = 1;
        return 0;
    }
    return !zox_screenshot_request[0];
}

// flat bare land: the ground the same height everywhere, its view meets it where expected
void zox_tst_ui3_occlusion_setup() {
    zox_tst_level_setup();
    terrain_lod_near = 0;
}

byte zox_tst_ui3_occlusion_ready(ecs* world) {
    if (!zox_tst_u3_stage && !zox_tst_u3_frames && !zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_getv(terrain, BlockScale);
    const entity camera = zox_tst_u3_camera(world, character);
    zox_tst_u3_frames++;
    zox_tst_progress(zox_tst_u3_stage);
    if (zox_tst_u3_stage == 0) {
        const float3 p = zox_getv(character, Position3D);
        const int ground = zox_tst_u3_ground_at(world, terrain, (int2) { (int) floorf(p.x / scale), (int) floorf(p.z / scale) });
        zox_tst_u3_ground = ground;
        if (ground < 0 || !zox_valid(camera)) {
            zox_tst_check(0, "no ground height under the player, or no head camera");
            return 1;
        }
        zox_tst_u3_at = (float3) { p.x, (ground + zox_tst_u3_height) * scale, p.z };
        zox_tst_u3_stage = 1;
        zox_tst_u3_frames = 0;
    }
    fog_density = 0;    // far off, fog tinted it out of red
    zox_setv(character, Position3D, zox_tst_u3_at);
    zox_setv(character, Velocity3D, float3_zero);
    zox_add(character, Invisible);
    // steeply down: its view meets the ground ~9 blocks off, in the fixture's one column (at 0.5 it met it ~44 off,
    //  past its height maps, where far terrain drew the frame through: "its ground [-1]")
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { -1.2f, is_camera_positive_z ? M_PI : 0, 0 }));
    if (zox_tst_u3_stage == 1) {
        zox_tst_waiting = "the camera and terrain to settle";
        zox_tst_u3_settled = zox_tst_terrain_busy(world, terrain) ? 0 : zox_tst_u3_settled + 1;
        if (zox_tst_u3_settled < 3) {
            return 0;
        }
        // its view: which way along it is down
        const float3 eye = zox_getv(camera, Position3D);
        float3 view = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
        if (view.y > 0) {
            view = float3_scale(view, -1);
        }
        // along it until under the ground, then 3 blocks on (shallow: just under it, far off, as behind a wall)
        int distance = 1;
        for (; distance < 120; distance++) {
            const float3 at = float3_add(eye, float3_scale(view, distance * scale));
            if (at.y / scale < zox_tst_u3_ground) {
                break;
            }
        }
        if (distance >= 120) {
            zox_tst_check(0, "the camera's view never met the ground (its height maps)");
            return 1;
        }
        zox_tst_u3_hidden_distance = distance + 3;
        const float3 hidden = float3_add(eye, float3_scale(view, zox_tst_u3_hidden_distance * scale));
        const int hidden_ground = zox_tst_u3_ground_at(world, terrain, (int2) { (int) floorf(hidden.x / scale),
            (int) floorf(hidden.z / scale) });
        zox_log("[tst] ui3_occlusion hidden at [%.2f %.2f %.2f], player ground [%i], its ground [%i]",
            hidden.x, hidden.y, hidden.z, zox_tst_u3_ground, hidden_ground);
        if (hidden_ground < 0) {
            zox_tst_check(0, "the hidden frame is past the fixture's terrain (no height map there)");
            return 1;
        }
        zox_tst_u3_spawn(world, hidden);
        zox_tst_u3_stage = 2;
        zox_tst_u3_frames = 0;
        return 0;
    }
    if (zox_tst_u3_stage == 2) {
        zox_tst_waiting = "the 3D ui under the ground";
        if (!zox_tst_u3_capture(world, terrain, "ui3_hidden.bmp")) {
            return 0;
        }
        zox_tst_u3_hidden_red = zox_tst_u3_pixels(zox_tst_path("ui3_hidden.bmp"), 2);
        // near the camera, in front of the ground
        zox_setv(zox_tst_u3_canvas, Position3D, zox_tst_u3_along(world, camera, 6 * scale));
        zox_tst_u3_stage = 3;
        zox_tst_u3_frames = 0;
        zox_tst_u3_shot = 0;
        return 0;
    }
    zox_tst_waiting = "the 3D ui in front";
    if (!zox_tst_u3_capture(world, terrain, "ui3_shown.bmp")) {
        return 0;
    }
    zox_tst_u3_shown_red = zox_tst_u3_pixels(zox_tst_path("ui3_shown.bmp"), 2);
    zox_delete(zox_tst_u3_canvas);
    zox_remove(character, Invisible);
    return 1;
}

void zox_tst_ui3_occlusion_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] ui3_occlusion blue pixels: under the ground [%i] blocks away [%i], in front [%i]",
        zox_tst_u3_hidden_distance, zox_tst_u3_hidden_red, zox_tst_u3_shown_red);
    zox_tst_check(zox_tst_u3_shown_red > 200, "the 3D ui in front isn't seen (the test can't see it)");
    zox_tst_check(zox_tst_u3_hidden_red >= 0 && zox_tst_u3_hidden_red < 20, "the 3D ui under the ground shows through it");
}

void zox_tsts_ui3_occlusion(ecs* world) {
    zox_tst_add("ui3_occlusion", zox_tst_ui3_occlusion_ready, zox_tst_ui3_occlusion_check, 90);
    zox_tst_set_setup("ui3_occlusion", zox_tst_ui3_occlusion_setup, 0);
}
