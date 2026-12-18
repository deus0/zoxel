// a piece of plate armour (doc/design/items.md): a metal shell over a part, a size its game fits to the part
//  - one shape for every piece (helm, cuirass, pauldron, gauntlet, greave, sabaton), its inputs fit it to its part
//  - bevel: how far its 12 edges are rounded in (0 none), a dome over its top, a curve round its sides
//  - rims: bands of trim round its bottom (1), its top (2), or both; a ridge of trim down its front's middle (+z)
//  - metal and trim: its colours, its game's (a realm's ore), so a set is made of any metal
entity spawn_blueprint_plate(ecs* world, byte3 size, byte bevel, byte rims, byte depth, color metal, color trim) {
    entity nodes[64];
    byte count = 0;
    nodes[count++] = spawn_blueprint_box(world, byte3_zero, size, 1, depth);
    for (byte axis = 0; axis < 3 && bevel; axis++) {
        count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, size, axis, bevel, depth);
    }
    nodes[count++] = spawn_blueprint_hollow(world, byte3_zero, size, 1, depth);
    nodes[count++] = spawn_node_model_colors(world, trim, 1);
    const byte3 band = { size.x - 1, 0, size.z - 1 };
    if (rims & 1) {
        nodes[count++] = spawn_blueprint_paint(world, byte3_zero, band);
    }
    if (rims & 2) {
        nodes[count++] = spawn_blueprint_paint(world, (byte3) { 0, size.y - 1, 0 }, band);
    }
    if (size.y > 2 * bevel + 2) {
        nodes[count++] = spawn_blueprint_paint(world, (byte3) { size.x / 2, 1, size.z - 1 },
            (byte3) { 0, size.y - 3, 0 });
    }
    return link_blueprint_nodes(world, metal, nodes, count);
}
