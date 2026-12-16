// Wave function collapse (the overlapping model, in 3D): new voxel grids made from a source's patches (2 or 3 a side)
//  - a patch is a window of the source (air around it), the cell it's placed on gets its voxel at -offset (on a side
//      of 3 its middle, of 2 its lower end)
//  - two patches can be neighbours if they overlap: shifted a voxel, the slab they share is the same
//  - the least sure cell takes a patch (weighted by how often it's in the source), its neighbours lose the patches
//      that can't touch it, and so on, until every cell is sure; a contradiction starts again on the next seed
//  - grids are x fastest: x + y * size.x + z * size.x * size.y, y is up
//  - rules (wfc_rule_*) shape it: air outside the box, a floor, mirrored on x, one piece, anchored, shaped, feet
//  - 3 a side keeps the source's details but one small source can only make itself, 2 recombines it; chooks use
//      2 wide and 3 tall (wfc_patch_size), so a leg sees it goes on up (at 2 tall a leg could end in air like a toe)
#define wfc_rule_air_border 1   // the voxels outside the box are air, shapes close inside it
#define wfc_rule_floor 2        // the bottom row only takes patches from the source's lowest row
#define wfc_rule_mirror_x 4     // half is made and mirrored, its middle matching its own mirror
#define wfc_rule_one_piece 8    // keeps the biggest piece, dropped onto the floor; one under half the source is redone
#define wfc_rule_anchored 16    // a patch only goes near where it is in the source (a share of the box, wfc_anchor_slack)
#define wfc_rule_shaped 32      // a cell favours patches like the source's voxel at its share of the box (wfc_shape_weight)
#define wfc_rule_feet 64        // solid on the floor under the source's feet, and (one piece) it stands on them
#define wfc_rule_feet_middle 128 // with feet: only under the middle of the source's feet (tried when all of them fail)
#define wfc_rule_features 256   // keeps every one of the source's features (rare voxels: eyes, a beak), anywhere near
#define wfc_rule_target_volume 512 // WFC2: the first input supplies the structural volume
#define wfc_guide_accents 1
#define wfc_guide_volume 2
#define wfc_rules_all 383
#define wfc_anchor_slack 0.2f
#define wfc_shape_bias 1000
#define wfc_tries 24
// tries with all of the feet: a seed that fits made it on its first or second, the rest fit none (a foot stretched
//  wider than the source's patches make), 22 more contradictions cost 20x its time (tst perf_wfc), less of the feet next
#define wfc_feet_tries 2
// tries in a row that lose a feature before it's given up: made without the features rule, still wfc (a pengu's side
//  markings fit no 12 wide box: 72 tries, then the source stretched, 2.3s)
#define wfc_feature_tries 12
#define wfc_n_max 3
#define wfc_patch_size (int3) { 2, 3, 2 }    // the nodes' patches

typedef struct {
    const byte* grid;
    int3 size;
} wfc_sample;

typedef struct {
    const byte* source;
    int3 source_size;
    int3 n;             // a patch's sides, 2 or 3
    int3 offset;        // a patch's corner from its cell, -(n - 1) / 2
    int volume;         // n.x * n.y * n.z
    int middle;         // the index of its cell's voxel
    int count;
    int words;          // uint64_t a bitset of patches
    byte* voxels;       // volume a patch, x + y * n.x + z * n.x * n.y
    float* weights;
    byte* floor;        // placed on the source's lowest solid row
    byte rare[256];     // a voxel under a tenth of the source's: its features (eyes, a beak, a comb)
    int floor_y;
    wfc_sample geometry[2];
    byte geometry_count;
    int blend_pin[2];
    byte preserve_accents;
    byte constrain_volume;
    byte base;
    float* place;       // 6 a patch: the lowest and highest share of the source's box it's placed on, per axis
    int* slab_lo[3];    // the id of a patch's lower slab on an axis (its side less the top layer)
    int* slab_hi[3];    // and its upper (less the bottom layer)
    int slabs[3];
    uint64_t* with_lo[3];   // a bitset per slab id: the patches whose lower slab it is
    uint64_t* with_hi[3];   // and whose upper slab it is
} wfc_patches;

static inline byte wfc_get(const byte* grid, int3 size, int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= size.x || y >= size.y || z >= size.z) {
        return 0;
    }
    return grid[x + y * size.x + z * size.x * size.y];
}

// a patch index's place in it on an axis
static inline int wfc_axis(const wfc_patches* p, int i, int axis) {
    return axis == 0 ? i % p->n.x : axis == 1 ? (i / p->n.x) % p->n.y : i / (p->n.x * p->n.y);
}

