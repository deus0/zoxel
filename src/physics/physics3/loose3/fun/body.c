// A body as the loose ones' step has it: how it'll move by the end of this frame (its forces so far, its drag), and what the
//  others change of that
#define loose_density 400.0f        // kg a cubic metre: a box without a Mass
#define loose_ground_grip 0.5f      // dry friction on the ground, of its weight, times its ground's grip
#define loose_ground_share 0.9f     // of the ground's push: the rest it sinks by, its terrain's to answer, so it knows it stands

typedef struct {
    entity e;
    obb box;
    float4 rotation;
    float3 velocity;    // the world's, by the end of this frame
    float3 spin;
    float3 shove;       // what the others gave it of those
    float3 twist;
    float3 turns;       // one over its inertia, each of its own axes: zero, it doesn't turn
    float3 up;
    float3 ground;      // the way out of what it lies on
    physics_step step, spin_step;
    float light;        // one over its mass
    float mass;
    float gravity;
    float radius;
    float grip;         // its ground's
    byte loose;
    byte grounded;
    byte touched;       // by another: if not, and it's still, there's nothing to work out
    byte on_loose;
    byte rests;         // on another or its ground
    byte stirred;       // by one that stands, or what that moves: it doesn't lie still
} loose_body;

static inline float loose_mass(ecs* world, entity e, float3 half) {
    const float mass = zox_has(e, Mass) ? zox_getv(e, Mass) : 0;
    return mass > 0 ? mass : fmaxf(0.01f, 8 * half.x * half.y * half.z * loose_density);
}

static loose_body loose_body_get(ecs* world, entity e, byte loose) {
    loose_body b = { .e = e, .loose = loose, .up = float3_up, .rotation = zox_getv(e, Rotation3D) };
    const float3 half = zox_getv(e, Bounds3D);
    const float dt = (float) zox_delta_time;
    b.box = obb_new(zox_getv(e, Position3D), b.rotation, half);
    b.radius = float3_length(half);
    b.mass = loose_mass(world, e, half);
    b.light = 1 / b.mass;
    b.grounded = zox_has(e, Grounded) && zox_getv(e, Grounded) == ground_state_grounded;
    b.grip = physics3_grip(world, e);
    b.step = physics3_body_step(world, e);
    b.spin_step = physics_step_new(zox_has(e, Frictioned) ? omega_dissipation3 : 0, dt);
    float3 push = zox_getv(e, Acceleration3D);
    if (zox_has(e, Gravity3D) && !zox_has(e, DisableGravity)) {
        const float3 gravity = zox_getv(e, Gravity3D);
        b.gravity = float3_length(gravity);
        b.up = physics3_up(gravity);
        if (loose || !b.grounded) {     // one that stands is held up
            push = float3_add(push, gravity);
        }
    }
    const float3 ground = zox_has(e, GroundNormal) ? zox_getv(e, GroundNormal) : float3_zero;
    b.ground = float3_length(ground) > 0.5f ? ground : b.up;
    b.velocity = float3_add(float3_scale(zox_getv(e, Velocity3D), b.step.keep), float3_scale(push, b.step.g));
    if (loose) {
        b.stirred = float3_length(zox_getv(e, Acceleration3D)) > 0.01f;     // something pushes it besides its weight
        const float3 inertia = physics3_box_inertia(b.mass, half);
        b.turns = (float3) { 1 / inertia.x, 1 / inertia.y, 1 / inertia.z };
        const float3 spin = float3_add(float3_scale(zox_getv(e, Omega3D), b.spin_step.keep), float3_scale(zox_getv(e, Alpha3D), b.spin_step.g));
        b.spin = physics3_body_to_world(b.rotation, spin);
    }
    return b;
}

// how a twist turns it: its inverse inertia, the world's
static inline float3 loose_turned(const loose_body* b, const float3 twist) {
    return b->turns.x ? physics3_body_to_world(b->rotation, float3_multiply(physics3_world_to_body(b->rotation, twist), b->turns)) : float3_zero;
}

static inline float3 loose_velocity_at(const loose_body* b, const float3 r) {
    return float3_add(b->velocity, float3_cross(b->spin, r));
}

// how easily a point of it is moved along a way, one over a mass
static inline float loose_ease(const loose_body* b, const float3 r, const float3 way) {
    return b->light + float3_dot(way, float3_cross(loose_turned(b, float3_cross(r, way)), r));
}

static inline void loose_twist(loose_body* b, const float3 twist, const float kept) {
    const float3 turned = loose_turned(b, twist);
    b->spin = float3_add(b->spin, turned);
    b->twist = float3_add(b->twist, float3_scale(turned, kept));
}

// a push (newton seconds) at a point from its middle, `kept` of it handed over as a force
static inline void loose_push(loose_body* b, const float3 r, const float3 push, const float kept) {
    const float3 moved = float3_scale(push, b->light);
    b->velocity = float3_add(b->velocity, moved);
    b->shove = float3_add(b->shove, float3_scale(moved, kept));
    loose_twist(b, float3_cross(r, push), kept);
}

// what the others gave it, as forces its own step takes this frame
static void loose_body_set(ecs* world, const loose_body* b) {
    if (!b->touched || b->step.g <= 0) {
        return;
    }
    Acceleration3D* acceleration = zox_getm(b->e, Acceleration3D);
    acceleration->value = float3_add(acceleration->value, float3_scale(b->shove, 1 / b->step.g));
    if (b->loose) {
        Alpha3D* alpha = zox_getm(b->e, Alpha3D);
        alpha->value = float3_add(alpha->value, float3_scale(physics3_world_to_body(b->rotation, b->twist), 1 / b->spin_step.g));
    }
}
