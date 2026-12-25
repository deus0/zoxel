zox_tag(Town);
zox_tag(Village);        // a town that's a small poor one: torches light its streets, not lamps
zox_tag(TownWallsDisabled);
zoxc_packed_quadtree(TownMap);
zox_tag(GenerateTowns);         // a region's towns to place (sys/spawn.c), a tunk's to draw (sys/maps.c), a terrain
                                //  chunk's to build (sys/walls.c): its work
zoxc_byte(GenerateTown);
zoxc_byte(WallThickness);
zoxc_byte(WallHeight);
zoxc_byte2(TownSize);
zoxc_byte(RegionSettled);    // how settled a region is, settled_wild to settled_city (fun/settled.c)
zoxc_byte(RegionDanger);     // levels a region's monsters are over their kind's at most (fun/settled.c)
zoxc_byte(TownGateSide);    // the wall its gate is in: 0 +z, 1 +x, 2 -z, 3 -x (fun/build.c's facings), from its seed
zoxc_byte(TownGateAt);      // its gate along that wall, blocks from its middle plus 128
zox_tag(Home);
zoxc_byte2(HomeSize);
zoxc_byte(HomeHeight);
zoxc_byte(HomeStyle);   // its type: home_types' index (fun/home.c: its levels, roof, walls), from its seed
zoxc_byte(HomeFloor);   // building base: terrain at its middle - 1; its floor block is +1, the ground levelled to it
zoxc_byte(HomeFacing);  // its door faces: 0 +z, 1 +x, 2 -z, 3 -x (fun/build.c), to its town's middle
zox_tag(PortalHouse);    // a town's building with a portal in it, not a home (fun/portal_house.c)
zoxc_int2(PortalRegion); // on a town and its portal house: the region its portal leads to the town of (fun/portal_pairs.c)
zox_tag(PortalScout);    // a portal house's streamer, loading that region so its other end's there (sys/portals.c)
zoxc_arrayd(RoadSegments, int3);  // a town's roads as segments, two points each (x, its ground or -1, z), fun/paths.c
zoxc_arrayd(StreetLamps, int2);   // a town's street lamps' columns (fun/town.c)
zox_tag(InTown);        // a player's character inside a town's walls (in_town_system)
zox_tag(TownLeft);      // event: a character walked out of its town (in_town_system), removed at the merge
// the town a character is in (with InTown)
zox_tag(TownLink);
zox_tag(MapTownMarker); // a town on a map (sys/map_marker.c), its style's kind too
zox_tag(MapPortalMarker);   // a portal house on one
#include "types.c"

void zox_components_towns(ecs* world) {
    zoxd_tag(Town);
    zoxd_tag(Village);
    zoxd_tag(TownWallsDisabled);
    zoxd_quadtree(TownMap);
    zoxd_tag_event(GenerateTowns);
    zoxd_byte(GenerateTown);
    zoxd_byte(WallThickness);
    zoxd_byte(WallHeight);
    zoxd_byte2(TownSize);
    zoxd_byte(RegionSettled);
    zoxd_byte(RegionDanger);
    zoxd_byte(TownGateSide);
    zoxd_byte(TownGateAt);
    zoxd_tag(Home);
    zoxd_byte2(HomeSize);
    zoxd_byte(HomeHeight);
    zoxd_byte(HomeStyle);
    zoxd_byte(HomeFloor);
    zoxd_byte(HomeFacing);
    zoxd_tag(PortalHouse);
    zoxd_int2(PortalRegion);
    zoxd_tag(PortalScout);
    zoxd_arrayd(RoadSegments);
    zoxd_arrayd(StreetLamps);
    zoxd_tag(InTown);
    zoxd_nf_tag(TownLeft);
    zoxd_nf_link(TownLink);
    zoxd_tag(MapTownMarker);
    zoxd_tag(MapPortalMarker);
}
