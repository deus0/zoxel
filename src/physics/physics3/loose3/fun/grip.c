// A hand's hold (grip3): a critically damped spring to its place, solved with everything else that pushes the body, so it's
//  steady at any frame rate and mass. Each push is given back to its holder
#define loose_grip_rate 11.0f       // times a second it would swing without its damping
#define loose_palm_grip 0.6f        // a palm's, of how hard it presses

typedef struct {
    int holder, body;
    grip3* grip;
    float3 pushed;
    float3 twisted;
    float3 off;         // metres its point is off its place
    float3 turned;      // radians it's off its turn
} loose_hold;

// held or pushed with all its strength it still doesn't come: its holder's legs don't take it away from its own hands (nor
//  into them, pushing), what's left of its way is lost under its feet
static void loose_hold_stop(loose_hold* h, loose_body* bodies, const float dt) {
    loose_body* holder = &bodies[h->holder];
    const loose_body* b = &bodies[h->body];
    const float pushed = float3_length(h->pushed);
    if (pushed < h->grip->strength * dt * 0.99f || pushed <= 0) {
        return;
    }
    const float3 way = physics3_flatten(float3_scale(h->pushed, 1 / pushed), holder->up);      // the way it's pulled, or pushed
    const float along = float3_length(way);
    if (along < 0.3f || float3_dot(h->off, way) > 0.01f) {
        return;
    }
    const float3 ahead = float3_scale(way, 1 / along);
    const float goes = float3_dot(holder->velocity, ahead);
    const float comes = fmaxf(0, float3_dot(loose_velocity_at(b, float4_rotate_float3(b->rotation, h->grip->at)), ahead));
    if (goes > comes) {
        const float3 stopped = float3_scale(ahead, comes - goes);
        loose_push(holder, float3_zero, float3_scale(stopped, holder->mass), 1);
        h->grip->stopped = float3_add(h->grip->stopped, stopped);
    }
}

// a spring as this frame's step has it: how much of it gives, and the speed that closes a metre
typedef struct { float gives; float closes; } loose_spring;
static inline loose_spring loose_spring_new(const float ease, const float dt) {
    const float rate = 2 * (float) M_PI * loose_grip_rate;
    const float stiff = rate * rate / ease, damp = 2 * rate / ease;
    const float gives = 1 / (dt * (damp + dt * stiff));
    return (loose_spring) { gives, dt * stiff * gives };
}

static void loose_hold_find(const loose_body* bodies, loose_hold* h) {
    const loose_body* b = &bodies[h->body];
    const float3 at = float3_add(b->box.centre, float4_rotate_float3(b->rotation, h->grip->at));
    h->off = float3_sub(at, h->grip->to);
    h->turned = physics3_rotation_turn(quaternion_rotate(h->grip->turn, quaternion_inverse(b->rotation)));
    h->pushed = h->twisted = float3_zero;
}

static inline float3 loose_within(const float3 v, const float most) {
    const float length = float3_length(v);
    return length > most ? float3_scale(v, length > 0 ? most / length : 0) : v;
}

static float loose_hold_give(loose_hold* h, loose_body* bodies, const float3 r, const float3 pushed) {
    const float3 push = float3_sub(pushed, h->pushed);
    h->pushed = pushed;
    loose_push(&bodies[h->body], r, push, 1);
    loose_push(&bodies[h->holder], float3_zero, float3_scale(push, -1), 1);
    return float3_length(push) * (bodies[h->body].light + bodies[h->holder].light);
}

static float loose_hold_solve(loose_hold* h, loose_body* bodies, const float dt) {
    loose_body* b = &bodies[h->body];
    const loose_body* holder = &bodies[h->holder];
    const grip3* grip = h->grip;
    const float3 r = float4_rotate_float3(b->rotation, grip->at);
    const float3 goes = float3_add(holder->velocity, grip->carry);
    const float most = grip->strength * dt;
    const float3 past = float3_sub(loose_velocity_at(b, r), goes);
    if (!float3_equals(grip->press, float3_zero)) {
        // a palm: only away from it, and what slides under it gripped
        const float ease = loose_ease(b, r, grip->press) + holder->light;
        const loose_spring spring = loose_spring_new(ease, dt);
        const float had = float3_dot(h->pushed, grip->press);
        const float wants = -(float3_dot(past, grip->press) + float3_dot(h->off, grip->press) * spring.closes + spring.gives * had) / (ease + spring.gives);
        const float pressed = clampf(had + wants, 0, most);
        const float3 slides = physics3_flatten(past, grip->press);
        const float3 along = loose_within(float3_sub(physics3_flatten(h->pushed, grip->press), float3_scale(slides, 0.5f / ease)), pressed * loose_palm_grip);
        return loose_hold_give(h, bodies, r, float3_add(float3_scale(grip->press, pressed), along));
    }
    float3 pushed = h->pushed;
    for (byte i = 0; i < 3; i++) {
        float3 way = float3_zero;
        *float3_axis(&way, i) = 1;
        const float ease = loose_ease(b, r, way) + holder->light;
        const loose_spring spring = loose_spring_new(ease, dt);
        *float3_axis(&pushed, i) -= (float3_dot(past, way) + float3_dot(h->off, way) * spring.closes + spring.gives * float3_dot(h->pushed, way)) / (ease + spring.gives);
    }
    const float changed = loose_hold_give(h, bodies, r, loose_within(pushed, most));
    if (!grip->twist) {
        return changed;
    }
    const float3 turning = float3_sub(b->spin, grip->spin);
    float3 twisted = h->twisted;
    for (byte i = 0; i < 3; i++) {
        float3 way = float3_zero;
        *float3_axis(&way, i) = 1;
        const float ease = float3_dot(way, loose_turned(b, way));
        const loose_spring spring = loose_spring_new(ease, dt);
        *float3_axis(&twisted, i) -= (float3_dot(turning, way) - float3_dot(h->turned, way) * spring.closes + spring.gives * float3_dot(h->twisted, way)) / (ease + spring.gives);
    }
    twisted = loose_within(twisted, grip->twist * dt);
    const float3 twist = float3_sub(twisted, h->twisted);
    loose_twist(b, twist, 1);
    h->twisted = twisted;
    return fmaxf(changed, float3_length(loose_turned(b, twist)) * b->radius);
}
