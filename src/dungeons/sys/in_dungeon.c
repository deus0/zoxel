// a player's character inside a dungeon, in a room, a corridor or on its stairs, gets InDungeon and DungeonLink (its
//  dungeon), both removed when it's out: observers greet it (eve/_.c). As a town's (towns/sys/in_town.c)
void in_dungeon_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_valid(terrain) || !zox_has(terrain, BlockScale)) {    // dungeons are in voxel terrains only
            continue;
        }
        const float scale = zox_getv(terrain, BlockScale);
        const int3 block = { (int) floorf(position->value.x / scale), (int) floorf(position->value.y / scale),
            (int) floorf(position->value.z / scale) };
        entity dungeon = 0;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(DungeonBoundsMin);
            zox_sys_in_2(DungeonBoundsMax);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_e_2();
                zox_sys_i_2(DungeonBoundsMin, min);
                zox_sys_i_2(DungeonBoundsMax, max);
                if (!dungeon && block.x >= min->value.x && block.y >= min->value.y && block.z >= min->value.z &&
                    block.x <= max->value.x && block.y <= max->value.y && block.z <= max->value.z &&
                    dungeon_open_at(world, e2, block)) {
                    dungeon = e2;
                }
            }
        }
        const entity old = zox_get_link(world, e, DungeonLink);
        // its link first, InDungeon once it reads back (a later frame), so InDungeon's observers read their dungeon
        if (dungeon != old) {
            if (dungeon) {
                zox_set_link(world, e, DungeonLink, dungeon);
            } else {
                zox_unlink(world, e, DungeonLink, old);
                zox_remove(e, InDungeon);
            }
        } else if (dungeon && !zox_has(e, InDungeon)) {
            zox_add(e, InDungeon);
        }
    }
    zox_sys_on_end();
} zoxd_system(in_dungeon_system);
