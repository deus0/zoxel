// A chest's lid: one model, placed whole; opened, two copies of it cut by its lid's mask (models/gen/furniture.c
//  chest_mask_part, at chest_lid_y) stand in for it, its lid popping up a little and swinging back about its back edge
//  (its hinge)
#define chest_swing_time 0.45f                          // seconds to open or shut
#define chest_open_angle (-0.58f * (float) M_PI)        // its front up and over: past a quarter turn, about its +x
#define chest_pop 0.06f                                 // of a block: its hop up, at its swing's middle
// its hinge from the chest's centre, in the chest's frame (blocks): the lid's bottom (chest_lid_y of 16), its back
//  (spawn_block_graph_chest: its lid from 2 to 14 of 16 in z, its front +z)
static const float3 chest_hinge = { 0, 9.0f / 16 - 0.5f, 2.0f / 16 - 0.5f };

// its lid's centre and turn swung (0 shut to 1 open): eased, turned about its hinge, popped up as it goes
static inline void chest_lid_pose(float3 rest, float4 rest_rotation, float scale, float swing, float3* position, float4* rotation) {
    const float t = swing * swing * (3 - 2 * swing);
    const float4 open = quaternion_from_axis_angle((float3) { 1, 0, 0 }, t * chest_open_angle);
    *rotation = quaternion_rotate(rest_rotation, open);
    // the hinge stays where it is: rest + R h - R' h, then up by its pop
    const float3 hinge = float3_scale(chest_hinge, scale);
    *position = float3_add(rest, float3_sub(float4_rotate_float3(rest_rotation, hinge), float4_rotate_float3(*rotation, hinge)));
    position->y += sinf(t * (float) M_PI) * chest_pop * scale;
}

// its parts' prefab: a vox drawn by itself (prefab_vox), cloned from its block's model as a crack vox is
entity spawn_prefab_chest_part(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("chest_part");
    zox_add(e, VoxMesh);
    // The lid animation writes world poses. Parenting only ties the parts' lifetime to the block vox.
    zox_add(e, DisableParentTransform);
    zox_setv(e, CloneVox, 0);
    zox_setv(e, BlockIndex, 0);
    zox_setv(e, VoxelLocalPosition, byte3_zero);
    zox_setv(e, BlockBrightness, 0);
    zox_setv(e, ChestPart, 0);
    zox_setv(e, ChestPartMasked, 0);
    return e;
}

entity prefab_chest_part;

// a part of a chest's vox: its block's model cloned (spawn_block_vox), hidden till cut and meshed, a child of the vox
static inline entity spawn_chest_part(ecs* world, entity vox, byte part) {
    const entity block = zox_get_link(world, vox, BlockLink);
    const entity model = zox_valid(block) ? zox_get_link(world, block, ModelLink) : 0;
    if (!zox_valid(model) || !zox_has(model, VoxelNode) || !zox_has(model, NodeDepth)) {
        return 0;
    }
    const byte depth = zox_getv(model, NodeDepth);
    const entity e = spawn_block_vox(world, prefab_chest_part, block, model, zox_getv(vox, BlockIndex), depth, 1,
        zox_getv(vox, VoxelLocalPosition), zox_getv(vox, ChestRestPosition), zox_getv(vox, ChestScale) / octree_size(depth));
    zox_set_parent_non_fragment(world, e, vox);
    zox_setv(e, Rotation3D, zox_getv(vox, ChestRestRotation));
    zox_setv(e, ChestPart, part);
    zox_setv(e, Brightness, zox_getv(vox, Brightness));
    zox_setv(e, BlockBrightness, zox_getv(vox, BlockBrightness));
    return e;
}

// its parts, made the first time it opens
static inline void chest_parts_make(ecs* world, entity vox) {
    if (zox_valid(zox_get_link(world, vox, ChestBodyLink))) {
        return;
    }
    zox_set_link(world, vox, ChestBodyLink, spawn_chest_part(world, vox, chest_part_body));
    zox_set_link(world, vox, ChestLidLink, spawn_chest_part(world, vox, chest_part_lid));
}

// a part cut and meshed: shown in its vox's place without a gap
static inline byte chest_part_ready(ecs* world, entity part) {
    return zox_valid(part) && zox_getv(part, ChestPartMasked) && !zox_has(part, BuildMesh) &&
        !zox_has(part, MeshDirty) && zox_getv(part, MeshRenderCount) > 0;
}

// a chest's block vox spawned: its rest pose (its turn its block data's, as vodes3 spawned it: BlockFacing), shut
void chest_on_spawned(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity block = zox_get_link(world, e, BlockLink);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
        if (!zox_valid(block) || !zox_has(block, BlockChest) || !zox_valid(terrain)) {
            continue;
        }
        const byte3 local = zox_getv(e, VoxelLocalPosition);
        const byte block_data = zox_has(chunk, BlockDatas) ? get_block_data(zox_get(chunk, BlockDatas), local) : 0;
        zox_set(e, ChestOpen, { 0 });
        zox_set(e, ChestSwing, { 0 });
        zox_set(e, ChestRestPosition, { zox_getv(e, Position3D) });
        zox_set(e, ChestRestRotation, { block_direction_rotation(block_data_direction(block_data)) });
        zox_set(e, ChestScale, { get_chunk_scale(zox_getv(chunk, NodeDepth), zox_getv(terrain, NodeDepth), zox_getv(terrain, BlockScale)) });
    }
}
