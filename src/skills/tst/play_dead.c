// tst: play_dead, the play dead skill (sys/play_dead.c, eve/play_dead.c) on a combat fixture character (no game, body
//  or terrain), taller than deep, its skill used as its key does (ActivateBegin)
//  - used: it plays dead (PlayingDead), its movement locked (movement_lock_play_dead), on its back (its up level)
//  - used again: it gets up, unlocked, upright, facing as it did (turned 1 radian), raised by its height over its depth
//  - used, then wanting to move (MoveDirection, a player's input): it gets up
//  - run: bash bsh/tst.sh play_dead
static entity zox_tst_pd_character, zox_tst_pd_skill;
static byte zox_tst_pd_stage;
static double zox_tst_pd_at;
static int zox_tst_pd_frames;     // since its last step: its timers take a few frames (trigger, warmup, activate)

static void zox_tst_pd_use(ecs* world) {
    zox_setv(zox_tst_pd_skill, ActivateBegin, zox_dirty_trigger);
    zox_tst_pd_at = zox_current_time;
    zox_tst_pd_frames = 0;
}

static float zox_tst_pd_up(ecs* world) {
    return float4_rotate_float3(zox_getv(zox_tst_pd_character, Rotation3D), (float3) { 0, 1, 0 }).y;
}

static void zox_tst_pd_check_lying(ecs* world, const char* how) {
    const entity e = zox_tst_pd_character;
    zox_tst_check(zox_has(e, DisableMovement) && (zox_getv(e, MovementLocks) & movement_lock_play_dead),
        "%s: its movement isn't locked", how);
    zox_tst_check(fabsf(zox_tst_pd_up(world)) < 0.01f, "%s: it isn't on its back, its up [%.2f]", how, zox_tst_pd_up(world));
}

static void zox_tst_pd_check_up(ecs* world, const char* how, float y) {
    const entity e = zox_tst_pd_character;
    zox_tst_check(!zox_has(e, DisableMovement), "%s: its movement is still locked", how);
    zox_tst_check(zox_tst_pd_up(world) > 0.99f, "%s: it isn't upright, its up [%.2f]", how, zox_tst_pd_up(world));
    const float facing = float3_dot(float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 }), (float3) { sinf(1), 0, cosf(1) });
    zox_tst_check(facing > 0.99f, "%s: it doesn't face as it did [%.2f]", how, facing);
    zox_tst_check(fabsf(zox_getv(e, Position3D).y - y - 0.7f) < 0.01f, "%s: it wasn't raised by its height over its depth [%.2f]",
        how, zox_getv(e, Position3D).y - y);
}

static byte zox_tst_play_dead_ready(ecs* world) {
    if (!zox_tst_pd_character) {
        zox_tst_pd_character = zox_tst_combat_character(world, float3_zero, 10);
        zox_setv(zox_tst_pd_character, Bounds3D, ((float3) { 0.3f, 0.9f, 0.2f }));
        zox_setv(zox_tst_pd_character, MoveDirection, float3_zero);
        zox_setv(zox_tst_pd_character, Rotation3D, quaternion_from_axis_angle((float3) { 0, 1, 0 }, 1));
        zox_tst_pd_skill = spawn_user_skill(world, zox_tst_pd_character, prefab_skill_play_dead);
        skill_set_cast(world, zox_tst_pd_skill, 0, 0.1f);
        return 0;
    }
    const entity e = zox_tst_pd_character;
    if (++zox_tst_pd_frames < 10 || zox_current_time - zox_tst_pd_at < 0.3) {
        return 0;   // its cooldown, and its state settled
    }
    const byte playing = zox_has(e, PlayingDead);
    switch (zox_tst_pd_stage++) {
        case 0: zox_tst_pd_use(world); return 0;
        case 1:
            zox_tst_check(playing, "used, it isn't playing dead");
            zox_tst_pd_check_lying(world, "used");
            zox_setv(e, Position3D, float3_zero);
            zox_tst_pd_use(world);
            return 0;
        case 2:
            zox_tst_check(!playing, "used again, it's still playing dead");
            zox_tst_pd_check_up(world, "used again", 0);
            zox_setv(e, Position3D, float3_zero);
            zox_tst_pd_use(world);
            return 0;
        case 3:
            zox_tst_check(playing, "used a third time, it isn't playing dead");
            zox_setv(e, MoveDirection, ((float3) { 1, 0, 0 }));
            zox_tst_pd_at = zox_current_time;
            zox_tst_pd_frames = 0;
            return 0;
        default:
            zox_tst_check(!playing, "moving, it's still playing dead");
            zox_tst_pd_check_up(world, "moved", 0);
            return 1;
    }
}

static void zox_tst_play_dead_check(ecs* world) {
    zox_tst_check(zox_tst_pd_stage >= 5, "it stopped at stage [%i]", zox_tst_pd_stage);
}

void zox_tsts_play_dead(ecs* world) {
    zox_tst_add("play_dead", zox_tst_play_dead_ready, zox_tst_play_dead_check, 10);
    zox_tst_set_setup("play_dead", NULL, 1);
}
