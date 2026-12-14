// a body's depth, its chest's (its limbs and hands one less): its realm's block models' (block_model_depth)
static inline byte body_parts_depth() {
    return block_model_depth();
}

// the limbs' depth: a body voxel's size at it the unit part offsets are made in (shoulders, hats, shorts' legs)
static inline byte body_limb_depth() {
    return body_parts_depth() - 1;
}
