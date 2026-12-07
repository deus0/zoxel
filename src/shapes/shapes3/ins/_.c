entity spawn_shape3_box(ecs* world, byte3 position, byte3 size) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_setv(e, Shape3Position, position);
    zox_setv(e, Shape3Size, size);
    return e;
}

entity spawn_shape3_union(ecs* world) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_add(e, Shape3Union);
    return e;
}

void shape3_union_add(ecs* world, entity union_shape, entity shape) {
    zox_set_parent_non_fragment(world, shape, union_shape);
}

entity spawn_shape3_scale(ecs* world, entity input, float3 scale) {
    const entity e = zox_new();
    zox_add(e, Shape3);
    zox_setv(e, Shape3Scale, scale);
    zox_link(world, e, Shape3InputLink, input);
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
