// Export the feature scan of each bound input once, before any seeds run.
static byte nodegraph_tool_feature_view(wfc_sample sample, const wfc_discovery* result, const char* base) {
    const int2 size = { sample.size.x, sample.size.y };
    byte* rgb = calloc((size_t) size.x * size.y, 3);
    if (!rgb) return 0;
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++) {
        int shade = 24;
        byte flags = 0, strongest = 0;
        for (int z = 0; z < sample.size.z; z++) {
            const int i = int3_array_index2((int3) { x, y, z }, sample.size);
            if (sample.grid[i]) shade = 55;
            if (result->cells[i].score > strongest) {
                strongest = result->cells[i].score;
                flags = result->cells[i].flags;
            }
        }
        const int pixel = 3 * (x + (size.y - 1 - y) * size.x);
        rgb[pixel] = flags & wfc_feature_material ? 245 : flags ? 104 : shade;
        rgb[pixel + 1] = flags & (wfc_feature_bridge | wfc_feature_protrusion) ? 230 : flags ? 110 : shade;
        rgb[pixel + 2] = flags & wfc_feature_mirrored ? 255 : flags ? 90 : shade;
    }
    char path[4250];
    snprintf(path, sizeof(path), "%s.png", base);
    const byte saved = zox_save_png(path, rgb, size.x, size.y);
    free(rgb);
    return saved;
}

static byte nodegraph_tool_feature_scan(wfc_sample sample, wfc_feature_settings settings, const char* base) {
    if (int3_array_size(sample.size) <= 0) return 1;
    wfc_discovery result = wfc_discover(sample, settings.scale, settings.sensitivity);
    if (!result.cells) return 0;
    char path[4250];
    snprintf(path, sizeof(path), "%s.csv", base);
    FILE* file = fopen(path, "w");
    if (!file) {
        free(result.cells);
        return 0;
    }
    fputs("x,y,z,material,score,flags,cluster,support,mirror_axes\n", file);
    for (int i = 0; i < int3_array_size(sample.size); i++) {
        const wfc_feature_cell cell = result.cells[i];
        if (cell.score) {
            const int3 p = model_wfc_sample_position(i, sample.size, sample.size);
            fprintf(file, "%d,%d,%d,%u,%u,%u,%u,%u,%u\n", p.x, p.y, p.z, sample.grid[i], cell.score,
                cell.flags, cell.cluster, cell.support, cell.mirror_axes);
        }
    }
    const byte written = !ferror(file);
    byte saved = fclose(file) == 0 && written && nodegraph_tool_feature_view(sample, &result, base);
    if (saved) {
        snprintf(path, sizeof(path), "%s.json", base);
        file = fopen(path, "w");
        if (file) {
            const int count = fprintf(file, "{\"cells\":%d,\"size\":[%d,%d,%d],\"symmetry_percent\":[%u,%u,%u],"
                "\"min\":[%d,%d,%d],\"max\":[%d,%d,%d]}\n", result.count, sample.size.x, sample.size.y, sample.size.z,
                result.symmetry[0], result.symmetry[1], result.symmetry[2], result.low.x, result.low.y, result.low.z,
                result.high.x, result.high.y, result.high.z);
            saved = fclose(file) == 0 && count > 0;
        } else {
            saved = 0;
        }
    }
    free(result.cells);
    return saved;
}

static byte nodegraph_tool_feature_files(ecs* world, entity graph, const char* output) {
    const GraphStack* stack = zox_get(graph, GraphStack);
    for (int step = 0; step < stack->count; step++) {
        const StackStep* s = &stack->steps[step];
        const entity node = s->node;
        if (!zox_has(node, WfcAutoFeatures) || !zox_getv(node, WfcAutoFeatures)) continue;
        const wfc_feature_settings settings = model_wfc_feature_settings(world, node);
        const StackRun run = { world, s, NULL, 0 };
        const entity roles[] = { zox_id(PinSource), zox_id(PinDetail) };
        const char* names[] = { "source", "detail" };
        for (int i = 0; i < (zox_has(node, ModelWfc2Node) ? 2 : 1); i++) {
            const entity vox = stack_input_link(&run, roles[i]);
            int3 size;
            const byte3 crop = i ? zox_getv(node, Shape3Size) : byte3_zero;
            const byte3 start = byte3_equals(crop, byte3_zero) ? byte3_zero : zox_getv(node, Shape3Position);
            byte* data = model_voxels_region(world, vox, &size, start, crop);
            char base[4200];
            snprintf(base, sizeof(base), "%s/features-%02d-%s", output, step + 1, names[i]);
            const byte saved = nodegraph_tool_feature_scan((wfc_sample) { data, size }, settings, base);
            free(data);
            if (!saved) return 0;
        }
    }
    return 1;
}
