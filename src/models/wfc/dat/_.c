enum {
    wfc2_blend,
    wfc2_shaped,
};

#define wfc_rule_air_border 1   // the voxels outside the box are air, shapes close inside it
#define wfc_rule_floor 2        // the bottom row only takes patches from the source's lowest row
#define wfc_rule_mirror_x 4     // half is made and mirrored, its middle matching its own mirror
#define wfc_rule_one_piece 8    // keeps the biggest piece, dropped onto the floor; one under half the source is redone
#define wfc_rule_anchored 16    // a patch only goes near where it is in the source (a share of the box, wfc_anchor_slack)
#define wfc_rule_shaped 32      // a cell favours patches like the source's voxel at its share of the box (wfc_shape_weight)
#define wfc_rule_feet 64        // solid on the floor under the source's feet, and (one piece) it stands on them
#define wfc_rule_feet_middle 128 // with feet: only under the middle of the source's feet (tried when all of them fail)
#define wfc_rule_features 256   // keeps every one of the source's features (rare voxels: eyes, a beak), anywhere near
#define wfc_rule_target_volume 512 // WFC2: the first input supplies the structural volume
#define wfc_rules_all 383
