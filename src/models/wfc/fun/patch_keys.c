// a patch index's place in it on an axis
static int wfc_axis(const wfc_patches* p, int i, int axis) {
    return axis == 0 ? i % p->n.x : axis == 1 ? (i / p->n.x) % p->n.y : i / (p->n.x * p->n.y);
}

static uint wfc_hash(const byte* key, int length) {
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

static int wfc_table_size(int count) {
    int size = 64;
    while (size < count * 2) {
        size *= 2;
    }
    return size;
}
