// tst: portal_views, what a portal shows is what's there
//  - a pair in the air far apart, on every kind of surface: a camera looks at the first, past the second stand a red cube
//    and a green one, a blue one right behind it
//  - its picture against the same camera carried through by hand, the portals and the blue cube gone: each pixel inside the
//    portal is the same one, so it's in the right place, as big, the right way round and nothing behind the way out shows
//  - two facing each other: each is in the other, over and over, a view for every one until portal_view_depth. The same
//    camera a portal further, its depth one less, sees the same
//  - a camera's views: only of the portals in its view, open, near enough; gone with their textures once they aren't wanted
//  - run: bash bsh/tst.sh portal_views --module portals (--vulkan): in the whole game the menu fades over its pictures
typedef struct {
    const char* label;
    float3 in, in_normal, out, out_normal;
    float3 eye;         // from the way in, as it faces
    byte deep;          // its portals stay, this many views one in another
} zox_tst_pv_case;
const zox_tst_pv_case zox_tst_pv_cases[] = {
    { "wall to wall", { 0, 1000, 0 }, { 0, 0, 1 }, { 60, 1010, 20 }, { 1, 0, 0 }, { 0.3f, 0.2f, 2.2f } },
    { "aside", { 0, 1000, 0 }, { 0, 0, 1 }, { 60, 1010, 20 }, { 0, 0, 1 }, { -0.7f, 0.6f, 1.4f } },
    { "wall to floor", { 0, 1000, 0 }, { -1, 0, 0 }, { 60, 1010, 20 }, { 0, 1, 0 }, { 0.5f, -0.4f, 2 } },
    { "ceiling to slope", { 0, 1000, 0 }, { 0, -1, 0 }, { 60, 1010, 20 }, { 0.6f, 0.8f, 0 }, { 0.2f, 0.3f, 2.5f } },
    { "facing each other", { 0, 1000, 0 }, { 0, 0, 1 }, { 0, 1000, 6 }, { 0, 0, -1 }, { 0.3f, 0.2f, 2.2f }, 3 },
};
#define zox_tst_pv_count (sizeof(zox_tst_pv_cases) / sizeof(zox_tst_pv_cases[0]))
#define zox_tst_pv_settle 6     // camera passes from a change to its picture

int zox_tst_pv_case_at = 0, zox_tst_pv_stage = 0;
uint zox_tst_pv_passes = 0;
entity zox_tst_pv_camera = 0;
entity zox_tst_pv_portals[2];
entity zox_tst_pv_cubes[3];
byte zox_tst_pv_shown[zox_tst_pv_count];
quad3 zox_tst_pv_quads[zox_tst_pv_count];
float4x4 zox_tst_pv_matrices[zox_tst_pv_count];

static const char* zox_tst_pv_shot(int i, const char* kind) {
    static char name[64];
    snprintf(name, sizeof(name), "portal_views_%i_%s.bmp", i, kind);
    return name;
}

void zox_tst_portal_views_setup() {
    noskybox = 1;
    zox_disable_post_processing = 1;    // straight to the screen (a module build has no ui to show a render texture)
#ifdef zox_tst_renderer_fixture
    zox_tst_renderer_setup();
#endif
}

static entity zox_tst_pv_cube(ecs* world, float3 position, float size, color c) {
    const entity e = spawn_cube(world, prefab_cube, position, size);
    zox_setv(e, Color, c);
    return e;
}

static quad3 zox_tst_pv_quad(float3 position, float3 normal) {
    const float3 up = fabsf(normal.y) > 0.9f ? (float3) { 0, 0, -1 } : (float3) { 0, 1, 0 };
    return (quad3) { position, quaternion_from_normal_up(normal, up), { 0.5f, 1 } };
}

static entity zox_tst_pv_portal(ecs* world, const quad3* q, color c) {
    return spawn_portal(world, prefab_portal, 0, q->position, q->rotation, (float2) { q->half.x * 2, q->half.y * 2 }, c, 0);
}

static byte zox_tst_pv_settled() {
    zox_tst_progress(zox_tst_camera_render_passes);
    return zox_tst_camera_render_passes - zox_tst_pv_passes >= zox_tst_pv_settle * 2;
}

static void zox_tst_pv_shoot(const char* kind) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(zox_tst_pv_shot(zox_tst_pv_case_at, kind)));
}

static int zox_tst_pv_views(ecs* world) {
    int count = 0;
    zox_each_begin(PortalPicture);
        count++;
    zox_each_end();
    return count;
}

