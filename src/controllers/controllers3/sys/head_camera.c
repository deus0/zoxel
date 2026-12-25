// NOTE: Sets camera position when body updates
// NOTE: We will use a camera negative Z from now on
// NOTE: Runs on skeletons, its owner character holds the CameraLink and BlockScale

// the camera at the eyes, in front of the face (+z), and in front of whatever is under it (a thick chest, a shirt):
//  bones in the head's column (covering its middle on x) and up to the neck push it forward, so looking down doesn't
//  see inside the body (a foot, its toes ahead, put the eyes 0.2m before the face: tst xr_hand_point). Bones' sizes
//  are half their size, about their parts' middles (BoneCentre, the skeleton's pose); the offset is from the head's
//  pivot (BonePosition, the neck)
#define head_eyes_ahead 0.054f      // metres (a block's a metre, default_vox_scale): two voxels of a depth 5 body

// a head built, with a size to put eyes on (head_camera_offset)
static inline byte head_has_eyes(ecs* world, entity head_bone) {
    return zox_has(head_bone, BoneSize) && zox_has(head_bone, BoneCentre) && zox_has(head_bone, BonePosition);
}

float3 head_camera_offset(ecs* world, entity skeleton, entity head_bone) {
    const float3 head_centre = zox_getv(head_bone, BoneCentre);
    const float3 head_size = zox_getv(head_bone, BoneSize);
    const float3 pivot = zox_getv(head_bone, BonePosition);
    float front = head_centre.z + head_size.z;
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; bones && i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || !zox_has(bone, BoneSize)) {
            continue;
        }
        const float3 centre = zox_getv(bone, BoneCentre);
        const float3 size = zox_getv(bone, BoneSize);
        if (fabsf(centre.x - head_centre.x) < size.x && centre.y + size.y > pivot.y && centre.z + size.z > front) {
            front = centre.z + size.z;
        }
    }
    // eyes a little above the head's middle (parts/ins/head.c), head_eyes_ahead in front of the face (a voxel of a
    //  depth 5 body, bending, the near plane met a hat's brim: tst xr_lean), the same at any body depth
    const float z = front - pivot.z + head_eyes_ahead * default_vox_scale;
    return (float3) { head_centre.x - pivot.x, head_centre.y - pivot.y + head_size.y * 0.15f, is_camera_positive_z ? z : -z };
}

// a first person camera takes a part of its body's walk bob (WalkBob), the rest taken off it: the whole of it, a
//  sharp low at every footfall, was too strong; the body keeps it all, its feet on the ground (tst walk_bob)
//  - not XR's: its eyes are the headset's
//  - its body off its feet (Balance), its eyes stay over the ground it lies on: its face down on it they were under it, nothing
//    to see
const float head_camera_bob = 0.3f;

#define head_camera_ground 0.12f    // metres its eyes stay over the ground, its body down

// how far its eyes (the head's space) have to come up off the ground its body lies on, in the head's space
static float3 head_camera_lift(ecs* world, entity skeleton, entity head, float3 eyes) {
    const entity character = zox_get_parent(world, skeleton);
    if (!zox_valid(character) || !zox_has(character, Bounds3D) || !zox_has(skeleton, Balance) ||
        zox_get(skeleton, Balance)->value.state < balance_falling) {
        return float3_zero;
    }
    const float3 up = character_up(world, character);
    const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
    const float4 rotation = zox_getv(head, Rotation3D);
    const float3 at = float3_add(zox_getv(head, Position3D), float4_rotate_float3(rotation, float3_scale(eyes, scale)));
    const obb box = obb_new(zox_getv(character, Position3D), zox_getv(character, Rotation3D), zox_getv(character, Bounds3D));
    const float ground = float3_dot(box.centre, up) - obb_reach(&box, up);
    const float lift = fmaxf(0, ground + head_camera_ground - float3_dot(at, up));
    return float3_scale(float4_rotate_float3(quaternion_inverse(rotation), up), lift / scale);
}

void head_camera_bob_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(WalkBob);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(WalkBob, bob);
        const entity head = zox_get_link(world, e, HeadBoneLink);
        const entity camera = zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
        if (!zox_valid(camera) || !head_has_eyes(world, head) || zox_has(camera, XrCamera) || !zox_has(camera, LocalPosition3D) || !zox_has(camera, CameraState) ||
            zox_getv(camera, CameraState) != zox_camera_state_first_person) {
            continue;
        }
        float3 eyes = head_camera_offset(world, e, head);
        eyes.y += bob->value * (1 - head_camera_bob);
        eyes = float3_add(eyes, head_camera_lift(world, e, head, eyes));
        zox_getm(camera, LocalPosition3D)->value = eyes;
    }
    zox_sys_on_end();
} zoxd_system(head_camera_bob_system);

// the bone the first person camera rides: the head, else the chest (the skeleton's root bone: a body built without a
//  head still gets its view, the eyes open on it, load_dark_hold)
static inline entity camera_view_bone(ecs* world, entity skeleton) {
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    return zox_valid(head) ? head : zox_get_child_by_id(world, skeleton, zox_id(Bone));
}

void place_camera_head_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity character = zox_get_parent(world, e);
        if (!zox_valid(character) || !zox_has(character, BlockScale)) {
            continue;
        }
        const entity head_bone = camera_view_bone(world, e);
        if (!zox_valid(head_bone)) {
            continue;
        }
        entity camera = zox_get_link(world, character, CameraLink);
        if (!zox_valid(camera)) {
            //zox_loge("Invalid Camera on Character %s",
            //    zox_getn(e));
            continue;
        }
        byte camera_state = zox_getv(camera, CameraState);
        if (camera_state != zox_camera_state_first_person) {
            continue;
        }
        const float3 camera_offset = head_camera_offset(world, e, head_bone);
        // A tracked headset keeps its eye offset over body/clothing rebuilds; bind-pose changes must not move the view
        //  - none yet: the camera let go of its last body (camera_detach), this one is new
        if (!zox_has(camera, XrCamera) || !zox_has(camera, LocalPosition3D) ||
            float3_length_squared(zox_getv(camera, LocalPosition3D)) == 0)
        {
            zox_setv(camera, LocalPosition3D, camera_offset);
        }
        // the look (its pitch) is kept when it's already on the head, a body update (its bones rebuilt) put it back
        //  there, a reset looked straight ahead again, and the raised arm follows the camera
        if (zox_get_parent(world, camera) != head_bone) {
            float3 euler = (float3) { 0, 0, 0 };    // 180
            if (is_camera_positive_z) {
                euler.y = 180;
            }
            // TODO: Remove euler use
            zox_setv(camera, Euler, euler);
            zox_setv(camera, LocalRotation3D,
                quaternion_from_euler(
                    float3_scale(
                        euler,
                        degrees_to_radians)));
            zox_set_parent(world, camera, head_bone);
        }
        if (dbg_log) {
            zox_log("Set Camera on Head (%s) at [%f]",
                zox_getn(head_bone),
                camera_offset.z);
        }
    }
    zox_sys_on_end();
} zoxd_system(place_camera_head_system);

