entity shader_textured3D;      // the world's textured meshes (terrain's tilemaps, textured cubes): in the sky's light
entity material_element3;      // the 3D uis' (element3): textured3D unlit, the same at night, masks coloured (ui3D.frag)

typedef struct {
    gint vertex_position;
    gint vertex_uv;
    gint vertex_color;
    gint mvp_matrix;
    gint texture;
    gint brightness;
    gint alpha_cutoff;
    gint fade;          // chunk meshes' (MeshFade), -1 for the rest
    gint alpha;         // see through ones' (textured3_overlay.frag), -1 for the rest
    gint mask;          // 3D uis' (ui3D.frag): a mask's colours, -1 for the rest
    gint fill_color;
    gint outline_color;
    gint clip;          // 3D uis' (ui3D.frag): a masked list's rows cut at its edges, -1 for the rest
    gint split_plane;   // a half of it cut (MeshSplit), -1 for a 3D ui's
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
        .fade = zox_gpu_get_material_property(material, "fade"),
        .alpha = zox_gpu_get_material_property(material, "alpha"),
        .mask = zox_gpu_get_material_property(material, "mask"),
        .fill_color = zox_gpu_get_material_property(material, "fill_color"),
        .outline_color = zox_gpu_get_material_property(material, "outline_color"),
        .clip = zox_gpu_get_material_property(material, "clip"),
        .split_plane = zox_gpu_get_material_property(material, "split_plane")
    };
}

entity spawn_material_element3(ecs *world) {
    material_element3 = spawn_material_request(world, "material_element3", "textured3D_unlit.vert", "ui3D.frag");
    if (material_element3) {
        zox_add(material_element3, MaterialTextured3D);
    }
    return material_element3;
}

static void material_element3_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialTextured3D data = create_MaterialTextured3D(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialTextured3D, data);
    }
}
