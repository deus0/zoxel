// tool: dungeon_view (bsh/tools/view_dungeon.sh), a real dungeon in the player's game, to look at: no checks (the
//  dungeon's voxels are tst dungeon_chunks' and dungeon_chunk_states', its graph dungeon_layouts')
//  - the player's game; once its terrain settles, the nearest dungeon with a shaft (its regions' Dungeon children)
//  - the player dropped into the shaft's top, a block over the ground; waits for it to land and its terrain to settle
//  - captures dungeon_view.png, the player's view from where it landed; then walks to its first chest (two blocks in
//    front of it, facing it) and captures dungeon_chest.png
//  - logs what it found: the shaft and entrance room, where the player landed, the solid voxels in the room and shaft,
//    the floor blocks not the wall block (read from the terrain's chunks)
static byte zox_tst_dview_stage = 0;
static int zox_tst_dview_calm = 0;
static DungeonBox zox_tst_dview_room, zox_tst_dview_shaft;
static entity zox_tst_dview_dungeon;
static double zox_tst_dview_time = 0;

static void zox_tst_dview_log_room(ecs* world);

static inline byte zox_tst_dview_settled(ecs* world, entity terrain) {
    const int busy = zox_tst_terrain_busy(world, terrain);
    zox_tst_dview_calm = busy ? 0 : zox_tst_dview_calm + 1;
    zox_tst_progress(zox_tst_dview_stage * 100000 + busy);
    return zox_tst_dview_calm >= 3;
}

// the nearest dungeon to a column with a shaft: its entrance room and shaft, 0 if none
static byte zox_tst_dview_find(ecs* world, entity terrain, int2 near_to) {
    byte found = 0;
    int best = INT_MAX;
    entity regions[zox_children_capacity];
    const uint regions_count = zox_get_children_by_id(world, terrain, regions, zox_children_capacity, zox_id(Region));
    for (uint r = 0; r < regions_count; r++) {
        entity dungeons[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, regions[r], dungeons, zox_children_capacity, zox_id(Dungeon));
        for (uint d = 0; d < count; d++) {
            const entity shaft = zox_get_child_by_id(world, dungeons[d], zox_id(DungeonShaft));
            const entity room = zox_get_child_by_id(world, dungeons[d], zox_id(DungeonEntrance));
            if (!zox_valid(shaft) || !zox_valid(room)) {
                continue;
            }
            const int3 at = zox_getv(shaft, BlockPosition);
            const int distance = abs(at.x - near_to.x) + abs(at.z - near_to.y);
            if (distance < best) {
                best = distance;
                zox_tst_dview_dungeon = dungeons[d];
                zox_tst_dview_shaft = (DungeonBox) { at, zox_getv(shaft, BlockSize) };
                zox_tst_dview_room = (DungeonBox) { zox_getv(room, BlockPosition), zox_getv(room, BlockSize) };
                found = 1;
            }
        }
    }
    return found;
}

