zox_tag(MenuMap);
zox_tag(Map);
zox_tag(Minimap);
zox_tag(MapArrow);
zox_tag(MapCompass);     // its N (ins/compass.c)
zox_tag(MapZoomButton);  // the big map's + and - (ins/zoom_buttons.c)
// a town and a dungeon (their MapPlaceLink) on the map (sys/place_marker.c), their styles' kinds too
zox_tag(MapTownMarker);
zox_tag(MapDungeonMarker);
zox_tag(MapPlaceLink);
zox_tag(MapMarker);      // another player (its PlayerLink) or an npc (its CharacterLink) on the map (sys/marker.c)
zox_tag(MapMarkerLinks);
// an npc marker's style kinds (ui styles: the engine's neutral, a game's from its theme)
zox_tag(MapMarkerVillager);
zox_tag(MapMarkerMonster);
zox_tag(MapMarkerCritter); // an npc's markers on maps, one a map that shows it (sys/npc_marker.c)
zoxc_byte(MapZoom);
zoxc_int2(MapPosition);
zoxc_int2(MapPiecePosition);
// a map's view: one texture of the land round the player, a texel blocks_per_texel blocks, redrawn as they move a
//  texel (map_view_system): it moves per texel, not per tunk
zox_tag(MapView);
zoxc_byte(MapBlocksPerTexel);
zoxc_float(MapTexelPixels);     // a texel's pixels on its view, kept as it's resized: more or less land shown
zoxc_int2(MapDrawnAt);          // the block it was last drawn round (its centre, MapLook)
zoxc_byte(MapDrawnBlocks);      // its blocks a texel when drawn (a zoomed big map draws more)
zoxc_int(MapDrawnVersion);      // its terrain's TunkMapsVersion when drawn
zoxc_byte(MapDrawnWhole);       // every tunk it shows had its colours (else it redraws every map_view_retry seconds)
zoxc_double(MapDrawnTime);

// an npc's markers go with it
void on_unlink_MapMarkerLinks(ecs* world, entity npc, entity marker) {
    if (!zox_valid(npc) && zox_valid(marker)) {
        zox_delete(marker);
    }
}

void zox_components_maps(ecs* world) {
    zoxd_tag(MenuMap);
    zoxd_tag(Map);
    zoxd_tag(Minimap);
    zoxd_tag(MapMarkerVillager);
    zoxd_tag(MapMarkerMonster);
    zoxd_tag(MapMarkerCritter);
    zoxd_tag(MapArrow);
    zoxd_tag(MapCompass);
    zoxd_tag(MapZoomButton);
    zoxd_tag(MapTownMarker);
    zoxd_tag(MapDungeonMarker);
    zoxd_nf_link(MapPlaceLink);
    zoxd_tag(MapMarker);
    zoxd_nf_links(MapMarkerLinks);
    zox_on_unlink(on_unlink_MapMarkerLinks, MapMarkerLinks);
    zoxd_byte(MapZoom);
    zoxd_int2(MapPosition);
    zoxd_int2(MapPiecePosition);
    zoxd_tag(MapView);
    zoxd_byte(MapBlocksPerTexel);
    zoxd_float(MapTexelPixels);
    zoxd_int2(MapDrawnAt);
    zoxd_byte(MapDrawnBlocks);
    zoxd_int(MapDrawnVersion);
    zoxd_byte(MapDrawnWhole);
    zoxd_double(MapDrawnTime);
}
