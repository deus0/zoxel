// tst: xr_portals, each eye sees through a portal from where that eye is
//  - a pair in the air, a fence of red and green cubes past the far one, a blue one right behind it: the head looks at the first
//    a little down, its body turned. Both eyes' pictures of the portal against the same head carried through by hand, the
//    portals and the blue cube gone: every pixel inside the portal is the same one
//  - an eye given the other's picture is told apart: how many points that would put off, well over what passes
//  - far out in the world too; and two facing each other, each in the other, against a portal further with one less
//  - See Through Portals off: neither cube, only its colour; on again, the picture it had
//  - run: bash bsh/tst.sh xr_portals (--vulkan, --multiview)
typedef struct {
    const char* label;
    float3 in, out, out_normal;
    float3 eye;         // from the way in, as it faces
    byte deep;          // its portals stay, this many views one in another
    byte toggled;
} zox_tst_xpo_case;
const zox_tst_xpo_case zox_tst_xpo_cases[] = {
    { "turned", { 0, 1000, 0 }, { 60, 1010, 20 }, { 0.6f, 0, 0.8f }, { 0.3f, 0.2f, 1.6f }, 0, 1 },
    { "aside", { 0, 1000, 0 }, { 60, 1010, 20 }, { 0, 0, 1 }, { -0.7f, 0.4f, 1.2f } },
    { "far out", { 2000, 1000, 0 }, { 2060, 1010, 20 }, { 0.6f, 0, 0.8f }, { 0.3f, 0.2f, 1.6f } },
    { "in each other", { 0, 1000, 0 }, { 0, 1000, 5 }, { 0, 0, -1 }, { 0.3f, 0.2f, 1.6f }, 3 },
};
#define zox_tst_xpo_count (int) (sizeof(zox_tst_xpo_cases) / sizeof(zox_tst_xpo_cases[0]))
#define zox_tst_xpo_settle 12       // frames from a change to its picture
enum { zox_tst_xpo_portal, zox_tst_xpo_off, zox_tst_xpo_on, zox_tst_xpo_there, zox_tst_xpo_done };
const char* zox_tst_xpo_kinds[zox_tst_xpo_done] = { "portal", "off", "on", "there" };
int zox_tst_xpo_case_at = -1, zox_tst_xpo_stage = 0, zox_tst_xpo_frames = 0;
#define zox_tst_xpo_fence 24
entity zox_tst_xpo_portals[2], zox_tst_xpo_cubes[zox_tst_xpo_fence + 1];     // the last the blue one
quad3 zox_tst_xpo_quads[zox_tst_xpo_count];
float4x4 zox_tst_xpo_matrices[zox_tst_xpo_count][2];    // each eye's, as the portal was shot

static const char* zox_tst_xpo_shot(int i, int kind) {
    static char name[64];
    snprintf(name, sizeof(name), "xr_portals_%i_%s.bmp", i, zox_tst_xpo_kinds[kind]);
    return zox_tst_path(name);
}

void zox_tst_xr_portals_setup() {
    zox_tst_xr_sim_setup();
    noskybox = 1;
    zox_disable_post_processing = 1;
}

static quad3 zox_tst_xpo_quad(float3 position, float3 normal) {
    return (quad3) { position, quaternion_from_normal_up(normal, float3_up), { 0.5f, 1 } };
}

static entity zox_tst_xpo_cube(ecs* world, const quad3* q, float3 at, float size, color c) {
    const entity e = spawn_cube(world, prefab_cube, quad3_world(q, at), size);
    zox_setv(e, Color, c);
    return e;
}

// views there are, and of those the drawn
static int2 zox_tst_xpo_views(ecs* world) {
    int2 count = int2_zero;
    zox_each_begin(PortalPicture);
        count.x++;
        count.y += zox_get(e, PortalPicture)->drawn;
    zox_each_end();
    return count;
}

static void zox_tst_xpo_place(ecs* world, float3 head, float4 body) {
    zox_setv(xr_camera, Position3D, head);
    zox_setv(xr_camera, Rotation3D, body);
}

