// manual test: handling_brace, a body shoved at a wall catches itself on it (bones/handling)
//  - shoved at a wall in its arms' reach: its hands go to it, stay where they meet it and never go through it; it sways less
//    than the same body without arms does there (the wall alone stops a body), and stands after, its arms its own again
//  - shoved at a crate as tall as it, too heavy to shift: it tips less than without arms; a light one gives way
//  - a hand held out to a place on the wall gets there and stays as the body walks past
//  - run: bash bsh/tst.sh handling_brace
#define zox_tst_brace_shoves 6
static const float zox_tst_brace_shove[zox_tst_brace_shoves] = { 3, 5, 7, 2, 3, 4 };
static const float zox_tst_brace_far[zox_tst_brace_shoves] = { 0.3f, 0.3f, 0.3f, 0.45f, 0.45f, 0.45f };     // the wall
typedef struct {
    float tipped;           // how far off its feet its weight went, the most
    float swayed;           // that, metre seconds, all of it
    float through;          // metres a palm was past the wall
    float slid;             // metres a palm on it moved
    int braced;             // frames
    int first;              // the frame a hand first held it
    int limp;
    byte state;
    float left;             // of its arms' weight after
} zox_tst_brace_measure;
static zox_tst_brace_measure zox_tst_brace[zox_tst_brace_shoves][3];     // nothing there, a wall, a wall and no arms
static float zox_tst_brace_touch = 1;
typedef struct {
    float tipped;
    float in;               // metres a palm was in the crate
    float off;              // metres a palm on it was off its place
    float went;             // the crate, metres
    int braced;
    int first;
    byte state;
} zox_tst_brace_crate;
static const float zox_tst_brace_crate_mass[2] = { 400, 3 };
static zox_tst_brace_crate zox_tst_brace_crates[2], zox_tst_brace_armless;

static void zox_tst_brace_at_crate(ecs* world, zox_tst_brace_crate* m, float mass, byte arms) {
    *m = (zox_tst_brace_crate) { 0 };
    const float3 half = { 0.4f, 0.5f, 0.2f }, at = { 0, half.y, 0.3f + half.z };
    zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, arms, at, half, mass);
    zox_tst_balance_kick(world, b, (float3) { 0, 0, 5 }, zox_tst_handle_dt);
    for (int f = 0; f < 150; f++) {
        zox_tst_handle_run(world, zox_tst_handle_dt, float3_zero);
        m->tipped = fmaxf(m->tipped, float3_length(zox_tst_balance_of(world, b)->tip));
        const obb box = zox_tst_handle_obb(world, zox_tst_handle_box);
        for (int i = 0; i < arms; i++) {
            const limb_hold* l = zox_tst_handle_limb(world, b, i);
            if (l->state != limb_bracing || !(l->braced > 0)) {
                continue;
            }
            const float3 palm = zox_tst_handle_palm(world, b, i);
            float3 near_to, way;
            m->braced += l->body == zox_tst_handle_box;
            m->first = m->first ? m->first : f;
            m->in = fmaxf(m->in, -obb_surface(&box, palm, &near_to, &way));
            m->off = fmaxf(m->off, float3_distance(palm, float3_add(box.centre, float4_rotate_float3(zox_getv(zox_tst_handle_box, Rotation3D), l->at))));
        }
    }
    m->went = zox_getv(zox_tst_handle_box, Position3D).z - at.z;
    m->state = zox_tst_balance_of(world, b)->state;
    zox_tst_handle_end(world);
}

static void zox_tst_brace_one(ecs* world, zox_tst_brace_measure* m, float shove, float wall, byte arms) {
    *m = (zox_tst_brace_measure) { 0 };
    zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, arms, float3_zero, float3_zero, 0);
    zox_tst_balance_wall = wall;
    zox_tst_balance_kick(world, b, (float3) { 0, 0, shove }, zox_tst_handle_dt);
    float3 last[2];
    byte was[2] = { 0, 0 };
    for (int f = 0; f < 150; f++) {
        zox_tst_handle_run(world, zox_tst_handle_dt, float3_zero);
        m->tipped = fmaxf(m->tipped, float3_length(zox_tst_balance_of(world, b)->tip));
        m->swayed += float3_length(zox_tst_balance_of(world, b)->tip) * zox_tst_handle_dt;
        m->limp += zox_has(b->body.skeleton, Limp);
        for (int i = 0; i < arms; i++) {
            const limb_hold* l = zox_tst_handle_limb(world, b, i);
            const float3 palm = zox_tst_handle_palm(world, b, i);
            const byte on = l->state == limb_bracing && l->braced > 0;
            m->through = wall ? fmaxf(m->through, palm.z - zox_tst_balance_wall) : m->through;
            m->slid = on && was[i] ? fmaxf(m->slid, float3_distance(palm, last[i])) : m->slid;
            m->braced += on;
            m->first = on && !m->first ? f : m->first;
            last[i] = palm;
            was[i] = on;
        }
    }
    m->state = zox_tst_balance_of(world, b)->state;
    m->left = !arms ? 0 : fmaxf(zox_getv(b->arms[0], IKWeight), zox_getv(b->arms[1], IKWeight));
    zox_tst_handle_end(world);
}

