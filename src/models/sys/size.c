// a size node: its run's own "size" (model_run_size), a seeded box in its ModelRatio, nodes after scale shapes to it
void model_size_step(ecs* world, ModelRun* run, entity node, entity vox) {
    const ushort inner_seed_shift = 39393;
    if (!zox_has(node, ModelRatio)) {
        zox_loge("Node has no ModelRatio");
        return;
    }
    if (!run->seed) {
        run->seed = zox_getv(vox, Seed);
    }
    const float6 limits = zox_getv(node, ModelRatio);
    const float x = seed_rangef(run->seed, limits.x, limits.y);
    run->seed += inner_seed_shift;
    const float y = seed_rangef(run->seed, limits.z, limits.w);
    run->seed += inner_seed_shift;
    const float z = seed_rangef(run->seed, limits.u, limits.v);
    run->seed += inner_seed_shift;
    byte3 size = get_scaled_size(nodegraph_max_depth, (float3) { x, y, z });
    if (zox_has(node, SameXZ)) {
        const float xz = (size.x + size.z) / 2.0f;
        size.x = xz;
        size.z = xz;
    } else if (zox_has(node, SameXY)) {
        const float xy = (size.x + size.y) / 2.0f;
        size.x = xy;
        size.y = xy;
    }
    model_run_set(run, "size", (StackData) { .b3 = size });
}
