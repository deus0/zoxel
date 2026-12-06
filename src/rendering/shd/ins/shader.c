static entity spawn_shader_data(ecs* world, entity vertex, entity fragment, guint2* ids) {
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
    zox_instance(prefab_shader);
    zox_name("shader");
    zox_link(world, e, ShaderVertexLink, vertex);
    zox_link(world, e, ShaderFragmentLink, fragment);
    zox_set(e, ShaderGPULink, { shader });
    if (ids) {
        *ids = shader;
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
