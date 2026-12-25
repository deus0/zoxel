// What a body's hands do, and what it does to its body
//  - its hands are given places on the thing (fun/places.c) once they could get there; the ones on it pull (Grips3D), as
//    strong as its body's weight has them: held, to where it's carried; too heavy, along the ground after it; pushed, ahead
//  - what it's pulled by it leans against, more as it's heavier or harder to move; what comes too sudden to lean against
//    tips it (balance_push). It bends for what's low (LandDip, its upper body over)
//  - off balance its free hands go for a wall the way it tips, and push it back up off it
//  - fallen, dead, asleep or held, it lets go
#define handling_strength 0.45f         // of its weight, each arm's
#define handling_twist 0.25f            // of its arm's length, how far off its middle a hand can hold that
#define handling_lifts 0.8f             // of its arms' strength: heavier it drags
#define handling_grip_time 0.35f        // seconds a hold gets as strong as it is
#define handling_carry_rate 1.4f        // metres a second it's brought to where it's carried
#define handling_turn_rate 3.0f         // radians a second it's turned level
#define handling_clear 0.04f            // metres it's held off its body
#define handling_carry_low 0.55f        // of its arm, under its shoulder
#define handling_push_reach 0.7f        // of its arm's length its palms are ahead, pushing
#define handling_from 1.35f             // of its reach, it holds its hands out to it from
#define handling_lean_most 0.4f         // 22 degrees
#define handling_slack 0.95f            // of its arm's length, held further off it leans back less
#define handling_lean_rate 7.0f
#define handling_bend_rate 6.0f
#define handling_sudden 3.0f            // metres a second squared it isn't leaning against yet: what's more tips it
#define handling_brace_strength 0.7f    // of its weight, an arm against a wall
#define handling_brace_rate 9.0f        // how stiff it is, a second
#define handling_brace_ahead 0.95f      // of its arm's length, a wall nearer it goes for

typedef struct {
    entity owner, skeleton;
    skeleton_now now;
    handling_ways ways;
    float3 at;              // its box's middle
    float4 rotation;
    float3 half;
    float3 hips;
    float leg;
    float crouch;           // how far it crouches already, of all the way
    float knees;            // how much further they can: none without legs
    float mass, gravity;
    float dt;
    int count;
    handling_limb limbs[handling_limbs_most];
} handling_body;

static byte handling_body_get(ecs* world, entity skeleton, const BoneLinks* bones, handling_body* b) {
    const entity owner = zox_get_parent(world, skeleton);
    if (!zox_valid(owner) || !zox_has(owner, Position3D) || !zox_has(owner, Rotation3D) || !zox_has(owner, Bounds3D) || !zox_has(owner, Velocity3D)) {
        return 0;
    }
    const float3 gravity = zox_has(owner, Gravity3D) ? zox_getv(owner, Gravity3D) : float3_zero;
    b->owner = owner;
    b->skeleton = skeleton;
    b->now = skeleton_now_get(world, skeleton);
    b->at = zox_getv(owner, Position3D);
    b->rotation = zox_getv(owner, Rotation3D);
    b->half = zox_getv(owner, Bounds3D);
    b->ways = handling_ways_get(b->rotation, physics3_up(gravity));
    b->gravity = float3_length(gravity) > 0 ? float3_length(gravity) : 9.8f;
    b->mass = loose_mass(world, owner, b->half);
    b->dt = fminf(zox_has(owner, ClockDelta) ? zox_getv(owner, ClockDelta) : (float) zox_delta_time, 0.1f);
    b->hips = b->at;
    b->knees = 0;
    b->leg = b->half.y;
    const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        b->knees = zox_valid(bone) && zox_has(bone, ThighBone) ? 1 : b->knees;
        if (zox_valid(bone) && zox_has(bone, HipsBone)) {
            b->hips = float3_add(b->now.now_position, float4_rotate_float3(b->now.now_rotation, float3_scale(zox_getv(bone, BonePosition), scale)));
            b->leg = fmaxf(0.01f, float3_dot(float3_sub(b->hips, b->at), b->ways.up) + b->half.y);
        }
    }
    b->count = limbs_get(world, &b->now, skeleton, b->limbs);
    // crouched, all it reaches from is lower
    b->crouch = zox_has(skeleton, CrouchBlend) ? zox_getv(skeleton, CrouchBlend) : 0;
    const float3 low = float3_scale(b->ways.up, b->crouch * handling_bend_drop * b->leg);
    b->hips = float3_sub(b->hips, low);
    b->knees = fmaxf(0, b->knees - b->crouch);
    for (int i = 0; i < b->count; i++) {
        b->limbs[i].rest = float3_sub(b->limbs[i].rest, low);
    }
    return b->count > 0;
}

