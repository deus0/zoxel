// tst: tile_collision, 2D bodies on solid tiles (sys/collision.c), at 60, 10 and 30fps: a floor 2 tiles deep with a wall on it
//  - dropped: lands on the floor's top, still, grounded; the same over an open block (BlockCollider air) falls through
//  - bolt: falls 5 floors' depth a frame, stopped on it as well
//  - walker: pushed along the floor over its tiles' seams never leaves it, stops flush at the wall
//  - run: bash bsh/tst.sh tile_collision
enum { zox_tst_tile_rock = 1, zox_tst_tile_open };
enum { zox_tst_tile_dropped, zox_tst_tile_sinker, zox_tst_tile_bolt, zox_tst_tile_walker, zox_tst_tile_bodies };
#define zox_tst_tile_scale 0.5f
static zox_tst_clock zox_tst_tile_clock;
static entity zox_tst_tile_body[zox_tst_tile_bodies];
static int zox_tst_tile_lifted;

// the floor's top is y 0, open left of x -8, a wall at x 8
static byte zox_tst_tile_at(lint seed, int2 tile) {
    (void) seed;
    if (tile.y == -1 || tile.y == -2) {
        return tile.x < -8 ? zox_tst_tile_open : zox_tst_tile_rock;
    }
    return tile.x == 8 && tile.y >= 0 ? zox_tst_tile_rock : 0;
}

static entity zox_tst_tile_spawn(ecs* world, entity terrain, float2 position, float2 velocity) {
    const entity e = zox_new();
    zox_setv(e, Velocity2D, velocity);
    zox_setv(e, Acceleration2D, float2_zero);
    zox_setv(e, Gravity2D, ((float2) { 0, -30 }));
    set_tile_body(world, e, terrain, position, (float2) { 0.5f, 0.95f });
    return e;
}

static byte zox_tst_tile_ready(ecs* world) {
    if (!zox_tst_tile_body[0]) {
        if (!zox_tst_clock_prepare(&zox_tst_tile_clock, zox_tst_physics_dt)) {
            return 0;
        }
        const entity realm = zox_new();
        spawn_block2(world, realm, zox_tst_tile_rock, 1, "rock", color_white, 0);
        const entity open = spawn_block2(world, realm, zox_tst_tile_open, 2, "open", color_white, 0);
        zox_setv(open, BlockCollider, zox_block_air);
        const entity terrain = spawn_chunk2_parent(world, realm);
        zox_setv(terrain, Scale1, zox_tst_tile_scale);
        spawn_chunks2(world, terrain, int2_single(-1), int2_zero, 0, zox_tst_tile_at);
        zox_tst_tile_body[zox_tst_tile_dropped] = zox_tst_tile_spawn(world, terrain, (float2) { 0.1f, 3 }, float2_zero);
        zox_tst_tile_body[zox_tst_tile_sinker] = zox_tst_tile_spawn(world, terrain, (float2) { -6, 3 }, float2_zero);
        zox_tst_tile_body[zox_tst_tile_bolt] = zox_tst_tile_spawn(world, terrain, (float2) { 1.1f, 5 }, (float2) { 0, -300 });
        zox_tst_tile_body[zox_tst_tile_walker] = zox_tst_tile_spawn(world, terrain, (float2) { -3, 0.475f }, float2_zero);
        return 0;
    }
    const double previous_dt = zox_delta_time;
    zox_delta_time = zox_tst_physics_dt;
    while (!zox_tst_physics_done(zox_tst_tile_clock.time, 3)) {
        zox_tst_clock_tick(&zox_tst_tile_clock);
        const entity walker = zox_tst_tile_body[zox_tst_tile_walker];
        zox_setv(walker, Velocity2D, ((float2) { 4, zox_getv(walker, Velocity2D).y }));
        zox_run(world, zox_id(gravity2d_system));
        zox_run(world, zox_id(acceleration2d_system));
        zox_run(world, zox_id(tile_collision_system));
        zox_tst_tile_lifted += !zox_getv(walker, Grounded) || float_abs(zox_getv(walker, Position2).y - 0.475f) > 0.001f;
    }
    zox_delta_time = previous_dt;
    return 1;
}

static void zox_tst_tile_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_tile_clock, "tile_collision");
    const int landed[] = { zox_tst_tile_dropped, zox_tst_tile_bolt };
    for (int i = 0; i < 2; i++) {
        const entity e = zox_tst_tile_body[landed[i]];
        const float2 at = zox_getv(e, Position2);
        zox_tst_check(float_abs(at.y - 0.475f) < 0.001f && !zox_getv(e, Velocity2D).y && zox_getv(e, Grounded),
            "%s didn't land on the floor, its middle [%f] speed [%f] grounded [%i]", i ? "the bolt" : "the dropped body", at.y,
            zox_getv(e, Velocity2D).y, zox_getv(e, Grounded));
    }
    const entity sinker = zox_tst_tile_body[zox_tst_tile_sinker];
    zox_tst_check(zox_getv(sinker, Position2).y < -2 && !zox_getv(sinker, Grounded), "an open block held a body at [%f]",
        zox_getv(sinker, Position2).y);
    const float2 walker = zox_getv(zox_tst_tile_body[zox_tst_tile_walker], Position2);
    zox_tst_check(float_abs(walker.x - 3.75f) < 0.001f, "the walker's at [%f], not flush with the wall", walker.x);
    zox_tst_check(!zox_tst_tile_lifted, "the walker left the floor for [%i] frames", zox_tst_tile_lifted);
    zox_tst_check(zox_log_errors_count == zox_tst_errors_start, "errors logged during tile_collision");
}

#include "perf_tiles.c"

static void zox_tsts_tile_terrains(void) {
    zox_tst_add_physics("tile_collision", zox_tst_tile_ready, zox_tst_tile_check, 30);
    zox_tst_set_setup("tile_collision", NULL, 1);
    zox_tst_set_setup("tile_collision_10fps", zox_tst_physics_10fps, 1);
    zox_tst_set_setup("tile_collision_30fps", zox_tst_physics_30fps, 1);
    zox_tsts_perf_tiles();
}
