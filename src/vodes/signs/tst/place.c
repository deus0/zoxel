// tst: sign_place, a sign's item placed by its user's aim (items' item_place_plan), in an air chunk (air_chunk.c, no player)
//  - down on the ground: the standing sign, its front to its placer; at a block's side: the hung one, its front out from
//    it; up at a block: neither
//  - its words after its turn (block_data.c): kept as a second sign goes in beside it, saved and loaded with its chunk,
//    gone as it's dug; the ground dug from under the standing one takes it, the wall from behind the hung one doesn't
//  - run: bash bsh/tst.sh sign_place
typedef struct {
    const char* name;
    float3 eye;         // the user, local to the chunk, in blocks
    float3 aim;
    int3 at;            // the cell it goes in
    byte block;         // 0 none, 1 the standing sign, 2 the hung one
    float3 front;
} ZoxTstSignPlace;

// its user looks +z
#define zox_tst_splace_count 4
const ZoxTstSignPlace zox_tst_splaces[zox_tst_splace_count] = {
    { "on the ground", { 2.5f, 6.5f, 4.5f }, { 2.5f, 2, 4.5f }, { 2, 4, 4 }, 1, { 0, 0, -1 } },
    { "on a side", { 5.5f, 4.5f, 8.5f }, { 12, 4.5f, 8.5f }, { 8, 4, 8 }, 2, { -1, 0, 0 } },
    { "beside it", { 5.5f, 4.5f, 9.5f }, { 12, 4.5f, 9.5f }, { 8, 4, 9 }, 2, { -1, 0, 0 } },
    { "under a ceiling", { 12.5f, 4.5f, 4.5f }, { 12.5f, 12, 4.5f }, { 12, 6, 4 }, 0 },
};
#define zox_tst_splace_words "The Old Mill\nby Orla"

static inline int3 zox_tst_splace_block(ecs* world, entity chunk, int3 local) {
    return int3_add(int3_scale(zox_getv(chunk, ChunkPosition), octree_size(zox_getv(chunk, NodeDepth))), local);
}

static inline byte3 zox_tst_splace_local(byte i) {
    const int3 at = zox_tst_splaces[i].at;
    return (byte3) { at.x, at.y, at.z };
}

// a voxel set through its chunk's queue, as an edit is
static inline void zox_tst_splace_queue(ecs* world, entity chunk, byte3 at, byte value) {
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = value, .position = at });
}

static inline void zox_tst_splace_aim(ecs* world, zox_tst_sign* s, entity chunk) {
    const ZoxTstSignPlace* p = &zox_tst_splaces[s->index];
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    const float3 origin = int3_to_float3(zox_tst_splace_block(world, chunk, int3_zero));
    zox_setv(s->user, Position3D, float3_scale(float3_add(origin, p->eye), scale));
    zox_setv(s->user, RaycastAim, float3_scale(float3_add(origin, p->aim), scale));
}

static inline void zox_tst_splace_build(ecs* world, zox_tst_sign* s, entity chunk) {
    const byte ground = zox_tst_ground_voxel(world, zox_tst_world_realm);
    const byte3 blocks[] = { { 2, 3, 4 }, { 9, 4, 8 }, { 9, 4, 9 }, { 12, 7, 4 } };
    for (byte i = 0; i < 4; i++) {
        zox_tst_splace_queue(world, chunk, blocks[i], ground);
    }
    const entity item = zox_new();
    zox_set(item, Quantity, { 99 });
    zox_set_link(world, item, BlockLink, zox_tst_air_block(world, zox_id(BlockSign)));
    s->item = item;
    const entity user = zox_new();
    zox_add(user, Character);
    zox_set(user, RaycastRange, { 8 * zox_getv(zox_tst_world_terrain, BlockScale) });
    zox_add(user, RaycastVoxelData);
    zox_set(user, RaycastType, { zox_raycast_type_place });
    zox_set(user, ActiveAction, { item });
    zox_set(user, Rotation3D, { quaternion_identity });
    zox_set(user, Position3D, { float3_zero });
    zox_set(user, RaycastAim, { float3_down });
    zox_set_link(world, user, TerrainLink, zox_tst_world_terrain);
    s->user = user;
}


static inline void zox_tst_splace_check_words(const BlockDatas* datas, const char* when) {
    char words[block_data_words_max + 1];
    get_block_data_words(datas, zox_tst_splace_local(1), words, sizeof(words));
    zox_tst_check(!strcmp(words, zox_tst_splace_words), "the hung sign's words are [%s] %s", words, when);
}