static inline float3 handling_to_body(const handling_body* b, float3 point) {
    return float4_rotate_float3(quaternion_inverse(b->rotation), float3_sub(point, b->at));
}

static inline float3 handling_to_world(const handling_body* b, float3 point) {
    return float3_add(b->at, float4_rotate_float3(b->rotation, point));
}

static byte handling_box(ecs* world, const body_handling* h, obb* box) {
    if (!zox_valid(h->body) || !zox_has(h->body, Position3D) || !zox_has(h->body, Rotation3D) || !zox_has(h->body, Bounds3D)) {
        return 0;
    }
    *box = obb_new(zox_getv(h->body, Position3D), zox_getv(h->body, Rotation3D), zox_getv(h->body, Bounds3D));
    return 1;
}

// is its body its own to use
static byte handling_able(ecs* world, const handling_body* b) {
    const ushort locks = zox_has(b->owner, MovementLocks) ? zox_getv(b->owner, MovementLocks) : 0;
    const byte state = zox_has(b->skeleton, Balance) ? zox_get(b->skeleton, Balance)->value.state : balance_steady;
    return !locks && !zox_has(b->skeleton, Limp) && state < balance_falling;
}

static void handling_limb_let(ecs* world, const handling_body* b, limb_hold* l) {
    if (l->state == limb_on && zox_valid(l->body)) {
        // its hand goes on after it as it went
        l->going = float3_sub(zox_getv(l->body, Velocity3D), zox_getv(b->owner, Velocity3D));
    } else if (l->state == limb_bracing) {
        // what it leaned on, the world's now: its hand goes down in front of it (hands_down)
        if (zox_valid(l->body)) {
            const float4 rotation = zox_getv(l->body, Rotation3D);
            l->at = float3_add(zox_getv(l->body, Position3D), float4_rotate_float3(rotation, l->at));
            l->out = float4_rotate_float3(rotation, l->out);
        }
        l->down = 1;
    }
    if (l->state != limb_free) {
        l->state = limb_letting;
    }
    l->body = 0;
}

// which of its limbs go to it and where: the nearest for what one holds, or all its arms
static void handling_places(ecs* world, const handling_body* b, body_handling* h, const obb* box) {
    const float half = obb_reach(box, b->ways.right);
    const byte one = b->count == 1 || h->kind == handling_reach || (h->kind == handling_hold && half < handling_one_hand * b->limbs[0].length);
    float span = 0, nearest = 1e9f;
    int only = 0;
    for (int i = 0; i < b->count; i++) {
        span = fmaxf(span, fabsf(float3_dot(float3_sub(b->limbs[i].rest, b->at), b->ways.right)));
        const float off = float3_distance(b->limbs[i].rest, box ? box->centre : h->point);
        if (off < nearest) {
            nearest = off;
            only = i;
        }
    }
    h->hands = one ? 1 : b->count;
    for (int i = 0; i < b->count; i++) {
        const handling_limb* limb = &b->limbs[i];
        limb_hold* l = &zox_getm(limb->root, LimbHold)->value;
        if (one && i != only) {
            continue;
        }
        float3 at, out;
        if (h->kind == handling_hold && !one) {
            handling_place_side(box, limb, &b->ways, span, &at, &out);
        } else {
            handling_place_front(box, limb, b->ways.up, &at, &out);
        }
        l->state = limb_reaching;
        l->body = h->body;
        l->at = h->body ? at : h->point;
        l->out = h->body ? out : float3_normalize(float3_sub(limb->rest, h->point));
        l->stretched = 0;
        l->palm = handling_to_body(b, limb->palm_now);
    }
}

