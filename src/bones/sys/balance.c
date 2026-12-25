// A near body's balance (Balance on its skeleton: its bones bodies, SimulationNear): its centre of mass over its feet
//  - its shove is how fast it's pushed that it didn't mean: its velocity changing in a frame by more than its legs or drag
//    could (a hit's kick, another body, a wall it ran into), gone at the ground's drag. What stops it holds it up too: half,
//    and none of it at a run or slower (it stops on its feet).
//    A push weaker than its own legs' (balance_own_push) it walks with; a player's move says what it adds (balance_meant)
//  - an inverted pendulum: its centre of mass, as high as its bones' masses have it, tips off its rest place as the shove
//    leaves its feet behind (tip, tipping), faster the shorter it is. Where it would come to rest (tip + tipping / sqrt(g / h),
//    its capture point) is what its feet have to be under
//  - its feet hold it within what they stretch over (their hull, each foot's size round it): any number of legs, a body
//    with none by its box. Pressing past the capture point brings it back; past the hull it goes on tipping
//  - out of their hold its feet are asked to land where it's going (reach: ik/sys/feet.c steps them, one at a time)
//  - its chest leans as it tips (skeleton_motion_lean), its knees bend (LandDip), its arms go out and to where it tips (brace,
//    arm_swing.c), its head stays level (head_steady.c)
//  - no step can reach it (balance_step_most past its hull): it falls. Its movement locked, no balance, its box tipped over by
//    gravity, its arms out ahead of it (falling); on the ground limp (down); still a moment, it gets up at its own pace, knees
//    bent (rising), and tries again if something's in its way
//  - never falls: one without legs. One seen from does: a first person view goes over with its head, a headset's stays the
//    player's (xr/fun/body.c)
//  - its movement held by something else (dead, asleep, talking, caught): its balance is let go, that has its body
//  - steady it costs a look at its velocity; first in zoxp_update, before the walk poses it
#define balance_own_push 45.0f          // metres a second squared: the most its own legs change its speed (a run's start)
#define balance_own_most 1.2f           // and in a frame, metres a second: a slow frame still sees a shove
#define balance_shove_least 0.3f        // metres a second: less it doesn't feel
#define balance_shove_drag 6.0f         // a second: how fast a shove's gone (ground_friction3)
#define balance_tip_share 0.35f         // of a shove that tips it, the rest slides its feet too
#define balance_stopped_share 0.5f      // of what it loses against a wall
#define balance_stopped_from 2.5f       // metres a second: slower it stops on its feet (a run at a step up: tst walk_view)
#define balance_stopped_full 4.0f
#define balance_correct 1.0f            // how far past its capture point its feet press, of how far off it is
#define balance_slide_share 0.8f        // of the way a foot left behind drags after its body
#define balance_carry_rate 4.0f         // a second: how fast its body goes along with its tip, its feet after it
#define balance_foot 0.12f              // of its leg's length: a foot's size round its ankle
#define balance_foot_most 2.0f          // of its leg's length: a foot further from its place isn't one it stands on
#define balance_jump 0.5f               // metres in a frame past its speed's: it was put there
#define balance_step_time 0.15f         // seconds ahead a step catches it
#define balance_step_most 1.0f          // of its leg's length: the furthest a step reaches past what it stands on
#define balance_reach_most 0.75f        // and from its place
#define balance_lean_most 0.5f          // its chest's lean as it tips (1 is 45 degrees)
#define balance_dip 0.45f               // of a crouch, its knees bent as it stumbles
#define balance_brace_rate 14.0f        // how fast its arms go out
#define balance_calm_rate 4.0f          // and come back
#define balance_fall_spin 5.5f          // radians a second: the fastest it goes over
#define balance_fall_start 1.0f         // and the slowest
#define balance_fall_time 1.5f          // seconds: it's propped up by something, it gets up from there
#define balance_down_tilt 0.45f         // its up along the sky's: less it's down
#define balance_down_time 0.7f          // seconds it lies there
#define balance_down_most 3.0f          // and at the most, still sliding
#define balance_rise_spin 3.0f          // radians a second, getting up
#define balance_rise_time 2.5f          // seconds: it can't, it lies down again
#define balance_up_tilt 0.985f          // up again: 10 degrees off
#define balance_up_turn 0.03f           // radians off the way it faced
#define balance_rise_turn 8.0f          // of it turned back a second
#define balance_points_max (walk_legs_max + 1)

