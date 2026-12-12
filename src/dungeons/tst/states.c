// tst: dungeon_chunk_states, chunks carving their region's dungeons as they generate (dungeon_chunk_system)
//  - bare entities: a realm with a dungeon wall block, its terrain (16 block chunks), a region (no Region tag: no
//      region system takes it) holding one dungeon and its layout, a tunk linked to the region; chunks all stone
//      under the terrain, each linked to the tunk
//  - A: the entrance's chunk at full detail, L: the same at a lod (8 voxels a side), F: a chunk far from the
//      dungeon, all at GenerateChunk dungeons
//  - while the region is still generating: A waits, nothing carved (its rooms might not all be in)
//  - once it's done: A and L carved as the layout says at their detail (dungeon_voxel_at), on to their light; F on
//      to its light untouched
//  - A unloaded (deleted) and generated again: the same voxels
//  - the player's edit kept through the save lifecycle: A's regenerated chunk edited (block 9 in its entrance room's
//      air), saved by chunk3_save_system (Saver Edited ChunkUpdate) into the realm's folder; S, a new chunk at its
//      position at GenerateChunk dungeons, loaded by chunk3_load_system (Saver Initialize): Loaded, past dungeons,
//      its voxels the saved ones, the edit kept (carved again, the edit would be air)
#define zox_tst_dcs_wall 7
#define zox_tst_dcs_edit 9
static entity zox_tst_dcs_region, zox_tst_dcs_terrain, zox_tst_dcs_tunk;
static entity zox_tst_dcs_realm, zox_tst_dcs_a, zox_tst_dcs_l, zox_tst_dcs_f, zox_tst_dcs_s, zox_tst_dcs_a2;
static DungeonLayout zox_tst_dcs_layout;
static int3 zox_tst_dcs_chunk, zox_tst_dcs_edit_at;
static int zox_tst_dcs_frames, zox_tst_dcs_a_wrong = -1, zox_tst_dcs_a_carved, zox_tst_dcs_a2_wrong = -1, zox_tst_dcs_a2_carved;
static char zox_tst_dcs_file[256];

static inline byte zox_tst_dcs_state(ecs* world, entity chunk) {
    return zox_valid(chunk) && zox_has(chunk, GenerateChunk) ? zox_getv(chunk, GenerateChunk) : 0;
}

static entity zox_tst_dcs_spawn_chunk(ecs* world, int3 position, byte depth, byte state) {
    const entity e = zox_new();
    zox_add(e, TerrainChunk);
    zox_set_parent(world, e, zox_tst_dcs_terrain);
    zox_setv(e, NodeDepth, depth);
    zox_setv(e, ChunkPosition, position);
    zox_setv(e, GenerateChunk, state);
    zox_add(e, VoxelNodeLock);
    zox_add(e, VoxelNode);
    VoxelNode* node = zox_getm(e, VoxelNode);
    octree_create(node, sizeof(VoxelNode), 1);
    zox_set_link(world, e, TunkLink, zox_tst_dcs_tunk);
    return e;
}

// a chunk's voxels unlike its layout's at its detail, carved counts its air
static int zox_tst_dcs_wrong(ecs* world, entity chunk, int* carved) {
    DungeonBox boxes[dungeon_rooms_max + dungeon_corridors_max];
    const int count = dungeon_layout_boxes(&zox_tst_dcs_layout, boxes);
    const byte depth = zox_getv(chunk, NodeDepth);
    const byte length = octree_size(depth);
    const int blocks = octree_size(4 - depth);
    const int3 low = int3_scale(zox_getv(chunk, ChunkPosition), 16);
    const VoxelNode* node = zox_get(chunk, VoxelNode);
    int wrong = 0;
    *carved = 0;
    byte3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const int3 v_low = int3_add(low, int3_scale(byte3_to_int3(p), blocks));
        const byte voxel = dungeon_voxel_at(boxes, count, v_low, int3_add(v_low, int3_single(blocks - 1)));
        const byte expected = voxel == dungeon_voxel_air ? 0 : voxel == dungeon_voxel_wall ? zox_tst_dcs_wall : 1;
        const byte value = getv_VoxelNode(node, depth, p);
        wrong += value != expected;
        *carved += !value;
    }
    return wrong;
}

