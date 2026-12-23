#include "spawn.c"
#include "emit.c"
#include "noise.c"
#include "render.c"

void zox_systems_particles2(ecs* world) {
    zox_system(particle2d_noise_system, zoxp_physics, [inout] ParticleNoiseDrift, [inout] transforms2.Position2);
    zox_system_1(particle2d_emit_system, zoxp_spawn, [none] particles2.Particle2DEmitter);
    zox_render3_system(2,
        particle2d_render_system,
        [in] transforms2.Position2,
        [in] transforms2.Rotation2,
        [in] transforms.Scale1,
        [in] colorz.Color,
        [in] rendering.Alpha,
        [in] rendering.Brightness,
        [none] (rendering.MeshLink, *),
        [none] particles2.Particle2D
    );
}
