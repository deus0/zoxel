// a vox's voxels as a grid (ChunkSize, x fastest), for wfc_generate; free it after
byte* model_voxels_grid(ecs* world, entity vox, int3* size) {
    const byte depth = zox_getv(vox, NodeDepth);
    const int length = octree_size(depth);
    const int3 chunk = zox_getv(vox, ChunkSize);
    *size = (int3) { int_min(chunk.x, length), int_min(chunk.y, length), int_min(chunk.z, length) };
    byte* grid = malloc(size->x * size->y * size->z);
    const VoxelNode* tree = zox_get(vox, VoxelNode);
    for (int z = 0; z < size->z; z++)
    for (int y = 0; y < size->y; y++)
    for (int x = 0; x < size->x; x++) {
        grid[x + y * size->x + z * size->x * size->y] = getv_VoxelNode(tree, depth, (byte3) { x, y, z });
    }
    return grid;
}

// a model made of its source's patches, with its source's colours
//  - box: Shape3Size in the model's voxels, scaled by its run's size (model_run_size)
void process_node_model_wfc(ecs* world, entity node, entity source, entity model, byte3 model_size) {
    byte3 position = byte3_zero;
    byte3 box = zox_getv(node, Shape3Size);
    if (!byte3_equals(model_size, byte3_zero)) {
        scale_node_transform(model_size, &position, &box);
    }
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const int3 size = { int_min(box.x, length), int_min(box.y, length), int_min(box.z, length) };
    int3 source_size;
    byte* source_grid = model_voxels_grid(world, source, &source_size);
    byte* grid = malloc(size.x * size.y * size.z);
    const uint seed = (uint) zox_getv(model, Seed);
    if (!wfc_generate(source_grid, source_size, grid, size, seed, zox_getv(node, WfcRules), wfc_patch_size)) {
        zox_logw("[wfc] no model from [%s] in [%ix%ix%i] for seed [%u]", zox_getn(source), size.x, size.y, size.z, seed);
    }
    VoxelNode* tree = zox_getm(model, VoxelNode);
    spinlock* write_lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(write_lock);
    for (int z = 0; z < size.z; z++)
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++) {
        const byte voxel = grid[x + y * size.x + z * size.x * size.y];
        if (voxel) {
            set_VoxelNode(tree, depth, (byte3) { x, y, z }, voxel);
        }
    }
    zox_octree_lock_end(write_lock);
    const ColorRGBs* source_colors = zox_get(source, ColorRGBs);
    ColorRGBs* colors = zox_getm(model, ColorRGBs);
    resize_ColorRGBs(colors, source_colors->length);
    memcpy(colors->value, source_colors->value, source_colors->length * sizeof(color_rgb));
    free(source_grid);
    free(grid);
}

// a model's wfc (GenerateWfc, its run's wfc node: eve/wfc.c) made from the node's "source" input's patches; on the
//  models, so a realm's critter variants run on worker threads together. Its run goes on after (sys/stack.c)
void model_wfc_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ModelRun);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ModelRun, run);
        zox_remove(e, GenerateWfc);
        const GraphStack* stack = zox_valid(run->graph) ? zox_get(run->graph, GraphStack) : NULL;
        if (!stack || !run->step || run->step > stack->count) {
            continue;
        }
        const StackRun s = { world, &stack->steps[run->step - 1], run->values, run->count };
        const entity source = stack_input_link(&s, zox_id(PinSource));
        if (!zox_valid(source) || !zox_has(source, VoxelNode) || !zox_has(e, VoxelNode)) {
            zox_logw("[wfc] model [%s] has no source", zox_sys_e_name);
        } else {
            process_node_model_wfc(world, s.step->node, source, e, model_run_size(world, run));
        }
    }
    zox_sys_on_end();
} zoxd_system(model_wfc_system);
