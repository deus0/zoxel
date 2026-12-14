// NOTE: Spawns a single max depth vox, made by its graph (block_graph_bed..), with lod meshes for instancing
entity spawn_model_lods_generated(
    ecs* world,
    entity parent,
    const char* name,
    entity graph,
    color fill,
    byte max_depth,
    lint seed)
{
    entity e = spawn_vox_lods(
        world,
        parent,
        name,
        max_depth,
        NULL);
    zox_setv(e, Seed, seed);
    zox_setv(e, Color, fill);
    if (graph) {
        set_block_vox_graph(world, e, graph);
    }
    return e;
}
