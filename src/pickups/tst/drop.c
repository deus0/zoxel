// tst: coin_drop, a dropped coin is a body (fun/body.c): it pops, falls turning, bounces, settles on the ground, never
//  hovering; picked up it's added and clinks by its metal (sys/sounds.c)
//  - the terrain collision tests' terrain (a floor's top at y 2), a coin item by hand (a gold one: ByteValue 3), its box
//    a coin's (a disc thin along z), dropped 1.5 above the floor at a fixed 60fps
//  - it turned as it fell, bounced (went up again after landing), then rests: its height still over its last half
//    second, grounded, lying flat (its thin axis up), its lowest point on the floor
//  - a picker overlapping it: a clink of a gold coin's pitch, and the coin in its inventory once it arrives
//  - run: bash bsh/tst.sh coin_drop
#define zox_tst_cd_seconds 3.0
static zox_tst_clock zox_tst_cd_clock;
static entity zox_tst_cd_coin, zox_tst_cd_meta, zox_tst_cd_inventory;
static byte zox_tst_cd_stage, zox_tst_cd_landed;
static float zox_tst_cd_low = 100, zox_tst_cd_rebound, zox_tst_cd_settled_min = 100, zox_tst_cd_settled_max;
static float zox_tst_cd_turned;
static int zox_tst_cd_clinks;

static byte zox_tst_cd_floor(const int3 block) {
    return block.y < 4;
}

static void zox_tst_cd_spawn(ecs* world) {
    const int3 chunks[] = { { 0, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_cd_floor);
    zox_tst_cd_meta = zox_new();
    zox_add(zox_tst_cd_meta, Item);
    zox_add(zox_tst_cd_meta, Coin);
    zox_setv(zox_tst_cd_meta, ByteValue, 3);
    zox_setv(zox_tst_cd_meta, Quantity, 1);
    zox_make_prefab(zox_tst_cd_meta);
    const entity e = zox_tst_cd_coin = zox_ins(world, prefab_pickup);
    zox_setv(e, Position3D, ((float3) { 2, 3.5f, 2 }));
    zox_setv(e, Quantity, 1);
    zox_link(world, e, ItemLink, zox_tst_cd_meta);
    drop_item_pickup(world, e, terrain, zox_tst_cd_meta, item_pickup_scale);
    // one toss each run: its random ones (pickup_spin) land it on its edge about 1 in 12, toppling late or balanced there
    zox_setv(e, Velocity3D, ((float3) { pickup_pop_out, pickup_pop_up, 0 }));
    zox_setv(e, Omega3D, ((float3) { 5, 2, 4 }));
    zox_setv(e, Bounds3D, ((float3) { 0.5f * item_pickup_scale, 0.5f * item_pickup_scale, 0.1f * item_pickup_scale }));
}

// how far its box reaches down from its centre, turned
static float zox_tst_cd_reach(ecs* world) {
    const float4 r = zox_getv(zox_tst_cd_coin, Rotation3D);
    const float3 h = zox_getv(zox_tst_cd_coin, Bounds3D);
    return fabsf(float4_rotate_float3(r, (float3) { h.x, 0, 0 }).y) + fabsf(float4_rotate_float3(r, (float3) { 0, h.y, 0 }).y) +
        fabsf(float4_rotate_float3(r, (float3) { 0, 0, h.z }).y);
}

static void zox_tst_cd_fall(ecs* world, double time) {
    const float y = zox_getv(zox_tst_cd_coin, Position3D).y;
    if (!zox_tst_cd_landed) {
        zox_tst_cd_landed = zox_getv(zox_tst_cd_coin, Grounded);    // its pop's rise isn't a bounce
    } else if (y < zox_tst_cd_low) {
        zox_tst_cd_low = y;
    } else if (time < 1.5) {
        zox_tst_cd_rebound = float_max(zox_tst_cd_rebound, y - zox_tst_cd_low);
    }
    zox_tst_cd_turned = float_max(zox_tst_cd_turned, 1 - fabsf(zox_getv(zox_tst_cd_coin, Rotation3D).w));
    if (time > zox_tst_cd_seconds - 0.5) {
        zox_tst_cd_settled_min = float_min(zox_tst_cd_settled_min, y);
        zox_tst_cd_settled_max = float_max(zox_tst_cd_settled_max, y);
    }
}

static void zox_tst_cd_rests(ecs* world) {
    const entity e = zox_tst_cd_coin;
    const float y = zox_getv(e, Position3D).y;
    const float flat = fabsf(float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 }).y);
    const float bottom = y - zox_tst_cd_reach(world);
    zox_log("[tst] coin_drop turned [%.3f], rebound [%.3f], rests at [%.4f] (moved [%.4f]), bottom [%.4f], flat [%.3f]",
        zox_tst_cd_turned, zox_tst_cd_rebound, y, zox_tst_cd_settled_max - zox_tst_cd_settled_min, bottom, flat);
    zox_tst_check(zox_tst_cd_turned > 0.05f, "it didn't turn as it fell");
    zox_tst_check(zox_tst_cd_rebound > 0.005f, "it didn't bounce, back up [%.4f]", zox_tst_cd_rebound);
    zox_tst_check(zox_tst_cd_settled_max - zox_tst_cd_settled_min < 0.002f, "it didn't settle, moved [%.4f] its last half second",
        zox_tst_cd_settled_max - zox_tst_cd_settled_min);
    zox_tst_check(zox_getv(e, Grounded) == ground_state_grounded, "it isn't grounded [%i]", zox_getv(e, Grounded));
    zox_tst_check(fabsf(bottom - 2) < 0.01f, "it doesn't touch the floor (y 2), its bottom at [%.4f]", bottom);
    zox_tst_check(flat > 0.98f, "it doesn't lie flat, its face up [%.3f]", flat);
}