// where it's carried: ahead of its body, clear of it, by its arms' middle; dragged, where it lies
static float3 handling_carried(const handling_body* b, const body_handling* h, const obb* box) {
    const float3 now = handling_to_body(b, box->centre);
    const float ahead = b->half.z + obb_reach(box, b->ways.front) + handling_clear;
    if (!h->lifts) {
        // no further off than it was taken
        return (float3) { now.x, now.y, fmaxf(fminf(now.z, h->place.z), ahead) };
    }
    float height = 0, side = 0;
    int held = 0;
    for (int i = 0; i < b->count; i++) {
        const float3 rest = handling_to_body(b, b->limbs[i].rest);
        height = held ? fminf(height, rest.y - b->limbs[i].length * handling_carry_low) : rest.y - b->limbs[i].length * handling_carry_low;
        side += rest.x;
        held++;
    }
    side = h->hands > 1 || held > 1 ? side / held : side;
    return (float3) { side, height, ahead };
}

// its nearest turn that stands on a face, off its body's
static float4 handling_level(const handling_body* b, const obb* box, float4 rotation) {
    float3 most;
    float3 corners[4];
    obb_face(box, b->ways.up, corners, &most);
    return quaternion_rotate(quaternion_inverse(b->rotation), quaternion_rotate(quaternion_from_to(most, b->ways.up), rotation));
}

// the hold's place moves from where it was taken to where it's carried, its turn level
static void handling_carry(ecs* world, const handling_body* b, body_handling* h, const obb* box, int on) {
    if (!on || (h->time <= 0 && on < h->hands)) {
        h->time = 0;
        return;
    }
    const float4 rotation = zox_getv(h->body, Rotation3D);
    if (h->time <= 0) {
        h->place = handling_to_body(b, box->centre);
        h->turn = quaternion_rotate(quaternion_inverse(b->rotation), rotation);
        h->level = handling_level(b, box, rotation);
        const float weight = loose_mass(world, h->body, box->half) * b->gravity;
        h->lifts = weight < handling_lifts * handling_strength * b->mass * b->gravity * h->hands;
    }
    h->time += b->dt;
    const float3 to = float3_sub(handling_carried(b, h, box), h->place);
    const float far_off = float3_length(to), step = handling_carry_rate * b->dt;
    h->place = float3_add(h->place, far_off > step ? float3_scale(to, step / far_off) : to);
    const float4 level = h->lifts ? h->level : quaternion_rotate(quaternion_inverse(b->rotation), rotation);
    const float off = float3_length(physics3_rotation_turn(quaternion_rotate(level, quaternion_inverse(h->turn))));
    h->turn = quaternion_normalize2(quaternion_slerp(h->turn, level, off > 1e-4f ? fminf(1, handling_turn_rate * b->dt / off) : 1));
}

// its hands' pull this frame, and what the last gave it back
static float3 handling_grips(ecs* world, const handling_body* b, body_handling* h, const obb* box, Grips3D* grips) {
    float3 pulled = float3_zero;
    for (int i = 0; i < grips->length; i++) {
        pulled = float3_sub(pulled, grips->value[i].force);
    }
    int on = 0, used = 0;
    for (int i = 0; i < b->count; i++) {
        const limb_hold* l = &zox_get(b->limbs[i].root, LimbHold)->value;
        on += h->kind > handling_reach && l->state == limb_on && l->body == h->body;
    }
    if (h->kind == handling_hold) {
        handling_carry(world, b, h, box, on);
    } else {
        h->time = on ? h->time + b->dt : 0;
    }
    const byte pulls = h->kind == handling_push || h->time > 0;
    if (grips->length != (pulls ? on : 0)) {
        resize_Grips3D(grips, pulls ? on : 0);
    }
    const float3 omega = zox_has(b->owner, Omega3D) ? physics3_body_to_world(b->rotation, zox_getv(b->owner, Omega3D)) : float3_zero;
    const float4 turn = quaternion_rotate(b->rotation, h->turn);
    for (int i = 0; i < b->count && used < grips->length; i++) {
        const handling_limb* limb = &b->limbs[i];
        const limb_hold* l = &zox_get(limb->root, LimbHold)->value;
        if (l->state != limb_on || l->body != h->body) {
            continue;
        }
        const float strength = handling_strength * b->mass * b->gravity * fminf(1, h->time / handling_grip_time);
        const float length = limb->is_head ? b->half.z : limb->length;
        grip3 grip = { .body = h->body, .at = l->at, .strength = strength, .turn = turn, .spin = omega };
        if (h->kind == handling_push) {
            grip.press = float4_rotate_float3(zox_getv(h->body, Rotation3D), float3_scale(l->out, -1));
            grip.to = float3_add(limb->rest, float3_scale(b->ways.front, length * handling_push_reach));
        } else {
            grip.to = float3_add(handling_to_world(b, h->place), float4_rotate_float3(turn, l->at));
            grip.twist = h->lifts ? strength * length * handling_twist : 0;
            if (!h->lifts) {
                // along the ground: as high as it is
                const float3 at = float3_add(box->centre, float4_rotate_float3(zox_getv(h->body, Rotation3D), l->at));
                grip.to = float3_add(grip.to, float3_scale(b->ways.up, float3_dot(float3_sub(at, grip.to), b->ways.up)));
            }
        }
        grip.carry = float3_cross(omega, float3_sub(grip.to, b->at));
        grips->value[used++] = grip;
    }
    return float3_scale(pulled, 1 / b->mass);
}

