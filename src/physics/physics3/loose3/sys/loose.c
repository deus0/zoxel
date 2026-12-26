// The loose bodies' frame, all of them together: who touches whom, what's held, then a few passes over it all till no two
//  move into each other and every hand has its hold
//  - what comes out is forces (Acceleration3D, Alpha3D), each push given back; their own steps move them (sys/acceleration.c)
//  - no loose ones, nothing is looked at; one that nobody touches lies as its terrain has it
#define loose_passes 40             // at most: a few boxes settle in ten or so
#define loose_settled 0.001f        // metres a second: a pass that changes none more is the last

typedef struct { int a, b; } loose_pair;      // indexes: b loose, a loose before it or one that stands
typedef struct {
    loose_body* bodies;
    loose_pair* pairs;
    int pair_count, pairs_held;
    loose_contact* contacts;
    loose_hold* holds;
    int count, loose, contact_count, contacts_held, hold_count, holds_held;
} loose_frame;

static byte loose_paused(ecs* world, entity e) {
    return zox_has(e, ClockDelta) && zox_getv(e, ClockDelta) <= 0;
}

static loose_contact* loose_contact_next(loose_frame* f) {
    if (f->contact_count == f->contacts_held) {
        f->contacts_held = f->contacts_held ? f->contacts_held * 2 : 32;
        f->contacts = zox_realloc(f->contacts, f->contacts_held * sizeof(loose_contact));
    }
    return &f->contacts[f->contact_count];
}

static int loose_index_of(const loose_frame* f, entity e, int count) {
    for (int i = 0; i < count; i++) {
        if (f->bodies[i].e == e) {
            return i;
        }
    }
    return -1;
}

static int loose_index(const loose_frame* f, entity e) {
    return loose_index_of(f, e, f->loose);
}

static int loose_pair_order(const void* x, const void* y) {
    const loose_pair* p = x;
    const loose_pair* q = y;
    return p->a != q->a ? (p->a > q->a) - (p->a < q->a) : (p->b > q->b) - (p->b < q->b);
}

// who may touch whom, from what each loose one found near it (sys/near.c), always in the same order
static void loose_pairs_add(ecs* world, loose_frame* f) {
    for (int b = 0; b < f->loose; b++) {
        const LooseNear3D* near_ones = zox_get(f->bodies[b].e, LooseNear3D);
        for (int i = 0; near_ones && i < near_ones->length; i++) {
            const int a = loose_index_of(f, near_ones->value[i], f->count);
            if (a < 0 || (a < f->loose && a > b)) {
                continue;       // paused, or the other has it
            }
            if (f->pair_count == f->pairs_held) {
                f->pairs_held = f->pairs_held ? f->pairs_held * 2 : 32;
                f->pairs = zox_realloc(f->pairs, f->pairs_held * sizeof(loose_pair));
            }
            f->pairs[f->pair_count++] = (loose_pair) { a, b };
        }
    }
    if (f->pair_count > 1) {
        qsort(f->pairs, f->pair_count, sizeof(loose_pair), loose_pair_order);
    }
}

// what one that stands holds
static void loose_holds_add(ecs* world, loose_frame* f, int holder) {
    if (!zox_has(f->bodies[holder].e, Grips3D)) {
        return;
    }
    Grips3D* grips = zox_getm(f->bodies[holder].e, Grips3D);
    for (int i = 0; i < grips->length; i++) {
        const int body = loose_index(f, grips->value[i].body);
        grips->value[i].force = grips->value[i].stopped = float3_zero;
        if (body < 0) {
            continue;
        }
        if (f->hold_count == f->holds_held) {
            f->holds_held = f->holds_held ? f->holds_held * 2 : 8;
            f->holds = zox_realloc(f->holds, f->holds_held * sizeof(loose_hold));
        }
        loose_hold* h = &f->holds[f->hold_count++];
        *h = (loose_hold) { .holder = holder, .body = body, .grip = &grips->value[i] };
        loose_hold_find(f->bodies, h);
        f->bodies[body].touched = f->bodies[holder].touched = f->bodies[body].stirred = 1;
    }
}

// in its arms it doesn't bump its holder: it's held off it
static byte loose_held_by(const loose_frame* f, int holder, int body) {
    for (int i = 0; i < f->hold_count; i++) {
        if (f->holds[i].holder == holder && f->holds[i].body == body && float3_equals(f->holds[i].grip->press, float3_zero)) {
            return 1;
        }
    }
    return 0;
}