byte zox_tst_portal_views_ready(ecs* world) {
    const zox_tst_pv_case* c = &zox_tst_pv_cases[zox_tst_pv_case_at];
    const quad3 in = zox_tst_pv_quad(c->in, c->in_normal), out = zox_tst_pv_quad(c->out, c->out_normal);
    const float3 eye = quad3_world(&in, c->eye);
    const float4 look = camera_look_at(eye, c->in);
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "a screenshot";
        return 0;
    }
    if (zox_tst_pv_stage == 0) {
        zox_tst_waiting = "the app and its shaders";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(shader_basic3) ||
            !zox_getv(shader_basic3, ShaderGPULink).x || !zox_getv(zox_get_link(world, prefab_portal, MaterialLink), MaterialGPULink)) {
            return 0;
        }
        if (!zox_tst_pv_camera) {
            apply_post_processing_setting(world, main_app, 0);
            zox_tst_pv_camera = spawn_viewport_camera(world, main_app, eye, look, 60, viewport_grid_cell(0, 1, 1));
            zox_setv(zox_tst_pv_camera, Color, ((color) { 20, 24, 32, 255 }));
        }
        zox_setv(zox_tst_pv_camera, Position3D, eye);
        zox_setv(zox_tst_pv_camera, Rotation3D, look);
        portal_view_depth = c->deep ? c->deep : 3;
        zox_tst_pv_portals[0] = zox_tst_pv_portal(world, &in, (color) { 60, 140, 255, 255 });
        zox_tst_pv_portals[1] = zox_tst_pv_portal(world, &out, (color) { 255, 140, 40, 255 });
        portals_link(world, zox_tst_pv_portals[0], zox_tst_pv_portals[1]);
        zox_tst_pv_cubes[0] = zox_tst_pv_cube(world, quad3_world(&out, (float3) { 0.3f, 0.35f, 2.5f }), 0.5f, (color) { 220, 40, 40, 255 });
        zox_tst_pv_cubes[1] = zox_tst_pv_cube(world, quad3_world(&out, (float3) { -0.4f, -0.4f, 1.2f }), 0.4f, (color) { 40, 200, 60, 255 });
        zox_tst_pv_cubes[2] = zox_tst_pv_cube(world, quad3_world(&out, (float3) { 0, 0, -0.45f }), 0.4f, (color) { 40, 40, 230, 255 });
        zox_tst_pv_passes = zox_tst_camera_render_passes;
        zox_tst_pv_stage = 1;
        return 0;
    }
    if (zox_tst_pv_stage == 1) {
        zox_tst_waiting = "the portal's picture";
        const entity view = portal_view_of(world, zox_tst_pv_portals[0], zox_tst_pv_camera);
        const byte drawn = view && zox_get(view, PortalPicture)->drawn;
        if (!zox_tst_pv_settled() || !drawn || (c->deep && (zox_tst_pv_views(world) < c->deep || zox_tst_camera_render_passes - zox_tst_pv_passes < 80))) {
            return 0;
        }
        zox_tst_check(zox_tst_pv_views(world) == (c->deep ? c->deep : 1), "[%s] has [%i] views", c->label, zox_tst_pv_views(world));
        zox_tst_check(!portal_view_of(world, zox_tst_pv_portals[1], zox_tst_pv_camera), "[%s] the way out, out of sight, has a view", c->label);
        zox_tst_pv_shown[zox_tst_pv_case_at] = 1;
        zox_tst_pv_quads[zox_tst_pv_case_at] = portal_quad(world, zox_tst_pv_portals[0]);
        zox_tst_pv_matrices[zox_tst_pv_case_at] = zox_getv(zox_tst_pv_camera, ViewProjectionMatrix);
        zox_tst_pv_shoot("portal");
        zox_tst_pv_stage = 2;
        return 0;
    }
    if (zox_tst_pv_stage == 2) {
        const quad3 a = portal_quad(world, zox_tst_pv_portals[0]), b = portal_quad(world, zox_tst_pv_portals[1]);
        zox_setv(zox_tst_pv_camera, Position3D, quad3_carry(&a, &b, eye));
        zox_setv(zox_tst_pv_camera, Rotation3D, quaternion_rotate(quad3_turn(&a, &b), look));
        if (c->deep) {
            portal_view_depth = c->deep - 1;
        } else {
            zox_delete(zox_tst_pv_portals[0]);
            zox_delete(zox_tst_pv_portals[1]);
        }
        zox_delete(zox_tst_pv_cubes[2]);
        zox_tst_pv_passes = zox_tst_camera_render_passes;
        zox_tst_pv_stage = 3;
        return 0;
    }
    if (zox_tst_pv_stage == 3) {
        zox_tst_waiting = "the view from there";
        if (!zox_tst_pv_settled() || (c->deep && zox_tst_camera_render_passes - zox_tst_pv_passes < 80)) {
            return 0;
        }
        zox_tst_check(c->deep || !zox_tst_pv_views(world), "[%s] a view is left after its portals", c->label);
        zox_tst_pv_shoot("there");
        zox_tst_pv_stage = 4;
        return 0;
    }
    zox_delete(zox_tst_pv_cubes[0]);
    zox_delete(zox_tst_pv_cubes[1]);
    if (c->deep) {
        zox_delete(zox_tst_pv_portals[0]);
        zox_delete(zox_tst_pv_portals[1]);
    }
    zox_tst_pv_stage = 0;
    return ++zox_tst_pv_case_at == zox_tst_pv_count;
}

