// NOTE: A chest opened: its parts made the first time (fun/lid.c chest_parts_make: its block's model cloned twice),
//  on the main thread (it spawns)
void chest_parts_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChestOpen);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChestOpen, open);
        if (open->value) {
            chest_parts_make(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(chest_parts_system);

// NOTE: A chest's part cloned: its lid's mask cut from its voxels once (models/gen/furniture.c chest_mask_part), remeshed
void chest_part_mask_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(CloneVox);
    zox_sys_in(ChestPart);
    zox_sys_in(NodeDepth);
    zox_sys_out(ChestPartMasked);
    zox_sys_out(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(CloneVox, cloning);
        zox_sys_i(ChestPart, part);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(ChestPartMasked, masked);
        zox_sys_o(VoxelNode, voxels);
        if (cloning->value || masked->value || !depth->value) {
            continue;
        }
        spinlock* lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(lock);
        chest_mask_part(voxels, depth->value, part->value);
        zox_octree_lock_end(lock);
        masked->value = 1;
        zox_add(e, VoxelNodeDirty);
    }
    zox_sys_on_end();
} zoxd_system(chest_part_mask_system);
