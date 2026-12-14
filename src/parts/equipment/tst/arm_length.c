#ifndef zox_module_universe
// tst: arm_length, a body's arms built to its ArmLength (sys/combine.c: the upper arms' and forearms' heights)
//  - body_views' character (its realm's parts), built again as a 1.5m wearer and a 1.9m one (HeightFloat, ArmLength
//    an average person's for each: xr_player_arm 0.6m at 1.7m), as XR builds its player's (xr_hands_height)
//  - each arm at rest, its shoulder's pivot to its palm's middle (the grip), within a voxel or two of its ArmLength;
//    the 1.9m one's longer
//  - run: bash bsh/tst.sh arm_length
const float zox_tst_arm_length_heights[2] = { 1.5f, 1.9f };
float zox_tst_arm_length_arms[2] = { -1, -1 };
byte zox_tst_arm_length_index = 0;
int zox_tst_arm_length_frames = 0;

// the right arm at rest, its shoulder's pivot to its hand's middle, metres
static float zox_tst_arm_length_measure(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; bones && i < bones->length; i++) {
        ik_arm arm;
        const entity bone = bones->value[i];
        if (zox_has(bone, ShoulderBone) && zox_getv(bone, BonePosition).x < 0 && ik_arm_find(world, bone, &arm)) {
            const entity hand = arm.bones[arm.length - 1];
            return float3_distance(zox_getv(bone, BonePosition), zox_getv(hand, BoneCentre)) / default_vox_scale;
        }
    }
    return -1;
}

byte zox_tst_arm_length_ready(ecs* world) {
    if (zox_tst_body_views_stage < 3) {
        zox_tst_body_views_ready(world);
        return 0;
    }
    const entity character = zox_tst_body_views_character;
    if (!zox_valid(character) || zox_tst_arm_length_index >= 2) {
        return 1;
    }
    zox_setv(character, Position3D, zox_tst_body_views_spot);
    const float height = zox_tst_arm_length_heights[zox_tst_arm_length_index];
    if (!zox_tst_arm_length_frames++) {
        zox_setv(character, HeightFloat, height);
        zox_setv(character, ArmLength, 0.6f * height / 1.7f);
        zox_setv(character, BodyDirty, zox_generate_body_start);
        return 0;
    }
    const entity skeleton = get_skeleton(world, character);
    const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;
    zox_tst_waiting = "the body built again";
    if (zox_tst_arm_length_frames < 5 || zox_getv(character, BodyDirty) != zox_generate_body_end || !bones || !bones->length) {
        return 0;
    }
    zox_tst_arm_length_arms[zox_tst_arm_length_index++] = zox_tst_arm_length_measure(world, skeleton);
    zox_tst_arm_length_frames = 0;
    return 0;
}

void zox_tst_arm_length_check(ecs* world) {
    (void) world;
    for (byte i = 0; i < 2; i++) {
        const float want = 0.6f * zox_tst_arm_length_heights[i] / 1.7f;
        zox_log("[tst] arm_length: a [%.1f]m wearer's arm [%.3f]m (want [%.3f])", zox_tst_arm_length_heights[i],
            zox_tst_arm_length_arms[i], want);
        zox_tst_check(fabsf(zox_tst_arm_length_arms[i] - want) < 0.04f, "a [%.1f]m wearer's arm is [%.3f]m, not [%.3f]",
            zox_tst_arm_length_heights[i], zox_tst_arm_length_arms[i], want);
    }
    zox_tst_check(zox_tst_arm_length_arms[1] - zox_tst_arm_length_arms[0] > 0.1f, "the 1.9m wearer's arm isn't longer [%.3f] [%.3f]",
        zox_tst_arm_length_arms[0], zox_tst_arm_length_arms[1]);
}

void zox_tsts_arm_length(ecs* world) {
    zox_tst_add("arm_length", zox_tst_arm_length_ready, zox_tst_arm_length_check, 240);
    zox_tst_set_game("arm_length");
    zox_tst_set_setup("arm_length", NULL, 1);
}

#endif
