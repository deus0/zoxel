// Two bodies touching, or one on its ground: their points don't move into each other and grip along it, no more than they're
//  pressed (impulses summed over the passes, never pulling)
//  - one that stands pushes as hard as its legs hold the ground (loose_legs_push): what doesn't give way for that stops it
#define loose_contact_grip 0.4f     // of how hard they're pressed
#define loose_contact_slop 0.004f   // metres in each other they rest at
#define loose_contact_out 0.2f      // of the rest pushed out a frame
#define loose_contact_fastest 1.5f  // metres a second, at most
#define loose_legs_push 1.0f        // of its weight

typedef struct {
    int a, b;               // b under 0: the ground
    float3 normal;          // a's way out
    float3 points[8];
    float out[8];           // metres a second apart, to come out of each other: under 0, how fast they may close
    float pressed[8];
    float3 gripped[8];
    int count;
    float grip;
    float most;             // newton seconds along the normal, all its points: 0 no most
} loose_contact;

static byte loose_contact_find(const loose_body* a, const loose_body* b, const float dt, loose_contact* c) {
    const float3 goes = float3_scale(float3_sub(a->velocity, b->velocity), dt);
    if (float3_distance(a->box.centre, b->box.centre) > a->radius + b->radius + float3_length(goes)) {
        return 0;
    }
    float depth, depths[8], closes = 0;
    obb box = a->box;
    if (!obb_contact(&box, &b->box, &c->normal, &depth)) {
        // not yet: by this frame's end they would, so they may close no more than what's between them
        box.centre = float3_add(box.centre, goes);
        if (!obb_contact(&box, &b->box, &c->normal, &depth)) {
            return 0;
        }
        closes = fmaxf(0, -float3_dot(goes, c->normal));
    }
    c->count = obb_touching(&box, &b->box, c->normal, loose_contact_slop * 2, c->points, depths);
    if (!c->count) {
        c->points[0] = float3_sub(box.centre, float3_scale(c->normal, obb_reach(&box, c->normal)));
        depths[c->count++] = depth;
    }
    for (int i = 0; i < c->count; i++) {
        const float between = closes - depths[i];
        c->out[i] = between > 0 ? -between / dt : fminf(fmaxf(0, depths[i] - loose_contact_slop) * loose_contact_out / dt, loose_contact_fastest);
        c->pressed[i] = 0;
        c->gripped[i] = float3_zero;
    }
    const byte stands_on = float3_dot(c->normal, a->up) > 0.7f;
    c->grip = a->loose ? loose_contact_grip : 0;    // whoever stands grips it by its feet's own drag
    c->most = a->loose || stands_on ? 0 : loose_legs_push * a->mass * fmaxf(a->gravity, 1) * dt;
    return 1;
}

// its ground, flat under its lowest corners: those a little up may come down to it
static void loose_ground_find(const loose_body* a, const float dt, loose_contact* c) {
    c->normal = a->ground;
    c->count = 0;
    c->grip = loose_ground_grip * a->grip;
    c->most = 0;
    const float lowest = -obb_reach(&a->box, a->ground);
    for (int k = 0; k < 8; k++) {
        const float3 corner = obb_corner(&a->box, k);
        if (float3_dot(corner, a->ground) < lowest + physics3_patch * 0.5f) {
            c->points[c->count] = float3_add(a->box.centre, corner);
            c->out[c->count] = (lowest - float3_dot(corner, a->ground)) / dt;
            c->pressed[c->count] = 0;
            c->gripped[c->count++] = float3_zero;
        }
    }
}

// how much of a speed it changed, the most
static float loose_contact_solve(loose_contact* c, loose_body* bodies, const byte back) {
    loose_body* a = &bodies[c->a];
    loose_body* b = c->b < 0 ? NULL : &bodies[c->b];
    const float kept = b ? 1 : loose_ground_share;
    const float light = a->light + (b ? b->light : 0);
    float all = 0, changed = 0;
    for (int i = 0; i < c->count; i++) {
        all += c->pressed[i];
    }
    for (int k = 0; k < c->count; k++) {
        const int i = back ? c->count - 1 - k : k;
        const float3 ra = float3_sub(c->points[i], a->box.centre), rb = b ? float3_sub(c->points[i], b->box.centre) : float3_zero;
        float3 apart = float3_sub(loose_velocity_at(a, ra), b ? loose_velocity_at(b, rb) : float3_zero);
        const float ease = loose_ease(a, ra, c->normal) + (b ? loose_ease(b, rb, c->normal) : 0);
        float pressed = fmaxf(0, c->pressed[i] + (c->out[i] - float3_dot(apart, c->normal)) / ease);
        if (c->most) {
            pressed = fminf(pressed, fmaxf(0, c->most - (all - c->pressed[i])));
        }
        const float3 push = float3_scale(c->normal, pressed - c->pressed[i]);
        all += pressed - c->pressed[i];
        c->pressed[i] = pressed;
        changed = fmaxf(changed, float3_length(push) * light);
        loose_push(a, ra, push, kept);
        if (b) {
            loose_push(b, rb, float3_scale(push, -1), 1);
        }
        if (!c->grip) {
            continue;
        }
        apart = float3_sub(loose_velocity_at(a, ra), b ? loose_velocity_at(b, rb) : float3_zero);
        const float3 slides = physics3_flatten(apart, c->normal);
        const float speed = float3_length(slides);
        if (speed < 1e-6f) {
            continue;
        }
        const float3 way = float3_scale(slides, 1 / speed);
        const float slip = loose_ease(a, ra, way) + (b ? loose_ease(b, rb, way) : 0);
        float3 gripped = float3_sub(c->gripped[i], float3_scale(way, speed / slip));
        const float held = float3_length(gripped), most = c->grip * pressed;
        gripped = held > most ? float3_scale(gripped, most / held) : gripped;
        const float3 drag = float3_sub(gripped, c->gripped[i]);
        c->gripped[i] = gripped;
        loose_push(a, ra, drag, 1);
        if (b) {
            loose_push(b, rb, float3_scale(drag, -1), 1);
        }
        changed = fmaxf(changed, float3_length(drag) * light);
    }
    return changed;
}

// one that stands, pushing what won't give way: it's stopped there, the rest of its way is lost under its feet
static void loose_contact_stop(const loose_contact* c, loose_body* bodies) {
    loose_body* a = &bodies[c->a];
    if (c->most) {
        const loose_body* b = &bodies[c->b];
        float short_of = 0;
        for (int i = 0; i < c->count; i++) {
            const float3 goes = loose_velocity_at(b, float3_sub(c->points[i], b->box.centre));
            short_of = fmaxf(short_of, c->out[i] - float3_dot(float3_sub(a->velocity, goes), c->normal));
        }
        loose_push(a, float3_zero, float3_scale(c->normal, short_of * a->mass), 1);
    }
}

// one that lies on something and all but does so still is: what's left of the passes doesn't creep it along
#define loose_still 0.02f           // metres a second
#define loose_still_share 0.08f     // or of what it falls by a frame
static void loose_lie(loose_body* b, const float dt) {
    const float still = fmaxf(loose_still, b->gravity * dt * loose_still_share);
    if (b->rests && !b->stirred && float3_length(b->velocity) < still && float3_length(b->spin) * b->radius < still) {
        b->shove = float3_sub(b->shove, b->velocity);
        b->twist = float3_sub(b->twist, b->spin);
        b->velocity = b->spin = float3_zero;
    }
}