static inline uint wfc_hash(const byte* key, int length) {
    uint h = 2166136261u;
    for (int i = 0; i < length; i++) {
        h = (h ^ key[i]) * 16777619u;
    }
    return h;
}

// finds key in a table of ids (-1 empty) into keys, or adds it; returns its id
static int wfc_intern(int* table, int table_size, byte* keys, int* count, const byte* key, int length) {
    uint slot = wfc_hash(key, length) & (table_size - 1);
    while (table[slot] >= 0) {
        if (!memcmp(keys + table[slot] * length, key, length)) {
            return table[slot];
        }
        slot = (slot + 1) & (table_size - 1);
    }
    memcpy(keys + *count * length, key, length);
    table[slot] = *count;
    return (*count)++;
}

static inline int wfc_table_size(int count) {
    int size = 64;
    while (size < count * 2) {
        size *= 2;
    }
    return size;
}

static int wfc_sample_capacity(int3 size) {
    return (size.x + 2) * (size.y + 2) * (size.z + 2);
}

// the source's n x n x n patches, placed on every voxel of it and the air shell around it
//  - flip_x (mirrored models): its x flipped too, each patch's mirror image at its mirrored place: a feature on one
//    side only (a mark on a cheek) then fits the made half, which is mirrored; without, it fit no cell there
static wfc_patches wfc_patches_learn(const wfc_sample* samples, int sample_count, int3 n, byte flip_x, byte guide_rules) {
    const byte* source = samples[0].grid;
    const int3 size = samples[0].size;
    n = (int3) { int_max(2, int_min(n.x, wfc_n_max)), int_max(2, int_min(n.y, wfc_n_max)), int_max(2, int_min(n.z, wfc_n_max)) };
    wfc_patches p = { .source = source, .source_size = size, .n = n, .volume = n.x * n.y * n.z };
    p.offset = (int3) { -(n.x - 1) / 2, -(n.y - 1) / 2, -(n.z - 1) / 2 };
    p.middle = -p.offset.x - p.offset.y * n.x - p.offset.z * n.x * n.y;
    p.floor_y = size.y;
    int voxel_counts[256] = { 0 };
    int solid = 0;
    for (int i = 0; i < size.x * size.y * size.z; i++) {
        if (source[i]) {
            p.floor_y = int_min(p.floor_y, (i / size.x) % size.y);
            voxel_counts[source[i]]++;
            solid++;
        }
    }
    p.preserve_accents = guide_rules & wfc_guide_accents;
    p.constrain_volume = (guide_rules & wfc_guide_volume) != 0;
    if (sample_count > 1) {
        p.geometry[0] = samples[1];
        p.geometry_count = 1;
        if (!p.preserve_accents) {
            p.geometry[1] = samples[2];
            p.geometry_count = 2;
        }
    }
    p.blend_pin[0] = p.blend_pin[1] = -1;
    if (p.geometry_count == 2 && !flip_x) {
        // Keep one representative material from each half where the exemplars disagree.
        int distance[2] = { INT_MAX, INT_MAX };
        for (int i = 0; i < int3_array_size(size); i++) {
            if (!source[i] || p.geometry[0].grid[i] == p.geometry[1].grid[i]) {
                continue;
            }
            const int exemplar = p.geometry[1].grid[i] == source[i];
            if (p.geometry[exemplar].grid[i] != source[i]) {
                continue;
            }
            const int centre_distance = abs(2 * (i % size.x) + 1 - size.x) +
                abs(2 * ((i / size.x) % size.y) + 1 - size.y) + abs(2 * (i / (size.x * size.y)) + 1 - size.z);
            if (centre_distance < distance[exemplar]) {
                p.blend_pin[exemplar] = i;
                distance[exemplar] = centre_distance;
            }
        }
    }
    for (int v = 1; v < 256; v++) {
        if (voxel_counts[v] > voxel_counts[p.base]) {
            p.base = v;
        }
        p.rare[v] = voxel_counts[v] && voxel_counts[v] * 10 < solid;
    }
    int most = 0;
    for (int i = 0; i < sample_count; i++) {
        most += wfc_sample_capacity(samples[i].size);
    }
    most *= flip_x ? 2 : 1;
    const int table_size = wfc_table_size(most);
    int* table = malloc(sizeof(int) * table_size);
    memset(table, -1, sizeof(int) * table_size);
    p.voxels = malloc(p.volume * most);
    int* counts = calloc(most, sizeof(int));
    p.floor = calloc(most, 1);
    p.place = malloc(sizeof(float) * 6 * most);
    byte patch[wfc_n_max * wfc_n_max * wfc_n_max];
    for (int sample = 0; sample < sample_count; sample++) {
        const int3 sample_size = samples[sample].size;
        // cells from the shell below to the shell above: a patch on each reaches the source
        for (byte flip = 0; flip <= flip_x; flip++)
        for (int cz = -1; cz <= sample_size.z; cz++)
        for (int cy = -1; cy <= sample_size.y; cy++)
        for (int cx = -1; cx <= sample_size.x; cx++) {
            for (int i = 0; i < p.volume; i++) {
                const int x = cx + wfc_axis(&p, i, 0) + p.offset.x;
                patch[i] = wfc_get(samples[sample].grid, sample_size, flip ? sample_size.x - 1 - x : x, cy + wfc_axis(&p, i, 1) + p.offset.y,
                    cz + wfc_axis(&p, i, 2) + p.offset.z);
            }
            const int id = wfc_intern(table, table_size, p.voxels, &p.count, patch, p.volume);
            const float share[3] = {
                (cx + 0.5f) / sample_size.x,
                (cy + 0.5f) / sample_size.y,
                (cz + 0.5f) / sample_size.z };
            float* place = p.place + id * 6;
            for (int axis = 0; axis < 3; axis++) {
                place[axis] = counts[id] ? fminf(place[axis], share[axis]) : share[axis];
                place[axis + 3] = counts[id] ? fmaxf(place[axis + 3], share[axis]) : share[axis];
            }
            counts[id]++;
            if (sample == 0 && cy == p.floor_y) {
                p.floor[id] = 1;
            }
        }
    }
    free(table);
    p.words = (p.count + 63) / 64;
    p.weights = malloc(sizeof(float) * p.count);
    for (int i = 0; i < p.count; i++) {
        p.weights[i] = sqrtf((float) counts[i]);   // damped, or air (most of a box) drowns the rest
    }
    free(counts);
    // slabs: the voxels two patches share when one is a step along the axis from the other
    const int slab_table_size = wfc_table_size(p.count * 2);
    table = malloc(sizeof(int) * slab_table_size);
    byte* keys = malloc(p.volume * p.count * 2);
    byte slab[wfc_n_max * wfc_n_max * wfc_n_max];
    for (int axis = 0; axis < 3; axis++) {
        const int side = axis == 0 ? n.x : axis == 1 ? n.y : n.z;
        const int slab_length = p.volume / side * (side - 1);
        memset(table, -1, sizeof(int) * slab_table_size);
        p.slabs[axis] = 0;
        p.slab_lo[axis] = malloc(sizeof(int) * p.count);
        p.slab_hi[axis] = malloc(sizeof(int) * p.count);
        for (int k = 0; k < p.count; k++) {
            for (byte upper = 0; upper < 2; upper++) {
                int length = 0;
                for (int i = 0; i < p.volume; i++) {
                    const int at = wfc_axis(&p, i, axis);
                    if (upper ? at >= 1 : at <= side - 2) {
                        slab[length++] = p.voxels[k * p.volume + i];
                    }
                }
                const int id = wfc_intern(table, slab_table_size, keys, &p.slabs[axis], slab, slab_length);
                (upper ? p.slab_hi : p.slab_lo)[axis][k] = id;
            }
        }
        p.with_lo[axis] = calloc((size_t) p.slabs[axis] * p.words, sizeof(uint64_t));
        p.with_hi[axis] = calloc((size_t) p.slabs[axis] * p.words, sizeof(uint64_t));
        for (int k = 0; k < p.count; k++) {
            p.with_lo[axis][p.slab_lo[axis][k] * p.words + k / 64] |= 1ull << (k % 64);
            p.with_hi[axis][p.slab_hi[axis][k] * p.words + k / 64] |= 1ull << (k % 64);
        }
    }
    free(table);
    free(keys);
    return p;
}