// what its balance is worked out from, across the ground: x along its right, y along its front
typedef struct {
    float3 up, right, front;
    float gravity;
    float height;       // its centre of mass off the ground
    float leg;          // its longest
    byte legs;
    byte stepping;      // one's on its way
    float2 feet[balance_points_max];    // those it stands on, from under its centre of mass at rest
    float foot;         // their size
    float3 pushed;      // its middle's push over them this frame (balance_push)
} balance_support;

static inline float2 balance_flat(const balance_support* s, float3 v) {
    return (float2) { float3_dot(v, s->right), float3_dot(v, s->front) };
}

static inline float3 balance_world(const balance_support* s, float2 v) {
    return float3_add(float3_scale(s->right, v.x), float3_scale(s->front, v.y));
}

// its centre of mass at rest (the skeleton's space) and as it's posed now (the world), its bones weighed by their voxels
//  (Mass), all alike till they are
static void balance_centre(ecs* world, const BoneLinks* bones, float3* rest, float3* now) {
    float3 rests[2] = { float3_zero, float3_zero }, nows[2] = { float3_zero, float3_zero };
    float total = 0;
    int count = 0;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone)) {
            continue;
        }
        const float mass = zox_has(bone, Mass) ? zox_getv(bone, Mass) : 0;
        const float3 centre = zox_getv(bone, BoneCentre);
        const float3 middle = float3_scale(float3_sub(centre, zox_getv(bone, BonePosition)), zox_has(bone, Scale1) ? zox_getv(bone, Scale1) : 1);
        const float3 posed = float3_add(zox_getv(bone, Position3D), float4_rotate_float3(zox_getv(bone, Rotation3D), middle));
        rests[0] = float3_add(rests[0], float3_scale(centre, mass));
        nows[0] = float3_add(nows[0], float3_scale(posed, mass));
        rests[1] = float3_add(rests[1], centre);
        nows[1] = float3_add(nows[1], posed);
        total += mass;
        count++;
    }
    const byte alike = total <= 0;
    const float share = alike ? 1.0f / (count ? count : 1) : 1 / total;
    *rest = float3_scale(rests[alike], share);
    *now = float3_scale(nows[alike], share);
}

