// tst: xr_portal_walk, a headset's player goes through a portal by its eyes, the view with them
//  - the XR body fixture's character in a room of its own: a portal on the wall ahead, the other on the wall to its side
//  - the stick: it walks in at one and out of the other: the eyes come out where they went in, turned with the way out, at
//    the stick's speed all the way, never in a wall, the lids open; the body comes after them
//  - the head: stood by the portal, the real head leans into it: the eyes are out of the other; leant back they're where
//    they were, looking the same way
//  - the floor: it drops into one there, out of the wall's, once: the view's upright, faces as its body does, clear of it
//  - run: bash bsh/tst.sh xr_portal_walk
#define zox_tst_xpw_begin 30
#define zox_tst_xpw_walk 300        // frames of the stick, at 72 a second
#define zox_tst_xpw_lean 40         // frames a lean takes there, and back
enum { zox_tst_xpw_walking, zox_tst_xpw_leaning, zox_tst_xpw_dropping, zox_tst_xpw_done };
const char* zox_tst_xpw_names[zox_tst_xpw_done] = { "the stick", "the head", "the floor" };
typedef struct {
    int through;                // times the eyes went through
    float jump, turned;         // the worst of them: metres off where they'd be carried to, and radians
    float lids;
    float behind;               // metres the eyes were behind a portal, the most (it takes them back past twice portal_lead)
    float slowest, fastest;     // the stick's, through it
    float3 from, from_ahead;    // the eyes, and where they look, at its start
    float3 eyes, ahead;         // at its end
    float body;                 // the body's middle in front of the portal it's at, at its end
    float tilted, off;          // and the view, radians from upright, and off the way its body faces
} zox_tst_xpw_seen;
zox_tst_xpw_seen zox_tst_xpw_saw[zox_tst_xpw_done];
int zox_tst_xpw_stage = 0, zox_tst_xpw_frame = 0;
entity zox_tst_xpw_portals[2];
quad3 zox_tst_xpw_quads[2];
float3 zox_tst_xpw_eyes, zox_tst_xpw_ahead;
float zox_tst_xpw_top = 0;

static byte zox_tst_xpw_solid(const int3 b) {
    return b.y >= 0 && b.y < 12 && (b.y < 4 || b.z >= 6 || b.x < -10);
}

static float3 zox_tst_xpw_looks(void) {
    return float4_rotate_float3(quaternion_rotate(xr_view_rotation, xr_head_now_rotation), (float3) { 0, 0, -1 });
}

static void zox_tst_xpw_portal(ecs* world, byte i, float3 at, float3 normal, float3 up, float2 size) {
    zox_tst_xpw_portals[i] = spawn_portal(world, prefab_portal, zox_tst_xs_terrain, at, quaternion_from_normal_up(normal, up), size, color_white, 0);
    zox_tst_xpw_quads[i] = portal_quad(world, zox_tst_xpw_portals[i]);
}

static void zox_tst_xpw_stand(ecs* world, entity character, float up, float z) {
    zox_tst_xs_reset_body(world, character);
    const float3 at = { 0, zox_tst_xs_rest.y + up, z };
    zox_setv(character, Position3D, at);
    zox_setv(character, LastPosition3D, at);
    zox_setv(character, Rotation3D, quaternion_identity);
}