wfc_patches wfc_patches_make(const byte* source, int3 size, int3 n, byte flip_x) {
    const wfc_sample sample = { source, size };
    return wfc_patches_learn(&sample, 1, n, flip_x, 0);
}

void wfc_patches_dispose(wfc_patches* p) {
    free(p->voxels);
    free(p->weights);
    free(p->floor);
    free(p->place);
    for (int axis = 0; axis < 3; axis++) {
        free(p->slab_lo[axis]);
        free(p->slab_hi[axis]);
        free(p->with_lo[axis]);
        free(p->with_hi[axis]);
    }
}

// the source's voxel at a cell's share of the box (its middle's, as anchored), at row y unless it's -1
static inline byte wfc_source_at(const wfc_patches* p, int3 cell, int3 full, int y) {
    const int3 ss = p->source_size;
    return wfc_get(p->source, ss,
        (int) ((cell.x + 0.5f) / full.x * ss.x),
        y >= 0 ? y : (int) ((cell.y + 0.5f) / full.y * ss.y),
        (int) ((cell.z + 0.5f) / full.z * ss.z));
}

// whether patch k may sit on a cell: near where it is in the source, a floor one on the floor, what of it lies
//  outside the box air, and what lies past the mirror's line the same as its mirror
//  - size: the cells made (the lower half of full, mirrored)
static byte wfc_patch_fits(const wfc_patches* p, int k, int3 cell, int3 size, int3 full, ushort rules) {
    const byte* v = p->voxels + k * p->volume;
    if (rules & wfc_rule_anchored) {
        const float share[3] = {
            (cell.x + 0.5f) / full.x,
            (cell.y + 0.5f) / full.y,
            (cell.z + 0.5f) / full.z };
        const float* place = p->place + k * 6;
        for (int axis = 0; axis < 3; axis++) {
            if (share[axis] < place[axis] - wfc_anchor_slack || share[axis] > place[axis + 3] + wfc_anchor_slack) {
                return 0;
            }
        }
    }
    if (rules & wfc_rule_floor && cell.y == 0 && !p->floor[k]) {
        return 0;
    }
    // feet: solid where the source's feet are on its floor row, or (feet middle) only their middles (solid there and
    //  at their 4 sides), the edges and toes left to the patches: a squashed or stretched foot may fit no patches
    if (rules & wfc_rule_feet && cell.y == 0 && !v[p->middle]) {
        byte middle = wfc_source_at(p, cell, full, p->floor_y) != 0;
        for (int side = 0; side < 4 && middle && rules & wfc_rule_feet_middle; side++) {
            const int3 beside = { cell.x + (side == 0) - (side == 1), 0, cell.z + (side == 2) - (side == 3) };
            middle = wfc_source_at(p, beside, full, p->floor_y) != 0;
        }
        if (middle) {
            return 0;
        }
    }
    const byte mirror = rules & wfc_rule_mirror_x;
    for (int i = 0; i < p->volume; i++) {
        const int3 local = { wfc_axis(p, i, 0), wfc_axis(p, i, 1), wfc_axis(p, i, 2) };
        const int3 at = { cell.x + local.x + p->offset.x, cell.y + local.y + p->offset.y, cell.z + local.z + p->offset.z };
        if (mirror && at.x >= size.x && at.x < full.x) {
            // the other half: the same as the voxel it mirrors, if this patch holds it
            const int mirrored = full.x - 1 - at.x - cell.x - p->offset.x;
            if (mirrored >= 0 && mirrored < p->n.x && v[i] != v[i - local.x + mirrored]) {
                return 0;
            }
            continue;
        }
        const byte outside = at.x < 0 || at.y < 0 || at.z < 0 || at.x >= full.x || at.y >= size.y || at.z >= size.z;
        if (rules & wfc_rule_air_border && outside && v[i]) {
            return 0;
        }
    }
    return 1;
}

