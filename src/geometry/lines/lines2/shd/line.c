// 2D lines' material, an entity (restored with the rest), its uniform locations a component on it
typedef struct {
    gint position;
    gint color;
    gint depth;
    gint camera_matrix;
} MaterialLine2D;
zoxc_custom(MaterialLine2D);

MaterialLine2D create_MaterialLine2D(guint material) {
    return (MaterialLine2D) {
        .position = zox_gpu_get_material_attribute(material, "position"),
        .color = zox_gpu_get_material_property(material, "color"),
        .depth = zox_gpu_get_material_property(material, "depth"),
        .camera_matrix = zox_gpu_get_material_property(material, "camera_matrix")
    };
}

entity material_line2D = 0;

void spawn_material_line2(ecs *world) {
    material_line2D = spawn_material_request(world, "material_line2D", "line2.vert", "line2.frag");
    if (material_line2D) {
        zox_add(material_line2D, MaterialLine2D);
    }
}

static void material_line2D_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialLine2D data = create_MaterialLine2D(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialLine2D, data);
    }
}

void gpu_restore_lines2(ecs* world) {
    zox_gpu_relocate(MaterialLine2D);
}
