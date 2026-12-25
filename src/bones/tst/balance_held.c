// manual test: balance_held, a body's balance with something in its way or holding it (sys/balance.c)
//  - balance_body.c's person each, a fixed step: into a wall at a jog it stops on its feet, flat out it stumbles and stays up
//  - pinned as it gets up: it lies down and tries again, and is up once it's let go
//  - killed as it lies: its balance lets it go (its fallen lock gone, dead's kept, still limp)
//  - gone far as it falls (bone_bodies_remove): free to move, not limp
//  - one seen from (a camera on its head) falls as any other, and gets up
//  - put 5 metres off and turned round as it stumbles (a portal's way): it tips no further than one that wasn't, the same
//    way by its own front
//  - run: bash bsh/tst.sh balance_held
#define zox_tst_balance_held_dt (1.0f / 60)
#define zox_tst_balance_held_hard 14.0f       // metres a second
static byte zox_tst_balance_held_jogged, zox_tst_balance_held_wall, zox_tst_balance_held_wall_ran, zox_tst_balance_held_pinned_up, zox_tst_balance_held_dead_locks, zox_tst_balance_held_dead_limp, zox_tst_balance_held_far, zox_tst_balance_held_seen_fell, zox_tst_balance_held_seen, zox_tst_balance_held_put_fell;
static int zox_tst_balance_held_tries;
static float zox_tst_balance_held_up, zox_tst_balance_held_tips[2], zox_tst_balance_held_ahead[2];

static const zox_tst_balance_body* zox_tst_balance_held_begin(ecs* world) {
    const int kinds[1] = { 0 };
    zox_tst_balance_begin(world, kinds, 1, zox_tst_balance_held_dt);
    return &zox_tst_balance[0];
}

// a hard shove, run till it's in a state; if it got there
static byte zox_tst_balance_held_shove(ecs* world, const zox_tst_balance_body* b, byte state) {
    zox_tst_balance_kick(world, b, (float3) { 0, 0, zox_tst_balance_held_hard }, zox_tst_balance_held_dt);
    for (int f = 0; f < 240; f++) {
        zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
        if (zox_tst_balance_of(world, b)->state == state) {
            return 1;
        }
    }
    return 0;
}

// run at a speed, then stopped dead: the worst state it's in, 255 if it wasn't steady after
static byte zox_tst_balance_held_run_into(ecs* world, float speed) {
    const zox_tst_balance_body* b = zox_tst_balance_held_begin(world);
    byte most = 0;
    for (int f = 0; f < 180; f++) {
        zox_tst_balance_walk(&zox_tst_balance[0], (float3) { 0, 0, f < 60 ? speed : 0 });
        if (f == 60) {
            zox_tst_balance_held_wall_ran += zox_getv(b->body.owner, Velocity3D).z > speed * 0.9f;
            zox_getm(b->body.owner, Velocity3D)->value.z = 0;
        }
        zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
        const byte state = zox_tst_balance_of(world, b)->state;
        most = state > most ? state : most;
    }
    most = zox_tst_balance_of(world, b)->state == balance_steady ? most : 255;
    zox_tst_balance_end(world, 1);
    return most;
}

static void zox_tst_balance_held_pin(ecs* world) {
    const zox_tst_balance_body* b = zox_tst_balance_held_begin(world);
    zox_tst_balance_held_shove(world, b, balance_rising);
    const float4 lying = zox_getv(b->body.owner, Rotation3D);
    byte last = balance_rising;
    for (int f = 0; f < 480; f++) {
        zox_setv(b->body.owner, Rotation3D, lying);
        zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
        const byte state = zox_tst_balance_of(world, b)->state;
        zox_tst_balance_held_tries += state == balance_down && last == balance_rising;
        last = state;
    }
    for (int f = 0; f < 300; f++) {
        zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
    }
    zox_tst_balance_held_up = zox_tst_balance_up(world, b);
    zox_tst_balance_held_pinned_up = zox_tst_balance_of(world, b)->state == balance_steady && !zox_has(b->body.owner, DisableMovement);
    zox_tst_balance_end(world, 1);
}

static void zox_tst_balance_held_let_go(ecs* world) {
    const zox_tst_balance_body* b = zox_tst_balance_held_begin(world);
    zox_tst_balance_held_shove(world, b, balance_down);
    movement_lock(world, b->body.owner, movement_lock_dead);
    zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
    zox_tst_balance_held_dead_locks = zox_getv(b->body.owner, MovementLocks) == movement_lock_dead;
    zox_tst_balance_held_dead_limp = zox_has(b->body.skeleton, Limp);
    zox_tst_balance_end(world, 1);
    b = zox_tst_balance_held_begin(world);
    zox_tst_balance_held_far = zox_tst_balance_held_shove(world, b, balance_down);
    bone_bodies_remove(world, b->body.skeleton);
    zox_tst_balance_held_far = zox_tst_balance_held_far && !zox_has(b->body.owner, DisableMovement) && !zox_has(b->body.skeleton, Limp) && !zox_tst_balance_of(world, b)->state;
    zox_tst_balance_end(world, 1);
}

