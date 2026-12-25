// the bone a slot's voxels move with: its CombineList entry (PartIndex) to the bone (doc/features/skeletons.md)
static inline void part_bone_set(ecs* world, CombineBones* table, entity slot, byte bone) {
    const byte index = zox_has(slot, PartIndex) ? zox_getv(slot, PartIndex) : 0;
    if (table && index && index <= table->length) {
        table->value[index - 1] = bone;
    }
}

// a bone's pivot, its joint with its parent's part (centres and half sizes, the skeleton's space)
//  - across the axis the two are furthest apart on (by their half sizes together): an arm under its shoulder at its
//    top, a shoulder beside the chest at its inner side; halfway between their faces there (a gap or an overlap)
//  - on the other axes the middle of where the two overlap, else the part's: a foot's ankle under its shin (not its
//    toes' middle), a thigh's hip on its own line (not the hips' middle)
//  - a part with many children has a joint each: every child finds its own with this part
//  - at their middles a forearm turned about mid forearm, bending the elbow pulled it a gap off the upper arm and the
//    skin between stretched into strips (tst punch_views)
static inline float3 part_bone_pivot(float3 centre, float3 size, float3 parent_centre, float3 parent_size) {
    const float* c = &centre.x;
    const float* s = &size.x;
    const float* pc = &parent_centre.x;
    const float* ps = &parent_size.x;
    float3 pivot = centre;
    float* p = &pivot.x;
    int axis = 0;
    float furthest = -1;
    for (int a = 0; a < 3; a++) {
        const float apart = fabsf(pc[a] - c[a]) / (s[a] + ps[a] + 0.0001f);
        if (apart > furthest) {
            furthest = apart;
            axis = a;
        }
    }
    for (int a = 0; a < 3; a++) {
        if (a == axis) {
            const float side = pc[a] > c[a] ? 1 : -1;
            p[a] = ((c[a] + side * s[a]) + (pc[a] - side * ps[a])) * 0.5f;
        } else {
            const float low = fmaxf(c[a] - s[a], pc[a] - ps[a]);
            const float high = fminf(c[a] + s[a], pc[a] + ps[a]);
            p[a] = low <= high ? (low + high) * 0.5f : c[a];
        }
    }
    return pivot;
}

// a body's bones as they spawn from its parts (character_bone_spawn_system)
typedef struct {
    entity skeleton;
    BoneLinks* bones;
    float3 half_bounds;
    float bscale;
    entity vox;             // the body's: its parts' entries (CombineList), their bones (CombineBones)
    CombineBones* table;
    entity* slots;          // each bone's slot, by index
    byte* parents;          // each bone's parent's index
    float3* locals;         // each bone's place on its parent at rest, by index
} part_bones;

// a bone spawned: its entity, index, pivot, and its part's middle and half size (the skeleton's space)
typedef struct {
    entity e;
    byte index;
    float3 position;
    float3 centre;
    float3 size;
} part_bone;

// a bone for a box of the body's voxels (its corner and size), jointed to its parent's (the skeleton's root: none),
//  for the body's entry (+ 1, 0 none)
static part_bone part_bone_spawn(ecs* world, part_bones* b, const part_bone* parent, int3 corner, int3 vsize, entity slot,
    byte entry)
{
    const float3 size = float3_add(float3_scale(int3_to_float3(vsize), b->bscale * 0.5f), float3_single(b->bscale * 0.5f));
    const int3 middle = int3_add(corner, (int3) { vsize.x / 2, vsize.y / 2, vsize.z / 2 });
    const float3 centre = float3_add(float3_sub(float3_scale(int3_to_float3(middle), b->bscale), b->half_bounds),
        float3_single(b->bscale * 0.5f));
    // the root (the chest) turns about its middle
    const float3 position = parent ? part_bone_pivot(centre, size, parent->centre, parent->size) : centre;
    const float3 local_position = float3_sub(position, parent ? parent->position : float3_zero);
    const entity e = spawn_body_bone(world, prefab_bone, b->skeleton, parent ? parent->e : b->skeleton, position,
        local_position, size);
    zox_setv(e, BoneCentre, centre);
    zox_set_unique_name(e, "bbone");
    add_to_BoneLinks(b->bones, e);
    const byte index = b->bones->length - 1;
    // its slot (what it is, kept over rebuilds) and parent, by index: zox_setv is deferred, read back as it spawns
    zox_setv(e, BoneSlot, slot);
    b->slots[index] = slot;
    b->parents[index] = parent ? parent->index : index;
    b->locals[index] = local_position;
    if (b->table && entry && entry <= b->table->length) {
        b->table->value[entry - 1] = index;
    }
    return (part_bone) { e, index, position, centre, size };
}

