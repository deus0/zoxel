// a flat shaded colored mesh lit by the sun (colored3D_lit): the meshes linking it (MaterialLink) draw with it
entity material_colored3D_lit;

typedef struct {
    MaterialColored3D colored;  // the same mesh data and uniforms as colored3D
    guint model_matrix;
    guint sun_direction;
    guint sun_light;
    guint ambient_light;
} MaterialColoredLit3D;
zoxc_custom(MaterialColoredLit3D);

MaterialColoredLit3D create_MaterialColoredLit3D(guint material) {
    return (MaterialColoredLit3D) {
        .colored = create_MaterialColored3D(material),
        .model_matrix = zox_gpu_get_material_property(material, "model_matrix"),
        .sun_direction = zox_gpu_get_material_property(material, "lit_sun_direction"),
        .sun_light = zox_gpu_get_material_property(material, "sun_light"),
        .ambient_light = zox_gpu_get_material_property(material, "ambient_light")
    };
}

entity spawn_material_colored3_lit(ecs *world) {
    material_colored3D_lit = spawn_material_request(world, "material_colored3D_lit", "colored3D_lit.vert", "colored3D_lit.frag");
    if (material_colored3D_lit) {
        zox_add(material_colored3D_lit, MaterialColoredLit3D);
    }
    return material_colored3D_lit;
}

static void material_colored3D_lit_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialColoredLit3D data = create_MaterialColoredLit3D(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialColoredLit3D, data);
    }
}
