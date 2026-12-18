// a sword's model (doc/design/items.md Swords), upright along y in the graph's space (32 a side, unscaled), centred on
//  x and z, held by its grip (a held item stands along the hand's thumb, actions/sys/hold.c):
//  - its pommel (voxel 2) at the bottom, a voxel wider than the grip each side; its grip (3) grip long; its guard (2)
//    across x, guard wide; its blade (1) blade long and wide, a voxel thinner than the guard each side, to a point
//  - blade its metal, trim its guard's and pommel's, grip its grip's; its sizes in voxels, the whole up to 32 tall
#define sword_pommel_height 2
#define sword_guard_height 2
#define sword_grip_width 2

entity spawn_model_nodegraph_sword(ecs* world, entity parent, byte blade_length, byte blade_width, byte guard_width,
    byte grip_length, color blade, color trim, color grip)
{
    const byte middle = octree_size(nodegraph_max_depth) / 2;
    const byte thick = blade_width > 3 ? 2 : 1;     // its blade front to back
    const byte guard_y = sword_pommel_height + grip_length;
    const byte blade_y = guard_y + sword_guard_height;
    const byte top = blade_y + blade_length - 1;
    const byte blade_x = middle - blade_width / 2;
    const entity root = spawn_node_model_colors(world, blade, 1);
    entity n = node_chain(world, root, spawn_node_model_colors(world, trim, 1));
    n = node_chain(world, n, spawn_node_model_colors(world, grip, 1));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { middle - sword_grip_width / 2 - 1, 0, middle - 2 },
        (byte3) { sword_grip_width + 2, sword_pommel_height, 4 }, 2));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { middle - sword_grip_width / 2, sword_pommel_height,
        middle - 1 }, (byte3) { sword_grip_width, grip_length, 2 }, 3));
    n = node_chain(world, n, spawn_node_model_box(world,
        (byte3) { middle - guard_width / 2, guard_y, middle - thick / 2 - 1 },
        (byte3) { guard_width, sword_guard_height, thick + 2 }, 2));
    n = node_chain(world, n, spawn_node_model_box(world, (byte3) { blade_x, blade_y, middle - thick / 2 },
        (byte3) { blade_width, blade_length, thick }, 1));
    // its point: the top voxel's outer columns cut, then the next's outermost, a step in each side a voxel up
    for (byte step = 0; step < 2 && blade_width > 2 * (step + 1); step++) {
        const byte cut = (blade_width - 2) / 2 - step;
        for (byte side = 0; side < 2 && cut; side++) {
            n = node_chain(world, n, spawn_node_model_box(world, (byte3) { side ? blade_x + blade_width - cut : blade_x,
                top - step, middle - thick / 2 }, (byte3) { cut, 1, thick }, 0));
        }
    }
    node_chain(world, n, spawn_node_model_end(world));
    return spawn_model_graph(world, parent, "sword", root);
}

// how far a sword is moved to be held by its grip (an item's ItemOffset): its grip's middle to its voxels', up its y
static inline int3 sword_grip_offset(byte blade_length, byte grip_length) {
    const int top = sword_pommel_height + grip_length + sword_guard_height + blade_length;
    return (int3) { 0, (top - 2 * sword_pommel_height - grip_length) / 2, 0 };
}
