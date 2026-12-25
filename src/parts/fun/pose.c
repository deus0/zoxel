// A body's model posed: its parts turned at their joints, seen from its front, for its picture (a pal's icon)
//  - a turn is in the front's plane: each turned part's voxels moved round its joint, its children's with it
//  - read from its combined vox (VoxLink) at rest, whichever part each voxel is (BoneNode)
//  - a new model, no owner: whoever asks for it keeps it
#define body_pose_wave 72.0f        // degrees outwards from hanging: the waving arm's upper, then its forearm more
#define body_pose_wave_elbow 84.0f
#define body_pose_hip 50.0f         // the other's hand on its hip, its elbow bent back in
#define body_pose_hip_elbow -92.0f
#define body_pose_stand 7.0f        // legs apart
#define body_pose_turns 7           // the body, and each limb's: arms, forearms, legs
#define body_pose_parts 255

typedef struct {
    float2 x;       // its turn: a place to where it's drawn, x' = x.x * x - x.y * y + at.x
    float2 at;
} body_turn;

typedef struct {
    body_turn turns[body_pose_turns];
    byte count;
    byte part_turns[body_pose_parts + 1];   // an entry's turn (its BoneNode value), 0 the body's
    float middle;
} body_pose;

static inline float2 body_turn_place(const body_turn* t, float2 p) {
    return (float2) { t->x.x * p.x - t->x.y * p.y + t->at.x, t->x.y * p.x + t->x.x * p.y + t->at.y };
}

static inline float2 body_turn_back(const body_turn* t, float2 p) {
    const float2 q = { p.x - t->at.x, p.y - t->at.y };
    return (float2) { t->x.x * q.x + t->x.y * q.y, -t->x.y * q.x + t->x.x * q.y };
}

// turned degrees outwards round a part's top, on top of the turn it hangs from
static byte body_pose_turn(body_pose* pose, byte from, float2 joint, float degrees) {
    if (pose->count >= body_pose_turns) {
        return from;
    }
    const body_turn* base = &pose->turns[from];
    const float angle = degrees * (float) degrees_to_radians * (joint.x < pose->middle ? -1 : 1);
    const float2 turn = { cosf(angle), sinf(angle) }, placed = body_turn_place(base, joint);
    body_turn t = { .x = { base->x.x * turn.x - base->x.y * turn.y, base->x.x * turn.y + base->x.y * turn.x } };
    const float2 moved = body_turn_place(&t, joint);
    t.at = (float2) { placed.x - moved.x, placed.y - moved.y };
    pose->turns[pose->count] = t;
    return pose->count++;
}

// down is how far below its shoulder an arm's part is
static void body_pose_slot(ecs* world, body_pose* pose, entity slot, byte turn, int down) {
    const entity part = zox_get_link(world, slot, DataLink);
    if (zox_valid(part) && zox_has(slot, PartIndex) && zox_getv(slot, PartIndex)) {
        const byte3 at = zox_getv(slot, PartPosition), size = zox_getv(slot, PartSize);
        const float2 joint = { at.x + size.x / 2.0f, at.y + size.y };
        const byte wave = joint.x < pose->middle;
        if (zox_has(part, Shoulder)) {
            turn = body_pose_turn(pose, turn, (float2) { joint.x, joint.y - size.y / 2.0f }, wave ? body_pose_wave : body_pose_hip);
            down = 1;
        } else if (down && zox_has(part, ArmPart) && ++down == 3) {
            turn = body_pose_turn(pose, turn, joint, wave ? body_pose_wave_elbow : body_pose_hip_elbow);
        } else if (zox_has(part, Thigh)) {
            turn = body_pose_turn(pose, turn, joint, body_pose_stand);
        }
        pose->part_turns[zox_getv(slot, PartIndex)] = turn;
    }
    entity slots[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        body_pose_slot(world, pose, slots[i], turn, down);
    }
}

