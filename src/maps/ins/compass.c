// north on a map: an N on its body's edge, the top while maps are flipped (zox_maps_flip_z), maps never turn
entity spawn_map_compass(ecs* world, entity body, byte layer) {
    const entity kind = zox_id(Header);
    const entity e = spawn_text(world, prefab_text, body, (int2) { 0, zox_maps_flip_z ? -3 * ui_scale : 3 * ui_scale },
        (float2) { 0.5f, zox_maps_flip_z ? 1 : 0 }, 4 * ui_scale, zox_alignment_centre, (byte2) { 0, 0 }, "N",
        style_font(world, kind), style_font_outline(world, kind));
    zox_add(e, MapCompass);
    zox_setv(e, Layer, layer);
    return e;
}
