typedef struct {
    gint vertex_position;
    gint mvp_matrix;
    gint color;
} MaterialBasic3D;
zoxc_custom(MaterialBasic3D);

MaterialBasic3D create_MaterialBasic3D(guint material) {
    return (MaterialBasic3D) {
        .vertex_position = zox_gpu_get_material_attribute(material, "vertex_position"),
        .mvp_matrix = zox_gpu_get_material_property(material, "mvp_matrix"),
        .color = zox_gpu_get_material_property(material, "color"),
    };
}

entity spawn_material_basic3(ecs* world) {
    material_basic3D = spawn_material_request(world, "material_basic3D", "basic3D.vert", "basic3D.frag");
    if (material_basic3D) {
        shader_basic3 = zox_get_link(world, material_basic3D, ShaderLink);
        zox_add(material_basic3D, MaterialBasic3D);
    }
    return material_basic3D;
}

static void material_basic3D_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialBasic3D data = create_MaterialBasic3D(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialBasic3D, data);
    }
}
