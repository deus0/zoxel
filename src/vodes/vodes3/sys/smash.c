// smashable blocks (fun/smash.c): their gaps shown for them, their chips, their break, their pieces going

// a damaged vode's gaps: shown in its place once meshed, lit as it is; closed, it shows again and they go
void smash_show_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MeshRenderCount);
    zox_sys_in(ModelFrame);
    zox_sys_in(ModelFrameTarget);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshRenderCount, count);
        zox_sys_i(ModelFrame, shown);
        zox_sys_i(ModelFrameTarget, target);
        const entity vode = zox_get_parent(world, e);
        if (!zox_valid(vode) || !zox_has(vode, BlockBrightness)) {
            continue;
        }
        if (shown->value == 0 && target->value == 0) {
            zox_remove(vode, Invisible);
            zox_remove(vode, SmashHit);
            zox_delete(e);
            continue;
        }
        if (zox_getv(e, Brightness) != zox_getv(vode, Brightness) || zox_getv(e, BlockBrightness) != zox_getv(vode, BlockBrightness)) {
            zox_setv(e, Brightness, zox_getv(vode, Brightness));
            zox_setv(e, BlockBrightness, zox_getv(vode, BlockBrightness));
        }
        if (zox_has(e, Invisible)) {
            if (!count->value || shown->value == 255 || zox_has(e, VoxelNodeDirty) || zox_has(e, BuildMesh) || zox_has(e, MeshDirty)) {
                continue;
            }
            zox_remove(e, Invisible);
        }
        if (!zox_has(vode, Invisible)) {
            zox_add(vode, Invisible);   // its chunk coming into view shows its voxes (streaming/sys/frustum.c)
        }
    }
    zox_sys_on_end();
} zoxd_system(smash_show_system);

// the voxels its gaps took since fly off; healing, they only come back
void smash_chips_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ModelFrame);
    zox_sys_in(VoxCracks);
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(BlockScale);
    zox_sys_in(NodeDepth);
    zox_sys_out(SmashChips);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ModelFrame, shown);
        zox_sys_i(VoxCracks, cracks);
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(BlockScale, scale);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(SmashChips, chips);
        const entity model = zox_get_link(world, e, CloneVoxLink);
        if (shown->value == 255 || shown->value == chips->value || !smash_model_ready(world, model)) {
            continue;
        }
        if (shown->value > chips->value) {
            const SmashPose pose = { position->value, rotation->value, scale->value * octree_size(depth->value),
                zox_getv(e, Brightness), zox_getv(e, BlockBrightness) };
            spawn_smash_chips(world, model, cracks, chips->value, shown->value, &pose, (uint) e + shown->value);
        }
        chips->value = shown->value;
    }
    zox_sys_on_end();
} zoxd_system(smash_chips_system);

// the oldest pieces (the least time left) go for new ones over the most (smash_pieces_max)
static void smash_pieces_cap(ecs* world, int added) {
    entity_array_d* pieces = zox_each_collect(world, zox_id(SmashPiece));
    for (int over = (int) pieces->size + added - smash_pieces_max; over > 0; over--) {
        int oldest = -1;
        for (int i = 0; i < (int) pieces->size; i++) {
            if (pieces->data[i] && (oldest < 0 || zox_getv(pieces->data[i], DestroyInTime) < zox_getv(pieces->data[oldest], DestroyInTime))) {
                oldest = i;
            }
        }
        if (oldest < 0) {
            break;
        }
        zox_delete(pieces->data[oldest]);
        pieces->data[oldest] = 0;
    }
    dispose_entity_array_d(pieces);
}

// a smashable block's voxel went: its vode falls apart, and stays till its pieces are drawn (smash_piece_system)
void smash_break_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    int added = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        added += smash_break(world, e);
        zox_remove(e, SmashBreak);
        zox_set(e, DestroyInTime, { 1 });      // its pieces, once drawn, take its place sooner
    }
    if (added) {
        smash_pieces_cap(world, added);
    }
    zox_sys_on_end();
} zoxd_system(smash_break_system);

// a piece drawn takes its block's place; it shrinks away at the end of its life
void smash_piece_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MeshRenderCount);
    zox_sys_in(DestroyInTime);
    zox_sys_out(Scale1);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshRenderCount, count);
        zox_sys_i(DestroyInTime, life);
        zox_sys_o(Scale1, scale);
        const entity vode = zox_get_link(world, e, SmashFrom);
        if (count->value && zox_valid(vode)) {
            zox_delete(vode);
        }
        if (life->value < smash_piece_shrink) {
            scale->value = fmaxf(0.01f, life->value / smash_piece_shrink);
        }
    }
    zox_sys_on_end();
} zoxd_system(smash_piece_system);
