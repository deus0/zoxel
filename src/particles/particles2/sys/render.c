#define particle2_depth 0.1f    // the 2D world's (render_material2_system): over what's drawn before them

// 2D particles with a mesh, a table one instanced draw
void particle2d_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Rotation2);
    zox_sys_in(Scale1);
    zox_sys_in(Color);
    zox_sys_in(Alpha);
    zox_sys_in(Brightness);
    const ParticlesDraw draw = {
        .columns = {
            [particle_column_position2] = Position2_,
            [particle_column_rotation2] = Rotation2_,
            [particle_column_size] = Scale1_,
            [particle_column_color] = Color_,
            [particle_column_alpha] = Alpha_,
            [particle_column_brightness] = Brightness_
        },
        .count = it->count, .unit = 1, .depth = particle2_depth, .opacity = 1
    };
    particles_draw(world, zox_get_link(world, it->entities[0], MeshLink), &draw);
    zox_sys_on_end();
} zoxd_system(particle2d_render_system);
