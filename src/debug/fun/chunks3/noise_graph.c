// the debug noise chunks' graphs, made once: voxel 1 scattered over half, then voxel 2 scattered twice (a repeat) over
//  a fifth each time (2026-12-22: replaced noise_model_system, its rates were globals)
//  - colored (a vox): two seeded colours first, its end after; a textured chunk's voxels are its realm's blocks
entity dbg_noise_graphs[2];

entity dbg_noise_graph(ecs* world, byte colored) {
    if (zox_valid(dbg_noise_graphs[colored])) {
        return dbg_noise_graphs[colored];
    }
    const entity first = spawn_node_model_scatter(world, 1, 50);
    const entity repeat = spawn_node_repeat(world, 2, spawn_node_model_scatter(world, 2, 20));
    new_link_single_node(world, first, repeat);
    entity start = first;
    if (colored) {
        const entity colors = spawn_node_model_colors_seed(world, 1);
        const entity colors2 = spawn_node_model_colors_seed(world, 1);
        new_link_single_node(world, colors, colors2);
        new_link_single_node(world, colors2, first);
        new_link_single_node(world, repeat, spawn_node_model_end(world));
        start = colors;
    }
    dbg_noise_graphs[colored] = spawn_model_graph(world, 0, colored ? "dbg noise vox" : "dbg noise chunk", start);
    return dbg_noise_graphs[colored];
}
