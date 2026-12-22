zox_tag(Region);
zox_tag(RegionLink);
zoxc_int2(RegionPosition);
zoxc_int2(RegionSize);
zox_tag(StreamRegions);      // a terrain with regions to load, a few a frame (region_far, terrains/voxel/sys/region_stream.c)
zox_tag(UpdateRegionLods);   // a terrain with new regions, or a streamer in another one: their SimulationLods to set
                            //  (terrains/voxel/sys/region_lods.c)
zoxc_hashmap(RegionLinks, int2)
zox_tag(PlacementZone);     // an area placed in a region (fun/zones.c), a circle (Radius) or a rect (ZoneSize)
zoxc_byte2(ZoneSize);

void zox_components_regions(ecs* world) {
    zoxd_tag(Region);
    zoxd_nf_link(RegionLink);
    zoxd_int2(RegionPosition);
    zoxd_int2(RegionSize);
    zoxd_tag_event(StreamRegions);
    zoxd_tag_event(UpdateRegionLods);
    zoxd_hashmap(RegionLinks);
    zoxd_tag(PlacementZone);
    zoxd_byte2(ZoneSize);
}
