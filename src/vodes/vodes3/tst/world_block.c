// tst: world_block_spawn, a non-rendering WorldBlock still spawns, links and emits BlockSpawned once
static entity zox_tst_world_kind;
static entity zox_tst_world_chunk;
static entity zox_tst_world_spawned;
static uint zox_tst_world_events;

static void zox_tst_world_kind_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_get_link(world, e, BlockLink) != zox_tst_world_kind) {
            continue;
        }
        zox_tst_world_events++;
        zox_tst_check(zox_get_link(world, e, ChunkLink) == zox_tst_world_chunk, "the event has the wrong chunk");
    }
}

static byte zox_tst_world_kind_ready(ecs* world) {
    if (!zox_tst_world_spawned) {
        zox_tst_world_chunk = zox_new();
        zox_prefab();
        const entity prefab = e;
        zox_add(prefab, WorldBlock);
        zox_tst_world_kind = zox_new();
        zox_link(world, zox_tst_world_kind, BlockPrefabLink, prefab);
        VoxelNode octree = { 0 };
        spawned_block_vox(world, &octree, zox_tst_world_chunk, 0, zox_tst_world_kind, byte3_zero, int3_zero,
            float3_zero, 1, 0, 0, quaternion_identity);
        zox_tst_world_spawned = get_entity_VoxelNode(&octree);
        zox_tst_check(zox_tst_world_spawned != 0, "the WorldBlock prefab spawned no entity");
        return 0;
    }
    zox_tst_check(zox_tst_world_events == 1, "BlockSpawned fired [%u] times", zox_tst_world_events);
    zox_tst_check(zox_get_parent(world, zox_tst_world_spawned) == zox_tst_world_chunk, "the world block left its chunk");
    zox_tst_check(!zox_has(zox_tst_world_spawned, BlockSpawned), "BlockSpawned survived the reset phase");
    return 1;
}

static void zox_tst_world_kind_check(ecs* world) {
    (void) world;
}

void zox_tsts_world_block(ecs* world) {
    zox_on_add(zox_tst_world_kind_event, [none] vodes3.BlockSpawned, (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_tst_add("world_block_spawn", zox_tst_world_kind_ready, zox_tst_world_kind_check, 10);
}
