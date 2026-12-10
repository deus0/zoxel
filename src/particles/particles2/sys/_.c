#include "spawn.c"
#include "emit.c"
#include "noise.c"

void zox_systems_particles2(ecs* world) {
    zox_system(particle2d_noise_system, zoxp_physics, [inout] ParticleNoiseDrift, [inout] transforms2.Position2);
    zox_system_1(particle2d_emit_system, zoxp_spawn, [none] particles2.Particle2DEmitter);
}