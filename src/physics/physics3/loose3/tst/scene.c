// A fixture: loose boxes and bodies that stand, on a flat floor (y 0) or in the air, their frames run here; no game or terrain
//  - zox_tst_loose_box, zox_tst_loose_stander: one of each at a place, its box's middle
//  - zox_tst_loose_run: one frame: the pushes on each other, gravity, their own steps, then the floor as terrains answer it
//    (out of it, its touching corners stopped: physics3_impulses)
//  - a stander has no gravity and no spin: it's held up. Its drive's a push held at a speed, as a character's move

entity zox_tst_loose_box(ecs* world, float3 at, float3 half, float mass) {
    const entity e = zox_new();
    loose_body_add(world, e, at, half, mass);
    return e;
}

// one that stands, its box half this size
void zox_tst_loose_stand(ecs* world, entity e, float3 at, float3 half, float mass) {
    zox_setv(e, Position3D, at);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, half);
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Grounded, ground_state_grounded);
    zox_setv(e, Mass, mass);
    zox_add(e, Frictioned);
    zox_add(e, Balanced);
}

static entity zox_tst_loose_stander(ecs* world, float3 at, float mass) {
    const entity e = zox_new();
    zox_setv(e, Position3D, at);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, ((float3) { 0.2f, 0.5f, 0.2f }));
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Grounded, ground_state_grounded);
    zox_setv(e, Mass, mass);
    zox_add(e, Frictioned);
    zox_add(e, Balanced);
    return e;
}

static void zox_tst_loose_walk(ecs* world, entity e, float3 wanted, float dt) {
    const float3 behind = float3_sub(wanted, zox_getv(e, Velocity3D));
    const float gap = float3_length(behind);
    Acceleration3D* a = zox_getm(e, Acceleration3D);
    a->value = float3_add(a->value, float3_add(float3_scale(wanted, ground_friction3),
        gap > 1e-4f ? float3_scale(behind, fminf(30, gap / dt) / gap) : float3_zero));
}

// out of the floor, its corners on it stopped
void zox_tst_loose_land(ecs* world, entity e) {
    const float4 rotation = zox_getv(e, Rotation3D);
    const float3 half = zox_getv(e, Bounds3D);
    Position3D* at = zox_getm(e, Position3D);
    const obb box = obb_new(at->value, rotation, half);
    const float low = at->value.y - obb_reach(&box, float3_up);
    Grounded* grounded = zox_getm(e, Grounded);
    grounded->value = low <= 0 ? ground_state_grounded : ground_state_air;
    if (low > 0) {
        return;
    }
    at->value.y -= low;
    float3 points[8];
    int count = 0;
    for (int k = 0; k < 8; k++) {
        const float3 corner = obb_corner(&box, k);
        if (corner.y < -obb_reach(&box, float3_up) + physics3_patch * 0.5f) {
            points[count++] = physics3_world_to_body(rotation, corner);
        }
    }
    physics3_impulses(rotation, half, points, count, float3_up, 0, 1, &zox_getm(e, Velocity3D)->value, &zox_getm(e, Omega3D)->value);
}

static void zox_tst_loose_run(ecs* world, const entity* boxes, int count, byte floor, double dt) {
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    zox_run(world, zox_id(loose_near_system));
    zox_run(world, zox_id(loose3_system));
    for (int i = 0; i < count; i++) {
        if (floor) {
            Acceleration3D* a = zox_getm(boxes[i], Acceleration3D);
            a->value = float3_add(a->value, zox_default_gravity);
        }
    }
    zox_run(world, zox_id(friction3_system));
    zox_run(world, zox_id(spin3_damped_system));
    for (int i = 0; i < count && floor; i++) {
        zox_tst_loose_land(world, boxes[i]);
    }
    zox_delta_time = delta;
}

float zox_tst_loose_tilt(ecs* world, entity e) {
    return acosf(fminf(1, float4_rotate_float3(zox_getv(e, Rotation3D), float3_up).y)) * radians_to_degrees;
}
