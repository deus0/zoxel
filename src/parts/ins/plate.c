// a piece of plate armour (doc/design/items.md): a metal shell over a part, a size its game fits to the part
//  - one shape for every piece (helm, cuirass, pauldron, rerebrace, vambrace, gauntlet, cuisse, greave, sabaton), its
//    inputs fit it to its part
//  - bevel: how far its 12 edges are rounded in (0 none), a dome over its top, a curve round its sides
//  - rims: bands of trim round its bottom (1), its top (2), or both; a ridge of trim down its front's middle (+z)
//  - metal and trim: its colours, its game's (a realm's ore), so a set is made of any metal
//  - face: an opening up its front from its bottom, wide and high (x, y), 0 none (a helm's face, its sides and brow
//    still one piece round it)
entity spawn_blueprint_plate_open(ecs* world, byte3 size, byte bevel, byte rims, byte depth, color metal, color trim,
    byte2 face)
{
    entity nodes[64];
    byte count = 0;
    nodes[count++] = spawn_blueprint_box(world, byte3_zero, size, 1, depth);
    for (byte axis = 0; axis < 3 && bevel; axis++) {
        count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, size, axis, bevel, depth);
    }
    // its wall 2 voxels thick (scaled with it): a bevel's cut through a 1 thick wall left its faces apart
    //  (tst realm_models), 2 keeps a voxel round each bevelled edge
    if (size.x > 4 && size.y > 4 && size.z > 4) {
        const entity outer = spawn_shape3_box(world, byte3_zero, size);
        const entity inner = spawn_shape3_box(world, byte3_single(2), (byte3) { size.x - 4, size.y - 4, size.z - 4 });
        const entity hollow = spawn_node_model_hollow_shape(world, outer, inner, depth);
        zox_set_parent_non_fragment(world, outer, hollow);
        zox_set_parent_non_fragment(world, inner, hollow);
        nodes[count++] = hollow;
    }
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
    if (face.x && face.y) {
        nodes[count++] = spawn_blueprint_box(world, (byte3) { (size.x - face.x) / 2, 0, size.z - 2 },
            (byte3) { face.x, face.y, 2 }, 0, depth);
    }
    return link_blueprint_nodes(world, metal, nodes, count);
}

entity spawn_blueprint_plate(ecs* world, byte3 size, byte bevel, byte rims, byte depth, color metal, color trim) {
    return spawn_blueprint_plate_open(world, size, bevel, rims, depth, metal, trim, (byte2) { 0, 0 });
}
