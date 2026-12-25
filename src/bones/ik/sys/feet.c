// Feet planted (PlantFeet on a skeleton: a near body's, XR's): each foot stays where it's planted in the world, the way
//  it points too, as the body moves over it (the legs angle, leg_ik.c), stepping after it
//  - a foot's place: where it stands at rest under its body, on the ground (its BonePosition: however the hips bob,
//    bend or crouch)
//  - walking (WalkState) the feet step by the walk's cycle (SwingPhase, arm_control.c): a leg lifts as its half cycle
//    begins and lands as it ends, where its place will be half its stance on, so its body passes over it: any way the
//    body moves, ahead, sideways or back, by its velocity and turn, not its input
//    - no further than the leg reaches; left past its reach behind it lifts early: running, both feet off the ground;
//      walking only with another down, the hips come down over it instead (FeetDrop)
//  - standing, or shifting slowly, too far from its place (feet_step_distance of the leg's length;
//    feet_settle_distance with the body still) or turned from its body (feet_step_turn, feet_settle_turn) it steps
//    there: an arc over feet_step_time, quicker the further; one foot at a time (a body of many legs, those that
//    swing together), the farther first, the others off their places at all (feet_pair_distance) queued to step after it (FootStep under 0): a step is every foot, never
//    one left behind
//  - off balance (Balance, sys/balance.c) their places are where they'd catch it (its reach): they step there, the one on that
//    side first, and home again once it's steady; fallen they're let go
//  - stopping, a step begun is finished by time, then the feet settle: nothing let go
//  - a step goes on from where the foot is now, to where it lands now: a body turning or pushed mid step bends its way
//  - its height is the ground's under the body, and under where it's planted (FootLift, a stair's step: terrains'
//    collision_feet)
//  - feet too far apart to stand up over hold the hips down (FeetDrop: the root lowered this frame by just what the legs
//    lack, so a planted foot is never lifted off; eased back up), a stepping one's share growing as it lands. Not an XR
//    body's, its hips are the headset's
//  - in the air (falling, jumping) or limp the legs are let go: the weight eases off, the feet noted where they are; back,
//    they're held all at once where they are (eased on they snapped to the walk's pose first), one over the ground
//    (feet_lifted) coming down as the end of a step (all of one, far from its place); an XR body's too walking fast (HeadHeld: its hips are the headset's), the walk's swing has them
//  - zoxp_follow: after physics moved the body, before the solve (zoxp_locals)
#define feet_step_distance 0.3f     // of the leg's length, from its place, across the ground
#define feet_step_time 0.25f        // seconds
#define feet_catch_time 0.15f       // off balance, to catch itself
#define feet_quickest_time 0.08f    // a whole step's least: one the walk takes over late (it was catching itself) doesn't jump there
#define feet_step_hurry 0.5f        // of it off, for a foot far from its place
#define feet_settle_distance 0.05f  // of the leg's length: still, a foot this far off its place steps home
#define feet_pair_distance 0.01f    // of the leg's length: another foot this far off its place steps after one
#define feet_step_turn 0.6f         // radians a foot's turned from its body: it steps round
#define feet_settle_turn 0.2f       // still
#define feet_turn_most 0.9f         // and no further: its toes are drawn round with the body (a sudden look behind)
#define feet_still_speed 0.05f      // metres a second across the ground: the body still
#define feet_step_lift 0.15f        // of the leg's length, the step's arc
#define feet_run_lift 0.2f          // more, running
#define feet_walk_speed 0.8f        // metres a second: faster the swing has an XR body's legs
#define feet_turn_ahead 6.0f        // radians a second: the most of its turn a step's landing counts on
#define feet_late 0.3f              // of a half cycle: with less left of it a leg waits for its next
#define feet_early 1.4f             // half cycles before it lands: the soonest a leg lifts; more left, a step's over
#define feet_reach_slack 1.03f      // of its reach across the ground, before a foot left behind lifts
#define feet_run_reach 0.35f        // of the leg's length: running it lifts from here, its leg straight
#define feet_drop_most 0.25f        // of the leg's length the hips come down for feet apart
#define feet_drop_catch 0.5f        // of it, catching itself: a foot flung out behind drags, its hips don't sit down to it
#define feet_drop_fall 2.0f         // of the leg's length a second, the fastest they come down, catching itself
#define feet_drop_rate 10.0f         // how fast they come back up
#define feet_weight_rate 10.0f
#define feet_lifted 0.03f           // of the leg's length off the ground: a foot held again there steps down
#define feet_legs_max walk_legs_max