static void zox_tst_xpo_begin(ecs* world, const zox_tst_xpo_case* c, const quad3* in, const quad3* out) {
    const quad3* quads[2] = { in, out };
    const color colors[2] = { { 60, 140, 255, 255 }, { 255, 140, 40, 255 } };
    portal_view_depth = c->deep ? c->deep : 3;
    for (byte i = 0; i < 2; i++) {
        zox_tst_xpo_portals[i] = spawn_portal(world, prefab_portal, 0, quads[i]->position, quads[i]->rotation, (float2) { 1, 2 }, colors[i], 0);
    }
    portals_link(world, zox_tst_xpo_portals[0], zox_tst_xpo_portals[1]);
    for (int i = 0; i < zox_tst_xpo_fence; i++) {
        const int across = i / 3;
        zox_tst_xpo_cubes[i] = zox_tst_xpo_cube(world, out, (float3) { (across - 3.5f) * 0.5f, (i % 3 - 1) * 0.6f, 2.5f }, 0.25f,
            (across + i) % 2 ? (color) { 220, 40, 40, 255 } : (color) { 40, 200, 60, 255 });
    }
    zox_tst_xpo_cubes[zox_tst_xpo_fence] = zox_tst_xpo_cube(world, out, (float3) { 0, 0, -0.45f }, 0.4f, (color) { 40, 40, 230, 255 });
}

// what's next once a shot of this one is saved
static void zox_tst_xpo_next(ecs* world, const zox_tst_xpo_case* c, const quad3* in, const quad3* out, float3 head, float4 body) {
    zox_tst_xpo_stage += zox_tst_xpo_stage == zox_tst_xpo_portal && !c->toggled ? 3 : 1;
    zox_tst_xpo_frames = 0;
    if (zox_tst_xpo_stage == zox_tst_xpo_off || zox_tst_xpo_stage == zox_tst_xpo_on) {
        zox_tst_check(set_app_setting_byte(world, main_app, "See Through Portals", zox_tst_xpo_stage == zox_tst_xpo_on), "no See Through Portals setting");
    } else if (zox_tst_xpo_stage == zox_tst_xpo_there) {
        zox_tst_xpo_place(world, quad3_carry(in, out, head), quaternion_rotate(quad3_turn(in, out), body));
        zox_delete(zox_tst_xpo_cubes[zox_tst_xpo_fence]);
        if (c->deep) {
            portal_view_depth = c->deep - 1;
        } else {
            zox_delete(zox_tst_xpo_portals[0]);
            zox_delete(zox_tst_xpo_portals[1]);
        }
    } else {
        for (int i = 0; i < zox_tst_xpo_fence; i++) {
            zox_delete(zox_tst_xpo_cubes[i]);
        }
        for (byte i = 0; i < 2 && c->deep; i++) {
            zox_delete(zox_tst_xpo_portals[i]);
        }
        zox_tst_xpo_stage = 0;
        zox_tst_xpo_case_at++;
    }
}

