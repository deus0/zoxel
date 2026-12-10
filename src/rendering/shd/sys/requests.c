static byte process_shader_request(ecs* world, entity e) {
    const entity vertex = get_shader_source_entity(world, zox_getv(e, ShaderVertexFile));
    const entity fragment = get_shader_source_entity(world, zox_getv(e, ShaderFragmentFile));
    const byte compiled = zox_valid(vertex) && zox_valid(fragment) && initialize_shader_data(world, e, vertex, fragment, NULL);
    zox_remove(e, ShaderRequest);
    if (compiled) {
        zox_add(e, ShaderReady);
        zox_remove(e, ShaderReady);
    }
    return compiled;
}

static void process_material_request(ecs* world, entity e) {
    const entity shader = zox_get_link(world, e, ShaderLink);
    if (!zox_valid(shader)) {
        zox_loge("material [%s] has no shader", zox_getn(e));
        zox_remove(e, MaterialRequest);
        return;
    }
    if (zox_has(shader, ShaderRequest) && !process_shader_request(world, shader)) {
        zox_remove(e, MaterialRequest);
        return;
    }
    const guint material = spawn_gpu_material_program(zox_getv(shader, ShaderGPULink));
    if (!material) {
        zox_loge("material [%s] failed to create its gpu program", zox_getn(e));
        zox_remove(e, MaterialRequest);
        return;
    }
    zox_setv(e, MaterialGPULink, material);
    zox_remove(e, MaterialRequest);
    zox_add(e, MaterialReady);
    zox_remove(e, MaterialReady);
}

static entity_array_d* collect_requests(ecs* world, entity request) {
    entity_array_d* entities = NULL;
    iter requests = zox_each_id(world, request);
    while (zox_each_next(requests)) {
        for (int i = 0; i < requests.count; i++) {
            if (!entities) {
                entities = create_entity_array_d(initial_dynamic_array_size);
            }
            entity_array_d_add(entities, requests.entities[i]);
        }
    }
    return entities;
}

void shader_requests_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    if (render_backend != zox_render_backend_headless && !rendering) {
        zox_sys_on_end();
        return;
    }
    entity_array_d* shaders = collect_requests(world, zox_id(ShaderRequest));
    entity_array_d* materials = collect_requests(world, zox_id(MaterialRequest));
    byte initial = 0;
    for (int i = 0; i < it->count; i++) {
        initial |= !zox_has(it->entities[i], ShadersCompiled);
    }
    if (!initial && !shaders && !materials) {
        zox_disable(it->system);
        zox_sys_on_end();
        return;
    }
    if (render_backend != zox_render_backend_headless && !render_view_ubo) {
        render_view_create();
    }
    if (shaders) {
        for (size_t i = 0; i < shaders->size; i++) {
            process_shader_request(world, shaders->data[i]);
        }
        dispose_entity_array_d(shaders);
    }
    if (materials) {
        for (size_t i = 0; i < materials->size; i++) {
            process_material_request(world, materials->data[i]);
        }
        dispose_entity_array_d(materials);
    }
    for (int i = 0; i < it->count; i++) {
        const entity manager = it->entities[i];
        const entity app = zox_get_parent(world, manager);
        if (!zox_has(manager, ShadersCompiled)) {
            zox_add(manager, ShadersCompiled);
            if (zox_valid(app)) {
                zox_add(app, ShadersCompiled);
            }
        }
    }
    zox_disable(it->system);
    zox_sys_on_end();
} zoxd_system(shader_requests_system);

static void render_resource_request_event(iter* it) {
    zox_sys_world();
    (void) it;
    zox_enable(zox_id(shader_requests_system));
}

void shaders_ready_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_add(e, ShadersReady);
    }
    zox_delete(it->system);
    zox_sys_on_end();
} zoxd_system(shaders_ready_system);