static void loose_contacts_add(loose_frame* f, float dt) {
    for (int i = 0; i < f->pair_count; i++) {
        const int a = f->pairs[i].a, b = f->pairs[i].b;
        loose_contact* c = loose_contact_next(f);
        if (!loose_contact_find(&f->bodies[a], &f->bodies[b], dt, c) || (a >= f->loose && loose_held_by(f, a, b))) {
            continue;
        }
        c->a = a;
        c->b = b;
        f->bodies[a].touched = f->bodies[b].touched = 1;
        const float up = float3_dot(c->normal, f->bodies[a].up);
        f->bodies[a].on_loose |= up > 0.7f;
        f->bodies[a].rests |= up > 0.7f;
        f->bodies[b].rests |= up < -0.7f;
        f->bodies[a].stirred |= a >= f->loose;
        f->bodies[b].stirred |= a >= f->loose;
        f->contact_count++;
    }
    for (int a = 0; a < f->loose; a++) {
        loose_body* b = &f->bodies[a];
        if (b->grounded && (b->touched || float3_length(physics3_flatten(b->velocity, b->up)) > loose_still)) {
            loose_contact* c = loose_contact_next(f);
            loose_ground_find(b, dt, c);
            c->a = a;
            c->b = -1;
            b->touched = b->rests = 1;
            f->contact_count++;
        }
    }
}

// what a stirred one touches is too
static void loose_stir(loose_frame* f) {
    for (byte more = 1; more;) {
        more = 0;
        for (int i = 0; i < f->contact_count; i++) {
            const loose_contact* c = &f->contacts[i];
            if (c->b >= 0 && f->bodies[c->a].stirred != f->bodies[c->b].stirred) {
                f->bodies[c->a].stirred = f->bodies[c->b].stirred = more = 1;
            }
        }
    }
}

static void loose_solve(loose_frame* f, float dt) {
    float changed = 1;
    for (byte pass = 0; pass < loose_passes && changed > loose_settled; pass++) {
        changed = 0;
        for (int i = 0; i < f->hold_count; i++) {
            changed = fmaxf(changed, loose_hold_solve(&f->holds[i], f->bodies, dt));
        }
        // there and back again, so none of them always has the last word
        const byte back = pass & 1;
        for (int i = 0; i < f->contact_count; i++) {
            changed = fmaxf(changed, loose_contact_solve(&f->contacts[back ? f->contact_count - 1 - i : i], f->bodies, back));
        }
    }
    for (int i = 0; i < f->contact_count; i++) {
        loose_contact_stop(&f->contacts[i], f->bodies);
    }
    for (int i = 0; i < f->hold_count; i++) {
        loose_hold_stop(&f->holds[i], f->bodies, dt);
    }
    loose_stir(f);
    for (int i = 0; i < f->loose; i++) {
        loose_lie(&f->bodies[i], dt);
    }
    for (int i = 0; i < f->hold_count; i++) {
        f->holds[i].grip->force = float3_scale(f->holds[i].pushed, 1 / dt);
        f->holds[i].grip->off = float3_length(f->holds[i].off);
    }
}

// those of a kind, a table at a time: the loose ones first, their indexes are what holds look for
static void loose_gather(ecs* world, iter* it, loose_frame* f, byte loose) {
    zox_sys_query();
    int room = f->count;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        if (!it2.count || zox_has(it2.entities[0], Loose3D) != loose) {
            continue;
        }
        room += it2.count;
        f->bodies = zox_realloc(f->bodies, room * sizeof(loose_body));
        for (int j = 0; j < it2.count; j++) {
            if (!loose_paused(world, it2.entities[j])) {
                f->bodies[f->count++] = loose_body_get(world, it2.entities[j], loose);
            }
        }
    }
    zox_sys_query_end();
}

void loose3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (zox_stage_index(world)) {
        return;     // one worker has them all: on no entities of its own, every worker is given it
    }
    const float dt = (float) zox_delta_time;
    if (!(dt > 0) || dt > zox_physics_max_delta_time) {
        return;
    }
    loose_frame f = { 0 };
    loose_gather(world, it, &f, 1);
    f.loose = f.count;
    if (f.loose) {
        loose_gather(world, it, &f, 0);
        for (int i = f.loose; i < f.count; i++) {
            loose_holds_add(world, &f, i);
        }
        loose_pairs_add(world, &f);
        loose_contacts_add(&f, dt);
        loose_solve(&f, dt);
        for (int i = 0; i < f.count; i++) {
            const loose_body* b = &f.bodies[i];
            loose_body_set(world, b);
            if (!b->loose && (zox_has(b->e, OnLoose3D) ? zox_getv(b->e, OnLoose3D) != b->on_loose : b->on_loose)) {
                zox_setv(b->e, OnLoose3D, b->on_loose);
            }
        }
    }
    void* used[] = { f.bodies, f.pairs, f.contacts, f.holds };
    for (byte i = 0; i < 4; i++) {
        if (used[i]) {
            zox_free(used[i]);
        }
    }
    zox_sys_on_end();
} zoxd_system(loose3_system);

void on_loose3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(OnLoose3D);
    zox_sys_out(Grounded);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(OnLoose3D, on);
        zox_sys_o(Grounded, grounded);
        if (on->value) {
            grounded->value = ground_state_grounded;
        }
    }
    zox_sys_on_end();
} zoxd_system(on_loose3_system);
