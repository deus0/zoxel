entity shader_textured2D = 0;
entity material_textured2D = 0;

entity spawn_shader_textured2D(ecs *world) {
    return spawn_shader_source(world, "shader_textured2D", "textured2D.vert", "textured2D.frag");
}

entity spawn_material_textured2D(ecs *world) {
    entity shader = spawn_shader_textured2D(world);
    if (!shader) {
        return 0;
    }
    uint material;
    entity e = spawn_material(world, shader, &material);
    if (!e) {
        return 0;
    }
    zox_link(world, e, ShaderLink, shader);
    MaterialTextured2D attributes = create_MaterialTextured2D(material);
    zox_set_data(e, MaterialTextured2D, attributes);
    material_textured2D = e;
    shader_textured2D = shader;
    return e;
}
