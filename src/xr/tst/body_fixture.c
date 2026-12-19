// A fixture: the XR body on hand-built floors, no game, menus, realm generation or streaming (xr_stick's, the
//  body's tests': reach, grip, the hands, lean_step, look_down)
//  - a bare realm of box parts (parts/tst/box_body.c, arms too), the simulator's player and xr camera, its character
//    on a floor of 4 bare chunks (no meshes); a walled floor and a pool of the same chunks to switch its terrain to
//  - zox_tst_xs_fixture_ready returns 1 once the complete body (two legs, its head on the camera) has settled on the
//    floor, the view scale and eyes still; it turns rendering off there (a test that screenshots sets it back)
//  - register with zox_tst_set_setup(name, zox_tst_xr_stick_setup, 1)
#define zox_tst_xs_depth 4
#define zox_tst_xs_scale 0.5f
int zox_tst_xs_fixture_stage = 0;
entity zox_tst_xs_terrain = 0;
entity zox_tst_xs_floor = 0;
entity zox_tst_xs_walls = 0;
entity zox_tst_xs_pool = 0;
entity zox_tst_xs_realm = 0;
int zox_tst_xs_fixture_frames = 0;
int zox_tst_xs_fixture_stable = 0;
float3 zox_tst_xs_fixture_eyes;
float zox_tst_xs_fixture_scale = -1;
float3 zox_tst_xs_rest = { 0, 3, 0 };
const float zox_tst_xs_yaw = 0.45f;

float3 zox_tst_xr_body_eyes() {
    return float4x4_get_position(float4x4_multiply(
        float4x4_transform(float3_scale(xr_head_now_position, xr_view_scale), xr_head_now_rotation), xr_view_body));
}

static inline float zox_tst_xr_body_across(float3 a, float3 b) {
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}
// the body's two feet in the world, 0 without two legs
byte zox_tst_xr_body_feet_get(ecs* world, entity character, float3* feet) {
    const entity skeleton = get_skeleton(world, character);
    const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;
    byte count = 0;
    ik_leg leg;
    for (int i = 0; bones && i < bones->length && count < 2; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], ThighBone) && ik_leg_find(world, bones->value[i], &leg)) {
            feet[count++] = zox_getv(leg.foot, Position3D);
        }
    }
    return count == 2;
}

// the spine's line, hips to neck at rest, metres in the room (unscaled): what the body leans, bends and steps by
//  (fun/body.c xr_spine_solve, xr_lean_step_reach), so a test's lean or bend fits any body's proportions
float zox_tst_xr_body_line(ecs* world, entity character) {
    spine_bones spine;
    const entity skeleton = get_skeleton(world, character);
    if (!zox_valid(skeleton) || !spine_bones_find(world, skeleton, &spine) || !zox_has(spine.head, RestPosition3D)) {
        return 0;
    }
    const float3 line = float3_sub(zox_getv(spine.head, RestPosition3D), zox_getv(spine.hips, LocalPosition3D));
    return float3_length(line) / xr_body_scale(world, character);
}

void zox_tst_xr_stick_setup() {
    zox_tst_xr_sim_setup();
}

static inline byte zox_tst_xs_floor_solid(const int3 block) {
    return block.y >= 0 && block.y < 4;
}

static inline byte zox_tst_xs_solid(const int3 block) {
    if (zox_tst_xs_floor_solid(block)) {
        return 1;
    }
    if (block.y < 4 || block.y >= 12) {
        return 0;
    }
    const float3 dir = { sinf(zox_tst_xs_yaw), 0, cosf(zox_tst_xs_yaw) };
    const float3 side = float3_cross(float3_up, dir);
    for (float ahead = 1.0f; ahead <= 1.75f; ahead += 0.25f) {
        for (float across = -1; across <= 1; across += 0.25f) {
            const float3 p = float3_add(float3_scale(dir, ahead), float3_scale(side, across));
            const int3 at = real_position_to_block_position(p, zox_tst_xs_scale);
            if (at.x == block.x && at.z == block.z) {
                return 1;
            }
        }
    }
    return 0;
}