byte zox_tst_xr_portals_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (zox_tst_xpo_case_at < 0) {
        const entity menu = zox_get_link(world, zox_players[0], MenuStart);
        zox_tst_waiting = "the start menu, the boot's fade over";
        if (!zox_valid(xr_camera) || !zox_valid(menu) || zox_tst_screen_fading(world) || !zox_valid(shader_basic3) || !zox_getv(shader_basic3, ShaderGPULink).x ||
            !zox_getv(zox_get_link(world, prefab_portal, MaterialLink), MaterialGPULink)) {
            return 0;
        }
        zox_delete(menu);
        apply_post_processing_setting(world, main_app, 0);
        zox_tst_lids_make_void(world, xr_camera);
        zox_tst_xpo_case_at = 0;
    }
    if (zox_tst_xpo_case_at == zox_tst_xpo_count) {
        return 1;
    }
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "a screenshot";
        return 0;
    }
    const zox_tst_xpo_case* c = &zox_tst_xpo_cases[zox_tst_xpo_case_at];
    const quad3 in = zox_tst_xpo_quad(c->in, (float3) { 0, 0, 1 }), out = zox_tst_xpo_quad(c->out, c->out_normal);
    const float3 head = quad3_world(&in, c->eye);
    const float4 body = camera_look_at(head, (float3) { c->in.x, head.y, c->in.z });
    const int f = zox_tst_xpo_frames++;
    zox_tst_waiting = zox_tst_xpo_kinds[zox_tst_xpo_stage];
    zox_tst_progress((zox_tst_xpo_case_at * 10 + zox_tst_xpo_stage) * 1000 + f);
    if (!f && zox_tst_xpo_stage == zox_tst_xpo_portal) {
        xr_script_head_euler = (float3) { -0.12f, 0, 0 };
        zox_tst_xpo_place(world, head, body);
        zox_tst_xpo_begin(world, c, &in, &out);
        return 0;
    }
    if (f == zox_tst_xpo_settle) {
        const int2 views = zox_tst_xpo_views(world);
        const byte pictures = !(zox_gpu_multiview && render_backend != zox_render_backend_vulkan);
        if (zox_tst_xpo_stage == zox_tst_xpo_portal) {
            const int wanted = c->deep ? c->deep : 1;
            zox_tst_check(views.x == wanted, "[%s] has [%i] views, not [%i]", c->label, views.x, wanted);
            zox_tst_check(views.y == (pictures ? wanted : 0), "[%s] [%i] of its views are drawn", c->label, views.y);
            zox_tst_xpo_quads[zox_tst_xpo_case_at] = in;
            const int2 window = zox_getv(main_app, WindowSize);
            for (byte i = 0; i < 2; i++) {
                zox_tst_xpo_matrices[zox_tst_xpo_case_at][i] = xr_eye_view_projection(xr_sim_eye_matrix(i, xr_head_now_rotation),
                    xr_sim_eye_fov(i, (window.x / 2) / (float) window.y), xr_view_body_get(), 0);
            }
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_xpo_shot(zox_tst_xpo_case_at, zox_tst_xpo_stage));
    } else if (f > zox_tst_xpo_settle) {
        zox_tst_xpo_next(world, c, &in, &out, head, body);
    }
    return 0;
}

// the pixel a point is at in an eye's half of a shot, NULL off it
static const byte* zox_tst_xpo_pixel(const byte* pixels, int2 size, byte eye, float4x4 m, float3 p) {
    const float w = p.x * m.x.w + p.y * m.y.w + p.z * m.z.w + m.w.w;
    const float x = (p.x * m.x.x + p.y * m.y.x + p.z * m.z.x + m.w.x) / w, y = (p.x * m.x.y + p.y * m.y.y + p.z * m.z.y + m.w.y) / w;
    if (w <= 0 || fabsf(x) >= 0.99f || fabsf(y) >= 0.99f) {
        return NULL;
    }
    const int half = size.x / 2;
    return zox_tst_pixel(pixels, size, eye * half + (int) ((x * 0.5f + 0.5f) * half), (int) ((0.5f - y * 0.5f) * size.y));
}

typedef struct { int points, off, swapped, red, green, blue; } zox_tst_xpo_seen;

static inline byte zox_tst_xpo_is(const byte* p, byte channel) {
    return p[channel] > p[(channel + 1) % 3] + 60 && p[channel] > p[(channel + 2) % 3] + 60;
}

// what an eye sees on the portal, against another shot: as that eye sees it there, and as the other one does
static zox_tst_xpo_seen zox_tst_xpo_compare(int i, byte eye, const byte* shot, const byte* there, int2 size) {
    zox_tst_xpo_seen seen = { 0 };
    const float4x4* m = zox_tst_xpo_matrices[i];
    for (int y = 0; y < 80; y++) {
        for (int x = 0; x < 40; x++) {
            // inside its rim and its round corners
            const float3 p = quad3_world(&zox_tst_xpo_quads[i], (float3) { (x / 39.0f - 0.5f) * 0.8f, (y / 79.0f - 0.5f) * 1.6f, 0 });
            const byte* a = zox_tst_xpo_pixel(shot, size, eye, m[eye], p);
            const byte* b = zox_tst_xpo_pixel(there, size, eye, m[eye], p);
            const byte* other = zox_tst_xpo_pixel(there, size, !eye, m[!eye], p);
            if (!a || !b || !other) {
                continue;
            }
            seen.points++;
            seen.off += zox_tst_pixel_difference(a, b) > 30;
            seen.swapped += zox_tst_pixel_difference(a, other) > 30;
            seen.red += zox_tst_xpo_is(a, 0);
            seen.green += zox_tst_xpo_is(a, 1);
            seen.blue += zox_tst_xpo_is(a, 2) && !zox_tst_xpo_is(b, 2);
        }
    }
    return seen;
}

