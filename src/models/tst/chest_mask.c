// tst: chest_mask, a chest's body and lid are copies of its one model cut by its lid's mask (models/gen/furniture.c
//  chest_mask_part, at chest_lid_y), as an opened chest's parts are (vodes/chests), pure
//  - a chest's shape built at depth 5 (2 voxels a u), copied twice (clone_at_depth_VoxelNode, as clone_vox_system), each cut:
//    every voxel of the whole is in exactly one of body and lid, neither holds one
//    the whole doesn't; the body all under the lid line, the lid all over it; both hold voxels, the lid its latch's top
//  - the antithesis: a lid masked a u lower overlaps the body (the check catches a wrong cut)
//  - run: bash bsh/tst.sh chest_mask
static byte zox_tst_chest_mask_ready(ecs* world) {
    (void) world;
    return 1;
}

static inline void zox_tst_chest_mask_new(VoxelNode* node) {
    memset(node, 0, sizeof(VoxelNode));
    octree_create(node, sizeof(VoxelNode), 0);
}

// a part: a copy of the model, cut
static inline void zox_tst_chest_mask_part(VoxelNode* node, const VoxelNode* model, byte depth, byte part) {
    zox_tst_chest_mask_new(node);
    for (byte d = 0; d <= depth; d++) {
        clone_at_depth_VoxelNode(node, model, d, 0);
    }
    chest_mask_part(node, depth, part);
}

// voxels of the whole in neither or both, voxels not in the whole, body over the line, lid under it
static inline int zox_tst_chest_mask_wrong(const VoxelNode* whole, const VoxelNode* body, const VoxelNode* lid, byte depth,
    int line, int* body_count, int* lid_count) {
    const int length = octree_size(depth);
    int wrong = 0;
    *body_count = *lid_count = 0;
    byte3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const byte w = getv_VoxelNode(whole, depth, p), b = getv_VoxelNode(body, depth, p), l = getv_VoxelNode(lid, depth, p);
        *body_count += b != 0;
        *lid_count += l != 0;
        wrong += (b && l) || (w && !b && !l) || (b && b != w) || (l && l != w) || (b && p.y >= line) || (l && p.y < line);
    }
    return wrong;
}

static void zox_tst_chest_mask_check(ecs* world) {
    (void) world;
    const byte depth = 5;
    const int u = octree_size(depth) / 16;
    VoxelNode whole, body, lid;
    zox_tst_chest_mask_new(&whole);
    // a chest's shape: a body and lid of wood, a gold latch across the lid line on its front
    furniture_fill(&whole, depth, (int3) { u, 0, 2 * u }, (int3) { 15 * u, 14 * u, 14 * u }, chest_wood);
    furniture_fill(&whole, depth, (int3) { 7 * u, 6 * u, 14 * u }, (int3) { 9 * u, 10 * u, 15 * u }, chest_gold);
    zox_tst_chest_mask_part(&body, &whole, depth, chest_part_body);
    zox_tst_chest_mask_part(&lid, &whole, depth, chest_part_lid);
    int body_count, lid_count;
    const int wrong = zox_tst_chest_mask_wrong(&whole, &body, &lid, depth, chest_lid_y * u, &body_count, &lid_count);
    zox_log("[tst] [metric] chest_mask body [%i] lid [%i] voxels, [%i] wrong", body_count, lid_count, wrong);
    zox_tst_check(!wrong, "[%i] voxels split wrong between the chest's body and lid", wrong);
    zox_tst_check(body_count && lid_count, "the body [%i] or the lid [%i] is empty", body_count, lid_count);
    zox_tst_check(getv_VoxelNode(&lid, depth, (byte3) { 8 * u, 9 * u, 14 * u }) == chest_gold, "the lid lost its latch's top");
    // the antithesis: a lid cut a u low overlaps the body
    VoxelNode low_lid;
    zox_tst_chest_mask_new(&low_lid);
    for (byte d = 0; d <= depth; d++) {
        clone_at_depth_VoxelNode(&low_lid, &whole, d, 0);
    }
    furniture_fill(&low_lid, depth, int3_zero, (int3) { 16 * u, (chest_lid_y - 1) * u, 16 * u }, 0);
    zox_tst_check(zox_tst_chest_mask_wrong(&whole, &body, &low_lid, depth, chest_lid_y * u, &body_count, &lid_count) > 0,
        "the split check passed a lid overlapping the body");
    close_VoxelNode(&whole);
    close_VoxelNode(&body);
    close_VoxelNode(&lid);
    close_VoxelNode(&low_lid);
}
