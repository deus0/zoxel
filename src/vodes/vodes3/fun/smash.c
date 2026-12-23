// smashable blocks (BlockSmash: a crate, a barrel, a pot): a block vox that opens up as it's hit and falls apart
//  - hit: its vode gets a health and a regen (as block_health.c's), and its gaps, a vox of its own model drawn in its
//      place with voxels gone along the borders of its future pieces (prefab_smash_gaps, models: fun/gaps.c); its
//      health picks their frame. The voxels a frame takes fly off as chips (smash_chips_system)
//  - healed: its frames go back, the last gone the first put back; whole again its vode shows and they go
//      (smash_show_system)
//  - broken: its voxel goes to air as any block's. That voxel gone, by a hit here or a room's, breaks its vode
//      (sys/removed.c, smash_break_system): each piece the voxels left of it, a body from where it was
#define smash_piece_least 10        // voxels: a smaller one is left out
#define smash_piece_away 1.3f       // metres a second away from the hit
#define smash_piece_up 1.1f
#define smash_piece_spin 5.0f       // radians a second at most, about each axis
#define smash_chip_spin 9.0f

// a block vox's turn (none set: it isn't turned)
static inline float4 vode_rotation(ecs* world, entity vode) {
    return zox_has(vode, Rotation3D) ? zox_getv(vode, Rotation3D) : quaternion_identity;
}

static inline entity smash_gaps(ecs* world, entity vode) {
    return zox_get_child_by_id(world, vode, zox_id(VoxGaps));
}

static inline uint smash_seed(byte3 position, float3 center) {
    return get_int3_hash(byte3_to_int3(position)) ^ (uint) (center.x * 7 + center.z * 13);
}

// where a hit landed in its model, 0 to 1 each axis, its top's middle for nowhere in particular
static inline float3 smash_hit_local(float3 hit, float3 normal, float3 center, float size, float4 rotation) {
    if (float3_equals(normal, float3_zero)) {
        return (float3) { 0.5f, 1, 0.5f };
    }
    const float3 local = float4_rotate_float3(quaternion_inverse(rotation), float3_scale(float3_sub(hit, center), 1 / size));
    return float3_add(local, float3_single(0.5f));
}

// its gaps' frame for its health: any damage opens one
static inline byte smash_frame_at(float value, float max) {
    return value >= max ? 0 : byte_max(1, block_crack_frame_at(value, max));
}

static inline void smash_crack(VoxCracks* cracks, ecs* world, entity model, uint seed, float3 local, byte first) {
    const byte depth = zox_getv(model, NodeDepth);
    const VoxelNode* voxels = zox_get(model, VoxelNode);
    VoxGapSites sites;
    vox_gap_sites(voxels, depth, seed, &sites);
    vox_gaps_hit(cracks->value, voxels, depth, &sites, local, first, block_crack_frames - 2);
}

static inline void smash_cracks_new(VoxCracks* cracks, ecs* world, entity model, uint seed, float3 local) {
    const int length = octree_size(zox_getv(model, NodeDepth));
    resize_VoxCracks(cracks, length * length * length);
    memset(cracks->value, 255, cracks->length);
    smash_crack(cracks, world, model, seed, local, 1);
}

static inline byte smash_model_ready(ecs* world, entity model) {
    return zox_valid(model) && zox_has(model, VoxelNode) && zox_has(model, NodeDepth) && zox_has(model, ColorRGBs);
}

// a vode's gaps, its first hit's, hidden till they're meshed
static void spawn_smash_gaps(ecs* world, entity vode, entity meta, const BlockDamageUpdate* hit, float3 center, float size,
    byte frame)
{
    const entity model = zox_get_link(world, vode, ModelLink);
    if (!smash_model_ready(world, model)) {
        return;
    }
    const byte depth = zox_getv(model, NodeDepth);
    const float4 rotation = vode_rotation(world, vode);
    const entity e = spawn_block_vox(world, prefab_smash_gaps, meta, model, zox_getv(vode, BlockIndex), depth, 1,
        hit->position, center, size / octree_size(depth));
    zox_set_parent_non_fragment(world, e, vode);
    zox_setv(e, Rotation3D, rotation);
    zox_setv(e, Brightness, zox_getv(vode, Brightness));
    zox_setv(e, BlockBrightness, zox_getv(vode, BlockBrightness));
    const uint seed = smash_seed(hit->position, center);
    zox_setv(e, Seed, seed);
    zox_setv(e, ModelFrameTarget, frame);
    VoxCracks cracks = { 0 };
    smash_cracks_new(&cracks, world, model, seed, smash_hit_local(hit->hit, hit->normal, center, size, rotation));
    zox_set_ptr(e, VoxCracks, cracks);
    dispose_VoxCracks(&cracks);
}