// how much of its arms' slack is gone, 0 .. 1: leaning further off what it holds would pull them off it
static float handling_stretched(ecs* world, const handling_body* b) {
    float most = 0;
    for (int i = 0; i < b->count; i++) {
        const handling_limb* limb = &b->limbs[i];
        if (!limb->is_head && zox_get(limb->root, LimbHold)->value.state == limb_on) {
            most = fmaxf(most, float3_distance(limb->shoulder, limb->palm_now) / limb->length);
        }
    }
    return clampf((most - handling_slack) / (handling_shrug - 0.05f - handling_slack), 0, 1);
}

// it leans against what pulls it, and back from what it carries out ahead; what it isn't leaning against yet tips it
static void handling_loaded(ecs* world, const handling_body* b, body_handling* h, const obb* box, float3 pulled) {
    const float3 across = physics3_flatten(pulled, b->ways.up);
    const float3 sudden = float3_sub(across, h->load);
    const float hard = float3_length(sudden);
    if (hard > handling_sudden) {
        balance_push(world, b->skeleton, float3_scale(sudden, 1 - handling_sudden / hard));
    }
    const float eased = 1 - expf(-handling_lean_rate * b->dt);
    h->load = float3_add(h->load, float3_scale(sudden, eased));
    const float carried = fmaxf(0, -float3_dot(pulled, b->ways.up));
    const float out = box ? fmaxf(0, float3_dot(float3_sub(box->centre, b->at), b->ways.front)) / fmaxf(b->half.y, 0.01f) : 0;
    float3 lean = float3_scale(float3_add(across, float3_scale(b->ways.front, carried * out)), -1 / b->gravity);
    const float back = -float3_dot(lean, b->ways.front);
    if (back > 0) {
        lean = float3_add(lean, float3_scale(b->ways.front, back * handling_stretched(world, b)));
    }
    const float leaned = float3_length(lean);
    lean = leaned > handling_lean_most ? float3_scale(lean, handling_lean_most / leaned) : lean;
    h->lean = float3_add(h->lean, float3_scale(float3_sub(lean, h->lean), eased));
    h->leans = float3_length(h->lean) > 0.001f;
    h->lean = h->leans || h->kind ? h->lean : float3_zero;
}

// bent for the lowest of its hands' places it can get to
static void handling_bent(ecs* world, const handling_body* b, body_handling* h, const obb* box, LandDip* dip) {
    float bend = 0;
    for (int i = 0; i < b->count && h->kind; i++) {
        const limb_hold* l = &zox_get(b->limbs[i].root, LimbHold)->value;
        if (l->state != limb_reaching && l->state != limb_on) {
            continue;
        }
        const float3 place = box ? float3_add(box->centre, float4_rotate_float3(zox_getv(h->body, Rotation3D), l->at)) : h->point;
        bend = fmaxf(bend, handling_bend(&b->limbs[i], &b->ways, b->hips, b->leg, b->knees, place));
    }
    h->bend = float_lerp(h->bend, bend, 1 - expf(-handling_bend_rate * b->dt));
    h->bend = h->bend < 0.002f ? 0 : h->bend;
    dip->value = fmaxf(dip->value, h->bend);
}

