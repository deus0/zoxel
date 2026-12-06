entity get_shader_source_entity(ecs* world, const char* filename) {
    const entity e = string_hashmap_get(files_hashmap_shaders, new_string_data(filename));
    if (!zox_valid(e)) {
        zox_loge("[%s] not found", filename);
    }
    return e;
}

char* get_shader_source(ecs* world, char* filename) {
    const entity e = get_shader_source_entity(world, filename);
    if (!zox_valid(e)) {
        return NULL;
    }
    const ShaderSource* source = zox_get(e, ShaderSource);
    if (!source || !source->value) {
        zox_loge("missing shader [%s]", filename);
        return NULL;
    }
    return source->value;
}

char* get_linked_shader_source(ecs* world, entity shader, entity link) {
    const entity source = zox_get_link_internal(world, shader, link);
    const ShaderSource* data = zox_valid(source) ? zox_get(source, ShaderSource) : NULL;
    return data ? data->value : NULL;
}
