// tst: zoxel_dungeon_blocks, a dungeon's wall, floor and ceiling (blocks/fun/dungeon.c) take longer to break than a home's bricks
//  - a bare realm with the four; the least a dungeon's may have over the most bricks may
//  - run: bash bsh/tst.sh zoxel_dungeon_blocks
void zox_tst_zoxel_dungeon_blocks_check(ecs* world) {
    const entity realm = zox_ins(world, prefab_realm);
    const entity bricks = spawn_zoxel_block_bricks(world, realm, 1);
    const entity blocks[] = { spawn_zoxel_block_dungeon_wall(world, realm, 1), spawn_zoxel_block_dungeon_floor(world, realm, 1),
        spawn_zoxel_block_dungeon_ceiling(world, realm, 1) };
    const float2 normal = zox_getv(bricks, BlockHealth);
    for (byte i = 0; i < 3; i++) {
        const float2 health = zox_getv(blocks[i], BlockHealth);
        zox_tst_check(health.x > normal.y, "[%s]'s health [%.0f to %.0f], bricks' [%.0f to %.0f]", zox_getn(blocks[i]), health.x,
            health.y, normal.x, normal.y);
    }
    zox_delete(realm);
}
