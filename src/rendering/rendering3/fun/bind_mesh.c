// a coloured mesh's buffers bound to a material's attributes, a gpu mesh's too (meshing3/sys/vox_gpu.c): its indices to
//  draw, 0 with none bound
static inline int bind_colored_mesh(ecs* world, entity mesh, gint vertex_position, gint vertex_color) {
    if (!zox_has(mesh, MeshIndicies)) {
        zox_loge("Invalid Instance Mesh [%s]: No MeshIndicies", zox_get_name(mesh));
        return 0;
    }
    // Ignore if no indicies; a gpu mesh has its count, its cpu arrays empty
    const byte gpu = zox_has(mesh, GpuMesh);
    const int indices = mesh_index_count(world, mesh);
    if (!indices) {
        return 0;
    }
    if (!zox_has(mesh, MeshGPULink)) {
        zox_loge("Invalid Instance Mesh [%s]: No MeshGPULink", zox_get_name(mesh));
        return 0;
    }
    const MeshGPULink* gpumesh = zox_get(mesh, MeshGPULink);
    if (!gpumesh->value.x || !gpumesh->value.y) {
        zox_loge("Invalid Instance Mesh [%s]: GPU Mesh is 0.", zox_get_name(mesh));
        return 0;
    }
    const ColorsGPULink* gpucolors = zox_get(mesh, ColorsGPULink);
    if (!gpucolors || !gpucolors->value) {
        zox_loge("Invalid Instance Mesh [%s]: GPU Color is 0.", zox_get_name(mesh));
        return 0;
    }
    zox_gpu_bind_buffer_element(gpumesh->value.x);
    if (gpu) {
        // the compute shader's: vec4 vertices, rgba8 colours
        zox_gpu_array_buffer_float3_stride(vertex_position, gpumesh->value.y, sizeof(float4));
        zox_gpu_array_buffer_byte4(vertex_color, gpucolors->value);
    } else {
        opengl_enable_vertex_buffer(vertex_position, gpumesh->value.y);
        opengl_enable_color_buffer(vertex_color, gpucolors->value);
    }
    return indices;
}

static inline void unbind_colored_mesh(gint vertex_position, gint vertex_color) {
    zox_gpu_disable_attribute(vertex_color);
    zox_gpu_disable_attribute(vertex_position);
    zox_gpu_reset_mesh();
}