static void zox_tst_cd_pick(ecs* world) {
    const entity user = zox_new();
    zox_add(user, PickUpperer);
    zox_setv(user, Position3D, ((float3) { 2, 2.5f, 2 }));
    zox_tst_cd_inventory = spawn_slots(world, user, 2);
    zox_add(zox_tst_cd_inventory, Inventory);
    nosounds = 0;
    on_overlap_pickup(world, zox_tst_cd_coin, user);
}

static int zox_tst_cd_count_clinks(ecs* world) {
    int count = 0;
    zox_each_begin(InstrumentType);
        count += zox_getv(e, InstrumentType) == instrument_clink && zox_getv(e, SoundFrequency) == coin_clink_frequency(3);
    zox_each_end();
    return count;
}

static byte zox_tst_coin_drop_ready(ecs* world) {
    if (!zox_tst_cd_stage) {
        if (!zox_tst_clock_prepare(&zox_tst_cd_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_cd_spawn(world);
        zox_tst_cd_stage = 1;
        return 0;
    }
    if (zox_tst_cd_stage == 1) {
        zox_tst_waiting = "the coin to fall and settle";
        zox_tst_clock_tick(&zox_tst_cd_clock);
        const double time = zox_tst_cd_clock.time;
        zox_tst_cd_fall(world, time);
        if (!zox_tst_physics_done(time, zox_tst_cd_seconds)) {
            return 0;
        }
        zox_tst_cd_rests(world);
        zox_tst_cd_pick(world);
        zox_tst_cd_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the coin to be picked up";
    zox_tst_cd_clinks = int_max(zox_tst_cd_clinks, zox_tst_cd_count_clinks(world));
    return !zox_valid(zox_tst_cd_coin);
}

static void zox_tst_coin_drop_check(ecs* world) {
    zox_tst_check(zox_tst_cd_clinks == 1, "picked up, [%i] gold clinks played", zox_tst_cd_clinks);
    int coins = 0;
    entity slots[4];
    const uint count = zox_get_children_by_id(world, zox_tst_cd_inventory, slots, 4, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity item = zox_get_link(world, slots[i], DataLink);
        coins += zox_valid(item) && zox_get_prefab(world, item) == zox_tst_cd_meta ? zox_getv(item, Quantity) : 0;
    }
    zox_tst_check(coins == 1, "the picker has [%i] coins", coins);
}

void zox_tsts_coin_drop(ecs* world) {
    (void) world;
    zox_tst_add("coin_drop", zox_tst_coin_drop_ready, zox_tst_coin_drop_check, 20);
}
