// a dungeon's room or corridor: a box of open space, no voxels of its own (its chunks carve it, sys/chunks.c)
entity spawn_prefab_dungeon_box(ecs* world, const char* name) {
    zox_prefab();
    zox_name(name);
    zox_set(e, BlockPosition, { int3_zero });
    zox_set(e, BlockSize, { int3_zero });
    return e;
}

// a dungeon's chest: where it is and its direction, the chest block written there as its chunk generates
entity spawn_prefab_dungeon_chest(ecs* world) {
    zox_prefab();
    zox_name("prefab_dungeon_chest");
    zox_set(e, BlockPosition, { int3_zero });
    zox_set(e, DungeonChest, { 0 });
    return e;
}
