zox_tag(Tunk);
zox_tag(TunkTexture);
zox_tag(GenerateTunkTexture);    // a map piece's texture drawn by its kind's system (TunkTexture, RegionTexture..)
zox_tag(RegionTexture);
zox_tag(HeightsTexture);
zox_tag(TownTexture);            // towns/dbg/maps.c
zox_tag(TunkLodPending);    // simulated finer (SimulationLod) while its maps generate: made again once done (sys/stack_trigger.c)
zoxc_byte(TunkLod);          // the depth its maps are made at, never lowered: coarser land reads the finer maps
// a mountain, town or highway is drawn over its height and vegetation maps: a finer lod makes those again, else it
//  keeps the columns they have
zox_tag(TunkMapsDrawn);
zoxc_int2(TunkPosition);
// its maps, a value a column at its lod (collections/quadtrees/fun/packed.c); vegetation and towns add theirs
zoxc_packed_quadtree(BiomeMap);
zoxc_packed_quadtree(HeightMap);
zoxc_hashmap(TunkLinks, int2);
// a tunk's chunks bottom to top, render_distance_y * 2 + 1 of them when it spawned (its own length, the setting can
//  change after): index k is chunk y k - length / 2
zoxc_arrayd(Chunk3Stack, entity);
zoxc_byte(Chunk3Stacked);
// a tunk's top down colours (the first block from the top in each column, shaded by height), a side a power of two
//  (its chunks' depth), made when a map needs them (tunk_map_colors), cleared when its chunks change
zoxc_arrayd(TunkMapColors, color);
// a terrain's maps redraw when this changes (a tunk's colours were cleared)
zoxc_int(TunkMapsVersion);
// Links
zox_tag(TunkLink);

void zox_components_tunks(ecs *world) {
    zoxd_tag(Tunk);
    zoxd_tag(TunkLodPending);
    zoxd_tag(TunkTexture);
    zoxd_tag(GenerateTunkTexture);
    zoxd_tag(RegionTexture);
    zoxd_tag(HeightsTexture);
    zoxd_tag(TownTexture);
    zoxd_byte(TunkLod);
    zoxd_tag(TunkMapsDrawn);
    zoxd_int2(TunkPosition);
    zoxd_quadtree(BiomeMap);
    zoxd_quadtree(HeightMap);
    zoxd_arrayd(Chunk3Stack);
    zoxd_byte(Chunk3Stacked);
    zoxd_arrayd(TunkMapColors);
    zoxd_int(TunkMapsVersion);
    zoxd_hashmap(TunkLinks);
    // Links
    zoxd_nf_link(TunkLink);
}
