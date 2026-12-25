// a dungeon's floor: worn flagstones, big and small
entity spawn_zoxel_block_dungeon_floor(ecs* world, entity realm, lint realm_seed) {
    const entity e = spawn_dungeon_block(world, realm, realm_seed, "dungeon floor", (theme_pick) theme_pick_slate, 1.0f,
        (BlockMotif) { motif_mosaic, .size = 130, .gap = 40, .dark = 45, .contrast = 35, .second = 12, .grain = 10, .hard = 1 });
    zox_add(e, BlockDungeonFloor);
    return e;
}
