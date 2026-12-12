// a dungeon's room or corridor: a box of open space, no voxels of its own (its chunks carve it, sys/chunks.c)
entity spawn_prefab_dungeon_box(ecs* world, const char* name) {
    zox_prefab();
    zox_name(name);
    zox_set(e, BlockPosition, { int3_zero });
    zox_set(e, BlockSize, { int3_zero });
    return e;
}