// shaped: how much more a patch is picked for the source's voxel at the cell's share of the box (wanted)
//  - the same voxel most, then solid where it's solid (or air where air), then anything
static inline float wfc_shape_weight(const wfc_patches* p, int k, byte wanted, ushort rules) {
    const byte voxel = p->voxels[k * p->volume + p->middle];
    if (!(rules & wfc_rule_shaped)) {
        return 1;
    }
    return voxel == wanted ? wfc_shape_bias : (voxel != 0) == (wanted != 0) ? wfc_shape_bias / 30 : 1;
}

static byte wfc_sample_at(wfc_sample sample, int3 cell, int3 full) {
    if (cell.x < 0 || cell.y < 0 || cell.z < 0 || cell.x >= full.x || cell.y >= full.y || cell.z >= full.z) {
        return 0;
    }
    return wfc_get(sample.grid, sample.size,
        (2 * cell.x + 1) * sample.size.x / (2 * full.x),
        (2 * cell.y + 1) * sample.size.y / (2 * full.y),
        (2 * cell.z + 1) * sample.size.z / (2 * full.z));
}

static float wfc_patch_weight(const wfc_patches* p, int k, int3 cell, int3 full, byte wanted, ushort rules) {
    if (!p->geometry_count) {
        return wfc_shape_weight(p, k, wanted, rules);
    }
    int matching = 0;
    const byte* patch = p->voxels + k * p->volume;
    for (int i = 0; i < p->volume; i++) {
        const int3 at = {
            cell.x + wfc_axis(p, i, 0) + p->offset.x,
            cell.y + wfc_axis(p, i, 1) + p->offset.y,
            cell.z + wfc_axis(p, i, 2) + p->offset.z,
        };
        for (int j = 0; j < p->geometry_count; j++) {
            const byte voxel = wfc_sample_at(p->geometry[j], at, full);
            matching += (patch[i] != 0) == (voxel != 0);
        }
    }
    // Geometry votes only on occupancy. Material uses the colour guide, independently of those votes.
    const float geometry = (float) (1u << (matching / (2 * p->geometry_count)));
    const byte material = wfc_source_at(p, cell, full, -1);
    const float color_bias = material && patch[p->middle] == material ? 8 : 1;
    const float* place = p->place + k * 6;
    const float share[] = { (cell.x + 0.5f) / full.x, (cell.y + 0.5f) / full.y, (cell.z + 0.5f) / full.z };
    float position = 1;
    for (int axis = 0; axis < 3; axis++) {
        if (share[axis] < place[axis] - wfc_anchor_slack || share[axis] > place[axis + 3] + wfc_anchor_slack) {
            position *= 0.5f;
        }
    }
    return geometry * color_bias * position;
}

