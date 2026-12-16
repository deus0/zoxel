// a vox's voxels as a grid (ChunkSize, x fastest), for wfc_generate; free it after
static byte* model_voxels_region(ecs* world, entity vox, int3* size, byte3 from, byte3 extent) {
    const byte depth = zox_getv(vox, NodeDepth);
    const int length = octree_size(depth);
    const int3 chunk = zox_getv(vox, ChunkSize);
    *size = (int3) { int_min(chunk.x, length), int_min(chunk.y, length), int_min(chunk.z, length) };
    if (!byte3_equals(extent, byte3_zero)) {
        size->x = int_max(0, int_min(extent.x, size->x - from.x));
        size->y = int_max(0, int_min(extent.y, size->y - from.y));
        size->z = int_max(0, int_min(extent.z, size->z - from.z));
    }
    byte* grid = malloc(size->x * size->y * size->z);
    const VoxelNode* tree = zox_get(vox, VoxelNode);
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    for (int z = 0; z < size->z; z++)
    for (int y = 0; y < size->y; y++)
    for (int x = 0; x < size->x; x++) {
        grid[x + y * size->x + z * size->x * size->y] = getv_VoxelNode(tree, depth, (byte3) { x + from.x, y + from.y, z + from.z });
    }
    zox_octree_lock_end(lock);
    return grid;
}

byte* model_voxels_grid(ecs* world, entity vox, int3* size) {
    return model_voxels_region(world, vox, size, byte3_zero, byte3_zero);
}

// Merge the colours actually referenced by the samples. Voxel zero stays air.
typedef struct {
    color_rgb colors[255];
    byte glows[255];
    int count;
} wfc_palette;

static byte model_wfc_remap(ecs* world, entity model, int3 size, byte* grid, wfc_palette* palette) {
    const ColorRGBs* colors = zox_get(model, ColorRGBs);
    const ColorGlows* glows = zox_get(model, ColorGlows);
    if (!colors) {
        return 0;
    }
    byte indices[256] = { 0 };
    byte occupied = 0;
    const int cells = int3_array_size(size);
    for (int i = 0; i < cells; i++) {
        const byte voxel = grid[i];
        if (voxel && !indices[voxel]) {
            if (voxel > colors->length) {
                return 0;
            }
            const color_rgb color = colors->value[voxel - 1];
            const byte glow = glows && voxel <= glows->length ? glows->value[voxel - 1] : 0;
            int at = 0;
            while (at < palette->count && (!color_rgb_equals(color, palette->colors[at]) || glow != palette->glows[at])) {
                at++;
            }
            if (at == palette->count) {
                if (at == 255) {
                    return 0;
                }
                palette->colors[at] = color;
                palette->glows[at] = glow;
                palette->count++;
            }
            indices[voxel] = at + 1;
            occupied = 1;
        }
        grid[i] = indices[voxel];
    }
    return occupied;
}

static byte model_wfc_volume_material(wfc_sample first, wfc_sample second, byte mode, wfc_palette* palette) {
    int first_counts[256] = { 0 }, second_counts[256] = { 0 };
    const byte donor = wfc_volume_material(second, second_counts);
    const byte shape = wfc_volume_material(first, first_counts);
    if (!donor || !shape) {
        return 0;
    }
    if (mode != wfc2_blend) {
        return donor;
    }
    const color_rgb a = palette->colors[shape - 1], b = palette->colors[donor - 1];
    const color_rgb blended = { (a.r + b.r * 3) / 4, (a.g + b.g * 3) / 4, (a.b + b.b * 3) / 4 };
    const byte glow = (palette->glows[shape - 1] + palette->glows[donor - 1] * 3) / 4;
    for (int i = 0; i < palette->count; i++) {
        if (color_rgb_equals(palette->colors[i], blended) && palette->glows[i] == glow) {
            return i + 1;
        }
    }
    if (palette->count == 255) {
        return donor;
    }
    palette->colors[palette->count] = blended;
    palette->glows[palette->count] = glow;
    return ++palette->count;
}

