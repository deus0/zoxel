// The walk's limbs, in step: each posed from its skeleton's SwingPhase and SwingBlend (arm_control.c)
//  - legs swing from the hips (SwingAngle each way), the one swinging ahead bends its knee to lift its foot, straight
//    again as it lands; arms swing against them, elbows a little bent, more as the arm comes ahead
//  - standing (SwingBlend 0) the legs are still, the arms sway a little
//  - arms slerp towards their target, smoothing any other snaps (i.e. shoulder raise ending), legs are on it (the
//    blend eases them); the elbows and knees are the walk's while it swings their limb (arm_ik, leg_ik leave them be
//    at weight 0)
//  - crouched (CrouchBlend) the thighs tip ahead and the knees bend back twice as far, so the feet stay under the
//    hips (the body lowered by arm_control.c), the feet turned back level; the walk swings on top
//  - running (RunBlend) a longer stride, the knee lifted higher ahead and the heel kicked up behind, the stance knee
//    bent as it passes under; the arms swing further, the elbows bent near square
//  - in the air (AirBlend) by its rise (up or down, its velocity): pushing off the legs trail straight and the arms
//    swing up; at the top the knees tuck up; coming down the legs reach down for the ground, the arms ahead; a long
//    fall (faster than a jump comes down) the legs bent apart and the arms out to the sides for balance
//  - off balance (Balance's brace) the arms go out to the sides, the one it tips away from highest, and reach the way it
//    tips to meet the ground: ahead of it falling ahead, back behind it falling back
//  - x turns a limb: less ahead, more back (a shin's more bends its knee, a forearm's less its elbow); z out to its
//    side (the right's -z)
#define walk_follow_rate 18.0f     // how fast an arm slerps to its swing
#define walk_idle_arm_angle 5.0f    // degrees each way, standing
#define walk_knee_lift 55.0f        // the knee's most bend, mid swing ahead
#define walk_knee_bend 4.0f         // and always, walking
#define walk_elbow_bend 12.0f       // the elbow's bend, walking
#define walk_elbow_lift 18.0f       // more as the arm swings ahead
#define walk_elbow_carry 35.0f      // and carrying an item: a blade up ahead, off the ground
#define crouch_angle 55.0f          // crouched, the thighs ahead, the knees twice it (the feet under the hips), degrees
#define crouch_arms 15.0f           // and the arms a little ahead, elbows bent more
#define crouch_knee_lift 0.4f       // crouched, of the step's knee lift (bent already, it folded the leg up, 168 degrees)
#define walk_run_stride 0.6f             // running, the stride's more, of the walk's
#define walk_run_knee_lift 45.0f         // and the knee's more lift ahead
#define walk_run_heel_kick 50.0f         // the heel kicked up, the leg behind swinging ahead
#define walk_run_stance_bend 20.0f       // the stance knee bent passing under the body
#define walk_run_arm_swing 0.7f          // the arms' more swing, of the walk's
#define walk_run_elbow_bend 70.0f        // the elbows' more bend
#define walk_air_rise_speed 5.0f         // metres a second up or down: all the way pushing off or reaching down
#define walk_air_fall_from 6.5f          // metres a second down: faster, a fall (not a jump coming down), all by walk_air_fall_full more
#define walk_air_fall_full 3.5f
#define walk_air_tuck_thigh 85.0f        // at the top, the thighs up ahead
#define walk_air_tuck_knee 125.0f
#define walk_air_step 8.0f               // one leg ahead of the other in the air
#define walk_air_arms_up 140.0f          // pushing off, the arms swung up ahead
#define walk_air_arms_top 65.0f          // at the top, ahead and up
#define walk_air_arms_down 35.0f         // coming down, ahead and down for the landing
#define walk_fall_thigh 20.0f            // a long fall's legs: ahead, bent, apart
#define walk_fall_knee 45.0f
#define walk_fall_spread 14.0f
#define walk_fall_arms_out 65.0f         // its arms out to the sides
#define walk_air_elbow_up 65.0f          // the elbows bent in the air: pushing off, at the top, coming down
#define walk_air_elbow_top 80.0f
#define walk_air_elbow_down 55.0f
#define walk_fall_elbow 25.0f            // a long fall's, the arms out
#define walk_brace_out 40.0f             // off balance, the arms out to the sides
#define walk_brace_counter 30.0f         // more, the one it tips away from
#define walk_brace_ahead 75.0f           // reaching ahead as it tips ahead
#define walk_brace_back 45.0f            // and back as it tips back
#define walk_brace_elbow 28.0f

