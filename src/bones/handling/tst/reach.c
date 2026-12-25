// manual test: handling_reach, a hand gets to a thing wherever it is, and stays on it as it moves (bones/handling)
//  - bodies short, long and a person's, a small box in the air at heights from its shins to over its head, ahead and to its
//    sides: its palm gets there in a second and a half, within 1cm, no arm through it; low, it bends down for it
//  - one moved about keeps its hand on it, within 1cm every frame
//  - out of its reach it isn't touched, and its hand's let down again when told to
//  - run: bash bsh/tst.sh handling_reach
#define zox_tst_reach_kinds 3
#define zox_tst_reach_places 15
typedef struct { float off, in, bent; int first, stumbled; float moved; } zox_tst_reach_measure;
static zox_tst_reach_measure zox_tst_reach[zox_tst_reach_kinds][zox_tst_reach_places], zox_tst_reach_moving[zox_tst_reach_kinds];
static int zox_tst_reach_far_on = 0;
static float zox_tst_reach_let = 1;

// held in the air: put back each frame, moved by what's asked
static void zox_tst_reach_hold(ecs* world, float3 at, float3 going, float seconds) {
    for (int f = 0; f * zox_tst_handle_dt < seconds; f++) {
        at = float3_add(at, float3_scale(going, cosf(f * 0.1f) * zox_tst_handle_dt));
        zox_setv(zox_tst_handle_box, Position3D, at);
        zox_setv(zox_tst_handle_box, Velocity3D, float3_zero);
        zox_setv(zox_tst_handle_box, Omega3D, float3_zero);
        zox_setv(zox_tst_handle_box, Rotation3D, quaternion_identity);
        zox_tst_handle_run(world, zox_tst_handle_dt, float3_zero);
    }
}

static byte zox_tst_reach_ready(ecs* world) {
    for (int k = 0; k < zox_tst_reach_kinds; k++) {
        const float leg = zox_tst_loco_kinds[k].upper + zox_tst_loco_kinds[k].lower;
        for (int p = 0; p < zox_tst_reach_places; p++) {
            const float heights[5] = { leg * 0.35f, leg * 0.8f, leg + 0.2f, leg + 0.35f, leg + 0.5f };
            const float3 at = { (p % 3 - 1) * 0.16f, heights[p / 3], 0.22f };
            zox_tst_balance_body* b = zox_tst_handle_begin(world, k, 2, at, float3_single(0.04f), 1);
            zox_remove(zox_tst_handle_box, Gravity3D);
            body_reach(world, b->body.owner, zox_tst_handle_box);
            zox_tst_reach_hold(world, at, float3_zero, 2);
            const zox_tst_handle_measure* m = &zox_tst_handle;
            zox_tst_reach[k][p] = (zox_tst_reach_measure) { m->off, m->in, m->bent, m->first, m->stumbled, 0 };
            if (p == 7) {
                zox_tst_reach_hold(world, at, (float3) { 0.4f, 0.4f, 0.2f }, 2);
                zox_tst_reach_moving[k] = (zox_tst_reach_measure) { m->off, m->in, m->bent, m->lost, m->stumbled, 0 };
            }
            zox_tst_handle_end(world);
        }
    }
    zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, 2, (float3) { 0, 0.6f, 1.5f }, float3_single(0.04f), 1);
    body_reach(world, b->body.owner, zox_tst_handle_box);
    zox_tst_reach_hold(world, (float3) { 0, 0.6f, 1.5f }, float3_zero, 1);
    zox_tst_reach_far_on = zox_tst_handle.on;
    zox_tst_reach_hold(world, (float3) { 0, 0.6f, 0.25f }, float3_zero, 1.5f);
    body_let_go(world, b->body.owner);
    zox_tst_reach_hold(world, (float3) { 0, 0.6f, 0.25f }, float3_zero, 1);
    zox_tst_reach_let = fmaxf(zox_getv(b->arms[0], IKWeight), zox_getv(b->arms[1], IKWeight));
    zox_tst_handle_end(world);
    return 1;
}

static void zox_tst_reach_check(ecs* world) {
    (void) world;
    for (int k = 0; k < zox_tst_reach_kinds; k++) {
        const char* name = zox_tst_loco_kinds[k].name;
        float off = 0, in = 0, slowest = 0, bent = 0;
        for (int p = 0; p < zox_tst_reach_places; p++) {
            const zox_tst_reach_measure* m = &zox_tst_reach[k][p];
            zox_tst_check(m->first > 0 && m->first < 90, "[%s] place [%i]: its hand got there at frame [%i]", name, p, m->first);
            zox_tst_check(m->off < 0.01f, "[%s] place [%i]: its palm's [%.4f] off it", name, p, m->off);
            zox_tst_check(m->in < 0.02f, "[%s] place [%i]: its arm was [%.3f] in it", name, p, m->in);
            zox_tst_check(!m->stumbled, "[%s] place [%i]: it stumbled reaching", name, p);
            off = fmaxf(off, m->off);
            in = fmaxf(in, m->in);
            slowest = fmaxf(slowest, m->first / 60.0f);
            bent = p < 3 ? fmaxf(bent, m->bent) : bent;
        }
        const zox_tst_reach_measure* m = &zox_tst_reach_moving[k];
        zox_log("[tst] [metric] handling_reach [%s]: off [%.4f], in [%.4f], slowest [%.2f] seconds, bent [%.2f] for the low; moved about off [%.4f], lost [%i]", name, off, in, slowest, bent, m->off, m->first);
        zox_tst_check(m->off < 0.01f && !m->first, "[%s] moved about its palm's [%.4f] off it, lost it [%i] frames", name, m->off, m->first);
    }
    zox_tst_check(zox_tst_reach[2][1].bent > 0.1f, "the long one didn't bend for the low one [%.2f]", zox_tst_reach[2][1].bent);
    zox_tst_check(!zox_tst_reach_far_on, "out of its reach it was touched");
    zox_tst_check(zox_tst_reach_let < 0.01f, "let go its arm's still held out [%.2f]", zox_tst_reach_let);
}

static void zox_tsts_handling_reach(void) {
    zox_tst_add("handling_reach", zox_tst_reach_ready, zox_tst_reach_check, 10);
    zox_tst_set_manual("handling_reach");
    zox_tst_set_setup("handling_reach", NULL, 1);
}