// near enough to hold its hands out to
static byte handling_nears(const handling_body* b, float3 point, const obb* box) {
    for (int i = 0; i < b->count; i++) {
        const handling_limb* limb = &b->limbs[i];
        float3 place = point, way;
        const float off = box ? obb_surface(box, limb->rest, &place, &way) : float3_distance(limb->rest, point);
        const float3 across = physics3_flatten(float3_sub(place, limb->rest), b->ways.up);
        const float reach = limb->is_head ? b->half.y : limb->length;
        if (off < reach * handling_from || (float3_length(across) < reach * handling_from && off < reach + b->leg * 1.2f)) {
            return float3_dot(across, b->ways.front) > -reach * 0.5f;
        }
    }
    return 0;
}

// a loose one a hand's on is pushed there
static void handling_pushes(ecs* world, entity e, float3 at, float3 push) {
    const float4 rotation = zox_getv(e, Rotation3D);
    const float3 half = zox_getv(e, Bounds3D);
    const float mass = loose_mass(world, e, half);
    Acceleration3D* a = zox_getm(e, Acceleration3D);
    a->value = float3_add(a->value, float3_scale(push, 1 / mass));
    const float3 inertia = physics3_box_inertia(mass, half);
    const float3 twist = physics3_world_to_body(rotation, float3_cross(float3_sub(at, zox_getv(e, Position3D)), push));
    Alpha3D* alpha = zox_getm(e, Alpha3D);
    alpha->value = float3_add(alpha->value, (float3) { twist.x / inertia.x, twist.y / inertia.y, twist.z / inertia.z });
}

// off balance, a free arm looks for a wall the way it tips, and one on a wall holds its body off it
static void handling_brace(ecs* world, const handling_body* b, body_handling* h, const body_balance* balance) {
    h->braces = 0;
    const byte unsteady = balance->state == balance_unsteady || balance->state == balance_falling;
    const float rate = sqrtf(b->gravity / fmaxf(b->half.y, 0.05f));
    const float3 goes = float3_add(float3_add(balance->tip, float3_scale(balance->tipping, 1 / rate)), float3_scale(balance->shove, 0.1f));
    for (int i = 0; i < b->count; i++) {
        const handling_limb* limb = &b->limbs[i];
        limb_hold* l = &zox_getm(limb->root, LimbHold)->value;
        if (limb->is_head || !zox_has(limb->root, SurfaceProbe)) {
            continue;
        }
        surface_probe* probe = &zox_getm(limb->root, SurfaceProbe)->value;
        if (l->state == limb_bracing) {
            float3 at = l->at, out = l->out;
            obb box;
            const byte gone = l->body && !handling_box(world, &(body_handling) { .body = l->body }, &box);
            if (l->body && !gone) {
                const float4 rotation = zox_getv(l->body, Rotation3D);
                at = float3_add(box.centre, float4_rotate_float3(rotation, l->at));
                out = float4_rotate_float3(rotation, l->out);
            }
            const float off = float3_distance(limb->rest, at);
            // once on it, it stays as long as its arm reaches there: a body back up moves off it
            const byte short_of = l->braced > 0 && float3_distance(limb->shoulder, at) > limb->length;
            if (gone || !unsteady || short_of || off > limb->length * handling_shrug) {
                handling_limb_let(world, b, l);
            } else if (l->braced > 0) {
                // it holds up what tips to it, and slows its body's way there: its feet hold the rest
                const float3 along = physics3_flatten(out, b->ways.up);
                const float3 velocity = zox_getv(b->owner, Velocity3D);
                const float into = -float3_dot(l->body ? float3_sub(velocity, zox_getv(l->body, Velocity3D)) : velocity, along);
                const float tips = fmaxf(0, -handling_brace_rate * (handling_brace_rate * float3_dot(balance->tip, along) + 2 * float3_dot(balance->tipping, along)));
                const float slows = fmaxf(0, 2 * handling_brace_rate * into);
                float most = handling_brace_strength * b->gravity;
                if (l->body) {
                    // what gives way holds it up no more than it grips the ground itself
                    most = fminf(most, loose_ground_grip * b->gravity * loose_mass(world, l->body, zox_getv(l->body, Bounds3D)) / b->mass);
                }
                const float share = tips + slows > most ? most / (tips + slows) : 1;
                const float3 slowed = float3_scale(along, slows * share), across = float3_scale(along, (tips + slows) * share);
                Acceleration3D* a = zox_getm(b->owner, Acceleration3D);
                a->value = float3_add(a->value, slowed);
                balance_meant(world, b->owner, float3_scale(slowed, physics3_body_step(world, b->owner).g));
                balance_push(world, b->skeleton, float3_scale(along, tips * share));
                if (l->body) {
                    handling_pushes(world, l->body, at, float3_scale(across, -b->mass));
                }
            }
            h->braces |= l->state == limb_bracing;
            continue;
        }
        if (!unsteady || (l->state != limb_free && l->state != limb_letting) || float3_length(goes) < 0.02f) {
            probe->asks = probe->hit = 0;
            continue;
        }
        if (probe->asks && probe->hit && float3_distance(limb->rest, probe->point) < limb->length * handling_brace_ahead) {
            float3 at = probe->point, out = probe->normal;
            if (zox_valid(probe->body)) {
                const float4 back = quaternion_inverse(zox_getv(probe->body, Rotation3D));
                at = float4_rotate_float3(back, float3_sub(at, zox_getv(probe->body, Position3D)));
                out = float4_rotate_float3(back, out);
            }
            *l = (limb_hold) { .state = limb_bracing, .body = probe->body, .at = at, .out = out, .blend = l->blend,
                .palm = handling_to_body(b, limb->palm_now) };
            probe->asks = probe->hit = 0;
            h->braces = 1;
            continue;
        }
        probe->from = limb->rest;
        probe->to = float3_add(limb->rest, float3_scale(float3_normalize(goes), limb->length * handling_brace_ahead));
        probe->asks = 1;
        probe->hit = 0;
    }
}

