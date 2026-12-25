// manual test: handling_push, boxes are pushed and dragged by the hands on them, by their mass (bones/handling)
//  - a tenth to ten times the body's own mass: walking into one with its hands on it, and backwards holding one: the heavier,
//    the less far it goes and the slower the body; the heaviest stays. Its hands stay on it, no arm through it
//  - it leans in to push and back to drag, more for a heavy one, and keeps its balance
//  - shoved aside as it's pushed, its hands stay on it or let go, it doesn't fall
//  - run: bash bsh/tst.sh handling_push
#define zox_tst_push_masses 4
static const float zox_tst_push_share[zox_tst_push_masses] = { 0.1f, 0.9f, 1.8f, 10 };
typedef struct {
    zox_tst_handle_measure all;
    float moved, walked;    // metres
    float leaned;           // degrees, ahead
    float mass;
} zox_tst_push_measure;
static zox_tst_push_measure zox_tst_push[2][zox_tst_push_masses], zox_tst_push_shoved;

static float zox_tst_push_lean(ecs* world, const zox_tst_balance_body* b) {
    const float3 lean = zox_tst_handling(world, b)->lean;
    const float4 rotation = zox_getv(b->body.owner, Rotation3D);
    return atanf(float3_dot(lean, float4_rotate_float3(rotation, float3_forward))) * radians_to_degrees;
}

static void zox_tst_push_one(ecs* world, zox_tst_push_measure* m, float share, byte drags, byte shoved) {
    const float3 half = { 0.2f, 0.3f, 0.2f };
    zox_tst_balance_body* b = zox_tst_handle_begin(world, 0, 2, (float3) { 0, half.y, 0.12f + half.z + 0.06f }, half, 1);
    const entity owner = b->body.owner;
    m->mass = share * zox_getv(owner, Mass);
    zox_setv(zox_tst_handle_box, Mass, m->mass);
    if (drags) {
        body_hold(world, owner, zox_tst_handle_box);
    } else {
        body_push(world, owner, zox_tst_handle_box);
    }
    zox_tst_handle_run(world, 1.2f, float3_zero);
    const float3 box = zox_getv(zox_tst_handle_box, Position3D), at = zox_getv(owner, Position3D);
    const float3 walk = { 0, 0, drags ? -1.1f : 1.1f };
    zox_tst_handle_run(world, 1, walk);
    if (shoved) {
        Velocity3D* v = zox_getm(zox_tst_handle_box, Velocity3D);
        v->value = float3_add(v->value, (float3) { 1.5f, 0, 0 });
    }
    zox_tst_handle_run(world, 1, walk);
    m->leaned = zox_tst_push_lean(world, b);
    m->moved = (zox_getv(zox_tst_handle_box, Position3D).z - box.z) * (drags ? -1 : 1);
    m->walked = (zox_getv(owner, Position3D).z - at.z) * (drags ? -1 : 1);
    m->all = zox_tst_handle;
    zox_tst_handle_end(world);
}

static byte zox_tst_push_ready(ecs* world) {
    for (byte drags = 0; drags < 2; drags++) {
        for (int i = 0; i < zox_tst_push_masses; i++) {
            zox_tst_push_one(world, &zox_tst_push[drags][i], zox_tst_push_share[i], drags, 0);
        }
    }
    zox_tst_push_one(world, &zox_tst_push_shoved, 0.9f, 0, 1);
    return 1;
}

static void zox_tst_push_check(ecs* world) {
    (void) world;
    for (byte drags = 0; drags < 2; drags++) {
        const char* name = drags ? "dragged" : "pushed";
        const zox_tst_push_measure* ms = zox_tst_push[drags];
        for (int i = 0; i < zox_tst_push_masses; i++) {
            const zox_tst_push_measure* m = &ms[i];
            zox_log("[tst] [metric] handling_push %s [%.1f]kg: moved [%.2f], it walked [%.2f], leaned [%.1f], palms off [%.4f], arms in [%.4f], hands on [%i] of [%i] frames, lost [%i], stumbled [%i], fell [%i]",
                name, m->mass, m->moved, m->walked, m->leaned, m->all.off, m->all.in, m->all.on, m->all.frames, m->all.lost, m->all.stumbled, m->all.fell);
            zox_tst_check(m->all.first && m->all.off < 0.01f, "%s [%.1f]kg: its palms were [%.4f] off it", name, m->mass, m->all.off);
            zox_tst_check(m->all.in < 0.025f, "%s [%.1f]kg: an arm was [%.4f] in it", name, m->mass, m->all.in);
            zox_tst_check(!m->all.fell, "%s [%.1f]kg: it fell", name, m->mass);
            zox_tst_check(!i || m->moved <= ms[i - 1].moved + 0.02f, "%s [%.1f]kg went [%.2f], further than a lighter one", name, m->mass, m->moved);
        }
        zox_tst_check(ms[0].moved > 1, "%s the light one only went [%.2f]", name, ms[0].moved);
        zox_tst_check(ms[1].moved > 0.2f && ms[1].moved < ms[0].moved - 0.1f, "%s its own weight went [%.2f], the light one [%.2f]", name, ms[1].moved, ms[0].moved);
        zox_tst_check(ms[3].moved < 0.03f, "%s the heaviest went [%.2f]", name, ms[3].moved);
    }
    zox_tst_check(zox_tst_push[0][2].leaned > zox_tst_push[0][0].leaned + 2, "it didn't lean into the heavy one [%.1f], the light [%.1f]", zox_tst_push[0][2].leaned, zox_tst_push[0][0].leaned);
    zox_tst_check(zox_tst_push[1][2].leaned < -2, "it didn't lean back dragging the heavy one [%.1f]", zox_tst_push[1][2].leaned);
    zox_tst_check(!zox_tst_push_shoved.all.fell && zox_tst_push_shoved.all.off < 0.01f, "shoved aside it fell [%i], its palms [%.4f] off", zox_tst_push_shoved.all.fell, zox_tst_push_shoved.all.off);
}

static void zox_tsts_handling_push(void) {
    zox_tst_add("handling_push", zox_tst_push_ready, zox_tst_push_check, 10);
    zox_tst_set_manual("handling_push");
    zox_tst_set_setup("handling_push", NULL, 1);
}
