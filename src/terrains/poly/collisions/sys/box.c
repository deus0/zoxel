// loose bodies on a smooth terrain (physics3/loose3): their box's corners out of the ground and stopped there together, and
//  held on a slope by dry friction as far as it grips; GroundNormal tells the loose ones' own step which way that lies
//  - the ground's under a corner, not what stands up between two of them: a box is small next to a cell

// its corners in the ground: how deep the deepest, the way out there
typedef struct {
    float3 normal;
    float depth;
} poly_box_ground;

static byte poly_box_ground_find(collider_heights3 ground, const obb* box, poly_box_ground* found) {
    found->depth = -1e9f;
    for (int k = 0; k < 8; k++) {
        const float3 corner = float3_add(box->centre, obb_corner(box, k));
        const float3 normal = collider_height_normal(ground.heights, ground.cells, ground.size, corner.x, corner.z);
        const float depth = (collider_height_at(ground.heights, ground.cells, ground.size, corner.x, corner.z) - corner.y) * normal.y;
        if (depth > found->depth) {
            *found = (poly_box_ground) { normal, depth };
        }
    }
    return found->depth >= 0;
}

static int poly_box_touching(collider_heights3 ground, const obb* box, float4 rotation, float3 points[8]) {
    int count = 0;
    for (int k = 0; k < 8; k++) {
        const float3 from = obb_corner(box, k), corner = float3_add(box->centre, from);
        if (corner.y - collider_height_at(ground.heights, ground.cells, ground.size, corner.x, corner.z) < physics3_patch * 0.5f) {
            points[count++] = physics3_world_to_body(rotation, from);
        }
    }
    return count;
}

void poly_box_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Bounds3D);
    zox_sys_in(Rotation3D);
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Omega3D);
    zox_sys_out(Grounded);
    zox_sys_out(GroundNormal);
    const float dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terrain = zox_get_link(world, e, TerrainLink);
        collider_heights3 ground;
        if (!poly_ground(world, terrain, &ground) || !zox_has(terrain, Position3D)) {
            continue;
        }
        zox_sys_i(Bounds3D, half);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Omega3D, omega);
        zox_sys_o(Grounded, grounded);
        zox_sys_o(GroundNormal, normal);
        obb box = obb_new(float3_sub(position->value, zox_getv(terrain, Position3D)), rotation->value, half->value);
        poly_box_ground found;
        if (!poly_box_ground_find(ground, &box, &found)) {
            grounded->value = ground_state_air;
            continue;
        }
        const float3 out = float3_scale(found.normal, found.depth);
        box.centre = float3_add(box.centre, out);
        position->value = float3_add(position->value, out);
        grounded->value = ground_state_grounded;
        normal->value = found.normal;
        float3 points[8];
        const int count = poly_box_touching(ground, &box, rotation->value, points);
        const float3 came = velocity->value;
        physics3_impulses(rotation->value, half->value, points, count, found.normal, 0, 1, &velocity->value, &omega->value);
        // what gravity slides it by in a frame, its grip holds
        const float pressed = fmaxf(0, float3_dot(float3_sub(velocity->value, came), found.normal));
        const float3 slides = physics3_flatten(velocity->value, found.normal);
        const float gravity = zox_has(e, Gravity3D) ? float3_length(zox_getv(e, Gravity3D)) : 0;
        if (float3_length(slides) <= loose_ground_grip * fminf(pressed, gravity * dt)) {
            velocity->value = float3_sub(velocity->value, slides);
            position->value = float3_sub(position->value, float3_scale(slides, dt * 0.5f));     // it came that way from rest
        }
    }
    zox_sys_on_end();
} zoxd_system(poly_box_collision_system);
