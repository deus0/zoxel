// a part of skin coloured flesh filling its blueprint bounds (nsize): an ellipsoid, or a box (a finger's segment, its
//  ends flat where the next one joins)
// each part's skin varies a little from the body's, on purpose (mutations, a simulation's variation)
//  - clamped: a byte += ±15 wrapped round, a dark channel became ~250 and an arm went olive
//  - from the seed (the realm's body and the part), the same realm the same skins
static inline color flesh_skin(color skin_color, uint seed) {
    skin_color.r = (byte) int_clamp((int) skin_color.r + seed_range(seed, -15, 15), 0, 255);
    skin_color.g = (byte) int_clamp((int) skin_color.g + seed_range(seed + 1, -15, 15), 0, 255);
    skin_color.b = (byte) int_clamp((int) skin_color.b + seed_range(seed + 2, -15, 15), 0, 255);
    return skin_color;
}

static entity spawn_blueprint_flesh(ecs* world, byte3 nsize, byte depth, color skin_color, uint seed, byte box, entity shape) {
    entity e = spawn_node_model_colors(world, flesh_skin(skin_color, seed), 1);
    const entity e2 = spawn_node_model_fit(world, box ? zox_id(ModelBoxNode) : zox_id(ModelFillNode), shape,
        box ? byte3_zero : byte3_half(nsize), nsize, 1, depth);
    new_link_single_node(world, e, e2);
    // Finish Him!
    entity end_node = spawn_node_model_end(world);
    new_link_single_node(world, e2, end_node);
    return spawn_model_graph(world, 0, "limb", e);
}

entity spawn_blueprint_flesh_part(ecs* world, entity realm, byte3 nsize, byte depth, color skin_color, uint seed) {
    return spawn_blueprint_flesh(world, nsize, depth, skin_color, seed, 0, child_named(world, realm, zox_id(Shape3), "limb"));
}

entity spawn_blueprint_flesh_box(ecs* world, byte3 nsize, byte depth, color skin_color, uint seed) {
    return spawn_blueprint_flesh(world, nsize, depth, skin_color, seed, 1, 0);
}

// a finger's segment: a box of flesh, its top row (its knuckle, where it joins the part above) a shade darker so the
//  joints read along a finger; its skin its palm's (seed the palm's)
entity spawn_blueprint_finger(ecs* world, byte3 nsize, byte depth, color skin_color, uint seed) {
    skin_color = flesh_skin(skin_color, seed);
    color knuckle = skin_color;
    knuckle.r = knuckle.r * 3 / 4;
    knuckle.g = knuckle.g * 3 / 4;
    knuckle.b = knuckle.b * 3 / 4;
    const entity e = spawn_node_model_colors(world, skin_color, 1);
    const entity e2 = spawn_node_model_colors(world, knuckle, 1);
    new_link_single_node(world, e, e2);
    const entity box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, nsize, 1);
    zox_setv(box, NodeDepth, depth);
    new_link_single_node(world, e2, box);
    const entity row = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode),
        (byte3) { 0, nsize.y - 1, 0 }, (byte3) { nsize.x, 1, nsize.z }, 2);
    zox_setv(row, NodeDepth, depth);
    new_link_single_node(world, box, row);
    new_link_single_node(world, row, spawn_node_model_end(world));
    return spawn_model_graph(world, 0, "finger", e);
}
