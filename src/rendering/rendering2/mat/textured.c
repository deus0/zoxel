entity shader_textured2D = 0;
entity material_textured2D = 0;

entity spawn_material_textured2(ecs *world) {
    material_textured2D = spawn_material_request(world, "material_textured2D", "textured2D.vert", "textured2D.frag");
    if (material_textured2D) {
        shader_textured2D = zox_get_link(world, material_textured2D, ShaderLink);
        zox_add(material_textured2D, MaterialTextured2D);
    }
    return material_textured2D;
}