// a part's joint with its parent's, from what it is (its slot): a hinge (one axis, a bend's range) or a ball (a cone
//  about its line, a twist's range); radians, the body's space at rest (+x its left, +z ahead). The walk bends knees +x,
//  elbows and fingers -x (bones/sys/arm_swing.c, bones/eve/finger.c); a hinge's small cone leaves ik's slight off axis
//  bends (doc/design/physics.md Bodies: joints from generation, never by hand)
typedef struct {
    byte slot;
    byte hinge;
    float min;      // its twist's (a hinge's bend's) range
    float max;
    float cone;     // its swing off its axis
} part_joint;

static const part_joint part_joints[] = {
    { zox_slot_head, 0, -1.4f, 1.4f, 1.1f },          // the neck
    { zox_slot_hips, 0, -0.8f, 0.8f, 1.6f },          // the waist
    { zox_slot_lshoulder, 0, -0.4f, 0.4f, 0.4f },     // the collarbones
    { zox_slot_rshoulder, 0, -0.4f, 0.4f, 0.4f },
    { zox_slot_lbicep, 0, -1.8f, 1.8f, 3.0f },        // the shoulders
    { zox_slot_rbicep, 0, -1.8f, 1.8f, 3.0f },
    { zox_slot_lforearm, 1, -2.8f, 0.3f, 0.4f },      // the elbows
    { zox_slot_rforearm, 1, -2.8f, 0.3f, 0.4f },
    { zox_slot_lhand, 0, -1.6f, 1.6f, 1.4f },         // the wrists
    { zox_slot_rhand, 0, -1.6f, 1.6f, 1.4f },
    { zox_slot_lthigh, 0, -1.0f, 1.0f, 2.2f },        // the hips
    { zox_slot_rthigh, 0, -1.0f, 1.0f, 2.2f },
    { zox_slot_lcalf, 1, -0.3f, 3.0f, 0.4f },         // the knees
    { zox_slot_rcalf, 1, -0.3f, 3.0f, 0.4f },
    { zox_slot_lfoot, 1, -1.0f, 1.0f, 0.6f },         // the ankles
    { zox_slot_rfoot, 1, -1.0f, 1.0f, 0.6f },
};
static const part_joint part_joint_finger = { 0, 1, -2.0f, 0.4f, 0.8f };   // a finger's knuckles, the thumb's cross

// its joint by its part's slot: a hinge about x (the body's sideways: the walk's bends), a ball about its line (its
//  pivot to its middle); the skeleton's root (the chest) has none
static void part_joint_set(ecs* world, const part_bone* bone, const part_joint* joint) {
    if (!joint) {
        return;
    }
    const float3 line = float3_sub(bone->centre, bone->position);
    const float3 axis = joint->hinge ? (float3) { 1, 0, 0 } :
        float3_length(line) > 1e-5f ? float3_normalize(line) : (float3) { 0, -1, 0 };
    zox_add_id(bone->e, joint->hinge ? zox_id(JointHinge) : zox_id(JointBall));
    zox_setv(bone->e, JointAxis, axis);
    zox_setv(bone->e, JointLimits, ((float2) { joint->min, joint->max }));
    zox_setv(bone->e, JointCone, joint->cone);
}