// a try's state: each cell's patches left (wave), and for each side of it how many of them have each slab there
//  (support): a patch beside it stays while one of this cell's patches shares its slab
typedef struct {
    const wfc_patches* p;
    int3 size;
    uint64_t* wave;
    int* remaining;
    float* sum;         // the weights of its patches left, for its entropy
    float* sum_log;
    ushort* support;    // [cell][axis * 2 + upper][slab]
    int slabs;
    int* queue;         // patches removed, their neighbours not yet told: cell * count + patch
    int queued;
    byte failed;
} wfc_state;

static inline ushort* wfc_support(wfc_state* s, int c, int axis, byte upper) {
    return s->support + ((size_t) c * 6 + axis * 2 + upper) * s->slabs;
}

static inline float wfc_weight_log(float w) {
    return w * logf(w);
}

static void wfc_remove(wfc_state* s, int c, int k) {
    const int words = s->p->words;
    s->wave[(size_t) c * words + k / 64] &= ~(1ull << (k % 64));
    s->sum[c] -= s->p->weights[k];
    s->sum_log[c] -= wfc_weight_log(s->p->weights[k]);
    if (--s->remaining[c] == 0) {
        s->failed = 1;
    }
    s->queue[s->queued++] = c * s->p->count + k;
}

// a neighbour's step along an axis, or -1 past the box
static inline int wfc_neighbour(wfc_state* s, int c, int axis, byte upper) {
    const int3 size = s->size;
    const int at = axis == 0 ? c % size.x : axis == 1 ? (c / size.x) % size.y : c / (size.x * size.y);
    const int length = axis == 0 ? size.x : axis == 1 ? size.y : size.z;
    const int step = axis == 0 ? 1 : axis == 1 ? size.x : size.x * size.y;
    if (upper ? at + 1 >= length : at == 0) {
        return -1;
    }
    return c + (upper ? step : -step);
}

// removes the patches of n (beside c, its upper side if upper) a slab of c no longer has: with[slab] in n
static void wfc_unsupport(wfc_state* s, int n, const uint64_t* with) {
    const int words = s->p->words;
    uint64_t* bits = s->wave + (size_t) n * words;
    for (int w = 0; w < words; w++) {
        uint64_t b = bits[w] & with[w];
        while (b) {
            const int j = w * 64 + __builtin_ctzll(b);
            b &= b - 1;
            wfc_remove(s, n, j);
        }
    }
}

static void wfc_propagate(wfc_state* s) {
    const wfc_patches* p = s->p;
    while (s->queued && !s->failed) {
        const int q = s->queue[--s->queued];
        const int c = q / p->count;
        const int k = q % p->count;
        for (int axis = 0; axis < 3; axis++) {
            for (byte upper = 0; upper < 2; upper++) {
                // above: their lower slab must be one of our upper ones; below: their upper one of our lower
                const int slab = (upper ? p->slab_hi : p->slab_lo)[axis][k];
                ushort* count = wfc_support(s, c, axis, upper) + slab;
                if (--(*count)) {
                    continue;
                }
                const int n = wfc_neighbour(s, c, axis, upper);
                if (n >= 0) {
                    wfc_unsupport(s, n, (upper ? p->with_lo : p->with_hi)[axis] + (size_t) slab * p->words);
                }
            }
        }
    }
}

