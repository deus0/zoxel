// tst: doorway_open, a character walks through an open door (characters/tst/doorway.c's doorway, a door in it)
//  - the doorway's wall built, a door placed in its gap (8, 4, 7), opened (door_toggle) and swung open before the walk
//  - the open door lets it through (open, its panel has no collider: doors/sys/swing.c): past the wall
//  - run: bash bsh/tst.sh doorway_open
byte zox_tst_doorway_open_stage = 0;
entity zox_tst_doorway_open_vode = 0;

// the door placed in the doorway, opened, swung open: 1 once it's open
static byte zox_tst_doorway_open_door(ecs* world, entity chunk) {
    const entity terrain = zox_tst_world_terrain;
    const entity realm = zox_tst_world_realm;
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 c = zox_getv(chunk, ChunkPosition);
    const int3 base = { c.x * length + 8, c.y * length + 4, c.z * length + 7 };
    if (zox_tst_doorway_open_stage == 0) {
        const byte door = zox_getv(zox_tst_fplace_block(world, realm, zox_id(BlockDoor)), BlockIndex);
        zox_tst_check(zox_tst_place_supported(world, terrain, realm, base, door, 1), "the door wasn't placed");
        zox_tst_doorway_open_stage = 1;
        return 0;
    }
    if (zox_tst_doorway_open_stage == 1) {
        zox_tst_waiting = "the door's block vox";
        const entity vode = terrain_vode_at(world, terrain, base);
        if (!zox_valid(vode) || !zox_has(vode, DoorOpen)) {
            return 0;
        }
        zox_tst_check(door_toggle(world, terrain, realm, base), "the door didn't open");
        zox_tst_doorway_open_vode = vode;
        zox_tst_doorway_open_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the door swinging open";
    return zox_getv(zox_tst_doorway_open_vode, DoorSwing) >= 1;
}

byte zox_tst_doorway_open_ready(ecs* world) {
    // the wall first (doorway's stages 0 and 1), then the door, then its walk
    if (zox_tst_doorway_stage < 2 || zox_tst_doorway_open_stage == 3) {
        return zox_tst_doorway_ready(world);
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (chunk && zox_tst_doorway_open_door(world, chunk)) {
        zox_tst_doorway_open_stage = 3;
    }
    return 0;
}

void zox_tst_doorway_open_check(ecs* world) {
    zox_tst_check(zox_tst_doorway_open_stage == 3, "the door never opened (stage [%i])", zox_tst_doorway_open_stage);
    zox_tst_doorway_check(world);
}
