/*
 * +------------------------------------------------------------------+
 * | Zox Module: Particles                                            |
 * |                                                                  |
 * |  Emitters - Effects - Motion - Lifetimes - Particle State        |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
zox_tag(Particle);
zox_tag(ParticlesEmitter);
zoxc_int(ParticleEmitRate);
zoxc_float(ParticleLife);        // seconds each emitted particle lives
zox_tag(ParticlePrefabLink);     // the prefab an emitter instantiates
#include "particles2/_.c"
#include "particles3/_.c"

void import_particles(ecs* world) {
    zox_module(particles);
    zoxd_tag(Particle);
    zoxd_tag(ParticlesEmitter);
    zoxd_int(ParticleEmitRate);
    zoxd_float(ParticleLife);
    zoxd_nf_link(ParticlePrefabLink);
    zox_add_module(particles2);
    zox_add_module(particles3);
}