// its feet from under its centre of mass, its box without legs
//  - one stepping holds where it is over the ground now: low, it's put down there if it has to be
//  - a foot left behind as its body slides drags after it (its drag on the ground is its feet's): balance_slide_share of the way
static void balance_support_get(ecs* world, entity owner, entity skeleton, const BoneLinks* bones, balance_support* s) {
    const float3 at = zox_getv(owner, Position3D);
    const float4 rotation = zox_getv(owner, Rotation3D);
    const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
    float3 rest, now;
    balance_centre(world, bones, &rest, &now);
    const float3 over = float3_add(at, float4_rotate_float3(rotation, float3_scale(rest, scale)));
    const float3 velocity = physics3_flatten(zox_getv(owner, Velocity3D), s->up);
    const float3 sliding = float3_length(velocity) > 0.05f ? float3_normalize(velocity) : float3_zero;
    float ground = 0;
    s->legs = s->stepping = 0;
    s->leg = 0;
    for (int i = 0; i < bones->length && s->legs < walk_legs_max; i++) {
        const entity thigh = bones->value[i];
        const entity shin = zox_valid(thigh) && zox_has(thigh, ThighBone) && zox_has(thigh, FootPlant) ? bone_child_bone(world, thigh) : 0;
        const entity ankle = zox_valid(shin) ? bone_child_bone(world, shin) : 0;
        if (!zox_valid(ankle)) {
            continue;
        }
        const float3 low = zox_getv(ankle, BonePosition), knee = zox_getv(shin, BonePosition);
        const float3 stands = float3_add(at, float4_rotate_float3(rotation, float3_scale(low, scale)));
        const float step = zox_getv(thigh, FootStep);
        const float leg = scale * (float3_distance(zox_getv(thigh, BonePosition), knee) + float3_distance(knee, low));
        const float3 held = step > 0 ? zox_getv(thigh, IKTarget) : zox_getv(thigh, FootPlant);
        // (further than it could stand: its body was put somewhere else, its foot isn't there yet)
        const float3 foot = zox_getv(thigh, IKWeight) <= 0 || float3_distance(held, stands) > leg * balance_foot_most ? stands : held;
        s->leg = fmaxf(s->leg, leg);
        const float trails = fminf(0, float3_dot(float3_sub(foot, stands), sliding));
        const float2 from = balance_flat(s, float3_sub(float3_sub(foot, float3_scale(sliding, trails * balance_slide_share)), over));
        s->stepping |= step > 0;
        s->feet[s->legs++] = from;
        ground += float3_dot(stands, s->up);
    }
    const float3 half = zox_has(owner, Bounds3D) ? zox_getv(owner, Bounds3D) : float3_single(0.25f);
    if (s->legs) {
        ground /= s->legs;
        s->foot = s->leg * balance_foot;
    } else {
        ground = float3_dot(at, s->up) - half.y;
        s->leg = half.y;
        s->foot = fminf(half.x, half.z);
    }
    s->height = fmaxf(float3_dot(now, s->up) - ground, s->leg * 0.5f);
}

// its turn since the last frame
static inline float4 balance_turned(ecs* world, entity owner, const body_balance* b) {
    return quaternion_rotate(zox_getv(owner, Rotation3D), quaternion_inverse(b->rotation));
}

// put somewhere else (a portal, a respawn), not moved there: it goes on as it was, turned as its body is
static void balance_jumped(ecs* world, entity owner, body_balance* b, float dt) {
    const float speed = fmaxf(float3_length(b->velocity), float3_length(zox_getv(owner, Velocity3D)));
    if (float3_distance(zox_getv(owner, Position3D), b->position) < speed * dt * 2 + balance_jump) {
        return;
    }
    const float4 turn = balance_turned(world, owner, b);
    float3* ways[] = { &b->shove, &b->tip, &b->tipping, &b->reach, &b->lean, &b->facing };
    for (byte i = 0; i < 6; i++) {
        *ways[i] = float4_rotate_float3(turn, *ways[i]);
    }
}

// how fast it was pushed this frame that it didn't mean, across the ground
static float3 balance_shoved(ecs* world, entity owner, const body_balance* b, const balance_support* s, float3 velocity, float dt) {
    // (its rotation and velocity turned together, through a portal, it feels nothing: its own frame's change is the less)
    const float3 change = float3_sub(velocity, b->velocity);
    const float3 own = float3_sub(velocity, float4_rotate_float3(balance_turned(world, owner, b), b->velocity));
    const float3 changed = physics3_flatten(float3_length(own) < float3_length(change) ? own : change, s->up);
    float3 shove = float3_sub(changed, physics3_flatten(b->meant, s->up));
    const float had = float3_length(physics3_flatten(b->velocity, s->up));
    const float against = had > 0.01f ? -float3_dot(shove, b->velocity) / had : 0;
    if (against > 0) {
        // its drag has some of it; stopped, not thrown back, what did holds it up, however hard it pushes on into it
        const float drag = fminf(against, had * (1 - expf(-balance_shove_drag * dt)));
        const byte stopped = -float3_dot(changed, b->velocity) / had <= had * 1.05f;
        const float hard = clampf((had - balance_stopped_from) / (balance_stopped_full - balance_stopped_from), 0, 1);
        shove = float3_scale(shove, (against - drag) / fmaxf(against, 1e-4f));
        shove = float3_scale(shove, stopped ? balance_stopped_share * hard * fminf(1, had / against) : 1);
    }
    const float least = fmaxf(balance_shove_least, fminf(balance_own_push * dt, balance_own_most));
    return float3_length(shove) > least ? shove : float3_zero;
}