static const part_joint* part_joint_find(byte slot) {
    for (uint i = 0; i < sizeof(part_joints) / sizeof(*part_joints); i++) {
        if (part_joints[i].slot == slot) {
            return &part_joints[i];
        }
    }
    return NULL;
}

// a hand's fingers' bones, a segment each (fun/hand.c), from the entries the combine put after its palm's: each finger
//  bends from the one above it (the palm, its knuckle), its finger in ByteValue, its curl in FloatValue (bones/eve/finger.c)
static void spawn_finger_bones(ecs* world, part_bones* b, const part_bone* hand, entity slot, entity part) {
    const entity finger = hand_finger_item(world, part);
    const entity vox = item_get_max_depth_vox(world, finger);
    const byte palm = zox_getv(slot, PartIndex);
    if (!zox_valid(vox) || !palm || !zox_has(b->vox, CombineList)) {
        return;
    }
    const CombineList* entries = zox_get(b->vox, CombineList);
    const CombinePositions* positions = zox_get(b->vox, CombinePositions);
    const int3 vsize = get_item_model_size(world, finger, vox);
    part_bone above = *hand;
    for (byte i = 0; i < hand_segments && palm + i < entries->length && entries->value[palm + i] == vox; i++) {
        const part_bone* parent = hand_segment_index(i) ? &above : hand;
        above = part_bone_spawn(world, b, parent, byte3_to_int3(positions->value[palm + i]), vsize, slot, palm + i + 1);
        zox_add(above.e, FingerBone);
        part_joint_set(world, &above, &part_joint_finger);
        zox_setv(above.e, ByteValue, hand_segment_finger(i));
        zox_setv(above.e, FloatValue, 0);
    }
}

// Spawns a bone for the item part, and children
static void spawn_part_bones(ecs* world, part_bones* b, const part_bone* parent, entity slot, entity part) {
    if (!zox_valid(slot)) {
        zox_logw("Invalid Slot for Bones");
        return;
    }
    // Many slots on bodys can have no parts
    if (!zox_valid(part)) {
        return;
    }
    if (!zox_has(slot, PartPosition)) {
        zox_logw("Invalid Part [%s]", zox_get_name(part));
        return;
    }
    // clothes (a shirt) move with what they cover: no bone, else a voxel picks the last bone around it
    //  (generate_weights) and a shirt's bone, wider than the chest, would hold the shoulders still
    if (zox_getv(slot, SlotAnchor) == body_anchor_over) {
        part_bone_set(world, b->table, slot, parent ? parent->index : 0);
        return;
    }
    entity vox = get_item_model(world, part);
    if (!zox_valid(vox) || !zox_has(vox, ChunkSize)) {
        zox_logw("Model components invalid for part [%s]", zox_get_name(part));
        return;
    }
    // its size as placed (PartSize: an arm built to its wearer's longer than its model)
    const part_bone bone = part_bone_spawn(world, b, parent, byte3_to_int3(zox_getv(slot, PartPosition)),
        byte3_to_int3(zox_getv(slot, PartSize)), slot, zox_has(slot, PartIndex) ? zox_getv(slot, PartIndex) : 0);
    const entity e = bone.e;
    if (zox_has(slot, EquipSlot)) {
        zox_add(e, WornBone);
    }
    part_joint_set(world, &bone, parent ? part_joint_find(zox_getv(part, SlotType)) : NULL);
    // TODO: FLip models around
    byte is_right_side = bone.centre.x < 0;
    if (zox_has(part, Head)) {
        zox_add(e, HeadBone);
        zox_link(world, b->skeleton, HeadBoneLink, e);
    }
    if (zox_has(part, ArmPart)) {
        zox_add(e, ArmBone);
    }
    if (zox_has(part, Hips)) {
        zox_add(e, HipsBone);
    }
    if (zox_has(part, Shoulder)) {
        zox_add(e, ShoulderBone);
        zox_setv(e, SwingState, 1);
        zox_setv(e, SwingAngle, 28);     // the walk's arm swing each way, degrees (110 swung them up level, a march)
        zox_setv(e, IKTarget, float3_zero);  // its hand reaches with ik (bones/ik), off until a driver weighs in
        zox_setv(e, IKWeight, 0);
        zox_setv(e, IKTargetRotation, quaternion_identity);
        // the right swings (actions), the left is the off hand
        if (is_right_side) {
            zox_link(world, b->skeleton, ShoulderBoneLink, e);
        } else {
            zox_link(world, b->skeleton, OffShoulderBoneLink, e);
        }
    }
    if (zox_has(part, Hand)) {
        zox_add(e, HandBone);
        if (is_right_side) {
            zox_link(world, b->skeleton, HandBoneLink, e);
        }
        spawn_finger_bones(world, b, &bone, slot, part);
    }
    if (zox_has(part, Thigh)) {
        zox_add(e, ThighBone);
        zox_set(e, SwingState, { 1 });
        zox_set(e, SwingAngle, { 25 });  // the walk's stride each way, degrees (60 scissored, tst walk_views)
        zox_setv(e, IKTarget, float3_zero);  // its foot plants with ik (bones/ik), off until a skeleton plants its feet
        zox_setv(e, IKWeight, 0);
        zox_setv(e, FootPlant, float3_zero);
        zox_setv(e, FootFacing, float3_zero);
        zox_setv(e, FootStepFrom, float3_zero);
        zox_setv(e, FootLift, 0);
        zox_setv(e, FootStep, 0);
    }
    // Now Recursively add parts
    iter it2 = zox_children(world, slot);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e2 = it2.entities[j];
            if (!zox_valid(e2) || !zox_has(e2, Slot)) {
                continue;
            }
            // its parent is set as it spawns (spawn_body_bone, non fragmenting): a ChildOf here too gave every
            //  humanoid ~45 tables of its own (tst tables_stream)
            spawn_part_bones(world, b, &bone, e2, zox_get_link(world, e2, DataLink));
        }
    }
}

