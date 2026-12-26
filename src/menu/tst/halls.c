// tst: menu_halls, the main menu's halls (menu/fun): a loop that closes, walkable, sealed
//  - its route's places in turn, the last back to the first: every place between is open two metres up (debris is walked
//    through), floor under it
//  - its torches each held by a solid wall, its vines by a wall, the floor or the ceiling, some of each
//  - nothing open at its chunks' outside, and a chunk's voxels are its blocks (menu_chunk_voxels)
//  - run: bash bsh/tst.sh menu_halls
void zox_tst_menu_halls_check(ecs* world) {
    (void) world;
    int walked = 0, blocked = 0, open = 0, wrong = 0, torches = 0, vines = 0, loose = 0, floors = 0, ceilings = 0;
    for (byte i = 0; i < menu_route_length; i++) {
        int3 p = menu_route_place(i);
        const int3 to = menu_route_place((i + 1) % menu_route_length);
        while (p.x != to.x || p.z != to.z) {
            p.x += (to.x > p.x) - (to.x < p.x);
            p.z += (to.z > p.z) - (to.z < p.z);
            walked++;
            blocked += menu_block_at((int3) { p.x, p.y - 1, p.z }) != menu_floor;
            for (int y = 0; y < 4; y++) {
                const byte block = menu_block_at((int3) { p.x, p.y + y, p.z });
                blocked += block && block < menu_vines;
            }
        }
    }
    const int length = octree_size(menu_chunk_depth);
    const int3 low = int3_scale(menu_chunks_min, length), high = int3_scale(int3_add(menu_chunks_max, int3_one), length);
    for (int x = low.x; x < high.x; x++) for (int y = low.y; y < high.y; y++) for (int z = low.z; z < high.z; z++) {
        const int3 p = { x, y, z };
        const byte is_edge = x == low.x || y == low.y || z == low.z || x == high.x - 1 || y == high.y - 1 || z == high.z - 1;
        const byte block = menu_block_at(p);
        open += is_edge && menu_in_halls(p);
        if (block == menu_torch) {
            const byte wall = menu_block_at(int3_add(p, menu_wall_beside(p)));
            torches++;
            loose += wall != menu_wall && wall != menu_mossy;
        } else if (block == menu_vines) {
            const uint joins = menu_vines_joins(p);
            vines++;
            floors += joins >> 2 & 1;
            ceilings += joins >> 3 & 1;
            loose += !(joins & 63);
        }
    }
    const int3 chunk = { -1, -1, 0 };
    VoxelNode voxels = menu_chunk_voxels(chunk);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        wrong += getv_VoxelNode(&voxels, menu_chunk_depth, (byte3) { x, y, z }) != menu_block_at((int3) { x - length, y - length, z });
    }
    collapse_VoxelNode(&voxels);
    zox_log("[tst] [metric] menu_halls [%i] torches [%i] vines [%i] on the floor [%i] on the ceiling", torches, vines, floors, ceilings);
    zox_tst_check(walked > 0 && !blocked, "[%i] places walked, [%i] blocked", walked, blocked);
    zox_tst_check(torches > 0 && vines > 0 && !loose, "[%i] torches, [%i] vines, [%i] with nothing to hold them", torches, vines, loose);
    zox_tst_check(floors > 0 && ceilings > 0, "[%i] vines on the floor, [%i] on the ceiling", floors, ceilings);
    zox_tst_check(!open, "[%i] openings at the outside", open);
    zox_tst_check(!wrong, "[%i] voxels of a chunk aren't its blocks", wrong);
}
