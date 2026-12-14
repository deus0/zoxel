// a finger's segments bend by its curl (FloatValue, 0 open to 1 closed), each segment a share of the whole bend
//  - fingers hang down the hand (-y), its palm +z: a curl turns each segment's tip to the palm, about x
//  - the thumb's first segment swings across the palm too, about z, to the hand's middle (its side, its pivot's)
#define finger_segment_bend 1.4f    // radians a closed segment turns (a fist's 3, ~240 degrees)
#define finger_thumb_cross 0.9f     // radians the thumb crosses the palm, closed

// a segment's turn by its finger's curl; the thumb's first (thumb_root) crosses the palm to the hand's middle, side its
//  pivot's (+1 on the hand's +x)
static inline float4 finger_segment_turn(float curl, byte thumb_root, float side) {
    if (thumb_root) {
        return quaternion_from_euler((float3) { -curl * finger_segment_bend * 0.5f, 0, -side * curl * finger_thumb_cross });
    }
    return quaternion_from_euler((float3) { -curl * finger_segment_bend, 0, 0 });
}

void on_finger_curl(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FloatValue);
    zox_sys_in(ByteValue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FloatValue, curl);
        zox_sys_i(ByteValue, finger);
        const byte thumb_root = !finger->value && zox_has(zox_get_parent(world, e), HandBone);
        const float side = zox_getv(e, LocalPosition3D).x < 0 ? -1 : 1;
        zox_setv(e, LocalRotation3D, finger_segment_turn(curl->value, thumb_root, side));
    }
}

// a hand bone's fingers curled, 0 open to 1 closed, curls[a finger] (5: the thumb, index, middle, ring, pinky)
void hand_bone_curl(ecs* world, entity bone, const float* curls) {
    iter it = zox_children(world, bone);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity e = it.entities[j];
            if (!zox_has(e, FingerBone)) {
                continue;
            }
            const float curl = curls[zox_getv(e, ByteValue) % 5];
            if (zox_getv(e, FloatValue) != curl) {
                zox_setv(e, FloatValue, curl);
            }
            hand_bone_curl(world, e, curls);
        }
    }
}
