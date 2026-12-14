// Gear blueprints use body voxels at limb depth 4 (body_limb_depth); a finer body doubles the body's voxel count.
static inline int gear_body_shift() {
    return (int) body_limb_depth() + 1 - (int) nodegraph_max_depth;
}

static inline int body_to_gear_blueprint(int body_voxels) {
    const int shift = gear_body_shift();
    return shift >= 0 ? body_voxels >> shift : body_voxels << -shift;
}

static inline int gear_blueprint_to_body(int blueprint_voxels) {
    const int shift = gear_body_shift();
    return shift >= 0 ? blueprint_voxels << shift : blueprint_voxels >> -shift;
}