// Spawns bones under the characters skeleton child, from its body parts
// NOTE: We could delete only bones that are linked to updated parts here, but that is a refactor, perhaps later
void character_bone_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BodySize);
    zox_sys_in(BlockScale);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BodySize, bsize);
        zox_sys_i(BlockScale, bscale);
        zox_sys_o(BodyDirty, body_dirty);
        if (body_dirty->value != zox_generate_body_bones) {
            continue;
        }
        // NOTE: Waits for the skeleton to spawn
        entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks)) {
            continue;
        }
        BoneLinks* bones = zox_getm(skeleton, BoneLinks);
        // NOTE: Deletes old bones, and old parts, spawns new ones
        // a bone keeps its index over a rebuild (matched by its slot), the index of one gone (a hat taken off) is its
        //  parent's, and new ones go on the end: the old skeleton mesh draws until the new one swaps in, its weights
        //  are by index, and every bone after the hat shifting down one drew it all glitched (tst bone_rebuild)
        const int old_length = bones->length;
        entity old_bones[zox_bones_max];
        entity old_slots[zox_bones_max];
        // the pose the old bones had, whether they kept a rest place (RestPosition3D), and the world transform the
        //  skeleton draws with (TransformMatrix), else new bones draw a frame at identity and a tracked view jumps when
        //  a refresh recreates its chest
        typedef struct { float4 local; float4 rotation; float3 position; float4x4 matrix; byte has_rest; } bone_pose;
        bone_pose old_pose[zox_bones_max];
        for (int k = 0; k < old_length && k < zox_bones_max; k++) {
            const entity old_bone = bones->value[k];
            old_bones[k] = old_bone;
            old_slots[k] = 0;
            old_pose[k] = (bone_pose) { quaternion_identity, quaternion_identity, float3_zero, float4x4_identity, 0 };
            if (zox_valid(old_bone) && zox_has(old_bone, TransformMatrix)) {
                old_slots[k] = zox_getv(old_bone, BoneSlot);
                old_pose[k] = (bone_pose) {
                    zox_getv(old_bone, LocalRotation3D),
                    zox_getv(old_bone, Rotation3D),
                    zox_getv(old_bone, Position3D),
                    zox_getv(old_bone, TransformMatrix),
                    zox_has(old_bone, RestPosition3D)
                };
            }
        }
        // what rides on the old bones (the camera on the head, a held item on the hand) is taken off them, and put on
        //  the bone at the same index right away: the HeadBoneLink to the new head is deferred (still the old one), the
        //  camera fell off, place_camera_head_system reset its look and the arm that follows it snapped
        enum { riders_max = 16 };
        entity riders[riders_max];
        int rider_bones[riders_max];
        int riders_length = 0;
        for (int k = 0; k < old_length && k < zox_bones_max; k++) {
            const entity old_bone = old_bones[k];
            // an index that was its parent's (a bone gone) has its riders found at the parent's own index
            byte first = 1;
            for (int j = 0; j < k && first; j++) {
                first = old_bones[j] != old_bone;
            }
            if (!first || !zox_valid(old_bone)) {
                continue;
            }
            iter rit = zox_children(world, old_bone);
            while (zox_children_next(rit)) {
                for (int j = 0; j < rit.count; j++) {
                    const entity rider = rit.entities[j];
                    if (zox_has(rider, Bone) || riders_length >= riders_max) {
                        continue;
                    }
                    riders[riders_length] = rider;
                    rider_bones[riders_length++] = k;
                }
            }
        }
        for (int k = 0; k < riders_length; k++) {
            zox_set_parent(world, riders[k], 0);
        }
        // the camera is kept even when it wasn't found on a bone
        entity camera = zox_get_child_by_id_recursive(world, e, zox_id(Camera));
        if (zox_valid(camera)) {
            zox_set_parent(world, camera, 0);
        }
        entity root_bone = zox_get_child_by_id(world, skeleton, zox_id(Bone));
        if (zox_valid(root_bone)) {
            zox_delete(root_bone);
        }
        resize_BoneLinks(bones, 0);
        float3 half_bounds = float3_scale(byte3_to_float3(bsize->value), bscale->value * 0.5f);
        if (dbg_log) {
            zox_log("+ [%s] is Spawning Bones", zox_get_name(e));
            zox_log("   - Size [%ix%ix%i]", bsize->value.x, bsize->value.y, bsize->value.z);
            zox_log("   - Bounds [%fx%fx%f]", half_bounds.x, half_bounds.y, half_bounds.z);
        }
        entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (!zox_valid(chest_slot)) {
            continue;
        }
        entity chest_part = zox_get_link(world, chest_slot, DataLink);
        // each body entry's bone (0, the chest, until set), for the meshes' weights
        const entity vox = zox_get_link(world, e, VoxLink);
        CombineBones* table = zox_valid(vox) && zox_has(vox, CombineBones) ? zox_getm(vox, CombineBones) : NULL;
        if (table) {
            resize_CombineBones(table, zox_get(vox, CombineList)->length);
            memset(table->value, 0, table->length);
        }
        entity new_slots[256];
        byte new_parents[256];
        float3 new_locals[256];
        part_bones spawning = { skeleton, bones, half_bounds, bscale->value, vox, table, new_slots, new_parents, new_locals };
        spawn_part_bones(world, &spawning, NULL, chest_slot, chest_part);
        // the spawned bones (in spawn order) placed at their old indexes
        const int new_length = bones->length;
        entity spawned[256];
        memcpy(spawned, bones->value, sizeof(entity) * new_length);
        int placed[256 + zox_bones_max];    // a final index's spawned bone
        byte matched[256 + zox_bones_max];  // it was the same bone (its pose carries over)
        int primary[256];                   // a spawned bone's final index
        for (int j = 0; j < new_length; j++) {
            primary[j] = -1;
        }
        int length = 0;
        if (old_length <= zox_bones_max) {
            for (int k = 0; k < old_length; k++) {
                int found = -1;
                for (int j = 0; j < new_length && old_slots[k] && found < 0; j++) {
                    if (new_slots[j] == old_slots[k] && primary[j] < 0) {
                        found = j;
                    }
                }
                matched[k] = found >= 0;
                if (found < 0) {
                    // gone: its parent's bone (before it, so already placed), the chest if none
                    //  an index already its parent's (gone before) stays with that bone
                    found = k ? placed[0] : 0;
                    int from = -1;
                    for (int j = 0; j < k && from < 0; j++) {
                        if (old_bones[j] == old_bones[k]) {
                            from = j;
                        }
                    }
                    const entity old_parent = from < 0 && zox_valid(old_bones[k]) ? zox_get_parent(world, old_bones[k]) : 0;
                    for (int j = 0; j < k && from < 0 && old_parent; j++) {
                        if (old_bones[j] == old_parent) {
                            from = j;
                        }
                    }
                    if (from >= 0) {
                        found = placed[from];
                    }
                } else {
                    primary[found] = k;
                }
                placed[length++] = found;
            }
        }
        for (int j = 0; j < new_length; j++) {
            if (primary[j] < 0) {
                matched[length] = 0;
                primary[j] = length;
                placed[length++] = j;
            }
        }
        // too many for the shader (zox_bones_max), or it went wrong: the spawn order (the old mesh glitches until swapped)
        byte stable = length <= zox_bones_max;
        for (int j = 0; j < new_length && stable; j++) {
            stable = primary[j] >= 0;
        }
        if (!stable) {
            length = new_length;
            for (int j = 0; j < new_length; j++) {
                placed[j] = j;
                primary[j] = j;
                matched[j] = 0;
            }
        }
        resize_BoneLinks(bones, length);
        for (int k = 0; k < length; k++) {
            bones->value[k] = spawned[placed[k]];
        }
        // the parts table points at the final indexes
        for (int k = 0; table && k < table->length; k++) {
            if (table->value[k] < new_length) {
                table->value[k] = primary[table->value[k]];
            }
        }
        // the pose carried over, a new bone (a hat put on) starts where its parent is
        for (int j = 0; j < new_length; j++) {
            const int k = primary[j];
            int from = k < old_length && matched[k] ? k : -1;
            if (from < 0) {
                const int parent_final = primary[new_parents[j]];
                from = parent_final < old_length && matched[parent_final] ? parent_final : -1;
                if (from < 0) {
                    continue;
                }
                zox_setv(spawned[j], Rotation3D, old_pose[from].rotation);
                zox_setv(spawned[j], Position3D, old_pose[from].position);
                zox_setv(spawned[j], TransformMatrix, old_pose[from].matrix);
                continue;
            }
            zox_setv(spawned[j], LocalRotation3D, old_pose[from].local);
            // its rest place the new parts' (the old one held a body without its feet at its old height, floating)
            if (old_pose[from].has_rest) {
                zox_setv(spawned[j], RestPosition3D, new_locals[j]);
            }
            zox_setv(spawned[j], Rotation3D, old_pose[from].rotation);
            zox_setv(spawned[j], Position3D, old_pose[from].position);
            zox_setv(spawned[j], TransformMatrix, old_pose[from].matrix);
            // its deletion is deferred, the old bone still reads
            ik_carry(world, old_bones[from], spawned[j]);
        }
        // the riders (the camera too) on the bone at their index (a hat's on the head)
        for (int k = 0; k < riders_length; k++) {
            if (stable && rider_bones[k] < length) {
                zox_set_parent(world, riders[k], bones->value[rider_bones[k]]);
            } else if (riders[k] != camera) {
                zox_delete(riders[k]);  // the hold system makes a held item again
            }
            // else the camera is put on the new head when the skeleton updates (its look reset)
        }
        // near, its new bones bodies too (bones/fun/bodies.c)
        if (zox_has(e, SimulationNear)) {
            bone_bodies_add(world, skeleton);
        }
        body_dirty->value = zox_generate_body_end;
        zox_add(skeleton, SkeletonDirty);
    }
    zox_sys_on_end();
} zoxd_system(character_bone_spawn_system);