static void zox_tst_balance_held_view(ecs* world) {
    const zox_tst_balance_body* b = zox_tst_balance_held_begin(world);
    const entity camera = zox_new();
    zox_add(camera, Camera);
    zox_setv(camera, Position3D, float3_zero);
    zox_setv(camera, Rotation3D, quaternion_identity);
    zox_setv(camera, LocalPosition3D, float3_zero);
    zox_setv(camera, LocalRotation3D, quaternion_identity);
    zox_set_parent_non_fragment(world, camera, b->head);
    zox_tst_balance_held_seen_fell = zox_tst_balance_held_shove(world, b, balance_falling);
    for (int f = 0; f < 240; f++) {
        zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
    }
    zox_tst_balance_held_seen = zox_tst_balance_of(world, b)->state == balance_steady && zox_tst_balance_up(world, b) > 0.98f;
    zox_tst_balance_end(world, 1);
}

// how far it tips from a hit, put somewhere else and turned round part way, or not; its tip ahead of it the frame after
static float zox_tst_balance_held_put(ecs* world, byte put, float* ahead) {
    const zox_tst_balance_body* b = zox_tst_balance_held_begin(world);
    const entity e = b->body.owner;
    zox_tst_balance_kick(world, b, (float3) { 0, 0, 3.5f }, zox_tst_balance_held_dt);
    float most = 0;
    for (int f = 0; f < 120; f++) {
        if (f == 6 && put) {
            const float4 round = quaternion_from_axis_angle(float3_up, M_PI);
            zox_getm(e, Position3D)->value.x += 5;
            zox_setv(e, Rotation3D, quaternion_rotate(round, zox_getv(e, Rotation3D)));
            zox_setv(e, Velocity3D, float4_rotate_float3(round, zox_getv(e, Velocity3D)));
        }
        zox_tst_balance_run(world, 1, zox_tst_balance_held_dt);
        const float3 tip = zox_tst_balance_of(world, b)->tip;
        most = fmaxf(most, float3_length(tip));
        zox_tst_balance_held_put_fell |= zox_tst_balance_of(world, b)->state >= balance_falling;
        if (f == 6) {
            *ahead = float3_dot(tip, float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 }));
        }
    }
    zox_tst_balance_end(world, 1);
    return most;
}

static byte zox_tst_balance_held_ready(ecs* world) {
    zox_tst_balance_held_jogged = zox_tst_balance_held_run_into(world, 2.2f);
    zox_tst_balance_held_wall = zox_tst_balance_held_run_into(world, 4.5f);
    zox_tst_balance_held_pin(world);
    zox_tst_balance_held_let_go(world);
    zox_tst_balance_held_view(world);
    for (byte i = 0; i < 2; i++) {
        zox_tst_balance_held_tips[i] = zox_tst_balance_held_put(world, i, &zox_tst_balance_held_ahead[i]);
    }
    return 1;
}

static void zox_tst_balance_held_check(ecs* world) {
    (void) world;
    zox_log("[tst] balance_held: pinned it tried to get up [%i] times, its up after [%.3f]", zox_tst_balance_held_tries, zox_tst_balance_held_up);
    zox_tst_check(zox_tst_balance_held_wall_ran == 2, "it never ran at the wall");
    zox_tst_check(zox_tst_balance_held_jogged == balance_steady, "at a jog into a wall it didn't stop on its feet, state [%i]", zox_tst_balance_held_jogged);
    zox_tst_check(zox_tst_balance_held_wall == balance_unsteady, "flat out into a wall it didn't stumble and stay up, state [%i]", zox_tst_balance_held_wall);
    zox_tst_check(zox_tst_balance_held_tries >= 2, "pinned it tried to get up [%i] times", zox_tst_balance_held_tries);
    zox_tst_check(zox_tst_balance_held_pinned_up && zox_tst_balance_held_up > 0.99f, "let go it didn't get up, its up [%.3f]", zox_tst_balance_held_up);
    zox_tst_check(zox_tst_balance_held_dead_locks, "killed as it lay, it's still locked as fallen, or not as dead");
    zox_tst_check(zox_tst_balance_held_dead_limp, "killed as it lay, it isn't limp");
    zox_tst_check(zox_tst_balance_held_far, "gone far as it lay, it's locked, limp or off balance");
    const float* tips = zox_tst_balance_held_tips;
    const float* ahead = zox_tst_balance_held_ahead;
    zox_log("[tst] balance_held: hit it tips [%.3f], put somewhere else [%.3f], ahead [%.3f] and [%.3f]", tips[0], tips[1], ahead[0], ahead[1]);
    zox_tst_check(!zox_tst_balance_held_put_fell, "hit and put somewhere else it fell");
    zox_tst_check(tips[0] > 0.02f && tips[1] < tips[0] * 1.3f, "put somewhere else it tipped [%.3f], not [%.3f]", tips[1], tips[0]);
    zox_tst_check(ahead[0] > 0.01f && fabsf(ahead[1] - ahead[0]) < ahead[0] * 0.3f, "turned round it tips [%.3f] ahead, not [%.3f]", ahead[1], ahead[0]);
    zox_tst_check(zox_tst_balance_held_seen_fell, "one seen from didn't fall");
    zox_tst_check(zox_tst_balance_held_seen, "one seen from didn't get up");
}

void zox_tsts_balance_held(void) {
    zox_tst_add("balance_held", zox_tst_balance_held_ready, zox_tst_balance_held_check, 10);
    zox_tst_set_manual("balance_held");
    zox_tst_set_setup("balance_held", NULL, 1);
}
