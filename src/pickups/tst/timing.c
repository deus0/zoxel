// tst: pickup_count_timing, inventory quantity changes only after the world item finishes reaching the player
static entity zox_tst_pickup_timing_item;
static entity zox_tst_pickup_timing_inventory;
static double zox_tst_pickup_timing_elapsed;
static double zox_tst_pickup_timing_added;
static int zox_tst_pickup_timing_frames;
static byte zox_tst_pickup_timing_early;

static int zox_tst_pickup_timing_quantity(ecs* world) {
    int quantity = 0;
    entity slots[8];
    const uint count = zox_get_children_by_id(world, zox_tst_pickup_timing_inventory, slots, 8, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity item = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(item) && zox_has(item, Quantity)) {
            quantity += zox_getv(item, Quantity);
        }
    }
    return quantity;
}

static byte zox_tst_pickup_timing_ready(ecs* world) {
    zox_delta_time_override = 1.0 / 60.0;
    zox_delta_time_override_count = 2;
    if (!zox_tst_pickup_timing_frames) {
        const entity user = zox_new();
        zox_add(user, PickUpperer);
        zox_setv(user, Position3D, float3_zero);
        zox_tst_pickup_timing_inventory = spawn_slots(world, user, 2);
        zox_add(zox_tst_pickup_timing_inventory, Inventory);
        const entity base = zox_new();
        zox_add(base, Item);
        zox_setv(base, Quantity, 1);
        zox_make_prefab(base);
        const entity pickup = zox_new();
        zox_add(pickup, Pickup);
        const float3 pickup_position = { 1, 0, 0 };
        zox_setv(pickup, Position3D, pickup_position);
        zox_setv(pickup, Quantity, 3);
        zox_setv(pickup, PickedUp, pickup_state_none);
        zox_link(world, pickup, ItemLink, base);
        zox_tst_pickup_timing_item = pickup;
        on_overlap_pickup(world, pickup, user);
    }
    zox_tst_pickup_timing_frames++;
    zox_tst_pickup_timing_elapsed += 1.0 / 60.0;
    zox_tst_progress(zox_tst_pickup_timing_frames);
    const int quantity = zox_tst_pickup_timing_quantity(world);
    if (quantity && zox_valid(zox_tst_pickup_timing_item)) {
        zox_tst_pickup_timing_early = 1;
    }
    if (zox_valid(zox_tst_pickup_timing_item)) {
        zox_tst_waiting = "the world item to reach the player";
        return 0;
    }
    if (!zox_tst_pickup_timing_added) {
        zox_tst_pickup_timing_added = zox_tst_pickup_timing_elapsed;
    }
    return quantity != 0;
}

static void zox_tst_pickup_timing_check(ecs* world) {
    (void) world;
    zox_log("[tst] pickup quantity added after [%.3f]s", zox_tst_pickup_timing_added);
    zox_tst_check(!zox_tst_pickup_timing_early, "inventory quantity changed before the world item was consumed");
    zox_tst_check(zox_tst_pickup_timing_added >= 0.5,
        "inventory quantity changed after [%.3f]s, before the pickup's arrival", zox_tst_pickup_timing_added);
    zox_tst_check(zox_tst_pickup_timing_quantity(world) == 3,
        "the consumed pickup added [%i] items, expected 3", zox_tst_pickup_timing_quantity(world));
}

void zox_tsts_pickup_timing(ecs* world) {
    (void) world;
    zox_tst_add("pickup_count_timing", zox_tst_pickup_timing_ready, zox_tst_pickup_timing_check, 10);
}

// tst: pickup_delay, a freshly spawned world item is not pickable until its PickupTime passes
static entity zox_tst_pickup_delay_item;
static entity zox_tst_pickup_delay_user;
static entity zox_tst_pickup_delay_inventory;
static int zox_tst_pickup_delay_frames;
static byte zox_tst_pickup_delay_immediate;

static int zox_tst_pickup_delay_quantity(ecs* world) {
    int quantity = 0;
    entity slots[8];
    const uint count = zox_get_children_by_id(world, zox_tst_pickup_delay_inventory, slots, 8, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity item = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(item) && zox_has(item, Quantity)) {
            quantity += zox_getv(item, Quantity);
        }
    }
    return quantity;
}

static byte zox_tst_pickup_delay_ready(ecs* world) {
    zox_delta_time_override = 1.0 / 60.0;
    zox_delta_time_override_count = 2;
    if (!zox_tst_pickup_delay_frames) {
        zox_tst_pickup_delay_user = zox_new();
        zox_add(zox_tst_pickup_delay_user, PickUpperer);
        zox_setv(zox_tst_pickup_delay_user, Position3D, float3_zero);
        zox_tst_pickup_delay_inventory = spawn_slots(world, zox_tst_pickup_delay_user, 2);
        zox_add(zox_tst_pickup_delay_inventory, Inventory);
        const entity base = zox_new();
        zox_add(base, Item);
        zox_setv(base, Quantity, 1);
        zox_make_prefab(base);
        const entity pickup = zox_new();
        zox_add(pickup, Pickup);
        const float3 pickup_position = { 1, 0, 0 };
        zox_setv(pickup, Position3D, pickup_position);
        zox_setv(pickup, Quantity, 3);
        zox_setv(pickup, PickedUp, pickup_state_none);
        zox_setv(pickup, PickupTime, zox_current_time + pickup_delay);
        zox_link(world, pickup, ItemLink, base);
        zox_tst_pickup_delay_item = pickup;
        on_overlap_pickup(world, pickup, zox_tst_pickup_delay_user);
        // the delay must hold the item back on the very first overlap
        zox_tst_pickup_delay_immediate = zox_getv(pickup, PickedUp) != pickup_state_none;
    }
    zox_tst_pickup_delay_frames++;
    if (zox_valid(zox_tst_pickup_delay_item)) {
        // keep trying so the pickup happens as soon as the delay passes
        on_overlap_pickup(world, zox_tst_pickup_delay_item, zox_tst_pickup_delay_user);
    }
    zox_tst_progress(zox_tst_pickup_delay_frames);
    const int quantity = zox_tst_pickup_delay_quantity(world);
    if (quantity) {
        return 1;
    }
    zox_tst_waiting = "the pickup delay to pass";
    return 0;
}

static void zox_tst_pickup_delay_check(ecs* world) {
    zox_tst_check(!zox_tst_pickup_delay_immediate,
        "the item was picked up on the first overlap, before its delay passed");
    zox_tst_check(zox_tst_pickup_delay_quantity(world) == 3,
        "the delayed pickup added [%i] items, expected 3", zox_tst_pickup_delay_quantity(world));
}

void zox_tsts_pickup_delay(ecs* world) {
    (void) world;
    zox_tst_add("pickup_delay", zox_tst_pickup_delay_ready, zox_tst_pickup_delay_check, 10);
}
