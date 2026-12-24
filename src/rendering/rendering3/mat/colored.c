entity shader_colored3D;
entity material_colored3D;

typedef struct {
    gint vertex_position;
    gint vertex_color;
    guint mvp_matrix;
    guint brightness;
    guint block_brightness;     // blocks' light on it (BlockBrightness), brightness the sky's
    guint alpha;
    gint outline;           // its outline id in the mask (doc/features/outlines.md)
    gint split_plane;       // a half of it cut (MeshSplit), -1 for a block's (colored3D_faces)
} MaterialColored3D;
zoxc_custom(MaterialColored3D);

MaterialColored3D create_MaterialColored3D(guint material) {
    return (MaterialColored3D) {
        .vertex_position = zox_gpu_get_material_attribute(material, "vertex_position"),
        .vertex_color = zox_gpu_get_material_attribute(material, "vertex_color"),
        .mvp_matrix = zox_gpu_get_material_property(material, "mvp_matrix"),
        .brightness = zox_gpu_get_material_property(material, "brightness"),
        .block_brightness = zox_gpu_get_material_property(material, "block_brightness"),
        .alpha = zox_gpu_get_material_property(material, "alpha"),
        .outline = zox_gpu_get_material_property(material, "outline"),
        .split_plane = zox_gpu_get_material_property(material, "split_plane")
    };
}

entity spawn_material_colored3(ecs *world) {
    material_colored3D = spawn_material_request(world, "material_colored3D", "colored3D.vert", "colored3D.frag");
    if (material_colored3D) {
        shader_colored3D = zox_get_link(world, material_colored3D, ShaderLink);
        zox_add(material_colored3D, MaterialColored3D);
    }
    return material_colored3D;
}

static void material_colored3D_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialColored3D data = create_MaterialColored3D(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialColored3D, data);
    }
}
