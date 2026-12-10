// todo: Different meshes, linking, and then use a stack
//  also LODing support
entity shader_vox_instance = 0;
entity material_vox_instance = 0;
#define zox_instance_matrices_binding 0    // the InstanceMatrices ubo's binding, a shared block (zox_gpu_share_block)

typedef struct {
    gint vertex_position;
    gint vertex_color;
    gint matrices;
    guint brightness;
    guint camera_matrix;
    guint alpha;
    gint outline;           // its outline id in the mask (doc/features/outlines.md)
} MaterialVoxInstance;
zoxc_custom(MaterialVoxInstance);

MaterialVoxInstance create_MaterialVoxInstance(const uint material) {
    return (MaterialVoxInstance) {
        zox_gpu_get_material_attribute(material, "vertex_position"),
        zox_gpu_get_material_attribute(material, "vertex_color"),
#ifndef zox_disable_ubos
        zox_gpu_get_material_uniform(material, "InstanceMatrices"),
#else
        0,
#endif
        zox_gpu_get_material_property(material, "brightness"),
        zox_gpu_get_material_property(material, "camera_matrix"),
        zox_gpu_get_material_property(material, "alpha"),
        zox_gpu_get_material_property(material, "outline")
    };
}

uint generate_ubo(gint binding_point) {
#ifndef zox_disable_ubos

    guint ubo = zox_gpu_create_buffer();
    zox_gpu_ubo_initialize_matricies(ubo, binding_point, zox_get_safe_ubo_size());
    zox_gpu_ubo_reset();

    // glGenBuffers(1, &ubo);
    // glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    // glBufferData(GL_UNIFORM_BUFFER, sizeof(float4x4) * zox_get_safe_ubo_size(), NULL, GL_DYNAMIC_DRAW);
    // glBindBufferBase(GL_UNIFORM_BUFFER, binding_point, ubo);
    // glBindBuffer(GL_UNIFORM_BUFFER, 0); // Unbind after allocation

    zox_logv(" + spawned ubo: %i bound at [%i]", ubo, binding_point);
    return ubo;
#else
    return 0;
#endif
}

/*uint spawn_ubo(ecs *world, const entity material) {
    const MaterialVoxInstance* materialVoxInstance = zox_get(material, MaterialVoxInstance);
    const gint binding_point = materialVoxInstance->matrices;
    if (binding_point == GL_INVALID_INDEX) {
        zox_loge("InstanceMatrices block index not found in shader")
    }
    return generate_ubo(binding_point);
}*/

entity spawn_material_vox_instance(ecs* world) {
    material_vox_instance = spawn_material_request(world, "material_vox_instance", "vox_instance.vert", "vox_instance.frag");
    if (material_vox_instance) {
        shader_vox_instance = zox_get_link(world, material_vox_instance, ShaderLink);
        zox_add(material_vox_instance, MaterialVoxInstance);
    }
    return material_vox_instance;
}

static void material_vox_instance_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialVoxInstance data = create_MaterialVoxInstance(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialVoxInstance, data);
        zox_setv(e, UboGPULink, generate_ubo(zox_instance_matrices_binding));
    }
}
