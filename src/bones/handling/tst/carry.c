// manual test: capsule_carry, a capsule body (ins/capsule_body.c) picks up what's ahead and puts it down (body_pick_or_put), on flat
//  ground: no game, menu or land
//  - spawned as in an event, its changes all at once after: its hands are its own from the start
//  - a pebble comes up in one hand, a boulder in both arms, off the floor as it walks; asked again it lets go and they lie on the
//    floor; one far too heavy stays down
//  - run: bash bsh/tst.sh capsule_carry --module bones
#define zox_tst_carries 3
static const float zox_tst_carry_half[zox_tst_carries] = { 0.045f, 0.13f, 0.4f };
static const float zox_tst_carry_mass[zox_tst_carries] = { 0.5f, 12, 350 };
typedef struct {
    byte simulated, limbs;
    byte hands;
    byte held, after;
    float lifted, down, off, in;
    int fell;
} zox_tst_carry_measure;
static zox_tst_carry_measure zox_tst_carry[zox_tst_carries];

static void zox_tst_carry_spawn(ecs* world) {
    zox_tst_balance_body* b = &zox_tst_balance[0];
    memset(b, 0, sizeof(*b));
    b->kind = zox_tst_loco_no_legs;     // (the fixture looks at no feet)
    const entity e = b->body.owner = zox_new();
    zox_tst_loose_stand(world, e, (float3) { 0, 0.5f, 0 }, (float3) { 0.25f, 0.5f, 0.15f }, 30);
    zox_defer_begin();
    b->body.skeleton = spawn_capsule_body(world, e, 1, 30, (color_rgb) { 235, 130, 70 });
    zox_defer_end();
}

static void zox_tst_carry_arms(ecs* world) {
    zox_tst_balance_body* b = &zox_tst_balance[0];
    const BoneLinks* bones = zox_get(b->body.skeleton, BoneLinks);
    int arms = 0, hands = 0;
    for (int i = 0; i < bones->length; i++) {
        if (zox_has(bones->value[i], ShoulderBone)) {
            b->arms[arms++] = bones->value[i];
        } else if (zox_has(bones->value[i], HandBone)) {
            b->hands[hands++] = bones->value[i];
        }
    }
}

static byte zox_tst_carry_ready(ecs* world) {
    for (int i = 0; i < zox_tst_carries; i++) {
        zox_tst_carry_measure* m = &zox_tst_carry[i];
        const float half = zox_tst_carry_half[i];
        zox_tst_carry_spawn(world);
        const zox_tst_balance_body* b = &zox_tst_balance[0];
        m->simulated = zox_has(b->body.skeleton, SimulationNear) && zox_has(b->body.skeleton, Handling);
        if (!m->simulated) {
            return 1;
        }
        zox_tst_balance_arm_count = 0;
        zox_tst_handle_box = zox_tst_balance_boxes[0] = zox_tst_loose_box(world, (float3) { 0, half, 0.3f + half }, float3_single(half), zox_tst_carry_mass[i]);
        zox_tst_balance_box_count = 1;
        zox_tst_handle_run(world, 0.5f, float3_zero);
        zox_tst_carry_arms(world);
        m->limbs = zox_has(b->arms[0], LimbHold) + zox_has(b->arms[1], LimbHold);
        if (m->limbs == 2) {
            zox_tst_balance_arm_count = 2;
            memset(&zox_tst_handle, 0, sizeof(zox_tst_handle));
            body_pick_or_put(world, b->body.owner, 0.9f);
            zox_tst_handle_run(world, 1.5f, float3_zero);
            zox_tst_handle_run(world, 1, (float3) { 0, 0, i < 2 ? 0.8f : 0 });
            m->hands = zox_tst_handling(world, b)->hands;
            m->held = body_holds(world, b->body.owner, zox_tst_handle_box);
            m->lifted = zox_getv(zox_tst_handle_box, Position3D).y - half;
            m->off = zox_tst_handle.off;
            m->in = zox_tst_handle.in;
            body_pick_or_put(world, b->body.owner, 0.9f);
            zox_tst_handle_run(world, 1.5f, float3_zero);
            m->after = body_holds(world, b->body.owner, zox_tst_handle_box);
            m->down = zox_getv(zox_tst_handle_box, Position3D).y - half;
            m->fell = zox_tst_handle.fell;
        }
        zox_tst_handle_end(world);
    }
    return 1;
}

