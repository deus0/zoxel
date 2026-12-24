static byte zox_tst_particle_prefabs_ready(ecs* world) {
    return zox_valid(prefab_particle3D) && zox_valid(prefab_particle3D_emitter);
}

#include "glow.c"
#include "burst.c"
#include "mesh.c"
#include "emit.c"
#include "stream.c"
#include "lifetime.c"
#include "fade_fps.c"

void zox_tsts_particles3(ecs* world) {
    zox_tst_add("particle_burst", zox_tst_particle_prefabs_ready, zox_tst_particle_burst_check, 30);
    zox_tst_set_setup("particle_burst", NULL, 1);
    zox_tst_add("particle_emit", zox_tst_particle_prefabs_ready, zox_tst_particle_emit_check, 30);
    zox_tst_set_setup("particle_emit", NULL, 1);
    zox_tst_add("particle_stream", zox_tst_particle_prefabs_ready, zox_tst_particle_stream_check, 30);
    zox_tst_set_setup("particle_stream", NULL, 1);
    zox_tst_add("particle_lifetime", zox_tst_particle_lifetime_ready, zox_tst_particle_lifetime_check, 30);
    zox_tst_set_setup("particle_lifetime", NULL, 1);
    zox_tst_add("particle_fade_fps", zox_tst_particle_fade_fps_ready, zox_tst_particle_fade_fps_check, 30);
    zox_tst_set_setup("particle_fade_fps", NULL, 1);
    zox_tst_add("particle_glow", zox_tst_particle_glow_ready, zox_tst_particle_glow_check, 60);
    zox_tst_set_args("particle_glow", "--window 256x256");
    zox_tst_set_setup("particle_glow", zox_tst_particle_glow_setup, 1);
    zox_tst_set_app("particle_glow");
    zox_tst_add("particle_mesh", zox_tst_particle_mesh_ready, zox_tst_particle_mesh_check, 60);
    zox_tst_set_args("particle_mesh", "--window 256x256");
    zox_tst_set_setup("particle_mesh", zox_tst_particle_mesh_setup, 1);
    zox_tst_set_app("particle_mesh");
}
