// tst: portal_layered, a portal is over the wall it's on from any distance (zox_gpu_layered_begin)
//  - shut portals on red walls, 6 to 60 metres off, seen from the side: one picture, none of the wall in them. Their gap to
//    it is portal_surface_offset, less than a step of depth from some 20 metres. Seen from the front they never flicker, the depth is even
//  - run: bash bsh/tst.sh portal_layered --module portals (--vulkan)
#define zox_tst_ply_shot "portal_layered.bmp"
const float zox_tst_ply_away[] = { 6, 15, 30, 60 };
#define zox_tst_ply_count (sizeof(zox_tst_ply_away) / sizeof(zox_tst_ply_away[0]))
const float2 zox_tst_ply_at[] = { { 32, 10 }, { 54, 10 }, { 32, -12 }, { 54, -12 } };    // degrees aside and up
const float3 zox_tst_ply_eye = { 0.37f, 1000.21f, 0.13f };
entity zox_tst_ply_camera = 0;
uint zox_tst_ply_passes = 0;
float4x4 zox_tst_ply_matrix;

// a place on a wall square to z, off to the right
static quad3 zox_tst_ply_quad(int i) {
    const float away = zox_tst_ply_away[i];
    const float aside = zox_tst_ply_at[i].x * degrees_to_radians, up = zox_tst_ply_at[i].y * degrees_to_radians;
    const float3 to = { sinf(aside) * cosf(up), sinf(up), -cosf(aside) * cosf(up) };
    return (quad3) { float3_add(zox_tst_ply_eye, float3_scale(to, away)),
        quaternion_from_normal_up((float3) { 0, 0, 1 }, (float3) { 0, 1, 0 }), { 0.12f * away, 0.12f * away } };
}

byte zox_tst_portal_layered_ready(ecs* world) {
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "a screenshot";
        return 0;
    }
    if (zox_tst_ply_passes) {
        zox_tst_waiting = "the portals to draw";
        if (zox_tst_camera_render_passes - zox_tst_ply_passes < zox_tst_pv_settle) {
            return 0;
        }
        if (zox_tst_ply_matrix.x.x) {
            return 1;
        }
        zox_tst_ply_matrix = zox_getv(zox_tst_ply_camera, ViewProjectionMatrix);
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(zox_tst_ply_shot));
        return 0;
    }
    zox_tst_waiting = "the app and its shaders";
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(shader_basic3) ||
        !zox_getv(shader_basic3, ShaderGPULink).x || !zox_getv(zox_get_link(world, prefab_portal, MaterialLink), MaterialGPULink)) {
        return 0;
    }
    apply_post_processing_setting(world, main_app, 0);
    zox_tst_ply_camera = spawn_viewport_camera(world, main_app, zox_tst_ply_eye,
        camera_look_at(zox_tst_ply_eye, float3_add(zox_tst_ply_eye, (float3) { sinf(0.75f), 0, -cosf(0.75f) })), 60, viewport_grid_cell(0, 1, 1));
    zox_setv(zox_tst_ply_camera, Color, ((color) { 20, 24, 32, 255 }));
    for (int i = 0; i < (int) zox_tst_ply_count; i++) {
        quad3 q = zox_tst_ply_quad(i);
        const float wall = q.half.x * 2.6f;
        zox_tst_pv_cube(world, quad3_world(&q, (float3) { 0, 0, -wall * 0.5f }), wall, (color) { 230, 30, 30, 255 });
        q.position = quad3_world(&q, (float3) { 0, 0, portal_surface_offset });
        zox_tst_pv_portal(world, &q, (color) { 60, 140, 255, 255 });
    }
    zox_tst_ply_passes = zox_tst_camera_render_passes + 1;
    return 0;
}

void zox_tst_portal_layered_check(ecs* world) {
    (void) world;
    int2 size;
    byte* picture = zox_load_bmp(zox_tst_path(zox_tst_ply_shot), &size);
    zox_tst_check(picture != NULL, "its screenshot is missing");
    for (int i = 0; picture && i < (int) zox_tst_ply_count; i++) {
        const quad3 q = zox_tst_ply_quad(i);
        int points = 0, wall = 0;
        for (int y = 0; y < 40; y++) {
            for (int x = 0; x < 40; x++) {
                // its middle: its corners are round
                const float3 p = quad3_world(&q, (float3) { (x / 39.0f - 0.5f) * q.half.x, (y / 39.0f - 0.5f) * q.half.x, 0 });
                const float4 at = float4x4_multiply_float4(zox_tst_ply_matrix, (float4) { p.x, p.y, p.z, 1 });
                const int px = (int) ((at.x / at.w * 0.5f + 0.5f) * size.x), py = (int) ((0.5f - at.y / at.w * 0.5f) * size.y);
                if (at.w <= 0 || px < 0 || py < 0 || px >= size.x || py >= size.y) {
                    continue;
                }
                const byte* c = zox_tst_pixel(picture, size, px, py);
                points++;
                wall += c[0] > c[2] + 60;
            }
        }
        zox_log("[tst] [%.0f] metres off, [%i] points on the portal, [%i] of the wall", zox_tst_ply_away[i], points, wall);
        zox_tst_check(points == 1600, "[%.0f] metres off only [%i] points are on the screen", zox_tst_ply_away[i], points);
        zox_tst_check(!wall, "[%.0f] metres off the wall shows through the portal, [%i] of [%i]", zox_tst_ply_away[i], wall, points);
    }
    free(picture);
}
