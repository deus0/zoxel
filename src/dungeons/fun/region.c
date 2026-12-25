// A chunk's view of its region's dungeons, read from the dungeon entities (the one layout every lod uses)
//  - dungeon_boxes_in: rooms and corridors (shafts too) whose walls reach a block range
//  - dungeon_chests_in: chests in a block range
//  - dungeon_monster_rooms_in: monster rooms whose floor (their lowest air) is in a block range, and how many

// does a dungeon's walled layout bounds overlap an inclusive block range
static inline byte dungeon_reaches(ecs* world, entity dungeon, int3 low, int3 high) {
    const DungeonBoundsMin* min = zox_get(dungeon, DungeonBoundsMin);
    const DungeonBoundsMax* max = zox_get(dungeon, DungeonBoundsMax);
    return min && max && max->value.x >= low.x && min->value.x <= high.x && max->value.y >= low.y &&
        min->value.y <= high.y && max->value.z >= low.z && min->value.z <= high.z;
}

static inline int dungeon_boxes_in(ecs* world, entity region, int3 low, int3 high, DungeonBox* boxes, int max) {
    int count = 0;
    if (!zox_valid(region)) {
        return 0;
    }
    zox_each_child(world, region, zox_id(Dungeon), dungeon) {
        if (!dungeon_reaches(world, dungeon, low, high)) {
            continue;
        }
        const byte wall = zox_has(dungeon, DungeonWall) ? zox_getv(dungeon, DungeonWall) : 1;
        zox_each_child(world, dungeon, zox_id(BlockSize), part) {
            if (count == max) {
                continue;
            }
            const DungeonBox box = { zox_getv(part, BlockPosition), zox_getv(part, BlockSize), wall };
            if (dungeon_box_overlaps(&box, low, high, wall)) {
                boxes[count++] = box;
            }
        }
    }
    return count;
}

static inline int dungeon_chests_in(ecs* world, entity region, int3 low, int3 high, DungeonChestSpot* chests, int max) {
    int count = 0;
    if (!zox_valid(region)) {
        return 0;
    }
    zox_each_child(world, region, zox_id(Dungeon), dungeon) {
        if (!dungeon_reaches(world, dungeon, low, high)) {
            continue;
        }
        zox_each_child(world, dungeon, zox_id(DungeonChest), chest) {
            if (count == max) {
                continue;
            }
            const int3 at = zox_getv(chest, BlockPosition);
            if (at.x >= low.x && at.y >= low.y && at.z >= low.z && at.x <= high.x && at.y <= high.y && at.z <= high.z) {
                chests[count++] = (DungeonChestSpot) { at, 0, zox_getv(chest, DungeonChest) };
            }
        }
    }
    return count;
}

static inline int dungeon_monster_rooms_in(ecs* world, entity region, int3 low, int3 high, DungeonBox* rooms, byte* monsters, int max) {
    int count = 0;
    if (!zox_valid(region)) {
        return 0;
    }
    zox_each_child(world, region, zox_id(Dungeon), dungeon) {
        if (!dungeon_reaches(world, dungeon, low, high)) {
            continue;
        }
        zox_each_child(world, dungeon, zox_id(DungeonMonsters), e) {
            if (count == max) {
                continue;
            }
            const DungeonBox room = { zox_getv(e, BlockPosition), zox_getv(e, BlockSize) };
            const DungeonBox floor = { room.min, { room.size.x, 1, room.size.z } };
            if (dungeon_box_overlaps(&floor, low, high, 0)) {
                rooms[count] = room;
                monsters[count++] = zox_getv(e, DungeonMonsters);
            }
        }
    }
    return count;
}

// whether a block is open space of the dungeon: in a room, a corridor or its way out
static inline byte dungeon_open_at(ecs* world, entity dungeon, int3 block) {
    iter it = zox_children(world, dungeon);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity part = it.entities[i];
            if (!zox_has(part, BlockSize)) {
                continue;
            }
            const DungeonBox box = { zox_getv(part, BlockPosition), zox_getv(part, BlockSize) };
            if (dungeon_boxes_inside(&box, 1, block)) {
                zox_children_end(it);
                return 1;
            }
        }
    }
    return 0;
}