static void handling_body_run(ecs* world, const handling_body* b, body_handling* h, LandDip* dip) {
    obb found;
    const byte able = handling_able(world, b);
    if (h->kind && (!able || (h->kind > handling_reach && !zox_valid(h->body)) || (h->body && !handling_box(world, h, &found)))) {
        body_let_go(world, b->owner);
    }
    obb place = obb_aligned(h->point, float3_zero);
    const obb* box = h->kind && h->body && handling_box(world, h, &found) ? &found : NULL;
    int busy = 0;
    for (int i = 0; i < b->count; i++) {
        limb_hold* l = &zox_getm(b->limbs[i].root, LimbHold)->value;
        const byte its = l->state == limb_reaching || l->state == limb_on;
        if (its && (!h->kind || l->body != h->body)) {
            handling_limb_let(world, b, l);
        } else {
            busy += its;
        }
    }
    const byte nears = h->kind && handling_nears(b, h->point, box);
    if (nears && busy < (h->hands ? h->hands : 1) && h->time <= 0) {
        handling_places(world, b, h, box ? box : &place);
    } else if (h->kind && !nears) {
        for (int i = 0; i < b->count; i++) {
            limb_hold* l = &zox_getm(b->limbs[i].root, LimbHold)->value;
            if (l->state == limb_reaching) {
                handling_limb_let(world, b, l);
            }
        }
    }
    float3 pulled = float3_zero;
    if (zox_has(b->owner, Grips3D)) {
        pulled = handling_grips(world, b, h, box, zox_getm(b->owner, Grips3D));
    }
    handling_loaded(world, b, h, box, pulled);
    handling_bent(world, b, h, box, dip);
    if (zox_has(b->skeleton, Balance)) {
        handling_brace(world, b, h, &zox_get(b->skeleton, Balance)->value);
    }
}

void handling_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_out(Handling);
    zox_sys_out(LandDip);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_o(Handling, handling);
        zox_sys_o(LandDip, dip);
        body_handling* h = &handling->value;
        if (!h->limbed) {
            limbs_add(world, e);
            h->limbed = 1;
            continue;
        }
        // nothing in its hands, on its feet: nothing to look at
        const byte unsteady = zox_has(e, Balance) && zox_get(e, Balance)->value.state != balance_steady;
        const entity owner = zox_get_parent(world, e);
        const byte grips = zox_valid(owner) && zox_has(owner, Grips3D) && zox_get(owner, Grips3D)->length;
        if (!h->kind && !grips && !unsteady && !h->bend && !h->leans && !h->time && !h->braces) {
            continue;
        }
        handling_body b;
        if (handling_body_get(world, e, bones, &b) && b.dt > 0) {
            handling_body_run(world, &b, h, dip);
            h->time = h->kind ? h->time : 0;
        }
    }
    zox_sys_on_end();
} zoxd_system(handling_system);
