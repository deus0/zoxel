// tst: menu_halls, the main menu's halls (menu/fun): a loop that closes, walkable, sealed
//  - its route's places in turn, the last back to the first: every place between is air two metres up, floor under it
//  - its torches each lean from a wall, none in the way
//  - nothing open at its chunks' outside, and a chunk's voxels are its blocks (menu_chunk_voxels)
//  - run: bash bsh/tst.sh menu_halls
void zox_tst_menu_halls_check(ecs* world) {
    (void) world;
    const MenuBlocks blocks = { 1, 2, 3, 4, 6 };
    int walked = 0, blocked = 0, open = 0, wrong = 0, torches = 0, loose = 0;
    for (byte i = 0; i < menu_route_length; i++) {
        int3 p = menu_route_place(i);
        const int3 to = menu_route_place((i + 1) % menu_route_length);
        while (p.x != to.x || p.z != to.z) {
            p.x += (to.x > p.x) - (to.x < p.x);
            p.z += (to.z > p.z) - (to.z < p.z);
            walked++;
            blocked += menu_block_at((int3) { p.x, p.y - 1, p.z }, &blocks) != blocks.floor;
            for (int y = 0; y < 4; y++) {
                blocked += menu_block_at((int3) { p.x, p.y + y, p.z }, &blocks) != 0;
            }
        }
    }
    const int length = octree_size(menu_chunk_depth);
    for (int x = -length; x < length; x++) for (int y = -length; y < length; y++) for (int z = -length; z < length; z++) {
        const byte is_edge = x == -length || y == -length || z == -length || x == length - 1 || y == length - 1 || z == length - 1;
        open += is_edge && !menu_block_at((int3) { x, y, z }, &blocks);
        if (menu_block_at((int3) { x, y, z }, &blocks) == blocks.torch) {
            const int3 wall = int3_add((int3) { x, y, z }, menu_torch_wall((int3) { x, y, z }));
            torches++;
            loose += menu_block_at(wall, &blocks) != blocks.wall;
        }
    }
    const int3 chunk = { -1, -1, 0 };
    VoxelNode voxels = menu_chunk_voxels(chunk, &blocks);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        wrong += getv_VoxelNode(&voxels, menu_chunk_depth, (byte3) { x, y, z }) !=
            menu_block_at((int3) { x - length, y - length, z }, &blocks);
    }
    collapse_VoxelNode(&voxels);
    zox_tst_check(walked > 0 && !blocked, "[%i] places walked, [%i] blocked", walked, blocked);
    zox_tst_check(torches > 0 && !loose, "[%i] torches, [%i] with no wall to lean from", torches, loose);
    zox_tst_check(!open, "[%i] openings at the outside", open);
    zox_tst_check(!wrong, "[%i] voxels of a chunk aren't its blocks", wrong);
}
