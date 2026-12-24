entity spawn_shape3_box(ecs* world, byte3 position, byte3 size) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_setv(e, Shape3Position, position);
    zox_setv(e, Shape3Size, size);
    return e;
}

entity spawn_shape3_volume(ecs* world, byte kind, float3 position, float3 size) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_set(e, Shape3Volume, { position, size, kind });
    return e;
}

entity spawn_shape3_primitive(ecs* world, byte kind, byte3 position, byte3 size) {
    return spawn_shape3_volume(world, kind, byte3_to_float3(position), byte3_to_float3(size));
}

entity spawn_shape3_sphere(ecs* world, byte3 position, byte diameter) {
    return spawn_shape3_primitive(world, shape3_ellipsoid, position, byte3_single(diameter));
}

entity spawn_shape3_union(ecs* world) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_add(e, Shape3Union);
    return e;
}

// Shared members keep their existing owner.
void shape3_union_reference(ecs* world, entity union_shape, entity shape) {
    if (union_shape && shape && union_shape != shape) {
        zox_link(world, union_shape, Shape3MemberLinks, shape);
    }
}

void shape3_union_add(ecs* world, entity union_shape, entity shape) {
    zox_set_parent_non_fragment(world, shape, union_shape);
}

// a box's 12 edges as one union: each edge a box of the given thickness along one axis
entity spawn_shape3_box_edges(ecs* world, byte3 size, byte thickness) {
    const entity e = spawn_shape3_union(world);
    for (byte axis = 0; axis < 3; axis++) {
        for (byte corner = 0; corner < 4; corner++) {
            // the two sides across the axis
            const byte a = corner & 1 ? (axis == 0 ? size.y : size.x) - thickness : 0;
            const byte b = corner & 2 ? (axis == 2 ? size.y : size.z) - thickness : 0;
            const byte3 p = axis == 0 ? (byte3) { 0, a, b } : (axis == 1 ? (byte3) { a, 0, b } : (byte3) { a, b, 0 });
            const byte3 s = axis == 0 ? (byte3) { size.x, thickness, thickness }
                : (axis == 1 ? (byte3) { thickness, size.y, thickness } : (byte3) { thickness, thickness, size.z });
            shape3_union_add(world, e, spawn_shape3_box(world, p, s));
        }
    }
    return e;
}

entity spawn_shape3_scale(ecs* world, entity input, float3 scale) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_setv(e, Shape3Scale, scale);
    zox_link(world, e, Shape3InputLink, input);
    return e;
}

entity spawn_shape3_translation(ecs* world, entity input, float3 offset) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_setv(e, Shape3Translation, offset);
    zox_link(world, e, Shape3InputLink, input);
    return e;
}

entity spawn_shape3_subtraction(ecs* world, entity input, entity cutout) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_link(world, e, Shape3InputLink, input);
    zox_link(world, e, Shape3CutoutLink, cutout);
    return e;
}

entity spawn_shape3_inset(ecs* world, entity input, byte thickness) {
    const Shape3Bounds bounds = shape3_bounds(world, input);
    const int3 size = { bounds.upper.x - bounds.lower.x, bounds.upper.y - bounds.lower.y, bounds.upper.z - bounds.lower.z };
    const float3 scale = {
        size.x > 2 * thickness ? (float) (size.x - 2 * thickness) / size.x : 0,
        size.y > 2 * thickness ? (float) (size.y - 2 * thickness) / size.y : 0,
        size.z > 2 * thickness ? (float) (size.z - 2 * thickness) / size.z : 0 };
    return spawn_shape3_scale(world, input, scale);
}
