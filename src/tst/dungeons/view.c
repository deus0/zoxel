// Captures a real dungeon from its entrance looking up the stairs, or after dropping down its shaft.
// A second capture shows its first chest when present.
static byte zox_tst_dview_stage = 0;
static int zox_tst_dview_calm = 0;
static DungeonBox zox_tst_dview_room, zox_tst_dview_exit;
static entity zox_tst_dview_dungeon;
static byte zox_tst_dview_stairs;
static double zox_tst_dview_time = 0;

static void zox_tst_dview_log_room(ecs* world);

static void zox_tst_dview_face(ecs* world, entity character, int x, int z) {
    const float sign = is_camera_positive_z ? 1 : -1;
    const float yaw = atan2f(sign * x, sign * z);
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, yaw));
    if (zox_has(character, FaceDirection)) {
        zox_setv(character, FaceDirection, ((float3) { x, 0, z }));
    }
}

static inline byte zox_tst_dview_settled(ecs* world, entity terrain) {
    const int busy = zox_tst_terrain_busy(world, terrain);
    zox_tst_dview_calm = busy ? 0 : zox_tst_dview_calm + 1;
    zox_tst_progress(zox_tst_dview_stage * 100000 + busy);
    return zox_tst_dview_calm >= 3;
}

// Prefer stairs for the capture, then take the nearest exit of that kind.
static byte zox_tst_dview_find(ecs* world, entity terrain, int2 near_to) {
    byte found = 0;
    int best = INT_MAX;
    entity regions[zox_children_capacity];
    const uint regions_count = zox_get_children_by_id(world, terrain, regions, zox_children_capacity, zox_id(Region));
    for (uint r = 0; r < regions_count; r++) {
        entity dungeons[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, regions[r], dungeons, zox_children_capacity, zox_id(Dungeon));
        for (uint d = 0; d < count; d++) {
            const entity landing = zox_get_child_by_id(world, dungeons[d], zox_id(DungeonStairLanding));
            const byte stairs = zox_valid(landing);
            const entity exit = stairs ? landing : zox_get_child_by_id(world, dungeons[d], zox_id(DungeonShaft));
            const entity room = zox_get_child_by_id(world, dungeons[d], zox_id(DungeonEntrance));
            if (!zox_valid(exit) || !zox_valid(room)) {
                continue;
            }
            const int3 at = zox_getv(exit, BlockPosition);
            const int distance = abs(at.x - near_to.x) + abs(at.z - near_to.y);
            if (!found || stairs > zox_tst_dview_stairs || (stairs == zox_tst_dview_stairs && distance < best)) {
                zox_tst_dview_stairs = stairs;
                best = distance;
                zox_tst_dview_dungeon = dungeons[d];
                zox_tst_dview_exit = (DungeonBox) { at, zox_getv(exit, BlockSize) };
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
        const int3 near = real_position_to_block_position(p, block);
        if (!zox_tst_dview_find(world, terrain, (int2) { near.x, near.z })) {
            zox_tst_check(0, "no dungeon with a surface exit in the player's regions");
            return 1;
        }
        const DungeonBox* exit = &zox_tst_dview_exit;
        const DungeonBox* room = &zox_tst_dview_room;
        const int3 top = dungeon_box_max(exit);
        const float x = exit->min.x + exit->size.x * 0.5f;
        const float z = exit->min.z + exit->size.z * 0.5f;
        zox_log("[tst] dungeon_view: %s at [%i %i %i], entrance room at [%i %i %i] size [%i %i %i]",
            zox_tst_dview_stairs ? "stair landing" : "shaft", exit->min.x, exit->min.y, exit->min.z,
            room->min.x, room->min.y, room->min.z, room->size.x, room->size.y, room->size.z);
        if (zox_tst_dview_stairs) {
            const int3 room_max = dungeon_box_max(room);
            const int dx = (exit->min.x > room_max.x) - (top.x < room->min.x);
            const int dz = (exit->min.z > room_max.z) - (top.z < room->min.z);
            zox_setv(character, Position3D, ((float3) { (x - 2 * dx) * block, (exit->min.y + 1) * block,
                (z - 2 * dz) * block }));
            zox_tst_dview_face(world, character, dx, dz);
        } else {
            zox_setv(character, Position3D, ((float3) { x * block, (top.y + 1) * block, z * block }));
        }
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
        if (zox_tst_dview_stairs) {
            zox_tst_head_camera_pitch(world, get_skeleton(world, character), 0.25f);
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
        zox_tst_dview_face(world, character, -facing.x, -facing.z);
        zox_tst_head_camera_pitch(world, get_skeleton(world, character), -0.2f);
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

// The entrance and exit voxels, the floor blocks, and monsters in the dungeon's zone.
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
    zox_log("[tst] dungeon_view: the player stood at block [%i %i %i], %s", at.x, at.y, at.z,
        in_room ? "in the entrance room" : "outside the entrance room");
    int solid_inside = 0, unloaded = 0, not_wall = 0, floor_blocks = 0;
    const DungeonBox* insides[2] = { room, &zox_tst_dview_exit };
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
