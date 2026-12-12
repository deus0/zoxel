// A chunk's view of its region's dungeons: the boxes (rooms, corridors, shafts: children with BlockPosition and
//  BlockSize) whose walls reach a block range, read from the dungeon entities, the one layout every lod uses
static inline int dungeon_boxes_in(ecs* world, entity region, int3 low, int3 high, DungeonBox* boxes, int max) {
    int count = 0;
    entity dungeons[zox_children_capacity];
    const uint dungeons_count = zox_valid(region) ? zox_get_children_by_id(world, region, dungeons, zox_children_capacity, zox_id(Dungeon)) : 0;
    for (uint d = 0; d < dungeons_count; d++) {
        // its zone first: a dungeon's boxes are inside it
        const int2 center = zox_getv(dungeons[d], BlockPosition2);
        const byte2 zone = zox_getv(dungeons[d], ZoneSize);
        if (center.x + zone.x / 2 + 1 < low.x || center.x - zone.x / 2 - 1 > high.x ||
            center.y + zone.y / 2 + 1 < low.z || center.y - zone.y / 2 - 1 > high.z) {
            continue;
        }
        entity parts[zox_children_capacity];
        const uint parts_count = zox_get_children_by_id(world, dungeons[d], parts, zox_children_capacity, zox_id(BlockSize));
        for (uint p = 0; p < parts_count && count < max; p++) {
            const DungeonBox box = { zox_getv(parts[p], BlockPosition), zox_getv(parts[p], BlockSize) };
            if (dungeon_box_overlaps(&box, low, high, 1)) {
                boxes[count++] = box;
            }
        }
    }
    return count;
}
