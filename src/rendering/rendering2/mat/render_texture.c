entity material_render_texture_rgb;
entity material_render_texture_rgba;

// a render texture's material from its shader: a material each (split screens share the shader), its uniforms its
//  camera's effects, set as it draws (post_processing/fun/pass.c); ids passed in, a new shader spawned in a
//  system (deferred) has no ShaderGPULink to read yet
entity spawn_material_render_texture_from(ecs* world, entity shader, guint2 shader_ids) {
    guint material_id;
    entity e = spawn_material_from_ids(world, shader, shader_ids, &material_id);
    if (!e) {
        zox_loge("[spawn_material_render_texture] failed to spawn e");
        return 0;
    }
    zox_set_unique_name(e, "material_render_texture");
    attributes_matrixui base_attributes = create_attributes_matrixui(material_id);
    zox_set_data(e, attributes_matrixui, base_attributes);
    zox_setv(e, MaterialBlur, zox_gpu_get_material_property(material_id, "blur"));
    zox_setv(e, MaterialVignette, zox_gpu_get_material_property(material_id, "vignette"));
    zox_setv(e, MaterialTint, zox_gpu_get_material_property(material_id, "tint"));
    zox_setv(e, MaterialLids, zox_gpu_get_material_property(material_id, "lids"));
    return e;
}

entity spawn_material_render_texture(ecs* world, byte is_alpha) {
    char* frag_filename = is_alpha ?
        "render_texture_rgba.frag" :
        "render_texture_rgb.frag";
    guint2 shader_ids;
    const entity vertex = get_shader_source_entity(world, "matrixui.vert");
    const entity fragment = get_shader_source_entity(world, frag_filename);
    const entity shader = spawn_shader_new(world, vertex, fragment, &shader_ids);
    if (!shader) {
        zox_loge("[spawn_material_render_texture] failed to spawn [shader]");
        return 0;
    }
    zox_set_unique_name(shader, "shader_render_texture");
    const entity e = spawn_material_render_texture_from(world, shader, shader_ids);
    if (e) {
        zox_set_parent(world, shader, e);
    }
    return e;
}

static entity spawn_render_texture_material(ecs* world, byte is_alpha) {
    const char* name = is_alpha ? "material_render_texture_rgba" : "material_render_texture_rgb";
    const char* fragment = is_alpha ? "render_texture_rgba.frag" : "render_texture_rgb.frag";
    const entity e = spawn_material_request(world, name, "matrixui.vert", fragment);
    if (e) {
        zox_add(e, attributes_matrixui);
        zox_add(e, MaterialBlur);
        zox_add(e, MaterialVignette);
        zox_add(e, MaterialTint);
        zox_add(e, MaterialLids);
    }
    return e;
}

static void material_render_texture_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const guint material = zox_getv(e, MaterialGPULink);
        const attributes_matrixui data = create_attributes_matrixui(material);
        zox_set_data(e, attributes_matrixui, data);
        zox_setv(e, MaterialBlur, zox_gpu_get_material_property(material, "blur"));
        zox_setv(e, MaterialVignette, zox_gpu_get_material_property(material, "vignette"));
        zox_setv(e, MaterialTint, zox_gpu_get_material_property(material, "tint"));
        zox_setv(e, MaterialLids, zox_gpu_get_material_property(material, "lids"));
    }
}

void spawn_materials_render_textures(ecs* world) {
    material_render_texture_rgb = spawn_render_texture_material(world, 0);
    material_render_texture_rgba = spawn_render_texture_material(world, 1);
}