static byte model_wfc_generate_pair(wfc_sample first, wfc_sample second, byte* grid, int3 size, uint seed,
    ushort rules, byte mode, wfc_palette* palette, wfc_measurement* metrics)
{
    if (rules & wfc_rule_target_volume) {
        const byte material = model_wfc_volume_material(first, second, mode, palette);
        return wfc_volume_generate(first, second, grid, size, seed, rules, material, metrics);
    }
    byte* first_scaled = NULL;
    byte* second_scaled = NULL;
    byte* guide;
    int3 guide_size = first.size;
    if (mode == wfc2_shaped) {
        guide = model_wfc_guide(first, second);
        rules |= wfc_rule_shaped;
    } else {
        first_scaled = model_wfc_resample(first, size);
        second_scaled = model_wfc_resample(second, size);
        first = (wfc_sample) { first_scaled, size };
        second = (wfc_sample) { second_scaled, size };
        guide_size = size;
        guide = model_wfc_blend(first_scaled, second_scaled, size, seed);
    }
    const wfc_sample samples[] = { { guide, guide_size }, first, second };
    if (rules & wfc_rule_features) {
        rules |= wfc_rule_shaped;
    }
    const int3 patch = mode == wfc2_shaped ? (int3) { 2, 2, 2 } : wfc_patch_size;
    const byte made = wfc_generate_samples(samples, 3, grid, size, seed, rules, patch, mode == wfc2_shaped, metrics);
    free(first_scaled);
    free(second_scaled);
    free(guide);
    return made;
}

// WFC uses its configured box. Shaped uses the first model's size, Blend the mean of both.
static void process_node_model_wfc(ecs* world, entity node, entity source, entity detail, entity model, byte3 model_size,
    byte mode)
{
    int3 source_size, detail_size = int3_zero;
    byte* source_grid = model_voxels_grid(world, source, &source_size);
    byte* detail_grid = NULL;
    if (detail) {
        const byte3 crop_size = zox_getv(node, Shape3Size);
        const byte3 crop_start = byte3_equals(crop_size, byte3_zero) ? byte3_zero : zox_getv(node, Shape3Position);
        detail_grid = model_voxels_region(world, detail, &detail_size, crop_start, crop_size);
    }
    const byte depth = zox_getv(model, NodeDepth);
    const ushort rules = zox_getv(node, WfcRules);
    const byte volume = (rules & wfc_rule_target_volume) != 0;
    byte3 box = detail ? int3_to_byte3(source_size) : zox_getv(node, Shape3Size);
    if (detail && mode == wfc2_blend && !volume) {
        box = (byte3) { (source_size.x + detail_size.x + 1) / 2, (source_size.y + detail_size.y + 1) / 2,
            (source_size.z + detail_size.z + 1) / 2 };
    }
    byte3 position = byte3_zero;
    if (!byte3_equals(model_size, byte3_zero)) {
        scale_node_transform(model_size, &position, &box);
    }
    const int length = octree_size(depth);
    const int3 size = { int_min(box.x, length), int_min(box.y, length), int_min(box.z, length) };
    byte* grid = malloc(int3_array_size(size));
    const uint seed = (uint) zox_getv(model, Seed);
    const ColorRGBs* source_colors = zox_get(source, ColorRGBs);
    wfc_palette palette = { 0 };
    wfc_measurement metrics = { 0 };
    byte made;
    if (detail) {
        // A stable order keeps the same seeded Blend when the two wires are swapped.
        const byte swap = mode == wfc2_blend && !volume && source > detail;
        const entity first = swap ? detail : source;
        const entity second = swap ? source : detail;
        byte* first_grid = swap ? detail_grid : source_grid;
        byte* second_grid = swap ? source_grid : detail_grid;
        const int3 first_size = swap ? detail_size : source_size;
        const int3 second_size = swap ? source_size : detail_size;
        made = int3_array_size(size) > 0 &&
            model_wfc_remap(world, first, first_size, first_grid, &palette) &&
            model_wfc_remap(world, second, second_size, second_grid, &palette);
        if (made) {
            made = model_wfc_generate_pair((wfc_sample) { first_grid, first_size },
                (wfc_sample) { second_grid, second_size }, grid, size, seed, rules, mode, &palette, &metrics);
        }
    } else {
        made = wfc_generate(source_grid, source_size, grid, size, seed, rules, wfc_patch_size);
    }
    free(detail_grid);
    if (!made) {
        zox_logw("[wfc] no model from [%s] in [%ix%ix%i] for seed [%u] after [%u] attempts",
            zox_getn(source), size.x, size.y, size.z, seed, metrics.attempts);
    } else if (metrics.fallbacks) {
        zox_logw("[wfc2] model [%s] seed [%u] used [%u] fallback stages across [%u] attempts",
            zox_getn(model), seed, metrics.fallbacks, metrics.attempts);
    }
    spinlock* write_lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(write_lock);
    if (made) {
        VoxelNode* tree = zox_getm(model, VoxelNode);
        if (detail) {
            close_VoxelNode(tree);
            create_VoxelNode(tree);
        }
        for (int z = 0; z < size.z; z++)
        for (int y = 0; y < size.y; y++)
        for (int x = 0; x < size.x; x++) {
            const byte voxel = grid[x + y * size.x + z * size.x * size.y];
            if (voxel) {
                set_VoxelNode(tree, depth, (byte3) { x, y, z }, voxel);
            }
        }
    }
    if ((detail && made) || (!detail && source_colors)) {
        ColorRGBs* colors = zox_getm(model, ColorRGBs);
        const int palette_count = detail ? palette.count : source_colors->length;
        resize_ColorRGBs(colors, palette_count);
        memcpy(colors->value, detail ? palette.colors : source_colors->value, palette_count * sizeof(color_rgb));
        if (detail && zox_has(model, ColorGlows)) {
            ColorGlows* glows = zox_getm(model, ColorGlows);
            resize_ColorGlows(glows, palette_count);
            memcpy(glows->value, palette.glows, palette_count);
        }
    }
    zox_octree_lock_end(write_lock);
    free(source_grid);
    free(grid);
}

