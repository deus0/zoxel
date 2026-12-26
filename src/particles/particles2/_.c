zox_tag(Particle2D);
zox_tag(Particle2DEmitter);
zoxc_uint(ParticleEmitIndex);
zoxc_int(ParticleSize);
zoxc_float2(ParticleRing);       // how far from an emitter its particles start, each way
zoxc_float(ParticleWaveInterval); // seconds between radial waves
zoxc_float(ParticleWaveNoise);   // drift speed in viewport units per second
zoxc_float(ParticleNoiseDrift);   // last emitter strength, retained after release
zoxc_uint(ParticleEmitLimit);     // total particles, zero for continuous emission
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
    zoxd(ParticleRing);
    zoxd_float(ParticleWaveInterval);
    zoxd_float(ParticleWaveNoise);
    zoxd_float(ParticleNoiseDrift);
    zoxd_uint(ParticleEmitLimit);
    zox_systems_particles2(world);
    spawn_prefabs_particles2D(world);
#ifdef zox_tests
    zox_tsts_particles2(world);
#endif
}