static inline void balance_state_set(body_balance* b, byte state) {
    b->state = state;
    b->time = 0;
}

static inline void balance_still(body_balance* b) {
    b->shove = b->tip = b->tipping = b->reach = b->lean = float3_zero;
    b->catching = 0;
}

// its body goes the way it tips, by a push as its legs' (against its drag too), so its next step's from there: a stumble's
//  as many steps as it takes. Its tip's off its body, so it's that much less
static float2 balance_carry(ecs* world, entity owner, const balance_support* s, float2 tip, float dt) {
    if (!s->legs || !zox_has(owner, Acceleration3D)) {
        return float2_zero;
    }
    const float2 speed = float2_multiply_float(tip, balance_carry_rate);
    Acceleration3D* push = zox_getm(owner, Acceleration3D);
    push->value = float3_add(push->value, balance_world(s, float2_multiply_float(speed, balance_shove_drag)));
    return float2_multiply_float(speed, dt);
}

// over its feet or stepping to be: its tip this frame; if it's past catching
static byte balance_tip(ecs* world, entity owner, body_balance* b, balance_support* s, byte walking, float dt) {
    const float rate = sqrtf(s->gravity / s->height);
    float2 tip = balance_flat(s, b->tip), tipping = balance_flat(s, b->tipping);
    const float2 shove = balance_flat(s, b->shove);
    const float gone = 1 - expf(-balance_shove_drag * dt);
    tipping = float2_add(tipping, float2_multiply_float(shove, gone * balance_tip_share));
    tipping = float2_add(tipping, float2_multiply_float(balance_flat(s, s->pushed), dt));
    b->shove = float3_scale(b->shove, 1 - gone);
    // walking as it means to, its next step is always on its way: it's as good as standing under itself
    byte points = s->legs;
    if (!points || (walking && float2_length(shove) < balance_shove_least)) {
        s->feet[points++] = float2_zero;
    }
    const float2 stand = float2_closest_in_hull(float2_zero, s->feet, points, s->foot);
    const float2 capture = float2_add(tip, float2_multiply_float(tipping, 1 / rate));
    const float2 pressed = float2_add(capture, float2_multiply_float(float2_sub(capture, stand), balance_correct));
    const float2 press = float2_closest_in_hull(pressed, s->feet, points, s->foot);
    // the pendulum exactly, its feet pressing there all frame: any frame rate goes the same way
    const float2 off = float2_sub(tip, press);
    const float c = coshf(rate * dt), h = sinhf(rate * dt);
    tip = float2_add(press, float2_add(float2_multiply_float(off, c), float2_multiply_float(tipping, h / rate)));
    tipping = float2_add(float2_multiply_float(off, rate * h), float2_multiply_float(tipping, c));
    const float2 lands = float2_add(tip, float2_multiply_float(tipping, 1 / rate));
    const float2 held = float2_closest_in_hull(lands, s->feet, points, s->foot);
    float2 past = float2_sub(lands, held);
    float missed = float2_length(past);
    const float most = s->legs ? s->leg * balance_step_most : 0;
    const byte lost = missed > most + 1e-5f;
    if (lost) {
        // as far as it's held, if it's kept up
        const float2 back = most > 0 ? float2_multiply_float(past, 1 - most / missed) : float2_add(past, float2_multiply_float(held, 0.1f));
        tipping = float2_sub(tipping, float2_multiply_float(back, rate));
        past = float2_multiply_float(past, most / missed);
        missed = most;
    }
    tip = float2_sub(tip, balance_carry(world, owner, s, tip, dt));
    b->tip = balance_world(s, tip);
    b->tipping = balance_world(s, tipping);
    // where a step has to land to have it, from what holds it now
    float2 reach = float2_zero;
    if (s->legs && missed > 0) {
        reach = float2_add(float2_add(held, past), float2_multiply_float(past, expf(rate * balance_step_time) - 1));
        const float length = float2_length(reach);
        const float furthest = s->leg * balance_reach_most;
        reach = length > furthest ? float2_multiply_float(reach, furthest / length) : reach;
    }
    // a step begun to catch it is gone through with, not taken back as it's nearly there
    const byte catches = missed > 0 || float2_length(shove) > balance_shove_least;
    if (!(s->stepping && b->catching && float2_length(reach) < float3_length(b->reach))) {
        b->reach = balance_world(s, reach);
        b->catching = catches;
    }
    float2 lean = float2_multiply_float(tip, 1 / s->height);
    const float leaned = float2_length(lean);
    b->lean = balance_world(s, leaned > balance_lean_most ? float2_multiply_float(lean, balance_lean_most / leaned) : lean);
    const float unsteady = clampf((missed + float2_length(tip) * 0.5f) / (s->leg * 0.35f), 0, 1);
    b->brace = fmaxf(b->brace, float_lerp(b->brace, unsteady, 1 - expf(-balance_brace_rate * dt)));
    return lost;
}

