// tst: combine_locks, bodies combined on every core while a part of them all is written: none gets it half made
//  - in the real pipeline: a writer clears the part's octree and fills it again, over and over under its lock, in the
//    same op as combine_vox_system (body_death crashed on a freed node, 2026-12-25)
//  - the first bodies have no parts: the writer runs on their core, it starts while the others are combining
//  - each body has every voxel of its part, each time
//  - run: bash bsh/tst.sh combine_locks
#define zox_tst_combine_locks_bodies 128
#define zox_tst_combine_locks_rounds 20
#define zox_tst_combine_locks_writes 60     // a frame
#define zox_tst_combine_locks_voxels 200
zox_tag(ZoxTstCombineWrite);
static entity zox_tst_combine_locks_body[zox_tst_combine_locks_bodies];
static entity zox_tst_combine_locks_part;
static int zox_tst_combine_locks_round, zox_tst_combine_locks_wrong, zox_tst_combine_locks_written;

static void zox_tst_combine_locks_fill(VoxelNode* node) {
    for (int i = 0; i < zox_tst_combine_locks_voxels; i++) {
        set_VoxelNode(node, combine_colors_depth, zox_tst_combine_colors_at(i), i + 1);
    }
}

void zox_tst_combine_write_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(VoxelNode, node);
        spinlock* lock = zox_octree_lock(world, e);
        for (int j = 0; j < zox_tst_combine_locks_writes; j++) {
            zox_octree_lock_begin(lock);
            node->value = 0;
            collapse_VoxelNode(node);
            zox_tst_combine_locks_fill(node);
            zox_octree_lock_end(lock);
            zox_tst_combine_locks_written++;
        }
    }
    zox_sys_on_end();
} zoxd_system(zox_tst_combine_write_system);

static byte zox_tst_combine_locks_ready(ecs* world) {
    zox_tst_waiting = "its bodies to combine";
    if (!zox_tst_combine_locks_part) {
        const entity part = zox_tst_combine_locks_part = zox_tst_combine_colors_vox(world, zox_tst_combine_locks_voxels, 0, 0);
        zox_setv(part, VoxelNodeLock, 0);
        zox_add(part, ZoxTstCombineWrite);
        for (int i = 0; i < zox_tst_combine_locks_bodies; i++) {
            const entity e = zox_tst_combine_locks_body[i] = zox_tst_combine_colors_body(world, part, 0);
            zox_setv(e, VoxelNodeLock, 0);
            if (i < zox_tst_combine_locks_bodies / 4) {
                resize_CombineList(zox_getm(e, CombineList), 0);
                resize_CombinePositions(zox_getm(e, CombinePositions), 0);
            }
            zox_add(e, CombineVox);
        }
        return 0;
    }
    for (int i = zox_tst_combine_locks_bodies / 4; i < zox_tst_combine_locks_bodies; i++) {
        int most = 0;
        const entity e = zox_tst_combine_locks_body[i];
        zox_tst_combine_locks_wrong += zox_has(e, CombineVox) ||
            zox_tst_combine_colors_gone(world, e, zox_tst_combine_locks_part, 0, &most) || most;
    }
    for (int i = 0; i < zox_tst_combine_locks_bodies; i++) {
        zox_add(zox_tst_combine_locks_body[i], CombineVox);
    }
    return ++zox_tst_combine_locks_round == zox_tst_combine_locks_rounds;
}

static void zox_tst_combine_locks_check(ecs* world) {
    zox_tst_check(zox_tst_combine_locks_written > zox_tst_combine_locks_rounds, "the part was written [%i] times", zox_tst_combine_locks_written);
    zox_tst_check(!zox_tst_combine_locks_wrong, "[%i] of [%i] bodies got a part half made", zox_tst_combine_locks_wrong,
        zox_tst_combine_locks_rounds * zox_tst_combine_locks_bodies * 3 / 4);
    for (int i = 0; i < zox_tst_combine_locks_bodies; i++) {
        zox_delete(zox_tst_combine_locks_body[i]);
    }
    zox_delete(zox_tst_combine_locks_part);
}

void zox_tsts_combine_locks(ecs* world) {
    zoxd_tag(ZoxTstCombineWrite);
    zox_system(
        zox_tst_combine_write_system,
        zoxp_octree_write,
        [out] chunks3.VoxelNode,
        [none] ZoxTstCombineWrite
    );
    zox_tst_add("combine_locks", zox_tst_combine_locks_ready, zox_tst_combine_locks_check, 30);
    zox_tst_add("combine_many_parts", zox_tst_chunk_io_ready, zox_tst_combine_many_parts_check, 10);
}
