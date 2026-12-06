entity shader_textured3D;      // the world's textured meshes (terrain's tilemaps, textured cubes): in the sky's light
entity material_element3;      // the 3D uis' (element3): textured3D unlit, the same at night

typedef struct {
    gint vertex_position;
    gint vertex_uv;
    gint vertex_color;
    gint mvp_matrix;
    gint texture;
    gint brightness;
    gint alpha_cutoff;
    gint alpha;         // see through ones' (textured3_overlay.frag), -1 for the rest
} MaterialTextured3D;
zoxc_custom(MaterialTextured3D);

MaterialTextured3D create_MaterialTextured3D(guint material) {
    return (MaterialTextured3D) {
        .vertex_position = zox_gpu_get_material_attribute(material, "vertex_position"),
        .vertex_uv = zox_gpu_get_material_attribute(material, "vertex_uv"),
        .vertex_color = zox_gpu_get_material_attribute(material, "vertex_color"),
        .mvp_matrix = zox_gpu_get_material_property(material, "mvp_matrix"),
        .texture = zox_gpu_get_material_property(material, "zexture"),
        .brightness = zox_gpu_get_material_property(material, "brightness"),
        .alpha_cutoff = zox_gpu_get_material_property(material, "alpha_cutoff"),
        .alpha = zox_gpu_get_material_property(material, "alpha")
    };
}

entity spawn_shader_textured3D(ecs *world) {
    return spawn_shader_source(world, "shader_textured3", "textured3D.vert", "textured3D.frag");
}

// a see through texture drawn over a surface, blended (a block's textured cracks, textured_transparent_render_system)
entity spawn_shader_textured3_overlay(ecs *world) {
    return spawn_shader_source(world, "shader_textured3_overlay", "textured3D.vert", "textured3_overlay.frag");
}

// the 3D uis' material: textured3D's fragment, an unlit vertex (no sky light: they're not in the world)
entity spawn_material_element3(ecs *world) {
    const entity shader = spawn_shader_source(world, "shader_element3", "textured3D_unlit.vert", "textured3D.frag");
    if (!shader) {
        zox_loge("[shader_element3] failed to spawn")
        return 0;
    }
    guint material;
    entity e = spawn_material(world, shader, &material);
    zox_set_unique_name(e, "material_element3");
    zox_link(world, e, ShaderLink, shader);
    MaterialTextured3D attributes = create_MaterialTextured3D(material);
    zox_set_data(e, MaterialTextured3D, attributes)
    material_element3 = e;
    return e;
}