typedef struct {
    ik_leg leg;
    float3 place;       // at rest under its body, on its ground
    float3 at;          // where its foot is now, across the ground
    float length;
    float reach;        // how far across the ground it reaches from its hip, its hips as high as they are now
    float off;          // its foot from its place, of its length
    float turned;       // and turned from its body, radians
} foot_now;

// how far a leg reaches across the ground from a height
static inline float feet_reach(float length, float height) {
    return sqrtf(fmaxf(0, length * length - height * height));
}

// a stepping foot's height p of the way: up from the ground it left to the ground it lands on, over an arc
static inline float foot_step_height(float from, float to, float p, float lift) {
    return from + (to - from) * float_smoothstep(fminf(1, p * 1.5f)) + sinf(p * (float) M_PI) * lift;
}

// how far through a step coming down from a height a foot is that high (0: only as it begins)
static inline float foot_step_down(float from, float to, float lift) {
    float p = 0.98f;
    while (p > 0.02f && foot_step_height(from, to, p, lift) < from) {
        p -= 0.02f;
    }
    return p;
}

// a foot's step gone on by share of what's left of it (1: it lands), toward where it lands; its target in the air
static float3 foot_step_on(ecs* world, foot_now* foot, float3 land, float3 ahead, float3 up, float share, float lift) {
    const entity thigh = foot->leg.thigh;
    FootStep* step = zox_getm(thigh, FootStep);
    FootFacing* facing = zox_getm(thigh, FootFacing);
    FootPlant* plant = zox_getm(thigh, FootPlant);
    const float was = step->value;
    const float p = share >= 1 ? 1 : was + (1 - was) * share;
    // eased along its way, on from where it is
    const float eased_was = float_smoothstep(was);
    const float t = p >= 1 ? 1 : (float_smoothstep(p) - eased_was) / fmaxf(1e-4f, 1 - eased_was);
    foot->at = float3_add(foot->at, float3_scale(float3_sub(land, foot->at), t));
    facing->value = float3_turn_about(facing->value, up, float3_angle_about(facing->value, ahead, up) * t);
    // (FootLift: the ground under where it lands)
    const float from = float3_dot(float3_sub(zox_getv(thigh, FootStepFrom), foot->place), up);
    const float to = zox_getv(thigh, FootLift);
    const float height = foot_step_height(from, to, p, lift * foot->length);
    step->value = p >= 1 ? 0 : fmaxf(p, 0.0001f);
    plant->value = p >= 1 ? foot->at : land;
    return float3_add(foot->at, float3_scale(up, p >= 1 ? to : height));
}

static inline void foot_step_begin(ecs* world, entity thigh) {
    zox_getm(thigh, FootStepFrom)->value = zox_getv(thigh, IKTarget);
    zox_getm(thigh, FootStep)->value = 0;
}

// the foot to step now, standing or shifting slowly, -1 none: the furthest past its step, if none is stepping
static int feet_next_step(ecs* world, foot_now* feet, byte count, byte still, float3 reach) {
    const float distance = still ? feet_settle_distance : feet_step_distance;
    const float turn = still ? feet_settle_turn : feet_step_turn;
    int next = -1;
    float farthest = 1;
    float middle = 0;   // of its feet's places, the way it's to step
    for (byte j = 0; j < count; j++) {
        middle += float3_dot(feet[j].place, reach) / count;
    }
    for (byte j = 0; j < count; j++) {
        const float leads = float3_dot(feet[j].place, reach) > middle + 1e-5f ? 1.3f : 1;
        const float past = fmaxf(feet[j].off / distance, fabsf(feet[j].turned) / turn) * leads;
        if (past > farthest) {
            farthest = past;
            next = j;
        }
    }
    for (byte j = 0; j < count; j++) {
        FootStep* queued = zox_getm(feet[j].leg.thigh, FootStep);
        const byte off = feet[j].off > feet_pair_distance || fabsf(feet[j].turned) > feet_settle_turn * 0.25f;
        if (next >= 0 && j != next && off) {
            queued->value = -1;
        } else if (next < 0 && queued->value < 0) {
            next = off ? j : next;      // the queued one's turn, if still off its place
            queued->value = 0;
        }
    }
    return next;
}

