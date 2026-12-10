// tst: pickup_pop, a dropped item pops: it hops a little away from where it dropped, then rests
//  - a pickup (prefab_pickup) popped by pop_pickup, what spawn_item_world_from_meta does for block and character drops
//  - the real pop system runs at its midpoint: above where it dropped, even if a slow frame would skip the apex
//  - after the pop it rests at the drop's height, moved sideways but within its block, PickupPop removed
//  - run: bash bsh/tst.sh pickup_pop
int zox_tst_pop_stage = 0;
entity zox_tst_pop_pickup = 0;
float3 zox_tst_pop_start;
double zox_tst_pop_time = 0;
float zox_tst_pop_highest = 0;

byte zox_tst_pickup_pop_ready(ecs* world) {
    if (zox_tst_pop_stage == 0) {
        zox_tst_pop_start = (float3) { 4, 2, -3 };
        zox_tst_pop_pickup = zox_ins(world, prefab_pickup);
        zox_setv(zox_tst_pop_pickup, Position3D, zox_tst_pop_start);
        pop_pickup(world, zox_tst_pop_pickup, zox_tst_pop_start, item_pickup_scale);
        zox_tst_pop_stage = 1;
        return 0;
    }
    if (zox_tst_pop_stage == 1) {
        // its components are set now: the pop system at the pop's midpoint
        zox_tst_pop_time = zox_current_time;
        zox_tst_pop_highest = zox_tst_pop_start.y;
        zox_setv(zox_tst_pop_pickup, PickupPopTime, zox_current_time - pickup_pop_seconds * 0.5);
        zox_run(world, zox_id(pickup_pop_system));
        zox_tst_pop_highest = zox_getv(zox_tst_pop_pickup, Position3D).y;
        zox_setv(zox_tst_pop_pickup, PickupPopTime, zox_current_time);
        zox_tst_pop_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the pop to finish";
    const entity pickup = zox_tst_pop_pickup;
    if (!zox_valid(pickup)) {
        return 1;
    }
    const float y = zox_getv(pickup, Position3D).y;
    if (y > zox_tst_pop_highest) {
        zox_tst_pop_highest = y;
    }
    return zox_current_time - zox_tst_pop_time >= pickup_pop_seconds + 0.3;
}

void zox_tst_pickup_pop_check(ecs* world) {
    const entity pickup = zox_tst_pop_pickup;
    zox_tst_check(zox_valid(pickup), "the dropped item is gone");
    if (!zox_valid(pickup)) {
        return;
    }
    const float3 position = zox_getv(pickup, Position3D);
    const float dx = position.x - zox_tst_pop_start.x;
    const float dz = position.z - zox_tst_pop_start.z;
    const float moved = sqrtf(dx * dx + dz * dz);
    zox_log("[tst] popped [%.3f] sideways, hopped [%.3f] high", moved, zox_tst_pop_highest - zox_tst_pop_start.y);
    zox_tst_check(!zox_has(pickup, PickupPop), "the pop didn't finish");
    zox_tst_check(zox_tst_pop_highest > zox_tst_pop_start.y + 0.01f, "the item didn't hop up");
    zox_tst_check(fabsf(position.y - zox_tst_pop_start.y) < 0.001f, "the item rests at [%.3f], dropped at [%.3f]", position.y, zox_tst_pop_start.y);
    zox_tst_check(moved > 0.001f, "the item didn't move away from where it dropped");
    zox_tst_check(moved <= item_pickup_scale * 1.5f + 0.001f, "the item moved [%.3f], further than its block", moved);
}

void zox_tsts_pop(ecs* world) {
    zox_tst_add("pickup_pop", zox_tst_pickup_pop_ready, zox_tst_pickup_pop_check, 10);
}
