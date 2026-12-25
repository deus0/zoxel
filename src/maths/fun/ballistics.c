// a throw: the velocity that takes a body from one point to another in `seconds`, falling at `gravity` on the way
//  (exact with physics' steps, which are: physics/fun/_.c)
static inline float3 ballistic_velocity(float3 from, float3 to, float3 gravity, float seconds) {
    return float3_sub(float3_scale(float3_sub(to, from), 1 / seconds), float3_scale(gravity, 0.5f * seconds));
}

// where a thrown body is, `seconds` after it left
static inline float3 ballistic_position(float3 from, float3 velocity, float3 gravity, float seconds) {
    return float3_add(from, float3_add(float3_scale(velocity, seconds), float3_scale(gravity, 0.5f * seconds * seconds)));
}
