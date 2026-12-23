// tst: pickup_taken, a pickup successfully taken tells its taker: one PickupTaken edge per pickup,
//  the taker's PickupItemLink reads the item taken; the owner removes the tag at the merge, so
//  taking again fires again
//  - a picker with an inventory takes one pickup: its observer counts the edges, the link is the item
//  - run: bash bsh/tst.sh pickup_taken
static entity zox_tst_ptk_user, zox_tst_ptk_base;
static int zox_tst_ptk_taken, zox_tst_ptk_frames;

// counts each PickupTaken edge (the owner removes the tag at the merge, a later zox_has would miss it)
static void zox_tst_ptk_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_tst_ptk_taken++;
    }
}

static byte zox_tst_ptk_ready(ecs* world) {
    zox_delta_time_override = 1.0 / 60.0;
    zox_delta_time_override_count = 2;
    if (!zox_tst_ptk_frames) {
        zox_tst_ptk_user = zox_new();
        zox_add(zox_tst_ptk_user, PickUpperer);
        zox_setv(zox_tst_ptk_user, Position3D, float3_zero);
        const entity inventory = spawn_slots(world, zox_tst_ptk_user, 2);
        zox_add(inventory, Inventory);
        zox_tst_ptk_base = zox_new();
        zox_add(zox_tst_ptk_base, Item);
        zox_setv(zox_tst_ptk_base, Quantity, 1);
        zox_make_prefab(zox_tst_ptk_base);
        const entity pickup = zox_new();
        zox_add(pickup, Pickup);
        const float3 pickup_position = { 1, 0, 0 };
        zox_setv(pickup, Position3D, pickup_position);
        zox_setv(pickup, Quantity, 1);
        zox_setv(pickup, PickedUp, pickup_state_none);
        zox_link(world, pickup, ItemLink, zox_tst_ptk_base);
        on_overlap_pickup(world, pickup, zox_tst_ptk_user);
    }
    zox_tst_ptk_frames++;
    zox_tst_progress(zox_tst_ptk_frames);
    if (zox_tst_ptk_taken) {
        return 1;
    }
    zox_tst_waiting = "the pickup to be taken";
    return 0;
}

static void zox_tst_ptk_check(ecs* world) {
    zox_tst_check(zox_tst_ptk_taken == 1, "taking a pickup fired [%i] PickupTaken edges, expected 1", zox_tst_ptk_taken);
    zox_tst_check(zox_get_link(world, zox_tst_ptk_user, PickupItemLink) == zox_tst_ptk_base,
        "the taker's PickupItemLink does not read the item taken");
}

void zox_tsts_pickup_taken(ecs* world) {
    (void) world;
    zox_on_add(zox_tst_ptk_event, [none] pickups.PickupTaken);
    zox_tst_add("pickup_taken", zox_tst_ptk_ready, zox_tst_ptk_check, 10);
}