// tall_most: only this many voxels down from its top (0 all of it); 0 while its body isn't made
entity spawn_body_posed(ecs* world, entity character, int tall_most) {
    const entity vox = zox_get_link(world, character, VoxLink), chest = zox_get_child_by_id(world, character, zox_id(Body));
    if (!zox_valid(vox) || !zox_valid(chest) || zox_has(vox, CombineVox) || !zox_has(vox, VoxelNode) || !zox_has(vox, BoneNode) ||
        !zox_has(vox, CombineParents) || !zox_has(vox, ColorRGBs) || !zox_get(vox, ColorRGBs)->length) {
        return 0;
    }
    const byte depth = zox_getv(vox, NodeDepth);
    const int length = octree_size(depth), volume = length * length * length;
    byte* voxels = calloc(volume, 1);
    byte* parts = calloc(volume, 1);
    int3 low = int3_single(length), high = int3_single(-1);
    // its octrees locked while read (thread_safety.md)
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_read_begin(lock);
    const VoxelNode* tree = zox_get(vox, VoxelNode);
    const BoneNode* bones = zox_get(vox, BoneNode);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte3 p = { x, y, z };
        const byte voxel = getv_VoxelNode(tree, depth, p);
        if (voxel) {
            const int i = (x * length + y) * length + z;
            voxels[i] = voxel;
            parts[i] = getv_BoneNode(bones, depth, p);
            low = (int3) { int_min(low.x, x), int_min(low.y, y), int_min(low.z, z) };
            high = (int3) { int_max(high.x, x), int_max(high.y, y), int_max(high.z, z) };
        }
    }
    zox_octree_read_end(lock);
    if (high.x < 0) {
        free(voxels);
        free(parts);
        return 0;
    }
    body_pose pose = { .count = 1, .middle = (low.x + high.x + 1) / 2.0f };
    pose.turns[0] = (body_turn) { { 1, 0 }, { 0, 0 } };
    // the entries of what has no slot of its own (fingers) after their parents'
    memset(pose.part_turns, 255, sizeof(pose.part_turns));
    pose.part_turns[0] = 0;
    body_pose_slot(world, &pose, chest, 0, 0);
    const CombineParents* parents = zox_get(vox, CombineParents);
    for (int k = 1; k <= body_pose_parts; k++) {
        if (pose.part_turns[k] == 255) {
            const byte parent = k <= parents->length ? parents->value[k - 1] : 0;
            pose.part_turns[k] = parent < k ? pose.part_turns[parent] : 0;
        }
    }
    // every place a turned one could reach, each asked which voxel of each turn's comes there
    const int reach = high.y - low.y + 1, wide = high.x - low.x + 1 + 2 * reach, tall = 2 * reach, deep = high.z - low.z + 1;
    byte* out = calloc(wide * tall * deep, 1);
    int2 first = { wide, tall }, last = { -1, -1 };
    for (int t = 0; t < pose.count; t++) for (int x = 0; x < wide; x++) for (int y = 0; y < tall; y++) {
        const float2 from = body_turn_back(&pose.turns[t], (float2) { x + low.x - reach + 0.5f, y + low.y - reach / 4 + 0.5f });
        const int2 p = { (int) floorf(from.x), (int) floorf(from.y) };
        if (p.x < low.x || p.y < low.y || p.x > high.x || p.y > high.y) {
            continue;
        }
        for (int z = 0; z < deep; z++) {
            const int i = (p.x * length + p.y) * length + z + low.z;
            if (voxels[i] && pose.part_turns[parts[i]] == t) {
                out[(x * tall + y) * deep + z] = voxels[i];
                first = (int2) { int_min(first.x, x), int_min(first.y, y) };
                last = (int2) { int_max(last.x, x), int_max(last.y, y) };
            }
        }
    }
    free(voxels);
    free(parts);
    if (tall_most) {
        first.y = int_max(first.y, last.y - tall_most + 1);
    }
    const int3 size = { last.x - first.x + 1, last.y - first.y + 1, deep };
    byte out_depth = 0;
    while (octree_size(out_depth) < int_max(size.x, int_max(size.y, size.z))) {
        out_depth++;
    }
    const entity e = zox_new();
    zox_set_unique_name(e, "body_posed");
    VoxelNode posed;
    create_VoxelNode(&posed);
    const int back = octree_size(out_depth) - deep;     // against its front
    for (int x = 0; x < size.x; x++) for (int y = 0; y < size.y; y++) for (int z = 0; z < deep; z++) {
        const byte voxel = out[((x + first.x) * tall + y + first.y) * deep + z];
        if (voxel) {
            set_VoxelNode(&posed, out_depth, (byte3) { x, y, z + back }, voxel);
        }
    }
    free(out);
    optimize_reduce_VoxelNode(&posed);     // read smaller too (model_bake_step)
    zox_set_ptr(e, VoxelNode, posed);
    collapse_VoxelNode(&posed);
    zox_set_ptr(e, ColorRGBs, *zox_get(vox, ColorRGBs));
    zox_setv(e, NodeDepth, out_depth);
    zox_setv(e, ChunkSize, size);
    initialize_voxel_lock(world, e);
    return e;
}