void zox_tst_portal_views_check(ecs* world) {
    (void) world;
    for (int i = 0; i < (int) zox_tst_pv_count; i++) {
        const char* label = zox_tst_pv_cases[i].label;
        zox_tst_check(zox_tst_pv_shown[i], "[%s] never showed a picture", label);
        int2 size, size2;
        byte* portal = zox_load_bmp(zox_tst_path(zox_tst_pv_shot(i, "portal")), &size);
        byte* there = zox_load_bmp(zox_tst_path(zox_tst_pv_shot(i, "there")), &size2);
        zox_tst_check(portal && there && int2_equals(size, size2), "[%s] its screenshots are missing", label);
        if (portal && there && int2_equals(size, size2)) {
            int points = 0, off = 0, red = 0, green = 0, blue = 0;
            for (int y = 0; y < 60; y++) {
                for (int x = 0; x < 30; x++) {
                    // a point on the portal inside its rim, where it's on the screen
                    const float3 p = quad3_world(&zox_tst_pv_quads[i], (float3) { (x / 29.0f - 0.5f) * 0.84f, (y / 59.0f - 0.5f) * 1.84f, 0 });
                    if (hypotf(fabsf(x / 29.0f - 0.5f) * 0.84f, 0) > 0.32f && fabsf(y / 59.0f - 0.5f) * 1.84f > 0.82f) {
                        continue;   // its round corners
                    }
                    const float4x4 m = zox_tst_pv_matrices[i];
                    const float w = p.x * m.x.w + p.y * m.y.w + p.z * m.z.w + m.w.w;
                    const float sx = (p.x * m.x.x + p.y * m.y.x + p.z * m.z.x + m.w.x) / w, sy = (p.x * m.x.y + p.y * m.y.y + p.z * m.z.y + m.w.y) / w;
                    const int px = (int) ((sx * 0.5f + 0.5f) * size.x), py = (int) ((0.5f - sy * 0.5f) * size.y);
                    if (w <= 0 || px < 0 || py < 0 || px >= size.x || py >= size.y) {
                        continue;
                    }
                    const byte* a = zox_tst_pixel(portal, size, px, py);
                    const byte* b = zox_tst_pixel(there, size, px, py);
                    points++;
                    off += abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) > 30;
                    red += a[0] > a[1] + 60 && a[0] > a[2] + 60;
                    green += a[1] > a[0] + 60 && a[1] > a[2] + 60;
                    blue += a[2] > a[0] + 60 && a[2] > a[1] + 60 && !(b[2] > b[0] + 60 && b[2] > b[1] + 60);   // not a blue rim
                }
            }
            zox_log("[tst] [%s] [%i] points on the portal: [%i] not as they are there, [%i] red [%i] green [%i] blue", label, points, off, red, green, blue);
            zox_tst_check(points > 600, "[%s] the portal is hardly on the screen, [%i] points", label, points);
            zox_tst_check(red + green > 20, "[%s] neither cube shows, nothing to compare", label);
            zox_tst_check(off <= points / 50, "[%s] [%i] of [%i] points aren't what's there", label, off, points);
            zox_tst_check(!blue, "[%s] what's behind the way out shows, [%i] points", label, blue);
        }
        free(portal);
        free(there);
    }
}
