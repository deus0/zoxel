// keeps the biggest piece of out (touching by a face, edge or corner) and drops it onto the floor, returns its voxels
//  - grounded: whether it reached the floor before it was dropped (it stood on its feet)
static int wfc_keep_one_piece(byte* out, int3 size, byte* grounded, byte fixed_position) {
    const int cells = size.x * size.y * size.z;
    int* piece = calloc(cells, sizeof(int));
    int* queue = malloc(sizeof(int) * cells);
    int best = 0;
    int best_count = 0;
    int best_low = 0;
    int pieces = 0;
    for (int c = 0; c < cells; c++) {
        if (!out[c] || piece[c]) {
            continue;
        }
        pieces++;
        int head = 0;
        int tail = 0;
        int low = size.y;
        queue[tail++] = c;
        piece[c] = pieces;
        while (head < tail) {
            const int at = queue[head++];
            const int3 cell = { at % size.x, (at / size.x) % size.y, at / (size.x * size.y) };
            low = int_min(low, cell.y);
            for (int d = 0; d < 27; d++) {
                const int3 n = { cell.x + d % 3 - 1, cell.y + (d / 3) % 3 - 1, cell.z + d / 9 - 1 };
                if (!wfc_get(out, size, n.x, n.y, n.z)) {
                    continue;
                }
                const int index = n.x + n.y * size.x + n.z * size.x * size.y;
                if (!piece[index]) {
                    piece[index] = pieces;
                    queue[tail++] = index;
                }
            }
        }
        if (tail > best_count) {
            best = pieces;
            best_count = tail;
            best_low = low;
        }
    }
    const int layer = size.x;
    const int offset = fixed_position ? 0 : best_low;
    for (int z = 0; z < size.z; z++)
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++) {
        const int c = x + y * layer + z * layer * size.y;
        const int above = y + offset < size.y ? c + offset * layer : -1;
        out[c] = above >= 0 && piece[above] == best ? out[above] : 0;
    }
    free(piece);
    free(queue);
    *grounded = best_count && !best_low;
    return best_count;
}

typedef struct {
    uint attempts;
    uint collapses;
    uint fallbacks;
    uint hierarchy_solved;
    uint hierarchy_skipped;
    size_t wave_bytes;  // peak solver workspace, excluding the learned patches
    void (*stage)(wfc_sample grid, int scale, void* context);
    void* stage_context;
} wfc_measurement;

