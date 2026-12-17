// A cluster is a face-connected region of one material. Pass zero to include all solid materials.
// Keep its whole component, including buried voxels that give it thickness.
typedef struct {
    byte material;
    int volume;
    int visible;
    int3 low, high;
    int faces[6];        // faces exposed to air
    int contacts[6];     // neighbours in the opposite direction that support the feature
    int64_t sum[3];      // voxel centroid before normalization
} wfc_cluster;

typedef struct {
    int* ids;            // one-based IDs in the input grid
    wfc_cluster* items;
    int count;
} wfc_clusters;

static const int3 wfc_face_directions[] = {
    { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 },
};

static wfc_clusters wfc_find_clusters(wfc_sample sample, byte body) {
    const int cells = int3_array_size(sample.size);
    wfc_clusters clusters = { .ids = calloc(cells, sizeof(int)) };
    int* queue = malloc(cells * sizeof(int));
    if (!clusters.ids || !queue) {
        free(clusters.ids);
        free(queue);
        return (wfc_clusters) { 0 };
    }
    int capacity = 0;
    for (int i = 0; i < cells; i++) {
        const byte material = sample.grid[i];
        if (!material || material == body || clusters.ids[i]) {
            continue;
        }
        wfc_cluster region = { .material = material, .low = sample.size };
        int tail = 1;
        queue[0] = i;
        clusters.ids[i] = clusters.count + 1;
        for (int head = 0; head < tail; head++) {
            const int3 p = model_wfc_sample_position(queue[head], sample.size, sample.size);
            region.low = (int3) { int_min(region.low.x, p.x), int_min(region.low.y, p.y), int_min(region.low.z, p.z) };
            region.high = (int3) { int_max(region.high.x, p.x), int_max(region.high.y, p.y), int_max(region.high.z, p.z) };
            region.sum[0] += p.x;
            region.sum[1] += p.y;
            region.sum[2] += p.z;
            byte exposed = 0;
            for (int side = 0; side < 6; side++) {
                const int3 at = int3_add(p, wfc_face_directions[side]);
                const byte voxel = wfc_get(sample.grid, sample.size, at.x, at.y, at.z);
                if (!voxel) {
                    region.faces[side]++;
                    exposed = 1;
                } else if (voxel == material) {
                    const int next = int3_array_index2(at, sample.size);
                    if (!clusters.ids[next]) {
                        queue[tail++] = next;
                        clusters.ids[next] = clusters.count + 1;
                    }
                } else {
                    region.contacts[side ^ 1] += voxel == body;
                }
            }
            region.visible += exposed;
        }
        region.volume = tail;
        if (clusters.count == capacity) {
            capacity = capacity ? capacity * 2 : 8;
            wfc_cluster* items = realloc(clusters.items, (size_t) capacity * sizeof(wfc_cluster));
            if (!items) {
                free(queue);
                free(clusters.ids);
                free(clusters.items);
                return (wfc_clusters) { 0 };
            }
            clusters.items = items;
        }
        clusters.items[clusters.count++] = region;
    }
    free(queue);
    return clusters;
}

static void wfc_free_clusters(wfc_clusters* clusters) {
    free(clusters->ids);
    free(clusters->items);
}
