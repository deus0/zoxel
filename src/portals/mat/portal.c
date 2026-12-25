typedef struct {
    gint vertex_position;
    gint mvp_matrix;
    gint view_matrix[2];    // the second the right eye's, both drawn in one pass (multiview)
    gint across[2];
    gint size;
    gint tint;
    gint open;
    gint time;
    gint outline_plane[2];
    gint outline_data;
} MaterialPortal;
zoxc_custom(MaterialPortal);

MaterialPortal create_MaterialPortal(guint material) {
    return (MaterialPortal) {
        .vertex_position = zox_gpu_get_material_attribute(material, "vertex_position"),
        .mvp_matrix = zox_gpu_get_material_property(material, "mvp_matrix"),
        .view_matrix = { zox_gpu_get_material_property(material, "view_matrix"), zox_gpu_get_material_property(material, "right_matrix") },
        .across = { zox_gpu_get_material_property(material, "across"), zox_gpu_get_material_property(material, "right_across") },
        .size = zox_gpu_get_material_property(material, "size"),
        .tint = zox_gpu_get_material_property(material, "tint"),
        .open = zox_gpu_get_material_property(material, "open"),
        .time = zox_gpu_get_material_property(material, "time"),
        .outline_plane = { zox_gpu_get_material_property(material, "outline_plane"), zox_gpu_get_material_property(material, "right_plane") },
        .outline_data = zox_gpu_get_material_property(material, "outline_data")
    };
}

// the portals' material, their prefab's (MaterialLink)
entity spawn_material_portal(ecs* world) {
    const entity e = spawn_material_request(world, "material_portal", "portal.vert", "portal.frag");
    if (e) {
        zox_add(e, MaterialPortal);
    }
    return e;
}