// WFC and WFC2 run on the worker threads while the graph stack waits on GenerateWfc.
void model_wfc_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ModelRun);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ModelRun, run);
        const GraphStack* stack = zox_valid(run->graph) ? zox_get(run->graph, GraphStack) : NULL;
        if (!stack || !run->step || run->step > stack->count) {
            zox_remove(e, GenerateWfc);
            continue;
        }
        const StackRun s = { world, &stack->steps[run->step - 1], run->values, run->count };
        const entity source = stack_input_link(&s, zox_id(PinSource));
        const byte two = zox_has(s.step->node, ModelWfc2Node);
        const entity detail = two ? stack_input_link(&s, zox_id(PinDetail)) : 0;
        // Realm equipment can reference a body model whose graph is still running.
        if (two && source != e && detail != e && zox_valid(source) && zox_valid(detail) &&
            (zox_has(source, Generating) || zox_has(detail, Generating))) {
            continue;
        }
        zox_remove(e, GenerateWfc);
        if (two && (!zox_valid(detail) || !zox_has(detail, VoxelNode) || detail == e || source == e)) {
            zox_logw("[wfc2] model [%s] needs two source models", zox_sys_e_name);
        } else if (!zox_valid(source) || !zox_has(source, VoxelNode) || !zox_has(e, VoxelNode)) {
            zox_logw("[wfc] model [%s] has no source", zox_sys_e_name);
        } else {
            const ByteValue* mode = two ? stack_input(&s, zox_id(PinWfcMode), zox_id(ByteValue)) : NULL;
            process_node_model_wfc(world, s.step->node, source, detail, e, model_run_size(world, run),
                mode && mode->value == wfc2_shaped ? wfc2_shaped : wfc2_blend);
        }
    }
    zox_sys_on_end();
} zoxd_system(model_wfc_system);