// a skeleton's body this frame, for its feet
typedef struct {
    float3 up;
    float3 front;       // the way it faces, across the ground
    float3 velocity;    // across the ground
    float speed;
    float spin;         // radians a second about its up
    float steps;        // a second, by its walk
    float pace;         // the same as it sets off, quicker
    float turn;         // the walk's cycle gone by this frame, radians
    float phase;
    float crouch;
    float run;
    float stride;       // its thigh's swing each way, radians
    float3 reach;       // how far off balance its feet have to step to catch it
    byte catching;      // and it's falling onto them now
} feet_body;

// how far a leg reaches across the ground walking, its hips as low as its stride brings them (walk_legs_drop)
static inline float foot_walk_reach(const foot_now* foot, const feet_body* body) {
    const float swing = body->stride * (1 + walk_run_stride * body->run);
    const float height = foot->length * (1 - (1 - cosf(swing)) * (1 - walk_run_flight * body->run));
    return fmaxf(foot->reach, feet_reach(foot->length, height));
}

// walking: how much of the step left this foot goes this frame, 0 none (planted), by the walk's cycle; held: another
//  foot's down to stand on, or it's running
static float foot_walk_share(ecs* world, const foot_now* foot, const feet_body* body, float sign, float3 hip, byte held) {
    const float pi = (float) M_PI;
    const float left = float_wrap(walk_lift_phase(sign) + pi - body->phase, 2 * (float) M_PI);     // of the cycle, till it lands
    const entity thigh = foot->leg.thigh;
    if (zox_getv(thigh, FootStep) > 0) {
        // (over by what's left of the cycle, not by how far it should have gone this frame: just short of its end, then
        //  a little past that, it hung there a whole cycle)
        return left > pi * feet_early ? 1 : body->turn / (left + body->turn);
    }
    const float3 off = float3_sub(foot->at, hip);
    const byte behind = float3_dot(off, body->velocity) < 0;
    const float reach = float_lerp(foot_walk_reach(foot, body), fmaxf(foot->reach, foot->length * feet_run_reach), body->run);
    const byte lost = held && behind && left <= pi * feet_early && float3_length(off) > reach * feet_reach_slack;
    // (on the frame nearest: a frame late on a slow one the body was a third of a leg past it)
    if (!lost && !(left <= fminf(pi + body->turn * 0.5f, pi * feet_early) && left >= pi * feet_late)) {
        return 0;
    }
    foot_step_begin(world, thigh);
    return body->turn / (left + body->turn);
}

// where a foot stepping lands walking: its place then, and as far on as its body goes in half the time it stands
static float3 foot_walk_land(const foot_now* foot, const feet_body* body, float sign, float3 at) {
    float left = float_wrap(walk_lift_phase(sign) + (float) M_PI - body->phase, 2 * (float) M_PI);
    if (left > (float) M_PI * feet_early) {
        left -= 2 * (float) M_PI;   // just past it: where it would have landed then
    }
    const float time = left / ((float) M_PI * body->pace);
    const float3 out = float3_sub(foot->place, at);
    const float3 turned = float3_turn_about(out, body->up, body->spin * clampf(time, 0, feet_step_time));
    const float3 place = float3_add(at, float3_add(turned, float3_scale(body->velocity, time)));
    return float3_add(place, float3_scale(body->velocity, fminf(0.5f / body->steps, foot_walk_reach(foot, body) / fmaxf(body->speed, 0.01f))));
}

