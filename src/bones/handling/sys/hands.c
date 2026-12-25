// The hands on their way to what they reach for, and on it: after physics, so they're where it is now
//  - on its way a palm goes round the thing, never through it: to just off its place, then on to it
//  - on it, its palm is flat on it and goes where it goes; pulled past its reach it's torn off
//  - a wall's the same, its place the world's; let go it goes on as it went, slowing, and the walk's swing has it again
#define hands_speed 2.2f                // metres a second, reaching
#define hands_brace_speed 5.0f          // catching itself
#define hands_slow 9.0f                 // of what's left, a second: slowing as it gets there
#define hands_brace_slow 40.0f          // catching itself, hardly
#define hands_off 0.05f                 // metres off its place it comes in from
#define hands_on 0.006f                 // near enough: it's there
#define hands_clear 0.012f              // metres its palm keeps off what it goes round
#define hands_blend_rate 7.0f
#define hands_brace_blend_rate 25.0f
#define hands_let_rate 2.6f
#define hands_let_slow 6.0f
#define hands_hang 0.9f                 // of its arm's length under its shoulder, its palm at rest
#define hands_hung 0.25f                // of it: near enough there
#define hands_curl_round 0.45f
#define hands_neck 0.25f                // of half its height, a mouth gets this near by its neck, which isn't posed
#define hands_torn 0.15f                // seconds past its reach

static float3 hands_toward(float3 from, float3 to, float speed, float slow, float dt) {
    const float3 d = float3_sub(to, from);
    const float off = float3_length(d);
    const float step = clampf(off * slow, speed * 0.15f, speed) * dt;
    return off <= step ? to : float3_add(from, float3_scale(d, step / off));
}

// a palm on its way: just off its place first, round the thing if it's in between
static void hands_reach(const handling_body* b, limb_hold* l, const handling_limb* limb, const obb* box, float3 place, float3 out) {
    const float speed = l->state == limb_bracing ? hands_brace_speed : hands_speed;
    float3 palm = handling_to_world(b, l->palm);
    if (l->braced > 0) {
        // on it, wherever its body goes, as far as its arm does
        palm = place;
    }
    const float3 d = float3_sub(palm, place);
    const float over = float3_dot(d, out);
    const byte in = float3_length(physics3_flatten(d, out)) < hands_off * 0.5f && over > -hands_on;
    palm = hands_toward(palm, in ? place : float3_add(place, float3_scale(out, hands_off)), speed,
        l->state == limb_bracing ? hands_brace_slow : hands_slow, b->dt);
    if (box && !in) {
        float3 surface, way;
        if (obb_surface(box, palm, &surface, &way) < hands_clear) {
            palm = float3_add(surface, float3_scale(way, hands_clear));
        }
    } else if (!box) {
        // its body goes at the wall, its palm not on through it
        palm = float3_add(palm, float3_scale(out, fmaxf(0, -float3_dot(float3_sub(palm, place), out))));
    }
    // no further than its arm is long: it's held out to what's still too far
    const float3 from = float3_sub(palm, limb->shoulder);
    const float most = limb->length * (l->state == limb_bracing ? 1 : handling_shrug), far_out = float3_length(from);
    l->palm = handling_to_body(b, far_out > most ? float3_add(limb->shoulder, float3_scale(from, most / far_out)) : palm);
}

// off a wall and down to where its arm hangs, never past the wall: 1 as it's there
static byte hands_down(const handling_body* b, limb_hold* l, const handling_limb* limb) {
    const float3 hangs = float3_add(limb->shoulder, float3_scale(b->ways.up, -limb->length * hands_hang));
    float3 palm = hands_toward(handling_to_world(b, l->palm), hangs, hands_brace_speed, hands_slow, b->dt);
    palm = float3_add(palm, float3_scale(l->out, fmaxf(0, hands_clear - float3_dot(float3_sub(palm, l->at), l->out))));
    l->palm = handling_to_body(b, palm);
    return float3_distance(palm, hangs) < limb->length * hands_hung;
}

// its fingers, round what one hand holds: flat on what takes more
static void hands_curl(ecs* world, const handling_limb* limb, float curl) {
    if (!limb->is_head) {
        const float curls[5] = { curl, curl, curl, curl, curl };
        hand_bone_curl(world, limb->tip, curls);
    }
}

