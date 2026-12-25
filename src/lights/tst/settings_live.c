// tst: settings_live, Lighting changed in a world already there (eve/settings.c): its chunks' meshes and light at once
//  - a room's block under a roof in the chunk3 parent (chunk3_parent.c): lit, its mesh's colours vary; off, the same mesh
//    is unlit; its lights lost meanwhile (as a chunk loaded without them), on, they're all back as they were
//  - Ambient Occlusion and Greedy Meshing build models' meshes again, not the land's
//  - run: bash bsh/tst.sh settings_live
static byte zox_tst_sv_stage;
static int zox_tst_sv_sums[3];      // the mesh's colours: lit, unlit, lit again
static int zox_tst_sv_lights[2];    // under the roof: at first, lit again

static void zox_tst_settings_live_setup() {
    zox_chunks3_gpu_meshing = 0;    // its colours read on the cpu
    zox_tst_views_setup();
}

static inline void zox_tst_sv_set(ecs* world, entity tag, byte value) {
    const entity setting = zox_get_child_by_id(world, main_app, tag);
    zox_tst_check(zox_valid(setting), "a setting is missing");
    if (zox_valid(setting)) {
        zox_setv(setting, SettingByte, value);
        zox_add(setting, Dirty);
    }
}

static inline int zox_tst_sv_sum(ecs* world, entity chunk) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    int sum = 0;
    for (uint i = 0; i < count; i++) {
        const MeshColors* colors = zox_has(meshes[i], MeshColors) ? zox_get(meshes[i], MeshColors) : NULL;
        for (int c = 0; colors && c < colors->length; c++) {
            sum += colors->value[c].r;
        }
    }
    return sum;
}

static byte zox_tst_settings_live_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_sv_stage);
    const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
    const byte depth = zox_getv(chunk, NodeDepth);
    const byte3 under = { 8, 4, 8 };
    if (zox_tst_sv_stage == 0) {
        const byte plain = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        for (byte x = 5; x <= 11; x++) for (byte z = 5; z <= 11; z++) {
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = plain, .position = { x, 5, z } });
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = plain, .position = { x, 3, z } });
        }
    } else if (zox_tst_sv_stage == 1) {
        chunks_relight(world);      // an edit can leave a voxel a step too bright (doc/todo/bugs.md)
    } else if (zox_tst_sv_stage == 2) {
        zox_tst_sv_sums[0] = zox_tst_sv_sum(world, chunk);
        zox_tst_sv_lights[0] = getv_LightOctree(zox_get(chunk, LightOctree), depth, under);
        zox_tst_sv_set(world, zox_id(SettingLighting), 0);
    } else if (zox_tst_sv_stage == 3) {
        zox_tst_sv_sums[1] = zox_tst_sv_sum(world, chunk);
        iter it = zox_children(world, zox_tst_chunks_parent);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                chunk_lights_clear(world, it.entities[i]);
            }
        }
        zox_tst_sv_set(world, zox_id(SettingLighting), 1);
    } else {
        zox_tst_sv_sums[2] = zox_tst_sv_sum(world, chunk);
        zox_tst_sv_lights[1] = getv_LightOctree(zox_get(chunk, LightOctree), depth, under);
        return 1;
    }
    zox_tst_sv_stage++;
    return 0;
}

static void zox_tst_settings_live_check(ecs* world) {
    zox_log("[tst] [metric] settings_live mesh colours lit [%i] unlit [%i] lit again [%i], under its roof [%i] then [%i]",
        zox_tst_sv_sums[0], zox_tst_sv_sums[1], zox_tst_sv_sums[2], zox_tst_sv_lights[0], zox_tst_sv_lights[1]);
    zox_tst_check(zox_tst_sv_sums[0] > 0 && zox_tst_sv_sums[1] != zox_tst_sv_sums[0], "Lighting off left the land's mesh as it was");
    zox_tst_check(zox_tst_sv_sums[2] == zox_tst_sv_sums[0], "Lighting back on, the land's mesh isn't as it was");
    zox_tst_check(zox_tst_sv_lights[0] > darklight && zox_tst_sv_lights[1] == zox_tst_sv_lights[0], "nor is its light");
    const entity settings[] = { zox_id(SettingAO), zox_id(SettingGreedyMeshing) };
    const entity model = zox_new(), land = zox_new();
    zox_add(model, VoxLodMesh);
    zox_add(land, ChunkMesh);
    for (byte i = 0; i < 2; i++) {
        zox_remove(model, BuildMesh);
        zox_tst_sv_set(world, settings[i], 0);
        zox_tst_check(zox_has(model, BuildMesh) && !zox_has(land, BuildMesh), "setting [%i] didn't build models alone again", i);
    }
    zox_delete(model);
    zox_delete(land);
}
