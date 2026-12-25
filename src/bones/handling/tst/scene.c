// A fixture: balance_body.c's bodies with a loose box each to handle, and what's measured of their hands; no game or terrain
//  - zox_tst_handle_begin: one body of a kind and arms, a box ahead of it; zox_tst_handle_run: a frame, measured
#define zox_tst_handle_dt (1.0f / 60)

typedef struct {
    float off;          // metres a palm on its place was off it, at the most
    float in;           // metres an arm was in the box
    int on;             // frames all its hands were on it
    int first;          // the frame they first were, 0 never
    int lost;           // times they came off
    int fell;           // frames it was falling or worse
    int stumbled;
    float lean;         // degrees its chest leaned the most
    float bent;
    int frames;
} zox_tst_handle_measure;
static zox_tst_handle_measure zox_tst_handle;
static entity zox_tst_handle_box = 0;

static const body_handling* zox_tst_handling(ecs* world, const zox_tst_balance_body* b) {
    return &zox_get(b->body.skeleton, Handling)->value;
}

static const limb_hold* zox_tst_handle_limb(ecs* world, const zox_tst_balance_body* b, int i) {
    return &zox_get(b->arms[i], LimbHold)->value;
}

static float3 zox_tst_handle_palm(ecs* world, const zox_tst_balance_body* b, int i) {
    const entity hand = b->hands[i];
    const float3 palm = float3_add(float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition)), (float3) { 0, 0, zox_getv(hand, BoneSize).z });
    return float3_add(zox_getv(hand, Position3D), float4_rotate_float3(zox_getv(hand, Rotation3D), palm));
}

static obb zox_tst_handle_obb(ecs* world, entity box) {
    return obb_new(zox_getv(box, Position3D), zox_getv(box, Rotation3D), zox_getv(box, Bounds3D));
}

// its arm's line, elbow to palm, in the box: how deep
static float zox_tst_handle_in(ecs* world, const zox_tst_balance_body* b, int i, const obb* box) {
    const float3 elbow = zox_getv(zox_get_parent(world, b->hands[i]), Position3D), palm = zox_tst_handle_palm(world, b, i);
    float deepest = 0;
    for (byte k = 0; k <= 8; k++) {
        float3 at, way;
        deepest = fmaxf(deepest, -obb_surface(box, float3_lerp(elbow, palm, k / 8.0f), &at, &way));
    }
    return deepest;
}

static void zox_tst_handle_look(ecs* world) {
    const zox_tst_balance_body* b = &zox_tst_balance[0];
    zox_tst_handle_measure* m = &zox_tst_handle;
    const byte state = zox_tst_balance_of(world, b)->state;
    m->frames++;
    m->fell += state >= balance_falling;
    m->stumbled += state == balance_unsteady;
    m->lean = fmaxf(m->lean, atanf(float3_length(zox_tst_handling(world, b)->lean)) * radians_to_degrees);
    m->bent = fmaxf(m->bent, zox_tst_handling(world, b)->bend);
    if (!zox_tst_handle_box) {
        return;
    }
    const obb box = zox_tst_handle_obb(world, zox_tst_handle_box);
    int on = 0;
    for (int i = 0; i < zox_tst_balance_arm_count; i++) {
        const limb_hold* l = zox_tst_handle_limb(world, b, i);
        m->in = fmaxf(m->in, zox_tst_handle_in(world, b, i, &box));
        if (l->state == limb_on && l->body == zox_tst_handle_box) {
            const float3 place = float3_add(box.centre, float4_rotate_float3(zox_getv(zox_tst_handle_box, Rotation3D), l->at));
            m->off = fmaxf(m->off, float3_distance(zox_tst_handle_palm(world, b, i), place));
            on++;
        }
    }
    const byte hands = zox_tst_handling(world, b)->hands;
    if (hands && on >= hands) {
        m->on++;
        m->first = m->first ? m->first : m->frames;
    } else if (m->first && m->on && zox_tst_handling(world, b)->kind) {
        m->lost++;
    }
}

static zox_tst_balance_body* zox_tst_handle_begin(ecs* world, int kind, byte arms, float3 at, float3 half, float mass) {
    zox_tst_balance_arm_count = arms;
    zox_tst_balance_begin(world, &kind, 1, zox_tst_handle_dt);
    memset(&zox_tst_handle, 0, sizeof(zox_tst_handle));
    zox_tst_handle_box = 0;
    if (mass) {
        zox_tst_handle_box = zox_tst_balance_boxes[0] = zox_tst_loose_box(world, at, half, mass);
        zox_tst_balance_box_count = 1;
    }
    return &zox_tst_balance[0];
}

static void zox_tst_handle_run(ecs* world, float seconds, float3 walk) {
    for (int f = 0; f * zox_tst_handle_dt < seconds; f++) {
        if (float3_length(walk) > 0) {
            const float4 rotation = zox_getv(zox_tst_balance[0].body.owner, Rotation3D);
            zox_tst_balance_walk(&zox_tst_balance[0], float4_rotate_float3(rotation, walk));
        }
        zox_tst_balance_run(world, 1, zox_tst_handle_dt);
        zox_tst_handle_look(world);
    }
}

static void zox_tst_handle_end(ecs* world) {
    zox_tst_balance_end(world, 1);
    if (zox_tst_handle_box) {
        zox_delete(zox_tst_handle_box);
    }
    zox_tst_handle_box = 0;
    zox_tst_balance_box_count = 0;
    zox_tst_balance_arm_count = 2;
    zox_tst_balance_wall = 0;
}
