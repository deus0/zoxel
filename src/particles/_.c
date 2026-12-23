/*
 * +------------------------------------------------------------------+
 * | Zox Module: Particles                                            |
 * |                                                                  |
 * |  Emitters - Effects - Motion - Lifetimes - Particle State        |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
// #define zox_disable_particles_gpu_instancing

zox_tag(Particle);
zox_tag(ParticlesEmitter);
zoxc_int(ParticleEmitRate);
zoxc_float(ParticleLife);        // seconds each emitted particle lives
zox_tag(ParticlePrefabLink);     // the prefab an emitter instantiates
#include "sha/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "particles2/_.c"
#include "particles3/_.c"

void import_particles(ecs* world) {
    zox_on_add(gpu_dispose_particles_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_particles_event, [none] rendering.RenderingRestored);
    zox_module(particles);
    zoxd_tag(Particle);
    zoxd_tag(ParticlesEmitter);
    zoxd_int(ParticleEmitRate);
    zoxd_float(ParticleLife);
    zoxd_nf_link(ParticlePrefabLink);
    zoxd(MaterialParticle);
    zoxd(ParticleBuffers);
    zox_on_add(material_particle_ready_event, [none] rendering.MaterialReady, [none] particles.MaterialParticle);
    zox_shaders_particles(world);
    zox_add_module(particles2);
    zox_add_module(particles3);
}