// a shoulder's arm hangs with an item in its hand (HoldingItem: the right's), not a tracked one (IKHeld)
static inline byte arm_carries(ecs* world, entity shoulder) {
    const entity skeleton = zox_get_link(world, shoulder, SkeletonLink);
    return zox_valid(skeleton) && zox_has(skeleton, HoldingItem) && !zox_has(shoulder, IKHeld) &&
        zox_get_link(world, skeleton, ShoulderBoneLink) == shoulder;
}

// a skeleton's motion this frame (arm_control.c): its walk's phase and blend, and how it crouches, runs, is in the air
typedef struct {
    float phase;
    float blend;
    float crouch;
    float run;
    float air;
    float rise;     // in the air, -1 coming down fast .. 1 going up fast
    float fall;     // a long fall's, 0 .. 1
    float brace;    // off balance, 0 .. 1 (sys/balance.c), and the way it tips: to its +x side, ahead
    float tip_side;
    float tip_ahead;
} walk_motion;

// a bone's child bone, along its limb (a thigh's shin, a shin's foot)
static inline entity bone_child_bone(ecs* world, entity bone) {
    return zox_get_child_by_id(world, bone, zox_id(Bone));
}

static inline void walk_bend(ecs* world, entity bone, float degrees, float t) {
    if (!zox_valid(bone)) {
        return;
    }
    LocalRotation3D* rotation = zox_getm(bone, LocalRotation3D);
    const float4 target = euler_to_quaternion((float3) { degrees * degrees_to_radians, 0, 0 });
    rotation->value = quaternion_normalize2(quaternion_slerp(rotation->value, target, t));
}

// which of its body's legs swing together, 1 or -1: a right against a left, and against the one ahead or behind it on
//  its own side (four legs trot, six step three and three); places the legs' at rest, the body's space
#define walk_legs_max 8
static inline float walk_leg_sign(const float3* places, byte count, byte leg) {
    const byte right = places[leg].x < 0;
    byte ahead = 0;     // legs ahead of it on its side
    for (byte i = 0; i < count; i++) {
        ahead += i != leg && (places[i].x < 0) == right && places[i].z > places[leg].z + 0.001f;
    }
    return (right ? 1 : -1) * (ahead & 1 ? -1 : 1);
}

// a leg's walk this frame, degrees (x: less ahead, more back): its thigh's turn, its knee's bend, its spread out
//  - its sign (walk_leg_sign: a right leg's 1, a left's -1) swings it against the others
// lifted: the knee's lift as it swings ahead (posing the leg); without it, the leg as it carries the body (its bob:
//  the lifted swinging leg counted as the longer one for a moment each step, two bumps a step, shaky walking)
static inline void walk_leg_angles(float swing_angle, float sign, const walk_motion* m, byte lifted, float* thigh,
    float* knee, float* spread)
{
    const float ahead = -cosf(m->phase) * sign;     // > 0 swinging ahead (x falling)
    const float behind = sinf(m->phase) * sign;     // > 0 the thigh back
    const float crouched = m->crouch * crouch_angle;
    const float lift = lifted ? (walk_knee_lift + walk_run_knee_lift * m->run) * (1 - (1 - crouch_knee_lift) * m->crouch) : 0;
    const float kick = lifted ? walk_run_heel_kick * m->run * fmaxf(0, behind) : 0;
    const float under = walk_run_stance_bend * m->run * (1 - fabsf(behind));
    *thigh = behind * swing_angle * (1 + walk_run_stride * m->run) * m->blend - crouched;
    *knee = 2 * crouched + m->blend * (walk_knee_bend + under + (lift + kick) * fmaxf(0, ahead));
    *spread = 0;
    if (m->air <= 0) {
        return;
    }
    // in the air: pushing off (rise 1), tucked at the top (0), reaching down (-1); a long fall's apart
    const float up = fmaxf(0, m->rise), down = fmaxf(0, -m->rise), tuck = 1 - up - down;
    float air_thigh = -walk_air_tuck_thigh * tuck + 10 * up - 25 * down + walk_air_step * sign * (1 - m->fall);
    float air_knee = walk_air_tuck_knee * tuck + 15 * up + 20 * down;
    air_thigh = float_lerp(air_thigh, -walk_fall_thigh + 6 * sign, m->fall);
    air_knee = float_lerp(air_knee, walk_fall_knee, m->fall);
    *thigh = float_lerp(*thigh, air_thigh, m->air);
    *knee = float_lerp(*knee, air_knee, m->air);
    *spread = walk_fall_spread * m->fall * m->air;
}

