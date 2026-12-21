// Shape definitions belong to the realm. Consumers reach them by name and link.
static entity own_realm_shape(ecs* world, entity realm, entity shape, const char* name) {
    set_ZoxName(world, shape, name);
    zox_set_parent_non_fragment(world, shape, realm);
    return shape;
}

static void spawn_realm_shapes(ecs* world, entity realm) {
    own_realm_shape(world, realm, spawn_shape2_box(world, float2_zero, float2_one), "rectangle");
    own_realm_shape(world, realm, spawn_shape2_circle(world, float2_zero, float2_one, 0.5f), "disc");
    own_realm_shape(world, realm, spawn_shape2_triangle(world, float2_zero, float2_one), "triangle");

    const entity box = own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_box, byte3_zero, byte3_single(16)), "box");
    own_realm_shape(world, realm, spawn_shape3_sphere(world, byte3_zero, 16), "sphere");
    own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_ellipsoid, byte3_zero, (byte3) { 12, 16, 10 }), "ellipsoid");
    own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_cylinder, byte3_zero, byte3_single(16)), "cylinder");
    own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_cone, byte3_zero, byte3_single(16)), "cone");
    const entity low = own_realm_shape(world, realm, spawn_shape3_scale(world, box, (float3) { 1, 0.5f, 1 }), "slab");
    const entity upright = own_realm_shape(world, realm, spawn_shape3_scale(world, box, (float3) { 0.5f, 1, 0.5f }), "post");
    const entity pedestal = own_realm_shape(world, realm, spawn_shape3_union(world), "pedestal");
    shape3_union_reference(world, pedestal, low);
    shape3_union_reference(world, pedestal, upright);

    const entity head = own_realm_shape(world, realm, spawn_shape3_union(world), "head");
    const entity cranium = own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_ellipsoid,
        (byte3) { 2, 4, 1 }, (byte3) { 12, 12, 14 }), "cranium");
    const entity jaw = own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_ellipsoid,
        (byte3) { 3, 3, 3 }, (byte3) { 10, 7, 12 }), "jaw");
    const entity neck = own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_ellipsoid,
        (byte3) { 5, 0, 4 }, (byte3) { 6, 5, 6 }), "neck");
    shape3_union_reference(world, head, cranium);
    shape3_union_reference(world, head, jaw);
    shape3_union_reference(world, head, neck);

    const entity chest = own_realm_shape(world, realm, spawn_shape3_union(world), "chest");
    const struct {
        const char* name;
        byte3 lower, size;
    } lobes[] = {
        { "belly", { 3, 0, 2 }, { 10, 10, 8 } },
        { "ribs", { 2, 5, 1 }, { 12, 10, 10 } },
        { "yoke", { 0, 11, 2 }, { 16, 5, 8 } },
        { "waist", { 2, 4, 1 }, { 12, 8, 10 } },
    };
    for (int i = 0; i < sizeof(lobes) / sizeof(*lobes); i++) {
        const entity lobe = own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_ellipsoid,
            lobes[i].lower, lobes[i].size), lobes[i].name);
        shape3_union_reference(world, chest, lobe);
    }
    own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_ellipsoid,
        (byte3) { 4, 0, 4 }, (byte3) { 8, 16, 8 }), "limb");
    own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_box,
        byte3_zero, (byte3) { 8, 5, 14 }), "shoe shell");
    own_realm_shape(world, realm, spawn_shape3_primitive(world, shape3_box,
        byte3_zero, (byte3) { 8, 1, 14 }), "sole");
}

void realm_shapes_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateShapes), counter);
        if (!child_named(world, e, zox_id(Shape3), "box")) {
            spawn_realm_shapes(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(realm_shapes_spawn_system);

// a realm starts generating (core Generating): its shapes are work to do
void realm_shapes_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateShapes));
}