// one try at filling cells (size) with patches, 0 on a contradiction
//  - possible (if given): the voxels some cell can still take once the box's rules have spread, before any pick: the
//    same for every seed, so a feature missing from it is lost by every try
static byte wfc_collapse(const wfc_patches* p, int3 size, int3 full, uint seed, ushort rules, int* chosen, byte* possible) {
    const int words = p->words;
    const int cells = size.x * size.y * size.z;
    wfc_state s = { .p = p, .size = size };
    s.slabs = int_max(p->slabs[0], int_max(p->slabs[1], p->slabs[2]));
    s.wave = calloc((size_t) words * cells, sizeof(uint64_t));
    s.remaining = calloc(cells, sizeof(int));
    s.sum = calloc(cells, sizeof(float));
    s.sum_log = calloc(cells, sizeof(float));
    s.support = calloc((size_t) cells * 6 * s.slabs, sizeof(ushort));
    s.queue = malloc(sizeof(int) * ((size_t) cells * p->count + 1));
    // A native-size guide has matching learned patches. Hold its occupied cells, accent colours and exposed faces.
    const byte native = int3_equals(full, p->source_size) && !(rules & wfc_rule_mirror_x);
    const byte guided = native && p->preserve_accents;
    const byte blended = native && p->geometry_count == 2;
    // what fits each cell: inside, all of them; on the box's sides, floor and mirror only some
    for (int c = 0; c < cells; c++) {
        const int3 cell = { c % size.x, (c / size.x) % size.y, c / (size.x * size.y) };
        const byte inside = !(rules & wfc_rule_anchored) && cell.x > 0 && cell.y > 0 && cell.z > 0 && cell.x < size.x - 1 && cell.y < size.y - 1 &&
            cell.z < size.z - 1;
        const byte wanted = guided ? p->source[c] : 0;
        byte accent_air = 0;
        byte neighbours = 0;
        if (guided) {
            for (int axis = 0; axis < 3; axis++) {
                for (byte upper = 0; upper < 2; upper++) {
                    const int beside = wfc_neighbour(&s, c, axis, upper);
                    if (beside >= 0) {
                        const byte near_voxel = p->source[beside];
                        neighbours += near_voxel != 0;
                        accent_air |= near_voxel && near_voxel != p->base;
                    }
                }
            }
        }
        const byte blend_material = c == p->blend_pin[0] || c == p->blend_pin[1] ? p->source[c] : 0;
        const byte occupied = blended && p->geometry[0].grid[c] != 0;
        const byte agree = blended && occupied == (p->geometry[1].grid[c] != 0);
        uint64_t* bits = s.wave + (size_t) c * words;
        for (int k = 0; k < p->count; k++) {
            const byte voxel = p->voxels[k * p->volume + p->middle];
            if ((p->constrain_volume && guided && (wanted != 0) != (voxel != 0)) ||
                (agree && occupied != (voxel != 0)) || (blend_material && voxel != blend_material) ||
                (voxel && guided && !wanted && (!neighbours || accent_air)) ||
                (guided && wanted && (wanted != p->base ? voxel != wanted :
                    !voxel && (neighbours >= 4 || accent_air)))) {
                continue;
            }
            if (inside || wfc_patch_fits(p, k, cell, size, full, rules)) {
                bits[k / 64] |= 1ull << (k % 64);
                s.remaining[c]++;
                s.sum[c] += p->weights[k];
                s.sum_log[c] += wfc_weight_log(p->weights[k]);
                for (int axis = 0; axis < 3; axis++) {
                    wfc_support(&s, c, axis, 0)[p->slab_lo[axis][k]]++;
                    wfc_support(&s, c, axis, 1)[p->slab_hi[axis][k]]++;
                }
            }
        }
        s.failed |= !s.remaining[c];
    }
    // shaped: cells on the source's features (its rare voxels at their share of the box), collapsed first so a face
    //  is placed while all around it is still open (last, it was often left no room: a pengu lost its face 1 in 3)
    //  - each its feature's voxel, wanted there: every rare voxel of the source put on the cell it falls in, so a box
    //    smaller than the source (sampled, it skipped a one voxel eye) still has a cell for each, at any size
    byte* feature = calloc(cells, 1);
    for (int c = 0; c < cells && rules & wfc_rule_shaped; c++) {
        const int3 cell = { c % size.x, (c / size.x) % size.y, c / (size.x * size.y) };
        const byte voxel = wfc_source_at(p, cell, full, -1);
        feature[c] = p->rare[voxel] ? voxel : 0;
    }
    const int3 ss = p->source_size;
    for (int i = 0; i < ss.x * ss.y * ss.z && rules & wfc_rule_shaped; i++) {
        if (!p->rare[p->source[i]]) {
            continue;
        }
        int3 cell = { (int) ((i % ss.x + 0.5f) / ss.x * full.x), (int) (((i / ss.x) % ss.y + 0.5f) / ss.y * full.y),
            (int) ((i / (ss.x * ss.y) + 0.5f) / ss.z * full.z) };
        if (cell.x >= size.x) {
            cell.x = full.x - 1 - cell.x;   // mirrored: its made half's
        }
        if (cell.x >= 0 && cell.x < size.x && cell.y < size.y && cell.z < size.z) {
            feature[cell.x + cell.y * size.x + cell.z * size.x * size.y] = p->source[i];
        }
    }
    // patches with no support from a neighbour go
    for (int c = 0; c < cells && !s.failed; c++) {
        for (int axis = 0; axis < 3; axis++) {
            for (byte upper = 0; upper < 2; upper++) {
                const int n = wfc_neighbour(&s, c, axis, upper);
                if (n < 0) {
                    continue;
                }
                const ushort* support = wfc_support(&s, c, axis, upper);
                const int* theirs = (upper ? p->slab_lo : p->slab_hi)[axis];
                uint64_t* bits = s.wave + (size_t) n * words;
                for (int k = 0; k < p->count; k++) {
                    if ((bits[k / 64] >> (k % 64)) & 1 && !support[theirs[k]]) {
                        wfc_remove(&s, n, k);
                    }
                }
            }
        }
    }
    wfc_propagate(&s);
    for (int c = 0; c < cells && possible && !s.failed; c++) {
        const uint64_t* bits = s.wave + (size_t) c * words;
        for (int k = 0; k < p->count; k++) {
            if ((bits[k / 64] >> (k % 64)) & 1) {
                possible[p->voxels[k * p->volume + p->middle]] = 1;
            }
        }
    }
    while (!s.failed) {
        // the least sure cell left (a seeded nudge breaks ties), shaped: where the source has a feature first, the one
        //  with the fewest patches of its feature left first (by entropy, common features placed first narrowed a rare
        //  crest's cells to none of it: a pengu lost its crest every try); one with none left waits as any cell
        int best = -1;
        float lowest = 0;
        for (int c = 0; c < cells; c++) {
            if (s.remaining[c] <= 1) {
                continue;
            }
            int feature_left = 0;
            const uint64_t* cell_bits = s.wave + (size_t) c * words;
            for (int k = 0; k < p->count && feature[c]; k++) {
                feature_left += (cell_bits[k / 64] >> (k % 64)) & 1 && p->voxels[k * p->volume + p->middle] == feature[c];
            }
            const float entropy = (feature_left ? feature_left - 100000.0f : logf(s.sum[c]) - s.sum_log[c] / s.sum[c]) +
                (seed_rand(seed ^ (uint) c * 2654435761u) & 1023) * 0.000001f;
            if (best < 0 || entropy < lowest) {
                best = c;
                lowest = entropy;
            }
        }
        if (best < 0) {
            break;
        }
        // it takes one of its patches, by their weights (shaped: the source's voxel at its share of the box favoured)
        uint64_t* bits = s.wave + (size_t) best * words;
        const int3 cell = { best % size.x, (best / size.x) % size.y, best / (size.x * size.y) };
        const byte wanted = feature[best] ? feature[best] : wfc_source_at(p, cell, full, -1);
        // a feature's cell takes a patch of its feature while one's left: weighted, a crest's few patches (each once
        //  in the source) lost to the common ones on all its cells, every try, and the model was lost
        byte only = 0;
        for (int k = 0; k < p->count && feature[best] && !only; k++) {
            only = (bits[k / 64] >> (k % 64)) & 1 && p->voxels[k * p->volume + p->middle] == wanted;
        }
        float total = 0;
        for (int k = 0; k < p->count; k++) {
            if ((bits[k / 64] >> (k % 64)) & 1 && (!only || p->voxels[k * p->volume + p->middle] == wanted)) {
                const float bias = wfc_patch_weight(p, k, cell, full, wanted, rules);
                total += p->weights[k] * bias;
            }
        }
        seed = seed_rand(seed + 0x9E3779B9u);
        float roll = (float) seed / (float) UINT_MAX * total;
        int pick = -1;
        for (int k = 0; k < p->count; k++) {
            if ((bits[k / 64] >> (k % 64)) & 1 && (!only || p->voxels[k * p->volume + p->middle] == wanted)) {
                const float bias = wfc_patch_weight(p, k, cell, full, wanted, rules);
                pick = k;
                roll -= p->weights[k] * bias;
                if (roll <= 0) {
                    break;
                }
            }
        }
        for (int k = 0; k < p->count; k++) {
            if (k != pick && (bits[k / 64] >> (k % 64)) & 1) {
                wfc_remove(&s, best, k);
            }
        }
        wfc_propagate(&s);
    }
    for (int c = 0; c < cells && !s.failed; c++) {
        const uint64_t* bits = s.wave + (size_t) c * words;
        chosen[c] = -1;
        for (int w = 0; w < words && chosen[c] < 0; w++) {
            if (bits[w]) {
                chosen[c] = w * 64 + __builtin_ctzll(bits[w]);
            }
        }
    }
    const byte made = !s.failed;
    free(s.wave);
    free(s.remaining);
    free(s.sum);
    free(s.sum_log);
    free(s.support);
    free(s.queue);
    free(feature);
    return made;
}

