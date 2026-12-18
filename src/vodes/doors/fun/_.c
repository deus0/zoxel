// Doors: opening, closing and where a swung door is
#define door_swing_angle (-0.5f * (float) M_PI)    // a quarter turn, its free edge to its back (+z), away from its placer
#define door_swing_time 0.4f                     // seconds to open or close
#define door_hinge_z (3.0f / 16)                 // the door's middle in z, a block's 3/16 from its front (spawn_block_graph_door)

// its hinge from its vox's middle, in its own frame: its model is two blocks a side from its base's corner, the door
//  the base's x (0 to 1 block), 2 door_hinge_z thick (models/ins/block_graphs.c spawn_block_graph_door); the hinge is
//  door_hinge_z in from the corner in x and z, so swung open it lies along its cell's side as it lies along its front
//  shut (tst door_in_cell); a hinge on its x 0 edge swung it 3/16 of a block into its wall and the next cell
static inline float3 door_hinge(float block) {
    return (float3) { (door_hinge_z - 1) * block, 0, (door_hinge_z - 1) * block };
}

// how far to move a span along an axis into its cell (-block to 0); wider than it (a door mid swing), centred
static inline float door_into_cell(float low, float high, float block) {
    if (high - low > block) {
        return -0.5f * (block + low + high);
    }
    return low < -block ? -block - low : high > 0 ? -high : 0;
}

// its centre and turn swung (0 closed to 1 open, eased): turned about its hinge, its panel's box (its base's x,
//  2 door_hinge_z thick at its front) moved back into its cell where it passes it mid swing (wider across than it)
static inline void door_swung(float3 rest, float4 rest_rotation, float3 hinge, float swing, float3* position, float4* rotation) {
    const float t = swing * swing * (3 - 2 * swing);
    const float4 turn = quaternion_from_axis_angle(float3_up, t * door_swing_angle);
    *rotation = quaternion_rotate(rest_rotation, turn);
    const float block = hinge.x / (door_hinge_z - 1);
    // in its rest's frame, the hinge staying: h - T h
    float3 offset = float3_sub(hinge, float4_rotate_float3(turn, hinge));
    float3 low = float3_single(block), high = float3_single(-2 * block);
    for (byte i = 0; i < 4; i++) {
        const float3 corner = float3_add(offset, float4_rotate_float3(turn,
            (float3) { i & 1 ? 0 : -block, 0, (i & 2 ? 2 * door_hinge_z - 1 : -1) * block }));
        low = (float3) { fminf(low.x, corner.x), 0, fminf(low.z, corner.z) };
        high = (float3) { fmaxf(high.x, corner.x), 0, fmaxf(high.z, corner.z) };
    }
    offset.x += door_into_cell(low.x, high.x, block);
    offset.z += door_into_cell(low.z, high.z, block);
    *position = float3_add(rest, float4_rotate_float3(rest_rotation, offset));
}

// a just spawned one (its components still deferred): set, not read
static inline void door_place(ecs* world, entity e, float3 rest, float4 rest_rotation, float3 hinge, float swing, float scale) {
    float3 position;
    float4 rotation;
    door_swung(rest, rest_rotation, hinge, swing, &position, &rotation);
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, rotation);
    zox_setv(e, TransformMatrix, float4x4_transform_scale(position, rotation, scale));
}

// a door's block vox spawned: its rest, its hinge (door_hinge), swung as its block data says
void door_on_spawned(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity block = zox_get_link(world, e, BlockLink);
        if (!zox_has(block, BlockDoor)) {
            continue;
        }
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity terrain = zox_get_parent(world, chunk);
        const byte3 local = zox_getv(e, VoxelLocalPosition);
        const float scale = get_chunk_scale(zox_getv(chunk, NodeDepth), zox_getv(terrain, NodeDepth), zox_getv(terrain, BlockScale));
        const float3 rest = zox_getv(e, Position3D);
        const byte block_data = zox_has(chunk, BlockDatas) ? get_block_data(zox_get(chunk, BlockDatas), local) : 0;
        const byte open = zox_has(chunk, ActiveOctree) &&
            getv_ActiveOctree(zox_get(chunk, ActiveOctree), zox_getv(chunk, NodeDepth), local);
        const float4 rest_rotation = block_direction_rotation(block_data_direction(block_data));
        const float3 hinge = door_hinge(scale);
        zox_setv(e, DoorOpen, open);
        zox_setv(e, DoorSwing, open);
        zox_setv(e, DoorRestPosition, rest);
        zox_setv(e, DoorRestRotation, rest_rotation);
        zox_setv(e, DoorHinge, hinge);
        // its box round its panel (its middle, half a block from its x 0 edge), not its vox's middle: a block over (the wall beside
        //  it closed), swung open it stood in the doorway (tst doorway_open)
        zox_setv(e, Bounds3D, ((float3) { 0.5f * scale, scale, 0.125f * scale }));
        zox_setv(e, ColliderOffset, float3_add(hinge, (float3) { (0.5f - door_hinge_z) * scale, 0, 0 }));
        zox_add(e, DynamicCollider);
        zox_setv(e, CollisionDisabled, open);   // open, walked past (sys/swing.c)
        // an unturned block vox has no Rotation3D until the door needs one
        zox_setv(e, Rotation3D, rest_rotation);
        if (open) {
            door_place(world, e, rest, rest_rotation, hinge, 1, 1);  // instanced block voxes are scale 1
        }
    }
}

// a voxel's block vox, 0 if none spawned
static inline entity terrain_vode_at(ecs* world, entity terrain, int3 block) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk) {
        return 0;
    }
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), local);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// opens or closes the door with a part at block: every part's block data, its block vox swings and sounds
//  - from a worker too (block_activate_system): data under its chunks' locks, the rest deferred
byte door_toggle(ecs* world, entity terrain, entity realm, int3 block) {
    int3 base;
    const entity kind = multi_block_base_at(world, terrain, realm, block, &base);
    if (!kind || !zox_has(kind, BlockDoor)) {
        return 0;
    }
    const byte open = block_toggle(world, terrain, realm, base);
    const byte direction = block_data_direction(terrain_block_data_at(world, terrain, base));
    const int3 size = block_size_of(world, realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, base)));
    // light through it only while it's open (block_light_pass_open), after every part's data is set
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++)
    for (int z = 0; z < size.z; z++) {
        byte3 local;
        const entity chunk = terrain_chunk_local(world, terrain,
            int3_add(base, block_direction_offset(direction, (int3) { x, y, z })), &local);
        if (open) {
            light_voxel_opened(world, chunk, local);
        } else {
            light_voxel_shut(world, chunk, local);
        }
    }
    const entity vode = terrain_vode_at(world, terrain, base);
    if (zox_valid(vode) && zox_has(vode, DoorOpen)) {
        zox_setv(vode, DoorOpen, open);
        zox_add(vode, DoorSound);
    }
    return 1;
}

// a door toggled (DoorSound): its creak opening, its thump closing, from where it hangs; on the main thread (spawns)
void on_door_sound(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_sound_effect_at(world, zox_getv(e, DoorOpen) ? sound_effect_door_open : sound_effect_door_close,
            zox_getv(e, DoorRestPosition));
        zox_remove(e, DoorSound);
    }
}