// the floor, water over it (voxel 2: its collider air)
static inline byte zox_tst_xs_water(const int3 block) {
    return zox_tst_xs_floor_solid(block) ? 1 : block.y < 12 ? 2 : 0;
}

static inline void zox_tst_xs_reset_body(ecs* world, entity character) {
    zox_setv(character, Position3D, zox_tst_xs_rest);
    zox_setv(character, LastPosition3D, zox_tst_xs_rest);
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, zox_tst_xs_yaw));
    zox_setv(character, Velocity3D, float3_zero);
    zox_setv(character, Acceleration3D, float3_zero);
    zox_setv(character, Omega3D, float3_zero);
    zox_setv(character, Alpha3D, float3_zero);
    zox_setv(character, MoveDirection, float3_zero);
    zox_setv(character, Grounded, 1);
    xr_body_room_started = 0;
    xr_body_view_off = float3_zero;
    xr_stick_started = 0;
    xr_stick_lead = float3_zero;
    xr_stick_velocity = float3_zero;
    xr_stick_turn = 0;
    xr_stick_frame_velocity = float3_zero;
    xr_stick_frame_dt = 0;
}

typedef byte (*zox_tst_xs_solid_fun)(const int3 block);

static inline entity zox_tst_xs_spawn_chunk(ecs* world, int3_hashmap* chunks, const int3 position,
    zox_tst_xs_solid_fun is_solid)
{
    const entity chunk = zox_new();
    zox_set(chunk, NodeDepth, { zox_tst_xs_depth });
    zox_add(chunk, VoxelNode);
    VoxelNode* node = zox_getm(chunk, VoxelNode);
    create_VoxelNode(node);
    const int length = 1 << zox_tst_xs_depth;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int3 block = { position.x * length + x, position.y * length + y, position.z * length + z };
        const byte voxel = is_solid(block);
        if (voxel) {
            set_VoxelNode(node, zox_tst_xs_depth, (byte3) { x, y, z }, voxel);
        }
    }
    reduce_VoxelNode(node);
    zox_add(chunk, ChunkEntities);
    zox_add(chunk, Invisible);
    zox_add(chunk, RenderDistance);
    int3_hashmap_add(chunks, position, chunk);
    return chunk;
}

// sets a block of one of the fixture's terrains (its chunks are bare octrees, read as they are)
static inline void zox_tst_xs_set_voxel(ecs* world, entity terrain, int3 block, byte value) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const int3 chunk_position = block_position_to_chunk_position(block, depth);
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, chunk_position);
    if (!zox_valid(chunk)) {
        return;
    }
    const byte3 local = { block.x - chunk_position.x * length, block.y - chunk_position.y * length, block.z - chunk_position.z * length };
    set_VoxelNode(zox_getm(chunk, VoxelNode), depth, local, value);
}

static inline entity zox_tst_xs_spawn_terrain(ecs* world, const int3 chunks[4], zox_tst_xs_solid_fun is_solid) {
    const entity block = zox_new();
    zox_set(block, BlockCollider, { zox_block_solid });
    zox_set(block, BlockSound, { 0 });
    const entity water = zox_new();
    zox_set(water, BlockCollider, { zox_block_air });
    zox_set(water, BlockSound, { 0 });
    const entity realm = zox_new();
    zox_add(realm, BlockLinks);
    BlockLinks* blocks = zox_getm(realm, BlockLinks);
    add_to_BlockLinks(blocks, block);
    add_to_BlockLinks(blocks, water);
    const entity terrain = zox_new();
    zox_set(terrain, BlockScale, { zox_tst_xs_scale });
    zox_set(terrain, NodeDepth, { zox_tst_xs_depth });
    ChunkLinks chunk_links = { .value = create_int3_hashmap(64) };
    zox_set_ptr(terrain, ChunkLinks, chunk_links);
    zox_link(world, terrain, RealmLink, realm);
    int3_hashmap* owned_chunks = zox_getm(terrain, ChunkLinks)->value;
    for (int i = 0; i < 4; i++) {
        zox_tst_xs_spawn_chunk(world, owned_chunks, chunks[i], is_solid);
    }
    dispose_ChunkLinks(&chunk_links);
    return terrain;
}

