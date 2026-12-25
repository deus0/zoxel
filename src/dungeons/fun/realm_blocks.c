// a realm's dungeon blocks: its core and what it builds with, wall the game's own (0: a plain dark one)
void spawn_dungeon_blocks(ecs* world, entity e, entity wall) {
    if (!wall) {
        wall = spawn_block_texture(
            world,
            0,
            "dark",
            "block_dark",
            zox_getv(e, Seed));
        zox_set_unique_name(wall, "block_dark_bricks");
        zox_add(wall, BlockDungeonBricks);
        link_hit_sound(world, wall, e, &hit_sound_stone);
        zox_set_parent(world, wall, e);
    }
    {
        entity e2 = spawn_realm_dungeon_core(world, wall, zox_getv(e, Seed));
        zox_set_parent(world, e2, e);
        zox_add(e2, BlockDungeonCore);
        link_hit_sound(world, e2, e, &hit_sound_stone);
    }
}

// the block indexes a dungeon's made of
typedef struct {
    byte wall, floor, ceiling, glow;
} DungeonBlocks;

static inline byte dungeon_block_index(ecs* world, entity realm, entity tag, byte none) {
    const entity block = zox_valid(realm) ? zox_get_child_by_id(world, realm, tag) : 0;
    return zox_valid(block) ? zox_getv(block, BlockIndex) : none;
}

// a realm's: its walls' under and over a room where it has no floor or ceiling, no glow stones if it has none (0)
static inline DungeonBlocks dungeon_blocks_of(ecs* world, entity realm) {
    const byte wall = dungeon_block_index(world, realm, zox_id(BlockDungeonBricks), 0);
    return (DungeonBlocks) { wall, dungeon_block_index(world, realm, zox_id(BlockDungeonFloor), wall),
        dungeon_block_index(world, realm, zox_id(BlockDungeonCeiling), wall),
        dungeon_block_index(world, realm, zox_id(BlockGlowStone), 0) };
}