static byte zox_tst_brace_ready(ecs* world) {
    for (int i = 0; i < zox_tst_brace_shoves; i++) {
        for (byte k = 0; k < 3; k++) {
            zox_tst_brace_one(world, &zox_tst_brace[i][k], zox_tst_brace_shove[i], k ? zox_tst_brace_far[i] : 0, k == 2 ? 0 : 2);
        }
    }
    for (int i = 0; i < 2; i++) {
        zox_tst_brace_at_crate(world, &zox_tst_brace_crates[i], zox_tst_brace_crate_mass[i], 2);
    }
    zox_tst_brace_at_crate(world, &zox_tst_brace_armless, zox_tst_brace_crate_mass[0], 0);
    zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, 2, float3_zero, float3_zero, 0);
    zox_tst_balance_wall = 0.25f;
    const float3 place = { -0.12f, 0.7f, 0.25f };
    body_reach_point(world, b->body.owner, place);
    zox_tst_handle_run(world, 1, float3_zero);
    zox_tst_brace_touch = 0;
    for (int f = 0; f < 15; f++) {
        zox_tst_handle_run(world, zox_tst_handle_dt, (float3) { -0.4f, 0, 0 });
        zox_tst_brace_touch = fmaxf(zox_tst_brace_touch, fminf(float3_distance(zox_tst_handle_palm(world, b, 0), place), float3_distance(zox_tst_handle_palm(world, b, 1), place)));
    }
    zox_tst_handle_end(world);
    return 1;
}

static void zox_tst_brace_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_brace_shoves; i++) {
        const zox_tst_brace_measure* open = &zox_tst_brace[i][0];
        const zox_tst_brace_measure* m = &zox_tst_brace[i][1];
        zox_log("[tst] [metric] handling_brace shoved [%.1f] at [%.2f]: swayed [%.4f] armless [%.4f], tipped [%.3f] by a wall (armless [%.3f], a hand on it from frame [%i]) and [%.3f] without, limp [%i] and [%i] frames, braced [%i], through [%.4f], slid [%.4f], ends [%i] and [%i], arms [%.2f]",
            zox_tst_brace_shove[i], zox_tst_brace_far[i], m->swayed, zox_tst_brace[i][2].swayed, m->tipped, zox_tst_brace[i][2].tipped, m->first, open->tipped, m->limp, open->limp, m->braced, m->through, m->slid, m->state, open->state, m->left);
        zox_tst_check(m->through < 0.01f, "shoved [%.1f] a palm went [%.4f] through the wall", zox_tst_brace_shove[i], m->through);
        zox_tst_check(m->slid < 0.01f, "shoved [%.1f] a palm on the wall slid [%.4f]", zox_tst_brace_shove[i], m->slid);
        zox_tst_check(m->braced && m->swayed < zox_tst_brace[i][2].swayed, "shoved [%.1f] it swayed [%.4f], [%.4f] without arms, a hand on the wall [%i] frames", zox_tst_brace_shove[i], m->swayed, zox_tst_brace[i][2].swayed, m->braced);
        zox_tst_check(!open->braced, "without a wall it braced [%i] frames", open->braced);
        zox_tst_check(!m->limp && m->state == balance_steady && m->left < 0.01f, "shoved [%.1f] by a wall it ends in state [%i], limp [%i] frames, its arms [%.2f] held out", zox_tst_brace_shove[i], m->state, m->limp, m->left);
    }
    for (int i = 0; i < 2; i++) {
        const zox_tst_brace_crate* m = &zox_tst_brace_crates[i];
        zox_log("[tst] [metric] handling_brace shoved at a crate of [%.0f] kg: tipped [%.3f], braced [%i] from frame [%i], a palm [%.4f] in it and [%.4f] off its place, it went [%.3f], ends [%i]",
            zox_tst_brace_crate_mass[i], m->tipped, m->braced, m->first, m->in, m->off, m->went, m->state);
        zox_tst_check(m->braced, "it never put a hand on the [%.0f] kg crate", zox_tst_brace_crate_mass[i]);
        zox_tst_check(m->in < 0.01f, "a palm went [%.4f] into the [%.0f] kg crate", m->in, zox_tst_brace_crate_mass[i]);
        zox_tst_check(m->state == balance_steady, "at the [%.0f] kg crate it ends in state [%i]", zox_tst_brace_crate_mass[i], m->state);
    }
    zox_log("[tst] [metric] armless at the heavy crate tipped [%.3f] ends [%i]", zox_tst_brace_armless.tipped, zox_tst_brace_armless.state);
    zox_tst_check(zox_tst_brace_crates[0].tipped < zox_tst_brace_armless.tipped, "a heavy crate didn't hold it up: tipped [%.3f], [%.3f] without arms", zox_tst_brace_crates[0].tipped, zox_tst_brace_armless.tipped);
    zox_tst_check(zox_tst_brace_crates[0].went < 0.02f && zox_tst_brace_crates[1].went > 0.1f, "the heavy crate went [%.3f], the light one [%.3f]", zox_tst_brace_crates[0].went, zox_tst_brace_crates[1].went);
    zox_log("[tst] [metric] handling_brace: touching a wall walking past, its palm [%.4f] off", zox_tst_brace_touch);
    zox_tst_check(zox_tst_brace_touch < 0.01f, "touching a wall walking past its palm was [%.4f] off", zox_tst_brace_touch);
}

static void zox_tsts_handling_brace(void) {
    zox_tst_add("handling_brace", zox_tst_brace_ready, zox_tst_brace_check, 10);
    zox_tst_set_manual("handling_brace");
    zox_tst_set_setup("handling_brace", NULL, 1);
}