// keeps the biggest piece of out (touching by a face, edge or corner) and drops it onto the floor, returns its voxels
//  - grounded: whether it reached the floor before it was dropped (it stood on its feet)
static int wfc_keep_one_piece(byte* out, int3 size, byte* grounded) {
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
    for (int z = 0; z < size.z; z++)
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++) {
        const int c = x + y * layer + z * layer * size.y;
        const int above = y + best_low < size.y ? c + best_low * layer : -1;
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
    size_t wave_bytes;  // peak solver workspace, excluding the learned patches
} wfc_measurement;

// makes out (size) from source's patches (n, 2 or 3 a side); returns 1 if it did, else out is left empty
static byte wfc_generate_samples(const wfc_sample* samples, int sample_count, byte* out, int3 size, uint seed,
    ushort rules, int3 n, byte guide_rules, wfc_measurement* metrics)
{
    const byte* source = samples[0].grid;
    const int3 source_size = samples[0].size;
    const int cells_out = size.x * size.y * size.z;
    memset(out, 0, cells_out);
    int source_solid = 0;
    for (int i = 0; i < source_size.x * source_size.y * source_size.z; i++) {
        source_solid += source[i] != 0;
    }
    if (!source_solid || !cells_out) {
        return 0;
    }
    wfc_patches p = wfc_patches_learn(samples, sample_count, n, (rules & wfc_rule_mirror_x) != 0, guide_rules);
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
        if (!wfc_collapse(&p, half, size, seed_rand(seed + t * 7919u), rules, chosen, t ? NULL : possible)) {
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
        if (rules & wfc_rule_one_piece && (wfc_keep_one_piece(out, size, &grounded) * 2 < source_solid ||
            (rules & wfc_rule_feet && !grounded))) {
            made = 0;
            features_lost = 0;
        }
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
                made = p.blend_pin[i] < 0 || kept[source[p.blend_pin[i]]];
            }
        }
        if (!made) {
            memset(out, 0, cells_out);
        }
    }
    free(chosen);
    wfc_patches_dispose(&p);
    // a feature lost try after try: made without it, the rest of its rules kept
    if (!made && features_lost >= wfc_feature_tries) {
        return wfc_generate_samples(samples, sample_count, out, size, seed, rules & ~wfc_rule_features, n, guide_rules, metrics);
    }
    // never made: with less of the feet, then without (its features kept), then the source stretched to the box;
    //  without feet, in pieces rather than nothing
    if (!made && rules & wfc_rule_feet && !(rules & wfc_rule_feet_middle)) {
        return wfc_generate_samples(samples, sample_count, out, size, seed, rules | wfc_rule_feet_middle, n, guide_rules, metrics);
    }
    if (!made && rules & wfc_rule_feet) {
        const ushort relaxed = rules & ~(wfc_rule_feet | wfc_rule_feet_middle);
        if (sample_count > 1) {
            return wfc_generate_samples(samples, sample_count, out, size, seed, relaxed, n, guide_rules, metrics);
        }
        if (rules & wfc_rule_features && wfc_generate_samples(samples, sample_count, out, size, seed, relaxed, n, guide_rules, metrics)) {
            return 1;
        }
        for (int c = 0; c < cells_out; c++) {
            const int3 cell = { c % size.x, (c / size.x) % size.y, c / (size.x * size.y) };
            out[c] = wfc_get(source, source_size, cell.x * source_size.x / size.x, cell.y * source_size.y / size.y,
                cell.z * source_size.z / size.z);
        }
        return 1;
    }
    if (!made && rules & wfc_rule_one_piece) {
        return wfc_generate_samples(samples, sample_count, out, size, seed, rules & ~wfc_rule_one_piece, n, guide_rules, metrics);
    }
    return made;
}

byte wfc_generate(const byte* source, int3 source_size, byte* out, int3 size, uint seed, ushort rules, int3 n) {
    const wfc_sample sample = { source, source_size };
    return wfc_generate_samples(&sample, 1, out, size, seed, rules, n, 0, NULL);
}
