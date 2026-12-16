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

static ushort* wfc_support(wfc_state* s, int c, int axis, byte upper) {
    return s->support + ((size_t) c * 6 + axis * 2 + upper) * s->slabs;
}

static float wfc_weight_log(float w) {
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
static int wfc_neighbour(wfc_state* s, int c, int axis, byte upper) {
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
