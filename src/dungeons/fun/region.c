// A chunk's view of its region's dungeons, read from the dungeon entities (the one layout every lod uses)
//  - dungeon_boxes_in: rooms and corridors (shafts too) whose walls reach a block range
//  - dungeon_chests_in: chests in a block range
//  - dungeon_monster_rooms_in: monster rooms whose floor (their lowest air) is in a block range, and how many

// a region's dungeons whose walled layout bounds overlap an inclusive block range
static inline uint dungeons_reaching(ecs* world, entity region, int3 low, int3 high, entity* reached_dungeons) {
    entity dungeons[zox_children_capacity];
    const uint count = zox_valid(region) ? zox_get_children_by_id(world, region, dungeons, zox_children_capacity, zox_id(Dungeon)) : 0;
    uint reached = 0;
    for (uint d = 0; d < count; d++) {
        const DungeonBoundsMin* min = zox_get(dungeons[d], DungeonBoundsMin);
        const DungeonBoundsMax* max = zox_get(dungeons[d], DungeonBoundsMax);
        if (!min || !max || max->value.x < low.x || min->value.x > high.x ||
            max->value.y < low.y || min->value.y > high.y || max->value.z < low.z || min->value.z > high.z) {
            continue;
        }
        reached_dungeons[reached++] = dungeons[d];
    }
    return reached;
}

static inline int dungeon_boxes_in(ecs* world, entity region, int3 low, int3 high, DungeonBox* boxes, int max) {
    int count = 0;
    entity dungeons[zox_children_capacity];
    const uint dungeons_count = dungeons_reaching(world, region, low, high, dungeons);
    for (uint d = 0; d < dungeons_count; d++) {
        entity parts[zox_children_capacity];
        const uint parts_count = zox_get_children_by_id(world, dungeons[d], parts, zox_children_capacity, zox_id(BlockSize));
        const byte wall = zox_has(dungeons[d], DungeonWall) ? zox_getv(dungeons[d], DungeonWall) : 1;
        for (uint p = 0; p < parts_count && count < max; p++) {
            const DungeonBox box = { zox_getv(parts[p], BlockPosition), zox_getv(parts[p], BlockSize), wall };
            if (dungeon_box_overlaps(&box, low, high, wall)) {
                boxes[count++] = box;
            }
        }
    }
    return count;
}

static inline int dungeon_chests_in(ecs* world, entity region, int3 low, int3 high, DungeonChestSpot* chests, int max) {
    int count = 0;
    entity dungeons[zox_children_capacity];
    const uint dungeons_count = dungeons_reaching(world, region, low, high, dungeons);
    for (uint d = 0; d < dungeons_count; d++) {
        entity found[zox_children_capacity];
        const uint found_count = zox_get_children_by_id(world, dungeons[d], found, zox_children_capacity, zox_id(DungeonChest));
        for (uint c = 0; c < found_count && count < max; c++) {
            const int3 at = zox_getv(found[c], BlockPosition);
            if (at.x >= low.x && at.y >= low.y && at.z >= low.z && at.x <= high.x && at.y <= high.y && at.z <= high.z) {
                chests[count++] = (DungeonChestSpot) { at, 0, zox_getv(found[c], DungeonChest) };
            }
        }
    }
    return count;
}

static inline int dungeon_monster_rooms_in(ecs* world, entity region, int3 low, int3 high, DungeonBox* rooms, byte* monsters, int max) {
    int count = 0;
    entity dungeons[zox_children_capacity];
    const uint dungeons_count = dungeons_reaching(world, region, low, high, dungeons);
    for (uint d = 0; d < dungeons_count; d++) {
        entity found[zox_children_capacity];
        const uint found_count = zox_get_children_by_id(world, dungeons[d], found, zox_children_capacity, zox_id(DungeonMonsters));
        for (uint r = 0; r < found_count && count < max; r++) {
            const DungeonBox room = { zox_getv(found[r], BlockPosition), zox_getv(found[r], BlockSize) };
            const DungeonBox floor = { room.min, { room.size.x, 1, room.size.z } };
            if (dungeon_box_overlaps(&floor, low, high, 0)) {
                rooms[count] = room;
                monsters[count++] = zox_getv(found[r], DungeonMonsters);
            }
        }
    }
    return count;
}

// whether a block is open space of the dungeon: in a room, a corridor or its way out
static inline byte dungeon_open_at(ecs* world, entity dungeon, int3 block) {
    entity parts[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, dungeon, parts, zox_children_capacity, zox_id(BlockSize));
    for (uint i = 0; i < count; i++) {
        const DungeonBox box = { zox_getv(parts[i], BlockPosition), zox_getv(parts[i], BlockSize) };
        if (dungeon_boxes_inside(&box, 1, block)) {
            return 1;
        }
    }
    return 0;
}
