// manual test: handling_brace, a body shoved at a wall catches itself on it (bones/handling)
//  - shoved the same with a wall in its arms' reach and without: by it its hands go to it, stay where they meet it and never
//    go through it; it tips less far than without, and stands after, its arms its own again
//  - a hand held out to a place on the wall gets there and stays as the body walks past
//  - run: bash bsh/tst.sh handling_brace
#define zox_tst_brace_shoves 3
static const float zox_tst_brace_shove[zox_tst_brace_shoves] = { 3, 5, 7 };
typedef struct {
    float tipped;           // how far off its feet its weight went, the most
    float through;          // metres a palm was past the wall
    float slid;             // metres a palm on it moved
    int braced;             // frames
    int limp;
    byte state;
    float left;             // of its arms' weight after
} zox_tst_brace_measure;
static zox_tst_brace_measure zox_tst_brace[zox_tst_brace_shoves][2];
static float zox_tst_brace_touch = 1;

static void zox_tst_brace_one(ecs* world, zox_tst_brace_measure* m, float shove, byte wall) {
    *m = (zox_tst_brace_measure) { 0 };
    zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, 2, float3_zero, float3_zero, 0);
    zox_tst_balance_wall = wall ? 0.3f : 0;
    zox_tst_balance_kick(world, b, (float3) { 0, 0, shove }, zox_tst_handle_dt);
    float3 last[2];
    byte was[2] = { 0, 0 };
    for (int f = 0; f < 150; f++) {
        zox_tst_handle_run(world, zox_tst_handle_dt, float3_zero);
        m->tipped = fmaxf(m->tipped, float3_length(zox_tst_balance_of(world, b)->tip));
        m->limp += zox_has(b->body.skeleton, Limp);
        for (int i = 0; i < 2; i++) {
            const limb_hold* l = zox_tst_handle_limb(world, b, i);
            const float3 palm = zox_tst_handle_palm(world, b, i);
            const byte on = l->state == limb_bracing && l->braced > 0;
            m->through = wall && l->state == limb_bracing ? fmaxf(m->through, palm.z - zox_tst_balance_wall) : m->through;
            m->slid = on && was[i] ? fmaxf(m->slid, float3_distance(palm, last[i])) : m->slid;
            m->braced += on;
            last[i] = palm;
            was[i] = on;
        }
    }
    m->state = zox_tst_balance_of(world, b)->state;
    m->left = fmaxf(zox_getv(b->arms[0], IKWeight), zox_getv(b->arms[1], IKWeight));
    zox_tst_handle_end(world);
}

static byte zox_tst_brace_ready(ecs* world) {
    for (int i = 0; i < zox_tst_brace_shoves; i++) {
        for (byte wall = 0; wall < 2; wall++) {
            zox_tst_brace_one(world, &zox_tst_brace[i][wall], zox_tst_brace_shove[i], wall);
        }
    }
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
    int braced = 0;
    for (int i = 0; i < zox_tst_brace_shoves; i++) {
        const zox_tst_brace_measure* open = &zox_tst_brace[i][0];
        const zox_tst_brace_measure* m = &zox_tst_brace[i][1];
        zox_log("[tst] [metric] handling_brace shoved [%.1f]: tipped [%.3f] by a wall and [%.3f] without, limp [%i] and [%i] frames, braced [%i], through [%.4f], slid [%.4f], ends [%i] and [%i], arms [%.2f]",
            zox_tst_brace_shove[i], m->tipped, open->tipped, m->limp, open->limp, m->braced, m->through, m->slid, m->state, open->state, m->left);
        braced += m->braced;
        zox_tst_check(m->through < 0.01f, "shoved [%.1f] a palm went [%.4f] through the wall", zox_tst_brace_shove[i], m->through);
        zox_tst_check(m->slid < 0.01f, "shoved [%.1f] a palm on the wall slid [%.4f]", zox_tst_brace_shove[i], m->slid);
        zox_tst_check(!m->braced || m->tipped < open->tipped, "shoved [%.1f] it tipped [%.3f] by a wall, [%.3f] without", zox_tst_brace_shove[i], m->tipped, open->tipped);
        zox_tst_check(!open->braced, "without a wall it braced [%i] frames", open->braced);
        zox_tst_check(!m->limp && m->state == balance_steady && m->left < 0.01f, "shoved [%.1f] by a wall it ends in state [%i], limp [%i] frames, its arms [%.2f] held out", zox_tst_brace_shove[i], m->state, m->limp, m->left);
    }
    zox_tst_check(braced, "it never put a hand on the wall");
    zox_log("[tst] [metric] handling_brace: touching a wall walking past, its palm [%.4f] off", zox_tst_brace_touch);
    zox_tst_check(zox_tst_brace_touch < 0.01f, "touching a wall walking past its palm was [%.4f] off", zox_tst_brace_touch);
}

static void zox_tsts_handling_brace(void) {
    zox_tst_add("handling_brace", zox_tst_brace_ready, zox_tst_brace_check, 10);
    zox_tst_set_manual("handling_brace");
    zox_tst_set_setup("handling_brace", NULL, 1);
}
