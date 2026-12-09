// Swaying vox instances (grass) - shares the vox_instance UBO and frag shader
entity shader_vox_instance_sway = 0;
entity material_vox_instance_sway = 0;

typedef struct {
    gint vertex_position;
    gint vertex_color;
    gint matrices;
    guint brightness;
    guint camera_matrix;
    guint sway_data;
    guint alpha;
    gint outline;
} MaterialVoxInstanceSway;
zoxc_custom(MaterialVoxInstanceSway);

MaterialVoxInstanceSway create_MaterialVoxInstanceSway(const uint material) {
    return (MaterialVoxInstanceSway) {
        zox_gpu_get_material_attribute(material, "vertex_position"),
        zox_gpu_get_material_attribute(material, "vertex_color"),
#ifndef zox_disable_ubos
        zox_gpu_get_material_uniform(material, "InstanceMatrices"),
#else
        0,
#endif
        zox_gpu_get_material_property(material, "brightness"),
        zox_gpu_get_material_property(material, "camera_matrix"),
        zox_gpu_get_material_property(material, "sway_data"),
        zox_gpu_get_material_property(material, "alpha"),
        zox_gpu_get_material_property(material, "outline")
    };
}

entity spawn_material_vox_instance_sway(ecs* world) {
    material_vox_instance_sway = spawn_material_request(world, "material_vox_instance_sway", "vox_instance_sway.vert", "vox_instance.frag");
    if (material_vox_instance_sway) {
        shader_vox_instance_sway = zox_get_link(world, material_vox_instance_sway, ShaderLink);
        zox_add(material_vox_instance_sway, MaterialVoxInstanceSway);
    }
    return material_vox_instance_sway;
}

static void material_vox_instance_sway_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialVoxInstanceSway data = create_MaterialVoxInstanceSway(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialVoxInstanceSway, data);
    }
}