byte zox_tst_xr_portal_walk_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const float dt = 1 / 72.0f;
    zox_tst_step(dt);
    if (zox_tst_xpw_stage == zox_tst_xpw_done) {
        return 1;
    }
    const entity character = xr_body_character(world);
    if (!zox_alive(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_check(0, "the body or its head camera went, by [%s]", zox_tst_xpw_names[zox_tst_xpw_stage]);
        zox_tst_xpw_stage = zox_tst_xpw_done;
        return 1;
    }
    zox_tst_xpw_seen* saw = &zox_tst_xpw_saw[zox_tst_xpw_stage];
    const byte walking = zox_tst_xpw_stage == zox_tst_xpw_walking, leaning = zox_tst_xpw_stage == zox_tst_xpw_leaning;
    const byte dropping = zox_tst_xpw_stage == zox_tst_xpw_dropping;
    const int f = zox_tst_xpw_frame++;
    zox_tst_waiting = zox_tst_xpw_names[zox_tst_xpw_stage];
    zox_tst_progress(zox_tst_xpw_stage * 1000 + f);
    if (!f) {
        if (walking) {
            const int3 chunks[] = { { -1, 0, -1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 0, 0, 0 } };
            zox_tst_xs_terrain = zox_tst_xs_spawn_terrain(world, chunks, zox_tst_xpw_solid);
            zox_set_link(world, character, TerrainLink, zox_tst_xs_terrain);
            zox_tst_xpw_portal(world, 0, (float3) { 0, 3.25f, 3 }, (float3) { 0, 0, -1 }, float3_up, (float2) { 1.5f, 2.5f });
            zox_tst_xpw_portal(world, 1, (float3) { -5, 3.25f, -2 }, (float3) { 1, 0, 0 }, float3_up, (float2) { 1.5f, 2.5f });
            portals_link(world, zox_tst_xpw_portals[0], zox_tst_xpw_portals[1]);
        } else if (dropping) {
            zox_delete(zox_tst_xpw_portals[0]);
            zox_tst_xpw_portal(world, 0, (float3) { 0, 2, 0 }, float3_up, (float3) { 0, 0, 1 }, (float2) { 1.5f, 1.5f });
            portals_link(world, zox_tst_xpw_portals[0], zox_tst_xpw_portals[1]);
        }
        zox_tst_xpw_top = character3_top_speed(world, character).y;
        saw->slowest = 1000;
        zox_tst_xpw_stand(world, character, dropping ? 2 : 0, leaning ? 2.55f : walking ? 0.5f : 0);
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes(), ahead = zox_tst_xpw_looks();
    const int t = f - (dropping ? 3 : zox_tst_xpw_begin);
    if (t == 0) {
        saw->from = eyes;
        saw->from_ahead = ahead;
    } else if (t > 0) {
        float3 last = zox_tst_xpw_eyes, last_ahead = zox_tst_xpw_ahead;
        if (float3_distance(eyes, last) > 1) {
            const quad3* in = &zox_tst_xpw_quads[saw->through % 2];
            const quad3* out = &zox_tst_xpw_quads[!(saw->through % 2)];
            last = quad3_carry(in, out, last);
            last_ahead = float4_rotate_float3(quad3_turn(in, out), last_ahead);
            saw->through++;
            saw->jump = float_max(saw->jump, float3_distance(eyes, last));
        }
        saw->turned = float_max(saw->turned, acosf(clampf(float3_dot(ahead, last_ahead), -1, 1)));
        if (walking && t > 4) {
            const float speed = float3_distance(eyes, last) / dt;
            saw->slowest = float_min(saw->slowest, speed);
            saw->fastest = float_max(saw->fastest, speed);
        }
        saw->behind = float_max(saw->behind, -quad3_local(&zox_tst_xpw_quads[saw->through % 2], eyes).z);
        saw->lids = float_max(saw->lids, xr_wall_lids);
    }
    zox_tst_xpw_eyes = eyes;
    zox_tst_xpw_ahead = ahead;
    int end = zox_tst_xpw_walk;
    if (leaning) {
        // there and back, half a metre
        end = zox_tst_xpw_lean * 3;
        const float along = t < zox_tst_xpw_lean ? t : t < zox_tst_xpw_lean * 2 ? zox_tst_xpw_lean * 2 - t : 0;
        xr_sim_script_head_position = (float3) { 0, 0, t > 0 ? -0.5f / xr_view_scale * along / zox_tst_xpw_lean : 0 };
    } else if (dropping) {
        end = 144;
    } else {
        // till they're a metre and a half out
        end = saw->through && quad3_local(&zox_tst_xpw_quads[1], eyes).z > 1.5f ? t : end;
        xr_sim_script_left_stick = (float2) { 0, t >= 0 && t < end };
    }
    if (t == end) {
        saw->eyes = eyes;
        saw->ahead = ahead;
        saw->body = quad3_local(&zox_tst_xpw_quads[saw->through % 2], zox_getv(character, Position3D)).z;
        saw->tilted = acosf(clampf(float4_rotate_float3(xr_view_rotation, float3_up).y, -1, 1));
        saw->off = fabsf(float3_angle_about(xr_body_heading, float4_rotate_float3(xr_view_rotation, (float3) { 0, 0, -1 }), float3_up));
        zox_tst_xpw_stage++;
        zox_tst_xpw_frame = 0;
    }
    return 0;
}

void zox_tst_xr_portal_walk_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_xpw_done; i++) {
        const zox_tst_xpw_seen* s = &zox_tst_xpw_saw[i];
        const char* name = zox_tst_xpw_names[i];
        zox_log("[tst] [metric] xr_portal_walk [%s]: through [%i], the eyes [%.4f] off, turned [%.4f], behind one [%.4f], the lids [%.2f], [%.2f] to [%.2f] metres a second of [%.2f], the body [%.2f] out, the view tilted [%.4f], [%.4f] off its body",
            name, s->through, s->jump, s->turned, s->behind, s->lids, s->slowest, s->fastest, zox_tst_xpw_top, s->body, s->tilted, s->off);
        zox_tst_check(s->through == (i == zox_tst_xpw_leaning ? 2 : 1), "by [%s] the eyes went through [%i] times", name, s->through);
        zox_tst_check(s->tilted < 0.01f && s->off < 0.05f, "by [%s] the view ends tilted [%f], [%f] off its body", name, s->tilted, s->off);
        zox_tst_check(i == zox_tst_xpw_dropping || s->turned < 0.01f, "by [%s] the view turned [%f] going through", name, s->turned);
        zox_tst_check(s->behind < portal_lead * 2 + 0.02f, "by [%s] the eyes were [%f] behind a portal", name, s->behind);
        zox_tst_check(s->lids == 0, "by [%s] the lids closed to [%f]", name, s->lids);
    }
    const zox_tst_xpw_seen* walk = &zox_tst_xpw_saw[zox_tst_xpw_walking];
    zox_tst_check(walk->slowest > zox_tst_xpw_top * 0.95f && walk->fastest < zox_tst_xpw_top * 1.05f,
        "walking through the view went at [%f] to [%f], not its [%f]", walk->slowest, walk->fastest, zox_tst_xpw_top);
    zox_tst_check(walk->body > 1, "the body's [%f] out, not after the view", walk->body);
    zox_tst_check(zox_tst_xpw_saw[zox_tst_xpw_dropping].body > 0, "dropped in, the body isn't out of the wall");
    const zox_tst_xpw_seen* lean = &zox_tst_xpw_saw[zox_tst_xpw_leaning];
    zox_tst_check(float3_distance(lean->eyes, lean->from) < 0.05f, "leant back the eyes are [%f] off where they were", float3_distance(lean->eyes, lean->from));
    zox_tst_check(float3_dot(lean->ahead, lean->from_ahead) > 0.999f, "leant back they look another way");
}

void zox_tsts_xr_portal_walk(ecs* world) {
    zox_tst_add("xr_portal_walk", zox_tst_xr_portal_walk_ready, zox_tst_xr_portal_walk_check, 60);
    zox_tst_set_setup("xr_portal_walk", zox_tst_xr_stick_setup, 1);
    zox_tst_set_manual("xr_portal_walk");
}