// a vode hit, health left: its health (new, or its stat's), and the hit's gaps on top of those it has
void smash_hit(ecs* world, entity vode, entity realm, entity meta, entity stat, float health, float max,
    const BlockDamageUpdate* hit, float3 center, float size)
{
    zox_set(vode, SmashHit, { hit->hit });
    if (zox_valid(stat)) {
        max = zox_getv(stat, StatValueMax);
        zox_getm(stat, StatValue)->value = health;
    } else {
        spawn_block_stats(world, vode, realm, health, max);
    }
    const byte frame = smash_frame_at(health, max);
    const entity gaps = smash_gaps(world, vode);
    if (!zox_valid(gaps)) {
        spawn_smash_gaps(world, vode, meta, hit, center, size, frame);
        return;
    }
    const byte shown = zox_getv(gaps, ModelFrame);
    const entity model = zox_get_link(world, gaps, CloneVoxLink);
    zox_getm(gaps, ModelFrameTarget)->value = frame;
    if (smash_model_ready(world, model)) {
        const float3 local = smash_hit_local(hit->hit, hit->normal, center, size, vode_rotation(world, vode));
        smash_crack(zox_getm(gaps, VoxCracks), world, model, (uint) zox_getv(gaps, Seed), local,
            shown == 255 ? 1 : byte_min(shown + 1, frame));
        zox_add(gaps, VoxCracksDirty);
    }
}

// its health changed (block_health_event): its gaps' frame; full, its stats go and its gaps close
void smash_health_changed(ecs* world, entity vode, entity stat, float value, float max) {
    const entity gaps = smash_gaps(world, vode);
    if (zox_valid(gaps)) {
        zox_getm(gaps, ModelFrameTarget)->value = smash_frame_at(value, max);
    }
    if (value >= max) {
        const entity regen = zox_get_child_by_id(world, vode, zox_id(StatRegen));
        zox_delete(stat);
        zox_delete_safe(regen);
    }
}

// a block vox's model as it's drawn: its middle, its turn, its size in the world, the light on it
typedef struct {
    float3 center;
    float4 rotation;
    float size;
    float brightness;
    float block_brightness;
} SmashPose;

// a spot in its model (voxels, length a side) in the world
static inline float3 smash_pose_at(const SmashPose* pose, float3 at, int length) {
    const float3 local = float3_scale(float3_sub(at, float3_single(length * 0.5f)), pose->size / length);
    return float3_add(pose->center, float4_rotate_float3(pose->rotation, local));
}

// the voxels a block loses past a frame up to another fly off, cubes of their size, turn and colour from where they were
void spawn_smash_chips(ecs* world, entity model, const VoxCracks* cracks, byte from, byte to, const SmashPose* pose,
    uint seed)
{
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const VoxelNode* voxels = zox_get(model, VoxelNode);
    const ColorRGBs* colors = zox_get(model, ColorRGBs);
    if (cracks->length != length * length * length) {
        return;
    }
    int count = 0;
    for (int i = 0; i < cracks->length; i++) {
        count += cracks->value[i] > from && cracks->value[i] <= to;
    }
    const int every = 1 + count / int_max(1, smash_chips_max);
    int seen = seed_rand(seed) % every;
    for (int i = 0; i < cracks->length; i++) {
        if (cracks->value[i] <= from || cracks->value[i] > to || seen++ % every) {
            continue;
        }
        const byte3 at = { i / (length * length), i / length % length, i % length };
        const byte value = getv_VoxelNode(voxels, depth, at);
        if (!value || value > colors->length) {
            continue;
        }
        const color_rgb c = colors->value[value - 1];
        const float3 position = smash_pose_at(pose, (float3) { at.x + 0.5f, at.y + 0.5f, at.z + 0.5f }, length);
        const float3 out = float3_scale(float3_sub(position, pose->center), 2.2f / pose->size);
        const uint s = seed + i * 4;
        const entity e = spawn_particle3_from(world, prefab_particle3_cube, position, float3_zero, (color) { c.r, c.g, c.b, 255 });
        zox_setv(e, Velocity3D, ((float3) { out.x + seed_rangef(s, -0.4f, 0.4f), out.y * 0.5f + seed_rangef(s + 1, 0.4f, 1.5f),
            out.z + seed_rangef(s + 2, -0.4f, 0.4f) }));
        zox_setv(e, Gravity3D, float3_scale(zox_default_gravity, 0.6f));
        zox_setv(e, Rotation3D, pose->rotation);
        zox_setv(e, Omega3D, ((float3) { seed_rangef(s + 5, -smash_chip_spin, smash_chip_spin),
            seed_rangef(s + 6, -smash_chip_spin, smash_chip_spin), seed_rangef(s + 7, -smash_chip_spin, smash_chip_spin) }));
        zox_setv(e, Scale1, pose->size / length / vox_model_scale);
        zox_setv(e, Brightness, pose->brightness);
        zox_setv(e, BlockBrightness, pose->block_brightness);
        zox_setv(e, DestroyInTime, seed_rangef(s + 4, 0.5f, 0.9f));
    }
}