static inline byte zox_tst_xs_fixture_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage == 0) {
        zox_tst_waiting = "the app and XR player";
        if (!zox_valid(local_game) || !zox_valid(main_app) || !zox_valid(dbg_player) || !zox_valid(xr_camera) ||
            ++zox_tst_xs_fixture_frames < 5)
        {
            return 0;
        }
        // a bare realm of box parts (parts/tst/box_body.c), no generated content
        zox_tst_xs_realm = zox_tst_blocks_manager(world);
        zox_setv(zox_tst_xs_realm, Seed, 666);
        zox_tst_box_body_add(world, zox_tst_xs_realm);
        zox_tst_box_arms_add(world, zox_tst_xs_realm);
        zox_set_link(world, local_game, RealmLink, zox_tst_xs_realm);
        const int3 chunks[] = { { -1, 0, -1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 0, 0, 0 } };
        zox_tst_xs_floor = zox_tst_xs_spawn_terrain(world, chunks, zox_tst_xs_floor_solid);
        zox_tst_xs_walls = zox_tst_xs_spawn_terrain(world, chunks, zox_tst_xs_solid);
        zox_tst_xs_pool = zox_tst_xs_spawn_terrain(world, chunks, zox_tst_xs_water);
        zox_tst_xs_terrain = zox_tst_xs_floor;
        const entity character = spawn_character3_player(world, prefab_character3_player, dbg_player, zox_tst_xs_realm,
            zox_tst_xs_terrain, zox_getv(zox_tst_xs_realm, Seed), zox_tst_xs_rest,
            quaternion_from_axis_angle(float3_up, zox_tst_xs_yaw), "xr_stick_player");
        zox_remove(character, DisableMovement);
        zox_remove(xr_camera, Roaming);
        attach_camera_to_character(world, xr_camera, character);
        zox_setv(dbg_player, PlayerState, zox_player_state_playing);
        zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
        zox_setv(dbg_player, DeviceModeDirty, zox_dirty_active);
        for (byte i = 0; i < 2; i++) {
            zox_remove(xr_controllers[i], Disabled);
        }
        zox_tst_xs_fixture_stage = 2;
        return 0;
    }
    const entity character = xr_body_character(world);
    zox_tst_waiting = "the complete XR body to settle on the manual floor";
    float3 feet[2];
    if (!zox_valid(character) || !xr_body_head(world, xr_camera) ||
        !zox_tst_xr_body_feet_get(world, character, feet) || zox_getv(character, Grounded) != 1 ||
        fabsf(zox_getv(character, Velocity3D).y) > 0.05f)
    {
        zox_tst_xs_fixture_stable = 0;
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes();
    const byte still = zox_tst_xs_fixture_scale >= 0 &&
        float3_distance(eyes, zox_tst_xs_fixture_eyes) < 0.0001f &&
        fabsf(xr_view_scale - zox_tst_xs_fixture_scale) < 0.00001f &&
        float3_length(xr_stick_lead) < 0.001f;
    zox_tst_xs_fixture_stable = still ? zox_tst_xs_fixture_stable + 1 : 0;
    zox_tst_xs_fixture_eyes = eyes;
    zox_tst_xs_fixture_scale = xr_view_scale;
    zox_tst_progress(zox_tst_xs_fixture_stable);
    if (zox_tst_xs_fixture_stable < 10) {
        return 0;
    }
    zox_tst_xs_rest = zox_getv(character, Position3D);
    rendering = 0;  // a test that looks sets it back
    zox_tst_xs_fixture_stage = 3;
    return 1;
}

