// tst: dungeon_inside, dungeon_boxes_inside (fun/geometry.c) says whether a block is in any box's air
//  - a point in either box's air is inside; a point in a wall or between the boxes is not
//  - with no boxes every point is outside
//  - run: bash bsh/tst.sh dungeon_inside
static byte zox_tst_dungeon_inside_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_dungeon_inside_check(ecs* world) {
    (void) world;
    const DungeonBox boxes[2] = {
        { (int3) { 10, 10, 10 }, (int3) { 4, 3, 4 }, 2 },
        { (int3) { 20, 10, 10 }, (int3) { 3, 3, 3 }, 1 },
    };
    const int3 inside[3] = { { 10, 10, 10 }, { 13, 12, 13 }, { 22, 12, 12 } };
    const int3 outside[4] = { { 9, 10, 10 }, { 14, 10, 10 }, { 10, 13, 10 }, { 17, 11, 11 } };
    for (int i = 0; i < 3; i++) {
        zox_tst_check(dungeon_boxes_inside(boxes, 2, inside[i]),
            "a point of a box's air was outside [%i %i %i]", inside[i].x, inside[i].y, inside[i].z);
    }
    for (int i = 0; i < 4; i++) {
        zox_tst_check(!dungeon_boxes_inside(boxes, 2, outside[i]),
            "a point outside the boxes was inside [%i %i %i]", outside[i].x, outside[i].y, outside[i].z);
        zox_tst_check(!dungeon_boxes_inside(boxes, 0, outside[i]),
            "a point was inside with no boxes [%i %i %i]", outside[i].x, outside[i].y, outside[i].z);
    }
}