void zox_tst_xr_portals_check(ecs* world) {
    (void) world;
    if (zox_gpu_multiview && render_backend != zox_render_backend_vulkan) {
        return;     // gl's: their colour (fun/eye_early.c)
    }
    for (int i = 0; i < zox_tst_xpo_case_at; i++) {
        const zox_tst_xpo_case* c = &zox_tst_xpo_cases[i];
        int2 size = int2_zero;
        byte* shots[zox_tst_xpo_done] = { NULL };
        for (int k = 0; k < zox_tst_xpo_done; k++) {
            if (c->toggled || k == zox_tst_xpo_portal || k == zox_tst_xpo_there) {
                shots[k] = zox_load_bmp(zox_tst_xpo_shot(i, k), &size);
                zox_tst_check(shots[k], "[%s] no screenshot [%s]", c->label, zox_tst_xpo_kinds[k]);
            }
        }
        for (byte eye = 0; eye < 2 && shots[zox_tst_xpo_portal] && shots[zox_tst_xpo_there]; eye++) {
            const zox_tst_xpo_seen s = zox_tst_xpo_compare(i, eye, shots[zox_tst_xpo_portal], shots[zox_tst_xpo_there], size);
            zox_log("[tst] [metric] xr_portals [%s] eye [%i]: [%i] points, [%i] not as they are there, [%i] by the other eye's; [%i] red [%i] green [%i] blue",
                c->label, eye, s.points, s.off, s.swapped, s.red, s.green, s.blue);
            zox_tst_check(s.points > 1500, "[%s] eye [%i]: the portal is hardly in view, [%i] points", c->label, eye, s.points);
            zox_tst_check(s.red > 20 && s.green > 20, "[%s] eye [%i]: [%i] red [%i] green, a cube isn't there to compare", c->label, eye, s.red, s.green);
            zox_tst_check(s.off <= s.points / 50, "[%s] eye [%i]: [%i] of [%i] points aren't what's there", c->label, eye, s.off, s.points);
            zox_tst_check(s.swapped > s.points / 25, "[%s] eye [%i]: the other eye's picture is only [%i] points off, it'd pass", c->label, eye, s.swapped);
            zox_tst_check(c->deep || !s.blue, "[%s] eye [%i]: what's behind the way out shows, [%i] points", c->label, eye, s.blue);
            if (shots[zox_tst_xpo_off] && shots[zox_tst_xpo_on]) {
                const zox_tst_xpo_seen off = zox_tst_xpo_compare(i, eye, shots[zox_tst_xpo_off], shots[zox_tst_xpo_there], size);
                const zox_tst_xpo_seen on = zox_tst_xpo_compare(i, eye, shots[zox_tst_xpo_on], shots[zox_tst_xpo_portal], size);
                zox_tst_check(!off.red && !off.green, "[%s] eye [%i]: See Through Portals off, [%i] red [%i] green still show", c->label, eye, off.red, off.green);
                zox_tst_check(on.off <= on.points / 100, "[%s] eye [%i]: on again, [%i] of [%i] points aren't as before", c->label, eye, on.off, on.points);
            }
        }
        for (int k = 0; k < zox_tst_xpo_done; k++) {
            free(shots[k]);
        }
    }
}

void zox_tsts_xr_portals(ecs* world) {
    zox_tst_add("xr_portals", zox_tst_xr_portals_ready, zox_tst_xr_portals_check, 60);
    zox_tst_set_args("xr_portals", "--window 640x360");
    zox_tst_set_setup("xr_portals", zox_tst_xr_portals_setup, 1);
    zox_tst_set_manual("xr_portals");
}