static void zox_tst_carry_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_carries; i++) {
        const zox_tst_carry_measure* m = &zox_tst_carry[i];
        zox_log("[tst] [metric] capsule_carry [%.2f] half [%.1f] kg: near [%i] limbs [%i], held [%i] by [%i] hands, [%.3f] up, palms [%.4f] off and arms [%.4f] in it, put down [%.4f], held after [%i], fell [%i] frames",
            zox_tst_carry_half[i], zox_tst_carry_mass[i], m->simulated, m->limbs, m->held, m->hands, m->lifted, m->off, m->in, m->down, m->after, m->fell);
        zox_tst_check(m->simulated && m->limbs == 2, "spawned, it's near [%i] with [%i] hands", m->simulated, m->limbs);
        zox_tst_check(i == 2 ? m->lifted < 0.05f : m->held && m->lifted > 0.1f, "[%.1f] kg held [%i] is [%.3f] up", zox_tst_carry_mass[i], m->held, m->lifted);
        zox_tst_check(!m->after && fabsf(m->down) < 0.02f && !m->fell, "[%.1f] kg put down is held [%i], [%.4f] up, it fell [%i] frames", zox_tst_carry_mass[i], m->after, m->down, m->fell);
        zox_tst_check(i == 2 || m->hands == i + 1, "it took [%i] hands to hold the [%.1f] kg", m->hands, zox_tst_carry_mass[i]);
        zox_tst_check(i == 2 || m->off < 0.02f, "its palms were [%.4f] off the [%.1f] kg", m->off, zox_tst_carry_mass[i]);
    }
}

// tst: capsule_body_near, what a body spawned in an event may count on, a frame after
//  - it's near, its bones bodies, both hands its own (its changes come all at once, before its bones': it had none)
//  - on land without chunks it stays near when the simulation distance is read again
//  - run: bash bsh/tst.sh capsule_body_near --module bones
static byte zox_tst_carry_new[4];       // near, hands, jointed, near after

static byte zox_tst_carry_new_near(ecs* world) {
    const zox_tst_balance_body* b = &zox_tst_balance[0];
    return zox_has(b->body.owner, SimulationNear) && zox_has(b->body.skeleton, SimulationNear) && zox_has(b->body.skeleton, Handling);
}

static byte zox_tst_carry_new_ready(ecs* world) {
    zox_tst_carry_spawn(world);
    const zox_tst_balance_body* b = &zox_tst_balance[0];
    const entity terrain = zox_new();
    zox_set_link(world, b->body.owner, TerrainLink, terrain);
    zox_tst_balance_arm_count = 0;
    zox_tst_balance_run(world, 1, zox_tst_handle_dt);
    zox_tst_carry_new[0] = zox_tst_carry_new_near(world);
    const BoneLinks* bones = zox_get(b->body.skeleton, BoneLinks);
    zox_tst_carry_new[2] = bones->length > 0;
    for (int i = 0; i < bones->length; i++) {
        zox_tst_carry_new[1] += zox_has(bones->value[i], ShoulderBone) && zox_has(bones->value[i], LimbHold);
        zox_tst_carry_new[2] &= zox_has(bones->value[i], Jointed);
    }
    bodies_simulation_refresh(world);
    zox_tst_carry_new[3] = zox_tst_carry_new_near(world);
    zox_tst_handle_end(world);
    zox_delete(terrain);
    return 1;
}

static void zox_tst_carry_new_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_carry_new[0], "a body just spawned isn't near");
    zox_tst_check(zox_tst_carry_new[1] == 2, "it has [%i] hands to use, not 2", zox_tst_carry_new[1]);
    zox_tst_check(zox_tst_carry_new[2], "its bones aren't all bodies");
    zox_tst_check(zox_tst_carry_new[3], "on land without chunks it's far once the distance is read again");
}

static void zox_tsts_capsule_carry(void) {
    zox_tst_add("capsule_carry", zox_tst_carry_ready, zox_tst_carry_check, 10);
    zox_tst_set_manual("capsule_carry");
    zox_tst_set_setup("capsule_carry", NULL, 1);
    zox_tst_add("capsule_body_near", zox_tst_carry_new_ready, zox_tst_carry_new_check, 3);
    zox_tst_set_setup("capsule_body_near", NULL, 1);
}