byte zox_tst_dungeon_chunk_states_ready(ecs* world) {
    if (!zox_tst_dcs_region) {
        const entity realm = zox_tst_dcs_realm = zox_new();
        // its saves' folder, no chunk file left from a run before
        char folder[256];
        snprintf(folder, sizeof(folder), "%s", zox_tst_path("dungeon_saves"));
        create_new_directory(folder);
        set_FolderPath(world, realm, folder);
        const entity wall = zox_new();
        zox_add(wall, BlockDungeonBricks);
        zox_setv(wall, BlockIndex, zox_tst_dcs_wall);
        zox_set_parent(world, wall, realm);
        zox_tst_dcs_terrain = zox_new();
        zox_set_parent(world, zox_tst_dcs_terrain, realm);
        zox_set_link(world, zox_tst_dcs_terrain, RealmLink, realm);     // the load's way to its folder (save's: parent)
        zox_setv(zox_tst_dcs_terrain, NodeDepth, 4);
        zox_tst_dcs_region = zox_new();
        zox_setv(zox_tst_dcs_region, GenerateRegion, zox_generate_region_dungeons);   // still generating
        const int2 center = { -70, 45 };
        const byte2 zone = { 90, 80 };
        const lint seed = 2468;
        dungeon_layout(&zox_tst_dcs_layout, seed, center, zone, -3);
        const entity dungeon = spawn_dungeon(world, prefab_dungeon, zox_tst_dcs_region, seed, center, zone);
        spawn_dungeon_layout(world, dungeon, &zox_tst_dcs_layout);
        zox_tst_dcs_tunk = zox_new();
        zox_set_link(world, zox_tst_dcs_tunk, RegionLink, zox_tst_dcs_region);
        const DungeonBox* entrance = &zox_tst_dcs_layout.rooms[0];
        zox_tst_dcs_chunk = (int3) { floor_div(entrance->min.x, 16), floor_div(entrance->min.y, 16), floor_div(entrance->min.z, 16) };
        zox_tst_dcs_a = zox_tst_dcs_spawn_chunk(world, zox_tst_dcs_chunk, 4, zox_generate_terrain_dungeons);
        zox_tst_dcs_l = zox_tst_dcs_spawn_chunk(world, zox_tst_dcs_chunk, 3, zox_generate_terrain_dungeons);
        zox_tst_dcs_f = zox_tst_dcs_spawn_chunk(world, int3_add(zox_tst_dcs_chunk, (int3) { 12, 0, -12 }), 4, zox_generate_terrain_dungeons);
        zox_tst_dcs_edit_at = int3_sub(entrance->min, int3_scale(zox_tst_dcs_chunk, 16));
        char filename[128];
        get_chunk_filename(filename, zox_tst_dcs_chunk);
        char* path = join_path(folder, filename);
        snprintf(zox_tst_dcs_file, sizeof(zox_tst_dcs_file), "%s", path);
        free(path);
        remove(zox_tst_dcs_file);
        zox_tst_waiting = "frames while the region generates";
        return 0;
    }
    if (zox_getv(zox_tst_dcs_region, GenerateRegion)) {
        // a few frames still generating: A must wait
        if (++zox_tst_dcs_frames < 5) {
            return 0;
        }
        int carved;
        zox_tst_check(zox_tst_dcs_state(world, zox_tst_dcs_a) == zox_generate_terrain_dungeons,
            "A went on while its region was still generating");
        zox_tst_dcs_wrong(world, zox_tst_dcs_a, &carved);
        zox_tst_check(!carved, "A carved [%i] voxels while its region was still generating", carved);
        zox_setv(zox_tst_dcs_region, GenerateRegion, zox_generate_region_end);
        zox_tst_waiting = "A, L and F carved";
        return 0;
    }
    if (!zox_tst_dcs_a2) {
        if (zox_tst_dcs_state(world, zox_tst_dcs_a) == zox_generate_terrain_dungeons ||
            zox_tst_dcs_state(world, zox_tst_dcs_l) == zox_generate_terrain_dungeons ||
            zox_tst_dcs_state(world, zox_tst_dcs_f) == zox_generate_terrain_dungeons) {
            return 0;
        }
        // A as carved, then unloaded and generated again
        zox_tst_dcs_a_wrong = zox_tst_dcs_wrong(world, zox_tst_dcs_a, &zox_tst_dcs_a_carved);
        zox_delete(zox_tst_dcs_a);
        zox_tst_dcs_a2 = zox_tst_dcs_spawn_chunk(world, zox_tst_dcs_chunk, 4, zox_generate_terrain_dungeons);
        zox_tst_waiting = "A generated again";
        return 0;
    }
    if (!zox_tst_dcs_s) {
        if (zox_tst_dcs_state(world, zox_tst_dcs_a2) == zox_generate_terrain_dungeons) {
            return 0;
        }
        if (zox_tst_dcs_a2_wrong < 0) {
            // A again as carved, then the player's edit in its entrance room, saved as an edited chunk is
            zox_tst_dcs_a2_wrong = zox_tst_dcs_wrong(world, zox_tst_dcs_a2, &zox_tst_dcs_a2_carved);
            set_VoxelNode(zox_getm(zox_tst_dcs_a2, VoxelNode), 4, int3_to_byte3(zox_tst_dcs_edit_at), zox_tst_dcs_edit);
            zox_add(zox_tst_dcs_a2, BlockDatas);
            zox_add(zox_tst_dcs_a2, ActiveOctree);
            zox_add(zox_tst_dcs_a2, ChunkTextured);
            zox_add(zox_tst_dcs_a2, Saver);
            zox_add(zox_tst_dcs_a2, Edited);
            zox_add(zox_tst_dcs_a2, ChunkUpdate);
            zox_tst_dcs_frames = 0;
            zox_tst_waiting = "the edited chunk saved";
            return 0;
        }
        if (!file_exists(zox_tst_dcs_file)) {
            return ++zox_tst_dcs_frames > 300;
        }
        zox_remove(zox_tst_dcs_a2, Saver);     // saved once: no more writes while S loads
        // S: a new chunk where it was, as streaming spawns one, loaded from its file
        zox_tst_dcs_s = zox_tst_dcs_spawn_chunk(world, zox_tst_dcs_chunk, 4, zox_generate_terrain_dungeons);
        zox_add(zox_tst_dcs_s, BlockDatas);
        zox_add(zox_tst_dcs_s, ActiveOctree);
        zox_add(zox_tst_dcs_s, ChunkTextured);
        zox_add(zox_tst_dcs_s, Saver);
        zox_add(zox_tst_dcs_s, Initialize);
        zox_tst_waiting = "S loaded";
        return 0;
    }
    return zox_tst_dcs_state(world, zox_tst_dcs_s) != zox_generate_terrain_dungeons;
}

