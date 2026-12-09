entity spawn_shader_skybox(ecs *world) {
    return spawn_shader_request(world, "shader_skybox", "skybox.vert", "skybox.frag");
}

void set_skybox_material_color(
    guint material,
    color_rgb top_color,
    color_rgb bottom_color)
{
    if (!material) {
        return; // disposed (minimized), the restore sets the colours it kept (ColorRGB)
    }
    float3 top_colorf = color_rgb_to_float3(top_color);
    float3 bottom_colorf = color_rgb_to_float3(bottom_color);
    zox_gpu_material(material);
    zox_gpu_float3(zox_gpu_get_material_property(material, "sky_top_color"), top_colorf);
    zox_gpu_float3(zox_gpu_get_material_property(material, "sky_bottom_color"), bottom_colorf);
    zox_gpu_material(0);
}