// going over the way it tips, as gravity turns it, whatever its balance would do
static void balance_fall(ecs* world, entity owner, const body_balance* b, const balance_support* s, float tilt, float dt) {
    if (!zox_has(owner, Alpha3D) || !zox_has(owner, Omega3D)) {
        return;
    }
    const float3 way = float3_length(b->tip) > 1e-4f ? float3_normalize(b->tip) : s->front;
    const float start = fmaxf(balance_fall_start, float3_length(b->tipping) / s->height);
    const float speed = fminf(balance_fall_spin, sqrtf(start * start + 2 * s->gravity / s->height * (1 - tilt)));
    const float3 spin = physics3_world_to_body(zox_getv(owner, Rotation3D), float3_scale(float3_cross(s->up, way), speed));
    const physics_step step = physics_step_new(zox_has(owner, Frictioned) ? omega_dissipation3 : 0, dt);
    Alpha3D* alpha = zox_getm(owner, Alpha3D);
    alpha->value = float3_scale(float3_sub(spin, float3_scale(zox_getv(owner, Omega3D), step.keep)), 1 / step.g);
}

// how far it would face off the way it did before it fell, stood up from here
static float balance_turned_off(ecs* world, entity owner, const body_balance* b, const balance_support* s) {
    const float4 rotation = zox_getv(owner, Rotation3D);
    const float4 stood = quaternion_rotate(quaternion_from_to(float4_rotate_float3(rotation, float3_up), s->up), rotation);
    return float3_length(b->facing) > 0 ? float3_angle_about(float4_rotate_float3(stood, float3_forward), b->facing, s->up) : 0;
}

// up onto its feet, turning back to the way it faced (it rolled as it lay: a first person view came up looking elsewhere)
static void balance_rise(ecs* world, entity owner, const body_balance* b, const balance_support* s, float dt) {
    if (!zox_has(owner, Alpha3D) || !zox_has(owner, Omega3D)) {
        return;
    }
    const physics_step step = physics_step_new(zox_has(owner, Frictioned) ? omega_dissipation3 : 0, dt);
    Alpha3D* alpha = zox_getm(owner, Alpha3D);
    alpha->value = float3_add(alpha->value, physics3_balance(zox_getv(owner, Rotation3D), zox_getv(owner, Omega3D), s->up, step, dt, balance_rise_spin));
    const float turn = clampf(balance_turned_off(world, owner, b, s) * balance_rise_turn, -balance_rise_spin, balance_rise_spin);
    float3 spin = physics3_world_to_body(zox_getv(owner, Rotation3D), float3_scale(s->up, turn));
    spin.y -= zox_getv(owner, Omega3D).y * step.keep;
    alpha->value = float3_add(alpha->value, float3_scale(spin, 1 / step.g));
}