void zox_tst_dungeon_chunk_states_check(ecs* world) {
    int carved_l, carved_f;
    const int wrong_l = zox_tst_dcs_wrong(world, zox_tst_dcs_l, &carved_l);
    const int wrong_a2 = zox_tst_dcs_a2_wrong, carved_a2 = zox_tst_dcs_a2_carved;   // before its edit
    const int wrong_f = zox_tst_dcs_wrong(world, zox_tst_dcs_f, &carved_f);
    zox_log("[tst] [metric] dungeon_chunk_states carved A [%i] voxels, L [%i] at a lod, F [%i]", zox_tst_dcs_a_carved, carved_l, carved_f);
    zox_tst_check(!zox_tst_dcs_a_wrong && zox_tst_dcs_a_carved, "A has [%i] voxels unlike its layout, [%i] carved", zox_tst_dcs_a_wrong, zox_tst_dcs_a_carved);
    zox_tst_check(!wrong_l && carved_l, "L, at a lod, has [%i] voxels unlike its layout, [%i] carved", wrong_l, carved_l);
    zox_tst_check(!wrong_f && !carved_f, "F, far from the dungeon, changed: [%i] voxels not stone", wrong_f + carved_f);
    zox_tst_check(!wrong_a2 && carved_a2 == zox_tst_dcs_a_carved, "A generated again differs: [%i] wrong, [%i] carved, was [%i]",
        wrong_a2, carved_a2, zox_tst_dcs_a_carved);
    // the saved chunk: loaded, its voxels the saved ones (the edit and the carving), not carved again
    zox_tst_check(zox_tst_dcs_s && file_exists(zox_tst_dcs_file), "the edited chunk was never saved to [%s]", zox_tst_dcs_file);
    if (!zox_tst_dcs_s) {
        return;
    }
    zox_tst_check(zox_has(zox_tst_dcs_s, Loaded), "S wasn't loaded from its save");
    zox_tst_check(zox_tst_dcs_state(world, zox_tst_dcs_s) == zox_generate_terrain_sunlight, "S's state [%i], not sunlight",
        zox_tst_dcs_state(world, zox_tst_dcs_s));
    const VoxelNode* saved = zox_get(zox_tst_dcs_a2, VoxelNode);
    const VoxelNode* loaded = zox_get(zox_tst_dcs_s, VoxelNode);
    int differ = 0;
    byte3 p;
    for (p.x = 0; p.x < 16; p.x++) for (p.y = 0; p.y < 16; p.y++) for (p.z = 0; p.z < 16; p.z++) {
        differ += getv_VoxelNode(saved, 4, p) != getv_VoxelNode(loaded, 4, p);
    }
    const byte edit = getv_VoxelNode(loaded, 4, int3_to_byte3(zox_tst_dcs_edit_at));
    zox_tst_check(edit == zox_tst_dcs_edit && !differ, "S isn't as saved: its edit [%i], [%i] voxels differ", edit, differ);
    remove(zox_tst_dcs_file);
}
