// npcs' marker looks on a map, by their tags: a monster's x, a critter's small square, a villager's square (a quest
//  giver's ! or ? over it, quests/sys/map_marker.c); their colours their kind's style (MapMarkerVillager..)

// the engine's neutral marker styles (a game's theme colours them, gam/zoxel/sys/colors.c)
void zox_styles_maps(ecs* world) {
    spawn_element_style(world, zox_id(MapMarkerVillager), (color) { 200, 200, 200, 230 }, (color) { 60, 60, 60, 233 });
    spawn_element_style(world, zox_id(MapMarkerMonster), (color) { 90, 90, 90, 240 }, (color) { 30, 30, 30, 233 });
    spawn_element_style(world, zox_id(MapMarkerCritter), (color) { 150, 150, 150, 220 }, (color) { 60, 60, 60, 233 });
    // a place's with its picture
    const entity town = spawn_element_style(world, zox_id(MapTownMarker), (color) { 220, 220, 220, 240 }, (color) { 50, 50, 50, 233 });
    zox_link(world, town, NodeGraphLink, texture_graph_fill);
    const entity dungeon = spawn_element_style(world, zox_id(MapDungeonMarker), (color) { 230, 230, 230, 240 }, (color) { 30, 30, 30, 233 });
    zox_link(world, dungeon, NodeGraphLink, spawn_texture_graph_skull(world));
}

// an npc's marker on a map's body (map_marker_system places it), linked both ways: it goes with the npc
entity spawn_map_npc_marker(ecs* world, entity body, entity npc) {
    const byte monster = zox_has(npc, Monster);
    const byte critter = !monster && zox_has(npc, Critter);
    const int2 size = int2_single((monster ? 4 : critter ? 2 : 3) * ui_scale);
    const entity kind = monster ? zox_id(MapMarkerMonster) : critter ? zox_id(MapMarkerCritter) : zox_id(MapMarkerVillager);
    const color fill = style_fill(world, kind), outline = style_outline(world, kind);
    const byte layer = zox_getv(body, Layer) + 2;
    const entity e = spawn_uic(world, prefab_element, body, float2_half, int2_zero, size, size, fill, outline);
    zox_set_unique_name(e, "map_npc_marker");
    zox_add(e, MapMarker);
    link_element_style(world, e, kind);
    zox_setv(e, Layer, layer);
    zox_setv(e, Rotation2, 0);
    zox_setv(e, LocalRotation2, monster ? 45 * degrees_to_radians : 0);
    zox_add(e, NodeGraphLinker);
    zox_link(world, e, NodeGraphLink, monster ? texture_graph_plus : texture_graph_fill);
    zox_setv(e, OutlineThickness, 0.5f * ui_scale);
    zox_add(e, Generate);
    zox_set_link(world, e, CharacterLink, npc);
    zox_link(world, npc, MapMarkerLinks, e);
    return e;
}
