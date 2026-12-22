zox_tag(TileMesh2);
zox_tag(TileMesh2Link);
zox_tag(MeshChunk2Parent);
zox_tag(GenerateTileMesh2);

#include "fun/build.c"
#include "ins/_.c"
#include "eve/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_meshing2(ecs* world) {
    zox_module(meshing2);
    zoxd_tag(TileMesh2);
    zoxd_nf_link(TileMesh2Link);
    zoxd_tag(MeshChunk2Parent);
    zoxd_tag(GenerateTileMesh2);
    spawn_prefabs_meshing2(world);
    zox_events_meshing2(world);
    zox_systems_meshing2(world);
#ifdef zox_tests
    zox_tsts_meshing2();
#endif
}
