// Keep the same detector settings for both sides of a controlled comparison.
static void model_wfc_measure(ModelRunReport* report, wfc_sample source, wfc_sample output) {
    const int length = int3_array_size(output.size);
    byte* occupied = malloc(length);
    if (!occupied) return;
    uint64_t hash = UINT64_C(14695981039346656037);
    uint solid = 0, largest = 0;
    for (int i = 0; i < length; i++) {
        occupied[i] = output.grid[i] != 0;
        const int3 at = model_wfc_sample_position(i, output.size, source.size);
        const byte expected = source.grid[int3_array_index2(at, source.size)] != 0;
        report->structure_overlap += expected && occupied[i];
        report->structure_union += expected || occupied[i];
        hash = (hash ^ occupied[i]) * UINT64_C(1099511628211);
        solid += occupied[i];
    }
    const int dimensions[] = { output.size.x, output.size.y, output.size.z };
    for (int i = 0; i < 3; i++) hash = (hash ^ dimensions[i]) * UINT64_C(1099511628211);
    wfc_clusters pieces = wfc_find_clusters((wfc_sample) { occupied, output.size }, 0);
    for (int i = 0; i < pieces.count; i++) {
        if ((uint) pieces.items[i].volume > largest) largest = pieces.items[i].volume;
    }
    wfc_free_clusters(&pieces);
    free(occupied);
    report->solid += solid;
    report->largest_piece += largest;
    report->occupancy_hash = hash;

    wfc_discovery expected = wfc_discover(source, 3, 55);
    wfc_discovery actual = wfc_discover(output, 3, 55);
    if (expected.cells && actual.cells) {
        for (int i = 0; i < int3_array_size(source.size); i++) {
            const byte kinds = expected.cells[i].flags &
                (wfc_feature_material | wfc_feature_protrusion | wfc_feature_bridge);
            if (!kinds) continue;
            const int3 p = model_wfc_sample_position(i, source.size, output.size);
            const int center = int3_array_index2(p, output.size);
            byte matched = kinds & actual.cells[center].flags;
            report->feature_sites++;
            report->feature_on_site += matched != 0;
            for (int side = 0; side < 6 && !matched; side++) {
                const int3 q = int3_add(p, wfc_face_directions[side]);
                if (q.x < 0 || q.y < 0 || q.z < 0 || q.x >= output.size.x || q.y >= output.size.y || q.z >= output.size.z) continue;
                matched = kinds & actual.cells[int3_array_index2(q, output.size)].flags;
            }
            report->feature_matches += matched != 0;
        }
    }
    free(actual.cells);
    free(expected.cells);
}
typedef struct {
    ModelRunReport* report;
    const wfc_palette* palette;
    const ColorRGBs* source_colors;
    lint seed;
    byte step;
} WfcStageExport;

static void model_wfc_stage_export(wfc_sample sample, int scale, void* context) {
    const WfcStageExport* stage = context;
    const int width = sample.size.x + sample.size.z + 1;
    const int height = sample.size.y;
    byte* pixels = malloc((size_t) width * height * 3);
    if (!pixels) {
        stage->report->stage_export_failed = 1;
        return;
    }
    for (int y = 0; y < height; y++)
    for (int x = 0; x < width; x++) {
        byte voxel = 0;
        if (x < sample.size.x) {
            for (int z = sample.size.z - 1; z >= 0 && !voxel; z--) {
                voxel = wfc_get(sample.grid, sample.size, x, y, z);
            }
        } else if (x > sample.size.x) {
            for (int u = sample.size.x - 1; u >= 0 && !voxel; u--) {
                voxel = wfc_get(sample.grid, sample.size, u, y, x - sample.size.x - 1);
            }
        }
        color_rgb color = voxel ? (color_rgb) { 215, 215, 215 } : (color_rgb) { 24, 24, 24 };
        if (voxel && stage->palette && voxel <= stage->palette->count) {
            color = stage->palette->colors[voxel - 1];
        } else if (voxel && !stage->palette && stage->source_colors && voxel <= stage->source_colors->length) {
            color = stage->source_colors->value[voxel - 1];
        }
        const int index = 3 * ((height - 1 - y) * width + x);
        pixels[index] = color.r;
        pixels[index + 1] = color.g;
        pixels[index + 2] = color.b;
    }
    char path[4250];
    snprintf(path, sizeof(path), "%s/seed-%lld-step-%02u-scale-%02d.png",
        stage->report->stage_folder, (long long) stage->seed, stage->step, scale);
    stage->report->stage_export_failed |= !zox_save_png(path, pixels, width, height);
    free(pixels);
}
