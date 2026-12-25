// tst: dungeon_room_blocks, one room carved into stone (dungeon_boxes_in_chunk): its floor's blocks under it, its ceiling's
//  over it, its walls' round it, none where the stone goes on; a realm with walls alone (dungeon_blocks_of) has them all round
//  - run: bash bsh/tst.sh dungeon_room_blocks
void zox_tst_dungeon_room_blocks_check(ecs* world) {
    const DungeonBox room = { .min = { 5, 5, 5 }, .size = { 6, 4, 6 }, .wall = 2 };
    const entity realm = zox_new(), floor = zox_new(), ceiling = zox_new(), wall = zox_new();
    const struct { entity e, tag; byte index; } blocks[] = { { wall, zox_id(BlockDungeonBricks), 7 },
        { floor, zox_id(BlockDungeonFloor), 5 }, { ceiling, zox_id(BlockDungeonCeiling), 6 } };
    for (byte i = 0; i < 3; i++) {
        zox_add_id(blocks[i].e, blocks[i].tag);
        zox_setv(blocks[i].e, BlockIndex, blocks[i].index);
        zox_set_parent(world, blocks[i].e, realm);
    }
    for (byte alone = 0; alone < 2; alone++) {
        if (alone) {
            zox_delete(floor);
            zox_delete(ceiling);
        }
        VoxelNode node;
        octree_create(&node, sizeof(VoxelNode), 1);
        dungeon_boxes_in_chunk(&node, 4, int3_zero, 1, 16, &room, 1, dungeon_blocks_of(world, realm));
        int wrong = 0;
        for (int x = 0; x < 16; x++) for (int y = 0; y < 16; y++) for (int z = 0; z < 16; z++) {
            const byte over = x >= 5 && x < 11 && z >= 5 && z < 11, round = x >= 3 && x < 13 && z >= 3 && z < 13 && y >= 3 && y < 11;
            const byte expected = !round ? 1 : !over ? 7 : y < 5 ? (alone ? 7 : 5) : y < 9 ? 0 : alone ? 7 : 6;
            wrong += getv_VoxelNode(&node, 4, (byte3) { x, y, z }) != expected;
        }
        zox_tst_check(!wrong, "[%i] blocks wrong of a room's [%s]", wrong, alone ? "with walls alone" : "with a floor and a ceiling");
        collapse_VoxelNode(&node);
    }
    zox_delete(realm);
}
