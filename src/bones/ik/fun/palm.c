// The right arm held out straight at a point, the palm to it, the fingers up (a ball that beams a pal in): over its guard
//  (sys/swing.c), and the upper body turns with it, so a point beside or behind is reached too, the legs and the look left be
#define palm_twist_most 1.1f    // radians the upper body turns, half the way to it at most
#define palm_open_most 1.9f     // the arm from the chest's front, out to its own side
#define palm_cross_most 0.8f    // and across the body
#define palm_round 2.2f         // further round than this to the other side it goes round by its own
#define palm_reach 0.92f        // of the arm

typedef struct {
    float3 point;
    float blend;
    float twist;
} palm_out;

// held out to a point for this long, said again to keep it there
void skeleton_palm_out(ecs* world, entity skeleton, float3 point, float seconds) {
    zox_setv(skeleton, PalmTarget, point);
    zox_setv(skeleton, PalmHold, seconds);
    if (!zox_has(skeleton, PalmBlend)) {
        zox_setv(skeleton, PalmBlend, 0);
    }
}

// a way's turn from the body's front, for the right arm (it's on -x): behind, round by its side
static inline float palm_turn(float3 way) {
    const float turn = way.x || way.z ? atan2f(way.x, way.z) : 0;
    return turn > palm_round ? turn - 2 * (float) M_PI : turn;
}

static inline float palm_twist(const skeleton_now* now, float3 point) {
    const float3 way = float4_rotate_float3(quaternion_inverse(now->now_rotation), float3_sub(point, now->now_position));
    return clampf(palm_turn(way) * 0.5f, -palm_twist_most, palm_twist_most);
}

// from its shoulder to the point, as far round as the arm goes
static inline float3 palm_way(const skeleton_now* now, float3 from, const palm_out* palm) {
    const float3 way = float3_normalize(float4_rotate_float3(quaternion_inverse(now->now_rotation), float3_sub(palm->point, from)));
    const float turn = clampf(palm_turn(way), palm->twist - palm_open_most, palm->twist + palm_cross_most);
    const float level = sqrtf(way.x * way.x + way.z * way.z);
    return float4_rotate_float3(now->now_rotation, (float3) { sinf(turn) * level, way.y, cosf(turn) * level });
}

// the hand's turn (IKTargetRotation) with its palm that way: the right palm's the target's -x, its fingers -z
static inline float4 palm_rotation(float3 way) {
    return ik_turn_to((float3) { -1, 0, 0 }, (float3) { 0, 0, -1 }, way, float3_up);
}