// a character's own move adds this to its velocity this frame: not a shove, however quick it is off the mark. After
//  balance_system, which looks at the last frame's (the modules that move one come after this one)
void balance_meant(ecs* world, entity character, float3 dv) {
    const entity skeleton = zox_has(character, SkeletonOwner) ? get_skeleton(world, character) : 0;
    if (zox_valid(skeleton) && zox_has(skeleton, Balance)) {
        body_balance* b = &zox_getm(skeleton, Balance)->value;
        b->meant = b->known ? float3_add(b->meant, dv) : float3_zero;
    }
}

// its middle pushed this hard this frame, its feet not: what its hands hold pulling it over, a wall they're against holding
//  it up (handling). Its next frame's balance has it
void balance_push(ecs* world, entity skeleton, float3 push) {
    if (zox_has(skeleton, Balance)) {
        body_balance* b = &zox_getm(skeleton, Balance)->value;
        b->pushed = float3_add(b->pushed, push);
    }
}

// let go of (something else holds its body, it's gone far): as if it never tipped
void balance_release(ecs* world, entity skeleton) {
    if (!zox_has(skeleton, Balance)) {
        return;
    }
    const entity owner = zox_get_parent(world, skeleton);
    if (zox_get(skeleton, Balance)->value.state >= balance_falling && zox_valid(owner)) {
        movement_unlock(world, owner, movement_lock_fallen);
        // (dead or playing dead its body's limp by that)
        const ushort locks = zox_has(owner, MovementLocks) ? zox_getv(owner, MovementLocks) : 0;
        if (!(locks & (movement_lock_dead | movement_lock_play_dead))) {
            zox_remove(skeleton, Limp);
        }
    }
    *zox_getm(skeleton, Balance) = (Balance) { 0 };
}

// fallen: falling, down, getting up
static void balance_fallen(ecs* world, entity owner, entity skeleton, body_balance* b, const balance_support* s, LandDip* dip, float dt) {
    const float tilt = float3_dot(float4_rotate_float3(zox_getv(owner, Rotation3D), float3_up), s->up);
    b->time += dt;
    switch (b->state) {
        case balance_falling:
            b->brace = float_lerp(b->brace, 1, 1 - expf(-balance_brace_rate * dt));
            b->lean = float3_scale(b->lean, expf(-balance_calm_rate * dt));     // its whole body goes over now
            if (tilt < balance_down_tilt) {
                zox_add(skeleton, Limp);
                balance_state_set(b, balance_down);
            } else if (b->time > balance_fall_time) {
                balance_state_set(b, balance_rising);
            } else {
                balance_fall(world, owner, b, s, tilt, dt);
            }
            return;
        case balance_down: {
            const byte still = float3_length(zox_getv(owner, Velocity3D)) < 0.2f;
            if (b->time > balance_down_most || (b->time > balance_down_time && still)) {
                zox_remove(skeleton, Limp);
                balance_still(b);
                balance_state_set(b, balance_rising);
            }
            return;
        }
        default:
            // up off its knees and hands
            dip->value = 1;
            b->brace = float_lerp(b->brace, 0.5f, 1 - expf(-balance_calm_rate * dt));
            if (tilt > balance_up_tilt && (fabsf(balance_turned_off(world, owner, b, s)) < balance_up_turn || b->time > balance_rise_time)) {
                movement_unlock(world, owner, movement_lock_fallen);
                balance_state_set(b, balance_steady);
            } else if (b->time > balance_rise_time) {
                zox_add(skeleton, Limp);
                balance_state_set(b, balance_down);
            } else {
                balance_rise(world, owner, b, s, dt);
            }
    }
}

