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

entity spawn_shader_basic3(ecs *world) {
    return spawn_shader_source(world, "shader_basic3", "basic3D.vert", "basic3D.frag");
}

entity spawn_material_basic3D(
    ecs* world,
    entity shader)
{
    if (!shader) {
        return 0;
    }
    guint material;
    entity e = spawn_material(world, shader, &material);
    zox_name("material_basic3D");
    zox_link(world, e, ShaderLink, shader);
    MaterialBasic3D attributes = create_MaterialBasic3D(material);
    zox_set_data(e, MaterialBasic3D, attributes);
    return e;
}