// makes out (size) from source's patches (n, 2 or 3 a side); returns 1 if it did, else out is left empty
static byte wfc_generate_configured(const wfc_sample* samples, int sample_count, byte* out, int3 size, uint seed,
    ushort rules, int3 n, byte guide_rules, wfc_measurement* metrics, const byte* mask, wfc_feature_settings settings)
{
    const byte* source = samples[0].grid;
    const int3 source_size = samples[0].size;
    const int cells_out = size.x * size.y * size.z;
    memset(out, 0, cells_out);
    int source_solid = 0;
    for (int i = 0; i < source_size.x * source_size.y * source_size.z; i++) {
        source_solid += source[i] != 0;
    }
    if (!source_solid || !cells_out || wfc_mask_contradicts(mask, cells_out)) {
        return 0;
    }
    byte fixed_position = 0;
    if (mask) {
        for (int i = 0; i < cells_out; i++) {
            fixed_position |= mask[i] & (wfc_blocked | wfc_required);
        }
    }
    wfc_patches p = wfc_patches_learn(samples, sample_count, n, (rules & wfc_rule_mirror_x) != 0, guide_rules);
    p.feature_settings = settings;
    if (settings.strength) {
        p.discovery = wfc_discover(samples[0], settings.scale, settings.sensitivity);
    }
    // mirrored, the made half is the lower x, the line on its last column (odd) or after it (even)
    const int3 half = { rules & wfc_rule_mirror_x ? (size.x + 1) / 2 : size.x, size.y, size.z };
    const int cells = half.x * half.y * half.z;
    if (metrics) {
        const size_t slabs = int_max(p.slabs[0], int_max(p.slabs[1], p.slabs[2]));
        const size_t bytes = sizeof(int) + (size_t) cells * (p.words * sizeof(uint64_t) +
            sizeof(int) * (2 + p.count) + 2 * sizeof(float) + 6 * slabs * sizeof(ushort) + 1);
        if (bytes > metrics->wave_bytes) {
            metrics->wave_bytes = bytes;
        }
        metrics->fallbacks += metrics->attempts > 0;
    }
    int* chosen = malloc(sizeof(int) * cells);
    byte made = 0;
    byte possible[256] = { 0 };
    int features_lost = 0;
    const int tries = rules & wfc_rule_feet && !(rules & wfc_rule_feet_middle) ? wfc_feet_tries : wfc_tries;
    for (int t = 0; t < tries && !made && features_lost < wfc_feature_tries; t++) {
        if (metrics) {
            metrics->attempts++;
        }
        if (!wfc_collapse(&p, half, size, seed_rand(seed + t * 7919u), rules, chosen, t ? NULL : possible, mask)) {
            features_lost = 0;
            continue;
        }
        if (metrics) {
            metrics->collapses++;
        }
        for (int c = 0; c < cells; c++) {
            const int3 cell = { c % half.x, (c / half.x) % half.y, c / (half.x * half.y) };
            const byte voxel = p.voxels[chosen[c] * p.volume + p.middle];
            out[cell.x + cell.y * size.x + cell.z * size.x * size.y] = voxel;
            if (rules & wfc_rule_mirror_x) {
                const int mirror = size.x - 1 - cell.x;
                out[mirror + cell.y * size.x + cell.z * size.x * size.y] = voxel;
            }
        }
        made = 1;
        byte grounded;
        if (rules & wfc_rule_one_piece && (wfc_keep_one_piece(out, size, &grounded, fixed_position) * 2 < source_solid ||
            (rules & wfc_rule_feet && !grounded))) {
            made = 0;
            features_lost = 0;
        }
        made &= wfc_mask_accepts(mask, out, cells_out);
        if (made && (rules & wfc_rule_features || p.blend_pin[0] >= 0 || p.blend_pin[1] >= 0)) {
            byte kept[256] = { 0 };
            for (int c = 0; c < cells_out; c++) {
                kept[out[c]] = 1;
            }
            // only features the box can hold: one its rules ruled out everywhere (a side marking squeezed out of a
            //  narrow box) is lost by every try, and every stage after, to the source stretched: not wfc's
            for (int v = 1; v < 256 && made; v++) {
                made = !(rules & wfc_rule_features) || !p.rare[v] || !possible[v] || kept[v];
            }
            features_lost = made ? 0 : features_lost + 1;
            for (int i = 0; i < 2 && made; i++) {
                const int pin = p.blend_pin[i];
                made = pin < 0 || (mask && !wfc_mask_allows(mask[pin], source[pin])) || kept[source[pin]];
            }
        }
        if (!made) {
            memset(out, 0, cells_out);
        }
    }
    free(chosen);
    free(p.discovery.cells);
    wfc_patches_dispose(&p);
    // a feature lost try after try: made without it, the rest of its rules kept
    if (!made && features_lost >= wfc_feature_tries) {
        return wfc_generate_configured(samples, sample_count, out, size, seed, rules & ~wfc_rule_features, n, guide_rules, metrics, mask, settings);
    }
    // never made: with less of the feet, then without (its features kept), then the source stretched to the box;
    //  without feet, in pieces rather than nothing
    if (!made && rules & wfc_rule_feet && !(rules & wfc_rule_feet_middle)) {
        return wfc_generate_configured(samples, sample_count, out, size, seed, rules | wfc_rule_feet_middle, n, guide_rules, metrics, mask, settings);
    }
    if (!made && rules & wfc_rule_feet) {
        const ushort relaxed = rules & ~(wfc_rule_feet | wfc_rule_feet_middle);
        if (sample_count > 1) {
            return wfc_generate_configured(samples, sample_count, out, size, seed, relaxed, n, guide_rules, metrics, mask, settings);
        }
        if (rules & wfc_rule_features && wfc_generate_configured(samples, sample_count, out, size, seed, relaxed, n, guide_rules, metrics, mask, settings)) {
            return 1;
        }
        for (int c = 0; c < cells_out; c++) {
            const int3 cell = { c % size.x, (c / size.x) % size.y, c / (size.x * size.y) };
            out[c] = wfc_get(source, source_size, cell.x * source_size.x / size.x, cell.y * source_size.y / size.y,
                cell.z * source_size.z / size.z);
        }
        if (!wfc_mask_accepts(mask, out, cells_out)) {
            memset(out, 0, cells_out);
            return 0;
        }
        return 1;
    }
    if (!made && rules & wfc_rule_one_piece) {
        return wfc_generate_configured(samples, sample_count, out, size, seed, rules & ~wfc_rule_one_piece, n, guide_rules, metrics, mask, settings);
    }
    return made;
}

static byte wfc_generate_masked(const wfc_sample* samples, int sample_count, byte* out, int3 size, uint seed,
    ushort rules, int3 n, byte guide_rules, wfc_measurement* metrics, const byte* mask)
{
    return wfc_generate_configured(samples, sample_count, out, size, seed, rules, n, guide_rules, metrics, mask,
        (wfc_feature_settings) { 0 });
}

static byte wfc_generate_samples(const wfc_sample* samples, int sample_count, byte* out, int3 size, uint seed,
    ushort rules, int3 n, byte guide_rules, wfc_measurement* metrics)
{
    return wfc_generate_masked(samples, sample_count, out, size, seed, rules, n, guide_rules, metrics, NULL);
}

static byte wfc_generate(const byte* source, int3 source_size, byte* out, int3 size, uint seed, ushort rules, int3 n) {
    const wfc_sample sample = { source, source_size };
    return wfc_generate_samples(&sample, 1, out, size, seed, rules, n, 0, NULL);
}