void balance_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float frame = (float) zox_delta_time;
    if (!(frame > 0)) {
        return;
    }
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_in(WalkState);
    zox_sys_in(AirBlend);
    zox_sys_out(LandDip);
    zox_sys_out(Balance);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_i(WalkState, walk);
        zox_sys_i(AirBlend, air);
        zox_sys_o(LandDip, dip);
        zox_sys_o(Balance, balance);
        body_balance* b = &balance->value;
        const entity owner = zox_get_parent(world, e);
        if (!zox_valid(owner) || !zox_has(owner, Velocity3D) || !zox_has(owner, Position3D) || !zox_has(owner, Rotation3D)) {
            continue;
        }
        const float dt = fminf(zox_has(owner, ClockDelta) ? zox_getv(owner, ClockDelta) : frame, 0.1f);
        if (!(dt > 0)) {
            b->meant = float3_zero;
            continue;       // its realm's paused
        }
        const float4 rotation = zox_getv(owner, Rotation3D);
        const float3 velocity = zox_getv(owner, Velocity3D);
        balance_support s = { .up = float3_up, .gravity = 9.8f };
        if (zox_has(owner, Gravity3D) && float3_length(zox_getv(owner, Gravity3D)) > 0) {
            s.up = physics3_up(zox_getv(owner, Gravity3D));
            s.gravity = float3_length(zox_getv(owner, Gravity3D));
        }
        const ushort locks = zox_has(owner, MovementLocks) ? zox_getv(owner, MovementLocks) : 0;
        const byte held = locks & ~movement_lock_fallen || (!locks && zox_has(owner, DisableMovement));
        const byte airborne = air->value > 0.5f || fabsf(float3_dot(velocity, s.up)) > walk_air_speed;
        const float3 shoved = held || airborne || !b->known ? float3_zero : balance_shoved(world, owner, b, &s, velocity, dt);
        if (b->state && b->known) {
            balance_jumped(world, owner, b, dt);
        }
        b->velocity = velocity;
        b->position = zox_getv(owner, Position3D);
        b->rotation = rotation;
        b->known = 1;
        b->meant = float3_zero;
        s.pushed = held || airborne ? float3_zero : b->pushed;
        b->pushed = float3_zero;
        if (held) {
            if (b->state) {
                balance_release(world, e);
            }
            continue;
        }
        if (!b->state) {
            b->brace *= expf(-balance_calm_rate * dt);
            b->brace = b->brace < 0.005f ? 0 : b->brace;
            if (float3_equals(shoved, float3_zero) && float3_equals(s.pushed, float3_zero)) {
                continue;
            }
            balance_state_set(b, balance_unsteady);
        }
        const float3 front = physics3_flatten(float4_rotate_float3(rotation, (float3) { 0, 0, 1 }), s.up);
        s.front = float3_length(front) > 0.1f ? float3_normalize(front) :
            float3_normalize(physics3_flatten(float4_rotate_float3(rotation, float3_up), s.up));
        s.right = float3_cross(s.up, s.front);
        balance_support_get(world, owner, e, bones, &s);
        if (b->state >= balance_falling) {
            balance_fallen(world, owner, e, b, &s, dip, dt);
            continue;
        }
        b->shove = float3_add(b->shove, shoved);
        b->time += dt;
        if (airborne) {
            // nothing under it to tip off: it lands on its feet, or doesn't
            b->reach = float3_zero;
            continue;
        }
        const byte lost = balance_tip(world, owner, b, &s, walk->value, dt);
        dip->value = fmaxf(dip->value, balance_dip * b->brace);
        if (lost && s.legs) {
            movement_lock(world, owner, movement_lock_fallen);
            b->reach = float3_zero;
            b->facing = s.front;
            balance_state_set(b, balance_falling);
        } else if (float3_length(b->shove) < 0.05f && float3_length(b->tip) < 0.02f * s.leg && float3_length(b->tipping) < 0.05f) {
            balance_still(b);
            balance_state_set(b, balance_steady);
        } else {
            b->brace *= expf(-balance_calm_rate * dt * 0.5f);
        }
    }
    zox_sys_on_end();
} zoxd_system(balance_system);
