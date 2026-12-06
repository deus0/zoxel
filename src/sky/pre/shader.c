// basic3's uniforms (MaterialBasic3D, drawn by basic3_render_system), shaded by face and a lighter fog
entity spawn_shader_cloud(ecs* world) {
    return spawn_shader_source(world, "shader_cloud", "cloud.vert", "cloud.frag");
}
