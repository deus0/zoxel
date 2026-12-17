// Keep the same detector settings for both sides of a controlled comparison.
static void model_wfc_measure(ModelRunReport* report, wfc_sample source, wfc_sample output) {
    const int length = int3_array_size(output.size);
    byte* occupied = malloc(length);
    if (!occupied) return;
    uint64_t hash = UINT64_C(14695981039346656037);
    uint solid = 0, largest = 0;
    for (int i = 0; i < length; i++) {
        occupied[i] = output.grid[i] != 0;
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
