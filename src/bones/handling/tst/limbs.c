// manual test: handling_limbs, bodies hold things with the limbs they have (bones/handling)
//  - every kind of the walk tests' bodies, four legs too, with one arm, two, four and none: each takes hold of a box as
//    high as it can get to (held there till it does) with all it takes and carries it, never off balance; no arms, its mouth has it
//  - run: bash bsh/tst.sh handling_limbs
#define zox_tst_limbs_arms 4
static const byte zox_tst_limbs_count[zox_tst_limbs_arms] = { 0, 1, 2, 4 };
#define zox_tst_limbs_kinds_most 16
typedef struct { byte held, hands; float up, went, off; int fell; } zox_tst_limbs_measure;
static zox_tst_limbs_measure zox_tst_limbs[zox_tst_limbs_kinds_most][zox_tst_limbs_arms];

static int zox_tst_limbs_kinds(void) {
    const int kinds = sizeof(zox_tst_loco_kinds) / sizeof(zox_tst_loco_kinds[0]);
    return kinds < zox_tst_limbs_kinds_most ? kinds : zox_tst_limbs_kinds_most;
}

static byte zox_tst_limbs_ready(ecs* world) {
    for (int k = 0; k < zox_tst_limbs_kinds(); k++) {
        for (int a = 0; a < zox_tst_limbs_arms; a++) {
            zox_tst_limbs_measure* m = &zox_tst_limbs[k][a];
            const float3 half = zox_tst_limbs_count[a] == 1 || !zox_tst_limbs_count[a] ? float3_single(0.05f) : (float3) { 0.12f, 0.1f, 0.1f };
            const float ahead = zox_tst_loco_kinds[k].legs > 2 ? 0.28f : 0.12f;
            const float leg = zox_tst_loco_kinds[k].upper + zox_tst_loco_kinds[k].lower;
            const float3 at = { 0, zox_tst_limbs_count[a] ? leg : leg + 0.25f, ahead + half.z + 0.05f };
            zox_tst_balance_body* b = zox_tst_handle_begin(world, k, zox_tst_limbs_count[a], at, half, 1);
            body_hold(world, b->body.owner, zox_tst_handle_box);
            for (int f = 0; f < 130; f++) {
                if (body_holds(world, b->body.owner, zox_tst_handle_box)) {
                    zox_tst_handle_run(world, zox_tst_handle_dt, float3_zero);
                } else {
                    zox_tst_reach_hold(world, at, float3_zero, zox_tst_handle_dt);
                }
            }
            const float from = zox_getv(zox_tst_handle_box, Position3D).z;
            zox_tst_handle_run(world, 1, (float3) { 0, 0, 0.8f });
            m->held = body_holds(world, b->body.owner, zox_tst_handle_box);
            m->hands = zox_tst_handling(world, b)->hands;
            m->up = zox_getv(zox_tst_handle_box, Position3D).y - half.y;
            m->went = zox_getv(zox_tst_handle_box, Position3D).z - from;
            m->off = zox_tst_handle.off;
            m->fell = zox_tst_handle.fell;
            zox_tst_handle_end(world);
        }
    }
    return 1;
}

static void zox_tst_limbs_check(ecs* world) {
    (void) world;
    for (int k = 0; k < zox_tst_limbs_kinds(); k++) {
        for (int a = 0; a < zox_tst_limbs_arms; a++) {
            const zox_tst_limbs_measure* m = &zox_tst_limbs[k][a];
            const char* name = zox_tst_loco_kinds[k].name;
            const int arms = zox_tst_limbs_count[a];
            zox_log("[tst] [metric] handling_limbs [%s] arms [%i]: held [%i] by [%i], up [%.2f], carried [%.2f], off [%.4f], fell [%i]", name, arms, m->held, m->hands, m->up, m->went, m->off, m->fell);
            zox_tst_check(m->held && m->hands == (arms ? arms : 1), "[%s] with [%i] arms: held [%i] by [%i]", name, arms, m->held, m->hands);
            zox_tst_check(m->up > 0.05f, "[%s] with [%i] arms: it's [%.2f] off the floor after", name, arms, m->up);
            zox_tst_check(m->went > 0.4f, "[%s] with [%i] arms: carried [%.2f]", name, arms, m->went);
            zox_tst_check(m->off < 0.01f && !m->fell, "[%s] with [%i] arms: palms [%.4f] off, fell [%i]", name, arms, m->off, m->fell);
        }
    }
}

static void zox_tsts_handling_limbs(void) {
    zox_tst_add("handling_limbs", zox_tst_limbs_ready, zox_tst_limbs_check, 10);
    zox_tst_set_manual("handling_limbs");
    zox_tst_set_setup("handling_limbs", NULL, 1);
}
