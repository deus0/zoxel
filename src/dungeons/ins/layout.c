// A dungeon's layout as its children (fun/layout.c): rooms and corridors, each a box, corridors linked to the rooms
//  they join. Spawned with the dungeon, deferred like it: they're all there at the same merge, before its region
//  finishes generating (what chunks wait on, sys/chunks.c)
static inline entity spawn_dungeon_box(ecs* world, entity prefab, entity dungeon, const DungeonBox* box) {
    zox_instance(prefab);
    zox_set_parent_non_fragment(world, e, dungeon);
    zox_setv(e, BlockPosition, box->min);
    zox_setv(e, BlockSize, box->size);
    return e;
}

void spawn_dungeon_layout(ecs* world, entity dungeon, const DungeonLayout* layout) {
    zox_set(dungeon, DungeonWall, { layout->wall });
    entity rooms[dungeon_rooms_max];
    for (byte i = 0; i < layout->rooms_count; i++) {
        rooms[i] = spawn_dungeon_box(world, prefab_dungeon_room, dungeon, &layout->rooms[i]);
    }
    if (layout->rooms_count) {
        zox_add(rooms[0], DungeonEntrance);
    }
    for (byte i = 0; i < layout->corridors_count; i++) {
        const entity e = spawn_dungeon_box(world, prefab_dungeon_corridor, dungeon, &layout->corridors[i]);
        zox_link(world, e, RoomLinks, rooms[layout->corridor_from[i]]);
        if (layout->corridor_to[i] == dungeon_room_surface) {
            zox_add(e, DungeonShaft);
        } else {
            zox_link(world, e, RoomLinks, rooms[layout->corridor_to[i]]);
        }
    }
    // its roles: monster rooms, treasure rooms and their chests
    for (byte i = 0; i < layout->rooms_count; i++) {
        if (layout->room_roles[i] & dungeon_role_monsters) {
            zox_set(rooms[i], DungeonMonsters, { layout->room_monsters[i] });
        }
        if (layout->room_roles[i] & dungeon_role_treasure) {
            zox_add(rooms[i], DungeonTreasure);
        }
    }
    for (byte i = 0; i < layout->chests_count; i++) {
        zox_instance(prefab_dungeon_chest);
        zox_set_parent_non_fragment(world, e, dungeon);
        zox_setv(e, BlockPosition, layout->chests[i].at);
        zox_setv(e, DungeonChest, layout->chests[i].direction);
    }
}