// standing or shifting: how much of the step left this foot goes this frame, by time, quicker the further it is off or
//  round; where it lands, and how far its body turns on till then
static float foot_shift_share(const foot_now* foot, const feet_body* body, float step, float3 at, float delta, float3* land, float* turning) {
    const float off = (foot->off - feet_step_distance) / feet_step_distance;
    const float far_off = clampf(fmaxf(off, fabsf(foot->turned) / feet_turn_most), 0, 1);
    const float left = (1 - step) * (body->catching ? feet_catch_time : feet_step_time * (1 - feet_step_hurry * far_off));
    // where its place will be as it lands, its body moving and turning on
    const float then = fmaxf(0, left - delta);
    *turning = body->spin * then;
    const float3 place = float3_add(at, float3_turn_about(float3_sub(foot->place, at), body->up, *turning));
    *land = float3_add(place, float3_scale(body->velocity, then));
    return left <= delta ? 1 : delta / left;
}

// a skeleton's legs, each foot's place at rest under its body and the leg's (places), its stride; how many
static byte feet_gather(ecs* world, const BoneLinks* bones, const skeleton_now* now, float3 at, float scale, foot_now* feet, float3* places, feet_body* body) {
    byte count = 0;
    for (int j = 0; j < bones->length && count < feet_legs_max; j++) {
        const entity thigh = bones->value[j];
        foot_now* foot = &feet[count];
        if (!zox_valid(thigh) || !zox_has(thigh, ThighBone) || !zox_has(thigh, FootFacing) || !ik_leg_find(world, thigh, &foot->leg)) {
            continue;
        }
        byte again = 0;     // (an index of a bone gone is its parent's: parts/sys/bones.c)
        for (byte k = 0; k < count; k++) {
            again |= feet[k].leg.thigh == thigh;
        }
        foot->length = ik_leg_length(world, &foot->leg);
        if (again || foot->length < 0.0001f) {
            continue;
        }
        const float3 rest = float3_scale(zox_getv(foot->leg.foot, BonePosition), scale);
        foot->place = float3_add(float3_add(at, float4_rotate_float3(now->now_rotation, rest)), body->reach);
        places[count] = zox_getv(thigh, BonePosition);
        if (zox_getv(thigh, SwingAngle)) {
            body->stride = zox_getv(thigh, SwingAngle) * degrees_to_radians;
        }
        count++;
    }
    return count;
}

// a foot held again where its leg has it; over the ground it comes down as the end of a step, all of one if it's far
//  from its place; if it steps
static byte foot_hold(ecs* world, const foot_now* foot, const feet_body* body) {
    const entity thigh = foot->leg.thigh;
    const float3 plant = zox_getv(thigh, FootPlant);
    zox_getm(thigh, IKWeight)->value = 1;
    zox_getm(thigh, IKTarget)->value = plant;
    const float3 off = float3_sub(plant, foot->place);
    const float from = float3_dot(off, body->up);
    const float ground = zox_getv(thigh, FootLift);
    if (from - ground <= feet_lifted * foot->length) {
        return 0;
    }
    const float lift = (feet_step_lift + feet_run_lift * body->run) * foot->length;
    const byte aside = float3_length(physics3_flatten(off, body->up)) > feet_step_distance * 0.5f * foot->length;
    foot_step_begin(world, thigh);
    zox_getm(thigh, FootStep)->value = aside ? 0.0001f : foot_step_down(from, ground, lift);
    return 1;
}

// a foot where it is now, across the ground, and the way it points; let go (not planting) it's where its leg has it, and
//  held from there again; if it steps, begun here
static byte foot_plant_now(ecs* world, foot_now* foot, const feet_body* body, const skeleton_now* now, byte planting) {
    const entity thigh = foot->leg.thigh;
    FootFacing* facing = zox_getm(thigh, FootFacing);
    byte stepping = 0;
    if (!planting || zox_getv(thigh, IKWeight) < 1) {
        zox_getm(thigh, FootPlant)->value = skeleton_now_point(now, zox_getv(foot->leg.foot, Position3D));
        facing->value = body->front;
        zox_getm(thigh, FootStep)->value = 0;
        stepping = planting && foot_hold(world, foot, body);
    }
    const float3 flat = physics3_flatten(facing->value, body->up);
    const float turned = float3_length(flat) < 0.01f ? 0 : float3_angle_about(body->front, flat, body->up);
    foot->turned = clampf(turned, -feet_turn_most, feet_turn_most);
    facing->value = float3_turn_about(body->front, body->up, foot->turned);
    const float3 from = zox_getv(thigh, FootStep) > 0 ? zox_getv(thigh, IKTarget) : zox_getv(thigh, FootPlant);
    foot->at = float3_add(foot->place, physics3_flatten(float3_sub(from, foot->place), body->up));
    foot->off = float3_distance(foot->at, foot->place) / foot->length;
    return stepping;
}

