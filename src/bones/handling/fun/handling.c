// What a body's hands are to do. Each takes over from the last; they do nothing for a body too far to have bones that are
//  bodies (SimulationNear)
static body_handling* handling_of(ecs* world, entity character) {
    const entity skeleton = get_skeleton(world, character);
    return zox_valid(skeleton) && zox_has(skeleton, Handling) ? &zox_getm(skeleton, Handling)->value : NULL;
}

static void handling_start(ecs* world, entity character, entity body, float3 point, byte kind) {
    body_handling* h = handling_of(world, character);
    if (h && (h->kind != kind || h->body != body || !body)) {
        const body_handling was = *h;
        *h = (body_handling) { .body = body, .point = point, .kind = kind, .turn = quaternion_identity, .limbed = was.limbed,
            .load = was.load, .lean = was.lean, .bend = was.bend };
    }
}

// takes hold of a loose body when it can reach it, lifts it and carries it; too heavy to, drags it
void body_hold(ecs* world, entity character, entity body) {
    handling_start(world, character, body, float3_zero, handling_hold);
}

// puts its hands on one and pushes as it walks into it
void body_push(ecs* world, entity character, entity body) {
    handling_start(world, character, body, float3_zero, handling_push);
}

// holds a hand out to one, touching it if it can
void body_reach(ecs* world, entity character, entity body) {
    handling_start(world, character, body, float3_zero, handling_reach);
}

// and to a place in the world
void body_reach_point(ecs* world, entity character, float3 point) {
    handling_start(world, character, 0, point, handling_reach);
}

// the loose body nearest ahead of it, its box no further than reach from it: 0 for none
entity body_ahead(ecs* world, entity character, float reach) {
    const float3 at = zox_getv(character, Position3D);
    const float3 front = float4_rotate_float3(zox_getv(character, Rotation3D), float3_forward);
    entity found = 0;
    float nearest = reach;
    zox_each_begin(Loose3D);
        const obb box = obb_new(zox_getv(e, Position3D), zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
        float3 place, way;
        const float off = obb_surface(&box, at, &place, &way);
        if (off < nearest && float3_dot(float3_sub(box.centre, at), front) > 0) {
            nearest = off;
            found = e;
        }
    zox_each_end();
    return found;
}

// lets go: what it held goes on as it was going, its hands after it a moment
void body_let_go(ecs* world, entity character) {
    handling_start(world, character, 0, float3_zero, handling_none);
}

// is it in its hands now, all it takes to hold it
byte body_holds(ecs* world, entity character, entity body) {
    const body_handling* h = handling_of(world, character);
    return h && h->body == body && h->time > 0;
}

// picks up what's ahead within reach, or lets go of what it has in hand
void body_pick_or_put(ecs* world, entity character, float reach) {
    const body_handling* h = handling_of(world, character);
    if (h && h->kind == handling_hold) {
        body_let_go(world, character);
        return;
    }
    const entity ahead = body_ahead(world, character, reach);
    if (ahead) {
        body_hold(world, character, ahead);
    }
}