// each placed as its aim should have it
static inline void zox_tst_splace_check_placed(ecs* world, entity chunk) {
    const byte signs[3] = { 0, zox_getv(zox_tst_air_block(world, zox_id(BlockSign)), BlockIndex),
        zox_getv(zox_tst_air_block(world, zox_id(BlockSignMounted)), BlockIndex) };
    for (byte i = 0; i < zox_tst_splace_count; i++) {
        const ZoxTstSignPlace* p = &zox_tst_splaces[i];
        const byte value = getv_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), zox_tst_splace_local(i));
        zox_tst_check(value == signs[p->block], "[%s] holds [%i], not [%i]", p->name, value, signs[p->block]);
        if (p->block) {
            const byte data = get_block_data(zox_get(chunk, BlockDatas), zox_tst_splace_local(i));
            const float3 front = float4_rotate_float3(block_direction_rotation(block_data_direction(data)), float3_forward);
            zox_tst_check(data && float3_distance(front, p->front) < 0.01f, "[%s] fronts [%.1f %.1f %.1f], data [%i]", p->name,
                front.x, front.y, front.z, data);
        }
    }
}

// its chunk's file, as chunk3_save_system writes it, read back
static inline void zox_tst_splace_check_file(ecs* world, entity chunk) {
    char filename[128];
    get_chunk_filename(filename, zox_getv(chunk, ChunkPosition));
    char* path = join_path(zox_get(zox_tst_world_realm, FolderPath)->value, filename);
    FILE* file = fopen(path, "wb");
    if (file) {
        save_voxel_node(file, zox_get(chunk, VoxelNode));
        save_block_datas(file, zox_get(chunk, BlockDatas));
        fclose(file);
    }
    free(path);
    VoxelNode voxels = { 0 };
    BlockDatas datas = { 0 };
    ActiveOctree actives = { 0 };
    zox_tst_check(load_chunk(world, zox_tst_world_realm, zox_getv(chunk, ChunkPosition), &voxels, &datas, &actives), "no chunk file");
    zox_tst_splace_check_words(&datas, "loaded");
    collapse_ActiveOctree(&actives);
    close_VoxelNode(&voxels);
    free(datas.value);
}

byte zox_tst_sign_place_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    zox_tst_sign* s = zox_tst_sign_state(world, zox_tst_world_realm);
    if (!s) {
        return 0;
    }
    if (s->stage == 0) {
        zox_tst_splace_build(world, s, chunk);
        zox_tst_splace_aim(world, s, chunk);
        zox_tst_sign_next(s, 1);
        return 0;
    }
    if (s->frames < 20) {
        return 0;   // its blocks, its aim, its edits in
    }
    if (s->stage == 1) {
        // each aim placed; the first hung sign worded before the next goes in beside it
        item_place(world, s->item, s->user);
        zox_tst_sign_next(s, 2);
    } else if (s->stage == 2) {
        if (s->index == 1) {
            BlockDatas* datas = zox_getm(chunk, BlockDatas);
            const byte3 at = zox_tst_splace_local(1);
            set_block_data_words(datas, at, get_block_data(datas, at), zox_tst_splace_words);
        }
        if (++s->index < zox_tst_splace_count) {
            zox_tst_splace_aim(world, s, chunk);
            zox_tst_sign_next(s, 1);
            return 0;
        }
        zox_tst_splace_check_placed(world, chunk);
        zox_tst_splace_check_words(zox_get(chunk, BlockDatas), "after one was placed beside it");
        zox_tst_splace_check_file(world, chunk);
        // the ground under the standing one, the wall behind the hung ones
        zox_tst_splace_queue(world, chunk, (byte3) { 2, 3, 4 }, 0);
        zox_tst_splace_queue(world, chunk, (byte3) { 9, 4, 8 }, 0);
        zox_tst_sign_next(s, 3);
    } else if (s->stage == 3) {
        const VoxelNode* voxels = zox_get(chunk, VoxelNode);
        const byte depth = zox_getv(chunk, NodeDepth);
        zox_tst_check(!getv_VoxelNode(voxels, depth, zox_tst_splace_local(0)), "the standing sign stayed without its ground");
        zox_tst_check(getv_VoxelNode(voxels, depth, zox_tst_splace_local(1)), "the hung sign went with its wall");
        zox_tst_splace_check_words(zox_get(chunk, BlockDatas), "after its wall was dug");
        zox_tst_splace_queue(world, chunk, zox_tst_splace_local(1), 0);
        zox_tst_sign_next(s, 4);
    } else {
        byte length;
        zox_tst_check(!get_block_data_bytes(zox_get(chunk, BlockDatas), zox_tst_splace_local(1), &length),
            "a dug sign left its data [%i]", length);
        return 1;
    }
    return 0;
}

void zox_tst_sign_place_check(ecs* world) {
    const byte stage = zox_tst_sign_stage(world, zox_tst_world_realm);
    zox_tst_check(stage == 4, "stopped at stage [%i]", stage);
}
