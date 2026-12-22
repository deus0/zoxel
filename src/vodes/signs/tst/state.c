// a waiting sign test's state, on an entity it spawns under its fixture (its realm, its player)
typedef struct {
    byte stage;
    byte index;         // its placement (sign_place)
    int frames;         // in its stage
    int3 base;          // its sign's block (sign_use)
    entity user;        // who places (sign_place), with what
    entity item;
    entity text;        // a text to find again or gone (sign_words)
} zox_tst_sign;
zoxc(TstSign, zox_tst_sign);

// found under its fixture, a frame counted, NULL the first time (spawned)
static inline zox_tst_sign* zox_tst_sign_state(ecs* world, entity parent) {
    const entity e = zox_get_child_by_id(world, parent, zox_id(TstSign));
    if (!zox_valid(e)) {
        const entity spawned = zox_new();
        zox_setv(spawned, TstSign, ((zox_tst_sign) { 0 }));
        zox_set_parent(world, spawned, parent);
        return NULL;
    }
    zox_tst_sign* s = &zox_getm(e, TstSign)->value;
    s->frames++;
    zox_tst_progress(s->stage * 1000 + s->index * 100 + s->frames);
    return s;
}

static inline void zox_tst_sign_next(zox_tst_sign* s, byte stage) {
    s->stage = stage;
    s->frames = 0;
}

// its stage reached, 255 if it never started
static inline byte zox_tst_sign_stage(ecs* world, entity parent) {
    const entity e = zox_valid(parent) ? zox_get_child_by_id(world, parent, zox_id(TstSign)) : 0;
    return zox_valid(e) ? zox_getv(e, TstSign).stage : 255;
}
