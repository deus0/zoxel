entity spawn_prefab_file_shader(ecs *world) {
    zox_prefab();
    zox_prefab_name("file_shader");
    zox_add(e, ShaderSource);
    return e;
}

void set_file_shader(ecs* world, entity e, char* source) {
    zox_set(e, ShaderSource, {
        .value = source,
        .length = strlen(source) + 1,
    })
    free(source);
}

entity spawn_file_shader(ecs *world, entity p,  char* source) {
    zox_instance(p);
    zox_name("file_shader");
    set_file_shader(world, e, source);
    return e;
}