byte zox_tst_dungeon_view_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float block = zox_getv(terrain, BlockScale);
    if (zox_tst_dview_stage == 0) {
        zox_tst_waiting = "the terrain settled round the player";
        if (!zox_tst_dview_settled(world, terrain)) {
            return 0;
        }
        const float3 p = zox_getv(character, Position3D);
        if (!zox_tst_dview_find(world, terrain, (int2) { (int) (p.x / block), (int) (p.z / block) })) {
            zox_log("[tst] dungeon_view: no dungeon with a shaft in the player's regions");
            return 1;
        }
        const int3 top = dungeon_box_max(&zox_tst_dview_shaft);
        zox_log("[tst] dungeon_view: shaft at [%i %i %i] to [%i], entrance room at [%i %i %i] size [%i %i %i]",
            zox_tst_dview_shaft.min.x, zox_tst_dview_shaft.min.y, zox_tst_dview_shaft.min.z, top.y,
            zox_tst_dview_room.min.x, zox_tst_dview_room.min.y, zox_tst_dview_room.min.z,
            zox_tst_dview_room.size.x, zox_tst_dview_room.size.y, zox_tst_dview_room.size.z);
        // into the shaft's middle, a block over its top
        zox_setv(character, Position3D, ((float3) { (zox_tst_dview_shaft.min.x + 1) * block, (top.y + 1) * block,
            (zox_tst_dview_shaft.min.z + 1) * block }));
        if (zox_has(character, Velocity3D)) {
            zox_setv(character, Velocity3D, float3_zero);
        }
        zox_tst_dview_stage = 1;
        zox_tst_dview_calm = 0;
        zox_tst_dview_time = zox_current_time;
        return 0;
    }
    if (zox_tst_dview_stage == 1) {
        zox_tst_waiting = "the player landed and the terrain settled round the dungeon";
        if (!zox_tst_dview_settled(world, terrain) || !zox_tst_player_spawn_standing(world, character) ||
            zox_current_time - zox_tst_dview_time < 2) {
            return 0;
        }
        zox_tst_ui_capture("dungeon_view.png");
        zox_tst_dview_stage = 2;
        return 0;
    }
    if (zox_tst_dview_stage == 2) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_dview_log_room(world);
        // to the first chest: on the floor in front of it, looking at it
        const entity chest = zox_get_child_by_id(world, zox_tst_dview_dungeon, zox_id(DungeonChest));
        if (!zox_valid(chest)) {
            return 1;
        }
        const int3 at = zox_getv(chest, BlockPosition);
        const int3 facing = block_direction_offset(zox_getv(chest, DungeonChest), (int3) { 0, 0, 1 });
        const int3 stand = int3_add(at, int3_scale(facing, 2));
        zox_setv(character, Position3D, ((float3) { (stand.x + 0.5f) * block, (stand.y + 1) * block, (stand.z + 0.5f) * block }));
        zox_setv(character, Rotation3D, camera_look_at(float3_zero, (float3) { -facing.x, 0, -facing.z }));
        if (zox_has(character, Velocity3D)) {
            zox_setv(character, Velocity3D, float3_zero);
        }
        zox_tst_dview_stage = 3;
        zox_tst_dview_calm = 0;
        zox_tst_dview_time = zox_current_time;
        return 0;
    }
    if (zox_tst_dview_stage == 3) {
        zox_tst_waiting = "the player beside the chest and the terrain settled round it";
        if (!zox_tst_dview_settled(world, terrain) || !zox_tst_player_spawn_standing(world, character) ||
            zox_current_time - zox_tst_dview_time < 2) {
            return zox_current_time - zox_tst_dview_time > 60;
        }
        zox_tst_ui_capture("dungeon_chest.png");
        zox_tst_dview_stage = 4;
        return 0;
    }
    return !zox_screenshot_request[0];
}

