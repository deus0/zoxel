zox_tag(Terrain);
zox_tag(TunkUnloading);     // a tunk the stream left, deleted a little a frame (sys/stream_unload.c), kept if it comes back
zox_tag(FlatTerrain);
zox_tag(FlatlandChunk);
zox_tag(TerrainWorld);
zox_tag(TerrainChunk);
zox_tag(ChunkTerrain);
// water flowing on a terrain (sys/water_flow.c): a block to check when its time comes
typedef struct {
    int3 block;
    double at;
} WaterFlow;
zoxc_arrayd(WaterFlows, WaterFlow)
#include "spawn2.c"

entity get_linked_terrain(ecs* world, entity e) {
    return zox_get_link(world, e, TerrainLink);
}

void zox_components_terrain(ecs *world) {
    zoxd_tag(Terrain);
    zoxd_tag(TunkUnloading);
    zoxd_tag(FlatTerrain);
    zoxd_tag(FlatlandChunk);
    zoxd_tag(TerrainWorld);
    zoxd_tag(TerrainChunk);
    zoxd_tag(ChunkTerrain);
    zoxd_arrayd(WaterFlows);
}