// a limb's walk pose this frame: phase and blend its skeleton's (arm_control.c), limb 1 a leg (its sign)
//  - posed by arm_control_system with its skeleton, on its thread: as systems of their own the limbs were split
//    across workers and some read the skeleton's phase before it moved (one leg a frame behind the other)
static inline void walk_limb(ecs* world, entity e, const walk_motion* m, byte limb, float sign, float follow_t) {
    const entity child = bone_child_bone(world, e);
    const float out = zox_getv(e, LocalPosition3D).x < 0 ? -1 : 1;     // its side's z turn out
    if (limb) {
        // legs on their swing, not eased: the body bobs from it this frame (arm_control.c), eased they lagged it (at
        //  10 frames a second a whole step) and the stance foot rose and sank 8cm
        float thigh, knee, spread;
        walk_leg_angles(zox_getv(e, SwingAngle), sign, m, 1, &thigh, &knee, &spread);
        zox_getm(e, LocalRotation3D)->value = euler_to_quaternion((float3) { thigh * degrees_to_radians, 0,
            spread * out * degrees_to_radians });
        // the knee: its shin, and its foot level again from the crouch
        walk_bend(world, child, knee, 1);
        walk_bend(world, zox_valid(child) ? bone_child_bone(world, child) : 0, -m->crouch * crouch_angle, 1);
        return;
    }
    // arms against the legs, a little sway standing, eased (smoothing a raise ending)
    const float angle = (walk_idle_arm_angle + ((float) zox_getv(e, SwingAngle) - walk_idle_arm_angle) * m->blend) *
        (1 + walk_run_arm_swing * m->run);
    const float swing = sinf(m->phase) * out;
    const float crouched = m->crouch * crouch_arms;
    float x = swing * angle - crouched, z = 0;
    // in the air: up pushing off, ahead at the top, lower coming down; a long fall's out to the sides
    const float up = fmaxf(0, m->rise), down = fmaxf(0, -m->rise), tuck = 1 - up - down;
    const float air_x = float_lerp(-(walk_air_arms_up * up + walk_air_arms_top * tuck + walk_air_arms_down * down), -20, m->fall);
    x = float_lerp(x, air_x, m->air);
    z = (10 + (walk_fall_arms_out - 10) * m->fall) * m->air * out;
    x = float_lerp(x, m->tip_ahead > 0 ? -walk_brace_ahead * m->tip_ahead : -walk_brace_back * m->tip_ahead, m->brace);
    z = float_lerp(z, (walk_brace_out - walk_brace_counter * m->tip_side * out) * out, m->brace);
    const float4 target = euler_to_quaternion((float3) { x * degrees_to_radians, 0, z * degrees_to_radians });
    LocalRotation3D* rotation = zox_getm(e, LocalRotation3D);
    rotation->value = quaternion_normalize2(quaternion_slerp(rotation->value, target, follow_t));
    // the elbow: the upper arm's child, the forearm (bending is less x)
    const entity elbow = zox_valid(child) ? bone_child_bone(world, child) : 0;
    const float more = fmaxf(0, -swing);   // the arm ahead
    const float bend = m->blend * (walk_elbow_bend + walk_elbow_lift * more + walk_run_elbow_bend * m->run) + 2 * crouched +
        arm_carries(world, e) * walk_elbow_carry;
    const float air_bend = float_lerp(walk_air_elbow_up * up + walk_air_elbow_top * tuck + walk_air_elbow_down * down,
        walk_fall_elbow, m->fall);
    walk_bend(world, elbow, -float_lerp(float_lerp(bend, air_bend, m->air), walk_brace_elbow, m->brace), follow_t);
}
