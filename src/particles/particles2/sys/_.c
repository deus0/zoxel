#include "spawn.c"
#include "emit.c"

void zox_systems_particles2(ecs* world) {
    zox_system_1(particle2d_emit_system, zoxp_spawn, [none] particles2.Particle2DEmitter);
}