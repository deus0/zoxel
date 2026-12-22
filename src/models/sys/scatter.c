// a scatter node: each voxel at its model's depth becomes its PinA "voxel" by its PinB "chance" (a percent), else
//  stays as it was; its inputs ByteValues, their own or wired to variables (a run's own first)
//  - seeded by its run's seed (its model's at first), moved on each time: a seed scatters the same voxels each run,
//    a repeated scatter (a repeat node's target) other voxels each time
//  - walks the octree, opening nodes down to the model's depth (a closed node's children take its value)
static void voctree_scatter(VoxelNode* node, byte depth, byte voxel, byte chance, uint seed, uint* index) {
    if (is_linked_VoxelNode(node)) {
        return;
    }
    if (!depth) {
        if (seed_rand(seed + (*index)++) % 100 < chance) {
            node->value = voxel;
        }
        return;
    }
    if (!has_children_VoxelNode(node)) {
        const byte value = node->value;
        open_one_VoxelNode(node);
        VoxelNode* kids = get_children_VoxelNode(node);
        for (byte i = 0; i < octree_length; i++) {
            kids[i].value = value;
        }
    }
    VoxelNode* kids = get_children_VoxelNode(node);
    for (byte i = 0; i < octree_length; i++) {
        voctree_scatter(&kids[i], depth - 1, voxel, chance, seed, index);
    }
}

static byte model_scatter_input(const StackRun* s, entity role) {
    const byte* value = stack_input(s, role, zox_id(ByteValue));
    return value ? *value : 0;
}

void model_scatter_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    if (!zox_has(vox, NodeDepth) || !zox_has(vox, VoxelNode)) {
        zox_loge("[scatter] model [%s] has no voxels", zox_getn(vox));
        return;
    }
    const byte voxel = model_scatter_input(s, zox_id(PinA));
    const byte chance = model_scatter_input(s, zox_id(PinB));
    if (!run->seed) {
        run->seed = zox_has(vox, Seed) ? zox_getv(vox, Seed) : 0;
    }
    run->seed = seed_rand((uint) run->seed * 2654435761u + voxel * 40503u + 7u);
    uint index = 0;
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    voctree_scatter(zox_getm(vox, VoxelNode), zox_getv(vox, NodeDepth), voxel, chance,
        (uint) run->seed, &index);
    zox_octree_lock_end(write_lock);
    zox_add(vox, VoxelNodeDirty);
}
