zox_tag(Particle2D);
zox_tag(Particle2DEmitter);
zoxc_uint(ParticleEmitIndex);
zoxc_int(ParticleSize);
#include "pre/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_particles2(ecs* world) {
    zox_module(particles2);
    zoxd_tag(Particle2D);
    zoxd_tag(Particle2DEmitter);
    zoxd_uint(ParticleEmitIndex);
    zoxd_int(ParticleSize);
    zox_systems_particles2(world);
    add_hook_spawn_prefabs(spawn_prefabs_particles2D);
#ifdef zox_tests
    zox_tsts_particles2(world);
#endif
}
