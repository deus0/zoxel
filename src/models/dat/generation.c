#define vox_type_none 0
#define vox_type_soil 1
#define vox_type_blended 2
#define vox_type_rubble 3
#define vox_type_noisey 4
#define vox_type_bricks 5
#define vox_type_wood 6
#define vox_type_flowers 7
#define vox_type_road 8
#define vox_type_sand 9
// two blocks a side, models/gen/furniture.c (doc/plans/multi_block_vox.md)
#define vox_type_bed 10
#define vox_type_door 11
#define vox_type_lamp 12    // four blocks a side, a street lamp three tall
#define vox_type_chest 13   // a block a side, its front +z: whole
#define vox_type_chest_body 14  // its body alone (placed, its lid a vox of its own)
#define vox_type_chest_lid 15   // its lid alone, from chest_lid_y up