void feet_plant_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float delta = zox_delta_time < 0.1f ? zox_delta_time : 0.1f;
    if (!(delta > 0)) {
        return;
    }
    const float weight_t = 1.0f - expf(-feet_weight_rate * delta);
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_in(WalkState);
    zox_sys_in(SwingPhase);
    zox_sys_in(SwingBlend);
    zox_sys_in(CrouchBlend);
    zox_sys_in(RunBlend);
    zox_sys_in(AirBlend);
    zox_sys_out(FeetDrop);
    zox_sys_out(WalkBob);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_i(WalkState, walk);
        zox_sys_i(SwingPhase, phase);
        zox_sys_i(SwingBlend, blend);
        zox_sys_i(CrouchBlend, crouch);
        zox_sys_i(RunBlend, run);
        zox_sys_i(AirBlend, air);
        zox_sys_o(FeetDrop, drop);
        zox_sys_o(WalkBob, bob);
        const entity owner = zox_get_parent(world, e);
        if (!zox_valid(owner)) {
            continue;
        }
        const skeleton_now now = skeleton_now_get(world, e);
        const float3 moving = zox_has(owner, Velocity3D) ? zox_getv(owner, Velocity3D) : float3_zero;
        feet_body body = { .up = float4_rotate_float3(now.now_rotation, float3_up),
            .front = float4_rotate_float3(now.now_rotation, (float3) { 0, 0, 1 }),
            .phase = phase->value, .crouch = crouch->value, .run = run->value };
        body.velocity = physics3_flatten(moving, body.up);
        const byte fallen = zox_has(e, Balance) && zox_get(e, Balance)->value.state >= balance_falling;
        if (zox_has(e, Balance)) {
            body.reach = zox_get(e, Balance)->value.reach;
            body.catching = zox_get(e, Balance)->value.catching;
        }
        body.speed = float3_length(body.velocity);
        const float3 was_ahead = float4_rotate_float3(quaternion_inverse(now.last_inverse), (float3) { 0, 0, 1 });
        body.spin = clampf(float3_angle_about(physics3_flatten(was_ahead, body.up), body.front, body.up) / delta, -feet_turn_ahead, feet_turn_ahead);
        // in the air by its fall or jump, not Grounded (it flickers on seams: the feet let go and replanted), nor at a
        //  jump's top
        const entity head = zox_get_link(world, e, HeadBoneLink);
        const byte held = zox_valid(head) && zox_has(head, HeadHeld);
        const byte planting = fabsf(float3_dot(moving, body.up)) < walk_air_speed && air->value < 0.5f && !zox_has(e, Limp) && !fallen &&
            !(held && body.speed >= feet_walk_speed);
        // (off balance it steps to catch itself, whichever foot's best, not the walk's next)
        const byte walking = walk->value && !held && !body.catching;
        // the ground its feet stand on, its skeleton still easing up a step (collision_step_ease) or not
        const float scale = zox_has(e, Scale1) ? zox_getv(e, Scale1) : 1;
        const float3 at = zox_getv(owner, Position3D);
        foot_now feet[feet_legs_max];
        float3 places[feet_legs_max];
        const byte count = feet_gather(world, bones, &now, at, scale, feet, places, &body);
        if (!count) {
            continue;
        }
        byte stepping = 0;
        for (byte j = 0; j < count; j++) {
            stepping |= zox_getv(feet[j].leg.thigh, FootStep) > 0;
        }
        body.steps = walk_steps(feet[0].length, body.stride, body.speed, body.crouch, body.run);
        body.pace = walk_steps_now(body.steps, blend->value, drop->value / feet[0].length, delta);
        body.turn = (float) M_PI * body.pace * delta;
        // each foot where it is, across the ground
        float3 hips[feet_legs_max];
        float heights[feet_legs_max];
        for (byte j = 0; j < count; j++) {
            foot_now* foot = &feet[j];
            stepping |= foot_plant_now(world, foot, &body, &now, planting);
            float4 hip_rotation;
            skeleton_now_bone(world, &now, e, foot->leg.thigh, &hips[j], &hip_rotation);
            const float height = float3_dot(float3_sub(hips[j], foot->place), body.up);
            heights[j] = height;
            foot->reach = feet_reach(foot->length, height);
            hips[j] = float3_sub(hips[j], float3_scale(body.up, height));    // on the ground under it
        }
        const byte still = body.speed < feet_still_speed;
        const int next = planting && !walking && !stepping ? feet_next_step(world, feet, count, still, body.catching ? float3_add(body.reach, float3_scale(body.velocity, 0.1f)) : float3_zero) : -1;
        byte down = 0;      // feet planted
        for (byte j = 0; j < count; j++) {
            down += zox_getv(feet[j].leg.thigh, FootStep) <= 0;
        }
        float lack = 0;     // how far its hips are over what its planted feet reach
        for (byte j = 0; j < count; j++) {
            foot_now* foot = &feet[j];
            const entity thigh = foot->leg.thigh;
            IKWeight* weight = zox_getm(thigh, IKWeight);
            if (!planting) {
                weight->value -= weight->value * weight_t;
                if (weight->value < 0.01f) {
                    weight->value = 0;
                }
                continue;
            }
            FootStep* step = zox_getm(thigh, FootStep);
            float share = 0;
            float turning = 0;      // how far its body turns on till it lands
            float3 land = foot->place;
            if (walking) {
                const float sign = walk_leg_sign(places, count, j);
                step->value = fmaxf(0, step->value);
                const byte planted = step->value <= 0;
                share = foot_walk_share(world, foot, &body, sign, hips[j], body.run > 0.3f || down > 1);
                down -= planted && share > 0;
                share = fminf(share, delta / fmaxf(delta, (1 - step->value) * feet_quickest_time));
                land = share > 0 ? foot_walk_land(foot, &body, sign, at) : land;
            } else if (step->value > 0 || (next >= 0 && walk_leg_sign(places, count, j) == walk_leg_sign(places, count, next) &&
                (j == next || foot->off > feet_pair_distance || fabsf(foot->turned) > feet_settle_turn * 0.25f))) {
                if (step->value <= 0) {
                    foot_step_begin(world, thigh);
                }
                share = foot_shift_share(foot, &body, step->value, at, delta, &land, &turning);
            }
            float3 target;
            if (share > 0) {
                target = foot_step_on(world, foot, land, float3_turn_about(body.front, body.up, turning), body.up, share, feet_step_lift + feet_run_lift * body.run);
            } else {
                target = float3_add(foot->at, float3_scale(body.up, zox_getv(thigh, FootLift)));    // on the ground under it (a step)
                zox_getm(thigh, FootPlant)->value = target;
            }
            const float3 off = float3_sub(foot->at, hips[j]);
            // a stepping one's from as high as it's lifted, more as it lands
            const float landing = step->value > 0 ? step->value * step->value * step->value : 1;
            const float lifted = float3_dot(float3_sub(target, foot->place), body.up);
            lack = fmaxf(lack, landing * (heights[j] - lifted - feet_reach(foot->length * 0.999f, float3_length(off))));
            zox_getm(thigh, IKTarget)->value = target;
        }
        // down at once by what they lack (it grows as the body goes on over them), eased back up
        const float leg_length = feet[0].length;
        const float dropped = body.catching ? fminf(fminf(lack, leg_length * feet_drop_most * feet_drop_catch), drop->value + leg_length * feet_drop_fall * delta) :
            fminf(lack, leg_length * feet_drop_most);
        drop->value = held ? 0 : fmaxf(dropped, drop->value * expf(-feet_drop_rate * delta));
        if (drop->value < 0.0001f) {
            drop->value = 0;
        }
        const entity root = zox_get_child_by_id(world, e, zox_id(Bone));
        if (drop->value && zox_valid(root)) {
            // its place is set each frame before this (arm_control.c, spine.c)
            zox_getm(root, LocalPosition3D)->value.y -= drop->value / scale;
            bob->value += drop->value / scale;
        }
    }
    zox_sys_on_end();
} zoxd_system(feet_plant_system);
