// a box at position, of size (fractions of what it's drawn on)
entity spawn_shape2_box(ecs* world, float2 position, float2 size) {
    const entity e = zox_new();
    zox_add(e, Shape2);
    zox_setv(e, Shape2Position, position);
    zox_setv(e, Shape2Size, size);
    return e;
}

// a box drawn as a circle about its centre, radius a fraction of the texture's height
entity spawn_shape2_circle(ecs* world, float2 position, float2 size, float radius) {
    const entity e = spawn_shape2_box(world, position, size);
    zox_add(e, Shape2Circle);
    zox_setv(e, Shape2Radius, radius);
    return e;
}

// a box drawn as a triangle, its point at its top centre
entity spawn_shape2_triangle(ecs* world, float2 position, float2 size) {
    const entity e = spawn_shape2_box(world, position, size);
    zox_add(e, Shape2Triangle);
    return e;
}

entity spawn_shape2_union(ecs* world) {
    const entity e = zox_new();
    zox_add(e, Shape2);
    zox_add(e, Shape2Union);
    return e;
}

// union_shape owns shape
// Shared members keep their existing owner.
void shape2_union_reference(ecs* world, entity union_shape, entity shape) {
    if (union_shape && shape && union_shape != shape) {
        zox_link(world, union_shape, Shape2MemberLinks, shape);
    }
}

void shape2_union_add(ecs* world, entity union_shape, entity shape) {
    zox_set_parent_non_fragment(world, shape, union_shape);
}

// input scaled about its bounds' centre: an output of its own, the input untouched and not owned
entity spawn_shape2_scale(ecs* world, entity input, float2 scale) {
    const entity e = zox_new();
    zox_add(e, Shape2);
    zox_setv(e, Shape2Scale, scale);
    zox_link(world, e, Shape2InputLink, input);
    return e;
}
