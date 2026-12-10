static byte initialize_shader_data(ecs* world, entity e, entity vertex, entity fragment, guint2* ids) {
    const ShaderSource* vertex_source = zox_get(vertex, ShaderSource);
    const ShaderSource* fragment_source = zox_get(fragment, ShaderSource);
    if (!vertex_source || !fragment_source) {
        zox_loge("shader source entities are missing their source data");
        return 0;
    }
    const guint2 shader = zox_gpu_compile_shader(vertex_source->value, fragment_source->value);
    if (guint2_equals(shader, guint2_zero)) {
        zox_loge("shader [%s] + [%s] failed to compile", zox_getn(vertex), zox_getn(fragment));
        return 0;
    }
    zox_link(world, e, ShaderVertexLink, vertex);
    zox_link(world, e, ShaderFragmentLink, fragment);
    zox_set(e, ShaderGPULink, { shader });
    // The component write can be deferred when a window opens from a system.
    if (ids) {
        *ids = shader;
    }
    return 1;
}

static entity spawn_shader_data(ecs* world, entity vertex, entity fragment, guint2* ids) {
    zox_instance(prefab_shader);
    zox_name("shader");
    if (!initialize_shader_data(world, e, vertex, fragment, ids)) {
        zox_delete(e);
        return 0;
    }
    return e;
}

entity spawn_shader(ecs* world, entity vertex, entity fragment) {
    return spawn_shader_data(world, vertex, fragment, NULL);
}

entity spawn_shader_new(ecs* world, entity vertex, entity fragment, guint2* ids) {
    return spawn_shader_data(world, vertex, fragment, ids);
}

entity spawn_shader_source(ecs* world, char* name, char* svert, char* sfrag) {
    const entity vertex = get_shader_source_entity(world, svert);
    const entity fragment = get_shader_source_entity(world, sfrag);
    const entity e = spawn_shader(world, vertex, fragment);
    if (!e) {
        zox_loge("[%s] failed to spawn", name);
        return 0;
    }
    zox_name(name);
    return e;
}

entity spawn_shader_request(ecs* world, const char* name, const char* vert, const char* frag) {
    if (render_backend == zox_render_backend_headless) {
        return 0;
    }
    zox_instance(prefab_shader);
    zox_name(name);
    zox_add(e, ShaderRequest);
    set_ShaderVertexFile(world, e, vert);
    set_ShaderFragmentFile(world, e, frag);
    return e;
}

entity spawn_material_request(ecs* world, const char* name, const char* vert, const char* frag) {
    char shader_name[80];
    const char* shader_suffix = !strncmp(name, "material_", 9) ? name + 9 : name;
    snprintf(shader_name, sizeof(shader_name), "shader_%s", shader_suffix);
    const entity shader = spawn_shader_request(world, shader_name, vert, frag);
    if (!shader) {
        return 0;
    }
    zox_instance(prefab_material);
    zox_name(name);
    zox_link(world, e, ShaderLink, shader);
    zox_add(e, MaterialRequest);
    return e;
}

// a shader from its source files and a material of it, named; 0 if either fails
entity spawn_material_source(ecs* world, char* name, char* vert, char* frag, guint* gpu_material) {
    *gpu_material = 0;
    const entity shader = spawn_shader_source(world, name, vert, frag);
    if (!shader) {
        return 0;
    }
    const entity e = spawn_material(world, shader, gpu_material);
    if (!*gpu_material) {
        zox_loge("[%s] material failed", name);
    }
    zox_name(name);
    return e;
}