// a piece of a model from where it was, pushed away from the hit
static void spawn_smash_piece(ecs* world, entity realm, entity terrain, entity vode, entity model, const byte* pieces_of,
    byte s, const VoxPiece* piece, const SmashPose* pose, float3 hit, uint seed)
{
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const float scale = pose->size / length;
    const int3 size = vox_piece_size(piece);
    const float3 half = float3_scale((float3) { size.x, size.y, size.z }, 0.5f);
    const float3 middle = float3_add((float3) { piece->min.x, piece->min.y, piece->min.z }, half);
    const float3 position = smash_pose_at(pose, middle, length);
    const entity e = zox_ins(world, prefab_smash_piece);
    initialize_voxel_lock(world, e);
    VoxelNode voxels = { 0 };
    const byte piece_depth = vox_piece_voxels(&voxels, zox_get(model, VoxelNode), depth, pieces_of, s, piece);
    zox_set_ptr(e, VoxelNode, voxels);
    collapse_VoxelNode(&voxels);
    zox_set_ptr(e, ColorRGBs, *zox_get(model, ColorRGBs));
    zox_setv(e, NodeDepth, piece_depth);
    zox_setv(e, RenderDepth, piece_depth);
    zox_setv(e, ChunkSize, size);
    zox_setv(e, BlockScale, scale);
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, pose->rotation);
    zox_setv(e, Bounds3D, float3_scale(half, scale));
    zox_setv(e, Brightness, zox_getv(vode, Brightness));
    zox_setv(e, BlockBrightness, zox_getv(vode, BlockBrightness));
    float3 away = float3_sub(position, hit);
    away = float3_scale(away, smash_piece_away / fmaxf(0.01f, float3_length(away)));
    zox_setv(e, Velocity3D, ((float3) { away.x, away.y * 0.4f + smash_piece_up * seed_rangef(seed, 0.4f, 1), away.z }));
    zox_setv(e, Omega3D, ((float3) { seed_rangef(seed + 1, -smash_piece_spin, smash_piece_spin),
        seed_rangef(seed + 2, -smash_piece_spin, smash_piece_spin), seed_rangef(seed + 3, -smash_piece_spin, smash_piece_spin) }));
    zox_setv(e, DestroyInTime, smash_piece_life * seed_rangef(seed + 4, 0.8f, 1.1f));
    zox_set_link(world, e, TerrainLink, terrain);
    zox_set_link(world, e, SmashFrom, vode);
    zox_set_parent(world, e, realm);
    zox_add(e, VoxelNodeDirty);
}

// a block falls apart: its pieces, chips of the rest of its gaps, its sound; returns its pieces
int smash_break(ecs* world, entity vode) {
    const entity block = zox_get_link(world, vode, BlockLink);
    const entity chunk = zox_get_link(world, vode, ChunkLink);
    const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
    const entity model = zox_get_link(world, vode, ModelLink);
    if (!zox_valid(terrain) || !smash_model_ready(world, model)) {
        return 0;
    }
    const SmashPose pose = { zox_getv(vode, Position3D), vode_rotation(world, vode), zox_getv(terrain, BlockScale),
        zox_getv(vode, Brightness), zox_getv(vode, BlockBrightness) };
    spawn_break_sound_at(world, block, pose.center);
    // where it was hit last, else its top (its room's break)
    const float3 top = { pose.center.x, pose.center.y + pose.size * 0.5f, pose.center.z };
    const float3 hit = zox_has(vode, SmashHit) ? zox_getv(vode, SmashHit) : top;
    const uint seed = smash_seed(zox_getv(vode, VoxelLocalPosition), pose.center);
    const entity gaps = smash_gaps(world, vode);
    const byte depth = zox_getv(model, NodeDepth), last = block_crack_frames - 2;
    const byte shown = zox_valid(gaps) ? zox_getv(gaps, SmashChips) : 0;
    VoxCracks fresh = { 0 };
    if (!zox_valid(gaps)) {
        smash_cracks_new(&fresh, world, model, seed, (float3) { 0.5f, 1, 0.5f });
    }
    const VoxCracks* cracks = zox_valid(gaps) ? zox_get(gaps, VoxCracks) : &fresh;
    spawn_smash_chips(world, model, cracks, shown, last, &pose, seed + 1);
    VoxGapSites sites;
    vox_gap_sites(zox_get(model, VoxelNode), depth, seed, &sites);
    VoxPiece pieces[vox_gap_sites_max];
    byte* pieces_of = malloc(cracks->length);
    vox_gap_pieces(zox_get(model, VoxelNode), cracks->value, depth, &sites, last, pieces_of, pieces);
    int count = 0;
    for (byte s = 0; s < sites.count; s++) {
        if (pieces[s].count >= smash_piece_least) {
            spawn_smash_piece(world, zox_get_parent(world, terrain), terrain, vode, model, pieces_of, s, &pieces[s], &pose,
                hit, seed_stream(seed, s));
            count++;
        }
    }
    free(pieces_of);
    dispose_VoxCracks(&fresh);
    return count;
}
