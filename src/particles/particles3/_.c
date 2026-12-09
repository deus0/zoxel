/*
 *  Particles Module in 3D Space!
 *
 *      - spawns point like entities
 *      - renders them as points, lines, meshes etc
 *      - uses instancing
 *
 * */
// #define zox_disable_particles_gpu_instancing

#include "dat/settings.c"
zox_tag(Particle3D);
zox_tag(Particle3DEmitter);
zox_tag(ParticleStreamer);       // an emitter whose ParticleEmitRate is a second's, not a frame's (sys/stream.c)

#include "sha/_.c"
#include "pre/_.c"
#include "fun/debug.c"
#include "fun/spawn.c"
#include "fun/burst.c"
#include "sys/_.c"
#ifdef zox_tests
    #include "tst/_.c"
#endif

void update_statistics_particles3D() {
    zox_statistics_particles3D = 0;
}

static void gpu_dispose_particles3_event(iter* it) {
    zox_sys_world();
    gpu_dispose_particles3(world);
}

static void gpu_restore_particles3_event(iter* it) {
    zox_sys_world();
    gpu_restore_particles3(world);
}

void import_particles3(ecs* world) {
    zox_on_add(gpu_dispose_particles3_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_particles3_event, [none] rendering.RenderingRestored);
    zox_module(particles3);
    zoxd_tag(Particle3D);
    zoxd_tag(Particle3DEmitter);
    zoxd_tag(ParticleStreamer);
    zoxd(MaterialParticle3D);
    zox_systems_particles3(world);
    spawn_prefabs_particles3D(world);
    zox_on_add(material_particle3D_ready_event, [none] rendering.MaterialReady, [none] particles3.MaterialParticle3D);
    zox_shaders_particles3(world);
#ifdef zox_tests
    zox_tsts_particles3(world);
#endif
}
