// a town's marker on a map's body (map_town_marker_system gives it its town and places it)
entity spawn_map_town_marker(ecs* world, entity body) {
    const entity kind = zox_id(MapTownMarker);
    const int2 size = int2_single(5 * ui_scale);
    const byte layer = zox_getv(body, Layer) + 2;
    const entity e = spawn_uic(world, prefab_element, body, float2_half, int2_zero, size, size, style_fill(world, kind),
        style_outline(world, kind));
    zox_set_unique_name(e, "map_town_marker");
    zox_add(e, MapTownMarker);
    link_element_style(world, e, kind);
    zox_setv(e, Layer, layer);
    zox_add(e, NodeGraphLinker);
    zox_link(world, e, NodeGraphLink, texture_graph_fill);
    zox_setv(e, OutlineThickness, 0.5f * ui_scale);
    zox_add(e, Generate);
    return e;
}
