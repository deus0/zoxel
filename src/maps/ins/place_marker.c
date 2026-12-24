// a kind of place's marker style, with its picture (a game's theme colours it)
void spawn_map_place_style(ecs* world, entity kind, color fill, color outline, entity graph) {
    zox_link(world, spawn_element_style(world, kind, fill, outline), NodeGraphLink, graph);
}

// a place's marker on a map's body (map_place_markers gives it its place and puts it there)
entity spawn_map_place_marker(ecs* world, entity body, entity kind, int2 size) {
    const byte layer = zox_getv(body, Layer) + 2;
    const entity e = spawn_uic(world, prefab_element, body, float2_half, int2_zero, size, size, style_fill(world, kind),
        style_outline(world, kind));
    zox_set_unique_name(e, "map_place_marker");
    zox_add_id(e, kind);
    link_element_style(world, e, kind);
    zox_setv(e, Layer, layer);
    zox_add(e, NodeGraphLinker);
    zox_link(world, e, NodeGraphLink, zox_get_link(world, element_style(world, kind), NodeGraphLink));
    zox_setv(e, OutlineThickness, 0.5f * ui_scale);
    zox_add(e, Generate);
    return e;
}
