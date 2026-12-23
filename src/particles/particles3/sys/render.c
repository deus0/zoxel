// #define zox_debug_particle3Ds

// TODO: Make particle type for lines, this looks coolaf

// 3D particles, a table one instanced draw: points, or their mesh's
void particle3d_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Color);
    zox_sys_in(Alpha);
    zox_sys_in(Scale1);
    zox_sys_in(Brightness);
    zox_sys_in(Rotation3D);         // optional: a mesh's turn
    zox_sys_in(BlockBrightness);    // optional: a mesh lit by the world
    const entity mesh = zox_get_link(world, it->entities[0], MeshLink);
    // a vox model's voxel in the world (vox_model_scale), a point's its pixels at depth 1: the shader divides by the depth
    const float fov = (render_camera_fov ? render_camera_fov : 90) * (float) M_PI / 180.0f;
    const float pixels = render_viewport_height / (2 * tanf(fov / 2));
    const ParticlesDraw draw = {
        .columns = {
            [particle_column_position] = Position3D_,
            [particle_column_rotation] = Rotation3D_,
            [particle_column_size] = Scale1_,
            [particle_column_color] = Color_,
            [particle_column_alpha] = Alpha_,
            [particle_column_brightness] = Brightness_,
            [particle_column_block_brightness] = BlockBrightness_
        },
        .count = it->count,
        .unit = mesh ? vox_model_scale : vox_model_scale * pixels,
        .opacity = mesh ? 1 : particle3_opacity
    };
    particles_draw(world, mesh, &draw);
#ifdef zox_debug_particle3Ds
    float3 debug_particle_line_addition = (float3) { 0, 0.2f, 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Position3D, position);
        zox_sys_i(Color, color);
        float3 end = float3_add(position->value, debug_particle_line_addition);
        spawn_line3(world, position->value, end, 0.5f, 0.03);
    }
#endif
    // zox_log("Rendering Particles [%i]", it->count);
    zox_sys_on_end();
} zoxd_system(particle3d_render_system);


// todo: use one draw call with array of positions, instead of multiple calls here
// todo: also push in colors
// todo: test function that spawns 100k particles at once and lerps their positions or something out from origin


// const Rotation3D *rotation3D = &rotation3Ds[i];
// const Scale1 *scale1D = &scale1Ds[i];
// glVertexAttribPointer(particle3D->position, 3, GL_FLOAT, GL_FALSE, 0, position3D->value);
// zox_gpu_float3(particle3D->position, position3D->value);

    // zox_gpu_set_buffer_array(position3Ds. it->count * sizeof(float3));
    // glBufferData(GL_ARRAY_BUFFER, it->count * sizeof(float3), position3Ds, GL_STATIC_DRAW);
    // glVertexAttribPointer(particle3D->position, 3, GL_FLOAT, GL_FALSE, 0, (void*) 0);
    // glBufferSubData(GL_ARRAY_BUFFER, 0, it->count * sizeof(float3), Position3D_); //, GL_STATIC_DRAW);
    // Colors
    // glBufferData(GL_ARRAY_BUFFER, it->count * sizeof(color), colors, GL_STATIC_DRAW);
    // glVertexAttribPointer(particle3D->color, 4, GL_UNSIGNED_BYTE, GL_TRUE, 0, (void*) 0);
    // glBufferSubData(GL_ARRAY_BUFFER, 0, it->count * sizeof(color), Color_); // , GL_STATIC_DRAW);