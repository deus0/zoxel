static entity zox_tst_shader_requests_material;

static byte zox_tst_shader_requests_ready(ecs* world) {
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
        zox_tst_waiting = "the initial shaders";
        return 0;
    }
    if (!zox_tst_shader_requests_material) {
        zox_tst_shader_requests_material = spawn_material_request(world, "material_shader_requests_tst", "line2.vert", "line2.frag");
        zox_tst_waiting = "a material spawned after boot";
        return 0;
    }
    return !zox_has(zox_tst_shader_requests_material, MaterialRequest);
}

static void zox_tst_shader_requests_check(ecs* world) {
    const entity material = zox_tst_shader_requests_material;
    const entity shader = zox_get_link(world, material, ShaderLink);
    zox_tst_check(zox_valid(shader), "the material links its shader");
    zox_tst_check(zox_getv(material, MaterialGPULink) != 0, "Rendering created the late material's gpu program");
    zox_tst_check(!zox_has(shader, ShaderRequest), "the late shader's request was consumed");
    zox_tst_check(zox_getv(shader, ShaderGPULink).x != 0, "Rendering compiled the late shader");
    const entity vertex = zox_get_link(world, shader, ShaderVertexLink);
    const entity fragment = zox_get_link(world, shader, ShaderFragmentLink);
    zox_tst_check(zox_valid(vertex) && zox_valid(fragment), "the shader links both loaded sources");
    zox_tst_check(zox_has(vertex, ShaderFile) && zox_has(fragment, ShaderFile), "both links are shader file assets");
    zox_delete(material);
    zox_delete(shader);
}