// what the landing found: the room's and shaft's voxels, the floor's blocks, the monsters in its zone
static void zox_tst_dview_log_room(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    const entity wall = zox_get_child_by_id(world, realm, zox_id(BlockDungeonBricks));
    const int wall_id = zox_valid(wall) ? zox_getv(wall, BlockIndex) : -2;
    const float block = zox_getv(terrain, BlockScale);
    const float3 p = zox_getv(character, Position3D);
    const int3 at = real_position_to_block_position(p, block);
    const DungeonBox* room = &zox_tst_dview_room;
    const int3 room_max = dungeon_box_max(room);
    const byte in_room = at.x >= room->min.x && at.x <= room_max.x && at.z >= room->min.z && at.z <= room_max.z &&
        at.y >= room->min.y && at.y <= room_max.y;
    zox_log("[tst] dungeon_view: the player landed at block [%i %i %i], %s", at.x, at.y, at.z,
        in_room ? "in the entrance room" : "outside the entrance room");
    int solid_inside = 0, unloaded = 0, not_wall = 0, floor_blocks = 0;
    const DungeonBox* insides[2] = { room, &zox_tst_dview_shaft };
    for (byte b = 0; b < 2; b++) {
        const int3 max = dungeon_box_max(insides[b]);
        for (int x = insides[b]->min.x; x <= max.x; x++) for (int y = insides[b]->min.y; y <= max.y; y++)
        for (int z = insides[b]->min.z; z <= max.z; z++) {
            const int v = terrain_voxel_at(world, terrain, (int3) { x, y, z });
            unloaded += v < 0;
            solid_inside += v > 0;
        }
    }
    for (int x = room->min.x; x <= room_max.x; x++) for (int z = room->min.z; z <= room_max.z; z++) {
        const int v = terrain_voxel_at(world, terrain, (int3) { x, room->min.y - 1, z });
        not_wall += v != wall_id;
        floor_blocks++;
    }
    zox_log("[tst] dungeon_view: [%i] solid voxels inside, [%i] unloaded, [%i] of [%i] floor blocks not the wall block [%i]",
        solid_inside, unloaded, not_wall, floor_blocks, wall_id);
    int monster_rooms = 0, monsters = 0;
    entity found[zox_children_capacity];
    monster_rooms = zox_get_children_by_id(world, zox_tst_dview_dungeon, found, zox_children_capacity, zox_id(DungeonMonsters));
    const int2 center = zox_getv(zox_tst_dview_dungeon, BlockPosition2);
    const byte2 zone = zox_getv(zox_tst_dview_dungeon, ZoneSize);
    ecs_query_t* q = ecs_query(world, { .terms = { { zox_id(Monster) }, { zox_id(Position3D) } } });
    ecs_iter_t qi = ecs_query_iter(world, q);
    while (ecs_query_next(&qi)) {
        for (int i = 0; i < qi.count; i++) {
            const int3 b = real_position_to_block_position(zox_getv(qi.entities[i], Position3D), block);
            monsters += abs(b.x - center.x) <= zone.x / 2 && abs(b.z - center.y) <= zone.y / 2 && b.y < room_max.y + 8;
        }
    }
    ecs_query_fini(q);
    zox_log("[tst] dungeon_view: monster rooms [%i], monsters in its zone [%i]", monster_rooms, monsters);
}

void zox_tst_dungeon_view_check(ecs* world) {
    if (!zox_tst_dview_stage) {
        return;     // nothing found
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    // its chests in the terrain (the chest block, its direction in its block data), the player beside the first
    const entity chest_block = zox_get_child_by_id(world, realm, zox_id(BlockChest));
    const int chest_id = zox_valid(chest_block) ? zox_getv(chest_block, BlockIndex) : -2;
    int chests = 0, chests_placed = 0, chests_unloaded = 0;
    entity found[zox_children_capacity];
    const uint found_count = zox_get_children_by_id(world, zox_tst_dview_dungeon, found, zox_children_capacity, zox_id(DungeonChest));
    for (uint i = 0; i < found_count; i++) {
        const int3 at = zox_getv(found[i], BlockPosition);
        const int v = terrain_voxel_at(world, terrain, at);
        chests++;
        chests_placed += v == chest_id;
        chests_unloaded += v < 0;
        zox_log("[tst] dungeon_view: chest at [%i %i %i] direction [%i]: voxel [%i]", at.x, at.y, at.z,
            zox_getv(found[i], DungeonChest), v);
    }
    zox_log("[tst] dungeon_view: chests [%i] placed [%i] unloaded [%i] (block [%i])", chests, chests_placed, chests_unloaded, chest_id);
}

void zox_tsts_zoxel_dungeons(ecs* world) {
    (void) world;
    zox_tst_add("dungeon_view", zox_tst_dungeon_view_ready, zox_tst_dungeon_view_check, 180);
    zox_tst_set_tool("dungeon_view");   // bsh/tools/view_dungeon.sh
}