static void hands_limb(ecs* world, const handling_body* b, const body_handling* h, const handling_limb* limb, limb_hold* l) {
    float3 place = l->at, out = l->out;
    obb box;
    const byte has_box = l->body && handling_box(world, &(body_handling) { .body = l->body }, &box);
    if (has_box) {
        const float4 rotation = zox_getv(l->body, Rotation3D);
        place = float3_add(box.centre, float4_rotate_float3(rotation, l->at));
        out = float4_rotate_float3(rotation, l->out);
    }
    if (limb->is_head) {
        // a mouth takes hold where it's come to it, its body bent
        const float off = float3_distance(limb->palm_now, place);
        const float near_enough = fmaxf(b->half.z * 0.5f, b->half.y * hands_neck);
        l->stretched = off > near_enough * 2 ? l->stretched + b->dt : 0;
        if (l->state == limb_reaching && off < near_enough) {
            l->state = limb_on;
        } else if (l->state == limb_on && l->stretched > hands_torn * 2) {
            l->state = limb_free;
        } else if (l->state == limb_letting) {
            l->state = limb_free;
        }
        l->blend = l->state == limb_on;
        return;
    }
    switch (l->state) {
        case limb_reaching:
        case limb_bracing:
            hands_reach(b, l, limb, has_box ? &box : NULL, place, out);
            l->blend = fminf(1, l->blend + (l->state == limb_bracing ? hands_brace_blend_rate : hands_blend_rate) * b->dt);
            if (float3_distance(handling_to_world(b, l->palm), place) < hands_on && l->blend >= 1) {
                if (l->state == limb_reaching) {
                    l->state = limb_on;
                    if (h->kind == handling_hold && h->hands == 1) {
                        hands_curl(world, limb, hands_curl_round);
                    }
                } else if (!l->braced) {
                    l->braced = float3_distance(limb->rest, place);
                }
            }
            break;
        case limb_on:
            l->stretched = float3_distance(limb->shoulder, place) > limb->length * handling_shrug ? l->stretched + b->dt : 0;
            l->palm = handling_to_body(b, place);
            l->blend = fminf(1, l->blend + hands_blend_rate * b->dt);
            if (l->stretched > hands_torn) {
                handling_limb_let(world, b, l);
            }
            break;
        default:
            if (l->down) {
                l->down = !hands_down(b, l, limb);
                break;
            }
            l->palm = float3_add(l->palm, float4_rotate_float3(quaternion_inverse(b->rotation), float3_scale(l->going, b->dt)));
            l->going = float3_scale(l->going, expf(-hands_let_slow * b->dt));
            l->blend -= hands_let_rate * b->dt;
            if (l->blend <= 0) {
                *l = (limb_hold) { 0 };
                hands_curl(world, limb, 0);
                zox_getm(limb->root, IKWeight)->value = 0;
                return;
            }
    }
    const float3 palm = handling_to_world(b, l->palm);
    float4 turn;
    zox_getm(limb->root, IKTarget)->value = limb_wrist(limb, palm, float3_length(out) > 0.5f ? out : float3_scale(b->ways.front, -1), &turn);
    zox_getm(limb->root, IKWeight)->value = float_smoothstep(l->blend);
    zox_set(limb->root, IKTargetRotation, { turn });
    // its elbow down and out, further the wider it holds
    const float wide = fmaxf(0, float3_dot(float3_sub(palm, limb->rest), b->ways.right) * (limb->right ? -1 : 1)) / limb->length;
    const float aside = 0.6f + 8 * wide;
    zox_set(limb->root, IKPole, { float3_add(float3_scale(b->ways.up, -1), float3_scale(b->ways.right, limb->right ? -aside : aside)) });
}

// what its hands held pushed it back by this frame: its own doing, not a shove (balance_meant); handling_loaded has what tips it
static void hands_felt(ecs* world, const handling_body* b) {
    if (!zox_has(b->owner, Grips3D)) {
        return;
    }
    const Grips3D* grips = zox_get(b->owner, Grips3D);
    float3 back = float3_zero, stopped = float3_zero;
    for (int i = 0; i < grips->length; i++) {
        back = float3_sub(back, grips->value[i].force);
        stopped = float3_add(stopped, grips->value[i].stopped);
    }
    if (!float3_equals(back, float3_zero)) {
        balance_meant(world, b->owner, float3_scale(physics3_flatten(back, b->ways.up), physics3_body_step(world, b->owner).g / b->mass));
    }
    if (!float3_equals(stopped, float3_zero)) {
        balance_meant(world, b->owner, stopped);
    }
}

void handling_hands_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BoneLinks);
    zox_sys_out(Handling);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BoneLinks, bones);
        zox_sys_o(Handling, handling);
        byte busy = handling->value.kind;
        for (int k = 0; k < bones->length && !busy; k++) {
            const entity bone = bones->value[k];
            busy = zox_valid(bone) && zox_has(bone, LimbHold) && zox_get(bone, LimbHold)->value.state;
        }
        handling_body b;
        if (!busy || !handling_body_get(world, e, bones, &b) || !(b.dt > 0)) {
            continue;
        }
        hands_felt(world, &b);
        for (int k = 0; k < b.count; k++) {
            limb_hold* l = &zox_getm(b.limbs[k].root, LimbHold)->value;
            if (l->state) {
                hands_limb(world, &b, &handling->value, &b.limbs[k], l);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(handling_hands_system);
