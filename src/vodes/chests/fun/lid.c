// A chest's lid: masked from its whole model (models/gen/furniture.c chest_lid_y), a vox of its own over its body,
//  it pops up a little and swings back about its back edge (its hinge) as it opens
#define chest_swing_time 0.45f                          // seconds to open or shut
#define chest_open_angle (-0.58f * (float) M_PI)        // its front up and over: past a quarter turn, about its +x
#define chest_pop 0.06f                                 // of a block: its hop up, at its swing's middle
// its hinge from the chest's centre, in the chest's frame (blocks): the lid's bottom (chest_lid_y of 16), its back
//  (build_vox_chest: its lid from 2 to 14 of 16 in z, its front +z)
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

static inline void chest_lid_place(ecs* world, entity lid, float3 rest, float4 rest_rotation, float scale, float swing) {
    float3 position;
    float4 rotation;
    chest_lid_pose(rest, rest_rotation, scale, swing, &position, &rotation);
    zox_setv(lid, Position3D, position);
    zox_setv(lid, Rotation3D, rotation);
    zox_setv(lid, TransformMatrix, float4x4_transform_scale(position, rotation, 1));    // instanced: scale 1
}

// a chest's block vox spawned: its lid spawned over it (its block's LidModelLink, the same instanced prefab), a
//  child of it (gone with it), shut; lit as its body
void chest_on_spawned(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity block = zox_get_link(world, e, BlockLink);
        const entity lid_model = zox_has(block, BlockChest) ? zox_get_link(world, block, LidModelLink) : 0;
        if (!zox_valid(lid_model)) {
            continue;
        }
        const entity prefab = zox_get_link(world, block, BlockPrefabLink);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity terrain = zox_get_parent(world, chunk);
        if (!zox_valid(lid_model) || !zox_valid(prefab) || !zox_has(prefab, RendererInstance) || !zox_valid(terrain)) {
            continue;
        }
        const byte3 local = zox_getv(e, VoxelLocalPosition);
        const float scale = get_chunk_scale(zox_getv(chunk, NodeDepth), zox_getv(terrain, NodeDepth), zox_getv(terrain, BlockScale));
        const float3 rest = zox_getv(e, Position3D);
        const byte block_data = zox_has(chunk, BlockDatas) ? get_block_data(zox_get(chunk, BlockDatas), local) : 0;
        const float4 rest_rotation = block_direction_rotation(block_data_direction(block_data));
        const entity lid = spawn_block_vox_instanced(world, prefab, block, lid_model, zox_getv(e, BlockIndex),
            zox_getv(e, RenderDepth), zox_getv(e, Invisible), local, int3_zero, rest, rest_rotation);
        if (!lid) {
            continue;
        }
        zox_set_parent_non_fragment(world, lid, e);
        zox_add(lid, ChestLid);
        zox_setv(lid, Rotation3D, rest_rotation);
        chest_lid_place(world, lid, rest, rest_rotation, scale, 0);
        set_block_vox_brightness(world, chunk, local, lid);
        zox_set(e, ChestOpen, { 0 });
        zox_set(e, ChestSwing, { 0 });
        zox_set(e, ChestRestPosition, { rest });
        zox_set(e, ChestRestRotation, { rest_rotation });
        zox_set(e, ChestScale, { scale });
        zox_set_link(world, e, ChestLidLink, lid);
    }
}
