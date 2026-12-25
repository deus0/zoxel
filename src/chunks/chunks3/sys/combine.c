// each voxel's part while combining (its entry + 1, 0 air), a flat grid the body's size: its lookups are array reads,
//  the octree walks made the combine 2.4 times slower; written to the BoneNode once at the end
//  - clothes (CombineOver) move with only the parts they cover, their entry's parent part and the parts under it (the
//    shorts: the hips and legs, never an arm hanging against them, which they followed at Block Res 6, tst clothes_res6):
//    a clothes voxel over a covered part takes it, the rest are open cells grown the nearest covered part reachable
//    inside their MaskOctree (combine_parts_resolve, a cellular automaton), their parent's with no route
typedef struct {
    byte* cells;
    byte* entries;                  // each open cell's clothes entry + 1 (its part grown once all are placed), 0 none
    int3 size;
    const CombineParents* parents;
    const MaskOctree* masks[256];   // each clothes entry's volume (its cloth and hollow inside), placed at origin, depth
    int3 origins[256];
    int3 sizes[256];                // its own size and its size placed (clothes stretched across: combine_over_size)
    int3 placed[256];
    byte depths[256];
    byte* covers;                   // each entry's 256 parts, 1 those it covers (combine_part_covered), made once
} combine_parts;

#define combine_part_unset 255

static inline byte combine_parts_get(const combine_parts* parts, int3 p) {
    if (p.x < 0 || p.y < 0 || p.z < 0 || p.x >= parts->size.x || p.y >= parts->size.y || p.z >= parts->size.z) {
        return 0;
    }
    return parts->cells[(p.x * parts->size.y + p.y) * parts->size.z + p.z];
}

static inline void combine_parts_set(combine_parts* parts, int3 p, byte part) {
    parts->cells[(p.x * parts->size.y + p.y) * parts->size.z + p.z] = part;
}

// a cell's position from its index in the parts grid
static inline int3 combine_parts_position(const combine_parts* parts, int i) {
    return (int3) { i / (parts->size.y * parts->size.z), (i / parts->size.z) % parts->size.y, i % parts->size.z };
}

// clothes' size across, stretched as the part they cover (its vox) is to the first of its kind (its parent's first
//  vox: a part's first build, what they're fitted to; parts' fun/build.c), else their own
static inline int3 combine_over_size(ecs* world, entity part_vox, int3 size) {
    const entity kind = zox_valid(part_vox) ? zox_get_parent(world, part_vox) : 0;
    const entity first = zox_valid(kind) ? zox_get_child_by_id(world, kind, zox_id(ChunkSize)) : 0;
    if (!zox_valid(first) || first == part_vox || !zox_has(part_vox, ChunkSize)) {
        return size;
    }
    const int3 a = zox_getv(first, ChunkSize), b = zox_getv(part_vox, ChunkSize);
    size.x = int_max(1, (int) lroundf((float) size.x * b.x / int_max(1, a.x)));
    size.z = int_max(1, (int) lroundf((float) size.z * b.z / int_max(1, a.z)));
    return size;
}

// a placed voxel's own across (an entry stretched: combine_over_size), its edges on its own edges (shrunk, its far
//  side's shell kept)
static inline int combine_across(int at, int own, int placed) {
    return own == placed || placed < 2 ? at : (at * (own - 1) + (placed - 1) / 2) / (placed - 1);
}

// an entry's part's vox, if it's clothes (over) over one (CombineParents)
static inline entity combine_over_part(const CombineList* voxes, const CombineOver* over, const CombineParents* parents,
    byte entry)
{
    const byte part = over && parents && (over->value[entry] & combine_over) ? parents->value[entry] : 0;
    return part && part - 1 < voxes->length ? voxes->value[part - 1] : 0;
}

// a part (entry + 1) a clothes entry covers: its parent part, or under it; any with no parents
static inline byte combine_part_covered(const CombineParents* parents, byte entry, byte part) {
    const byte cover = parents && entry < parents->length ? parents->value[entry] : 0;
    for (byte n = 0; cover && part && n < 255; n++) {
        if (part == cover || part == entry + 1) {
            return 1;
        }
        part = part - 1 < parents->length ? parents->value[part - 1] : 0;
    }
    return !cover;
}

// a voxel's part: a part's its entry's; a clothes voxel keeps a covered part under it (or an open cell's there
//  already), else it's open, grown its part after (combine_parts_resolve); an empty clothes cell (its hollow) keeps any
//  part, it adds no voxel
static inline void combine_part_set(combine_parts* parts, int3 position, byte entry, byte is_over, byte visible) {
    if (!is_over) {
        combine_parts_set(parts, position, entry + 1);
        return;
    }
    const byte part = combine_parts_get(parts, position);
    if (part && (part == combine_part_unset || !visible || parts->covers[entry * 256 + part])) {
        return;
    }
    parts->entries[(position.x * parts->size.y + position.y) * parts->size.z + position.z] = entry + 1;
    combine_parts_set(parts, position, combine_part_unset);
}

// two parts (entries + 1) joined: the same, or one the other's parent (CombineParents); any if there are no parents
static inline byte combine_parts_joined(const CombineParents* parents, byte a, byte b) {
    if (a == b || !parents) {
        return 1;
    }
    const byte parent_a = a - 1 < parents->length ? parents->value[a - 1] : 0;
    const byte parent_b = b - 1 < parents->length ? parents->value[b - 1] : 0;
    return parent_a == b || parent_b == a;
}

// a part's voxel there would touch (or be over) a part it isn't joined to: left out, a gap between them, so neither
//  part's faces there are culled and each skin stays closed as they move apart (the faces between touching parts
//  were kept before, many unseen ones, tst body_poses)
static inline byte combine_part_touches(const combine_parts* parts, int3 p, byte part) {
    for (byte d = 0; d < 7; d++) {
        const byte other = combine_parts_get(parts, d == 6 ? p : int3_add(p, get_direction_int3(d)));
        if (other && other != combine_part_unset && !combine_parts_joined(parts->parents, part, other)) {
            return 1;
        }
    }
    return 0;
}

// a clothes entry's volume walked into its open cells' sides: each closed node inside (or one at its depth) a block,
//  each of its cells marking the open cells of that entry beside it (bit d: its neighbour that way is inside). Read
//  through the MaskOctree once, x and z placed across as the entry is (combine_across), y as is
typedef struct {
    const combine_parts* parts;
    byte* sides;
    byte entry;
    byte depth;
    const int* low[2];          // each own x and z's body cells: low to high (none if low >= high)
    const int* high[2];
} combine_volume;

static inline void combine_volume_node(const combine_volume* volume, const void* node, byte depth, int3 position) {
    const combine_parts* parts = volume->parts;
    const int span = 1 << (volume->depth - depth);
    const void* kids = depth < volume->depth ? octree_children(node, octree_type_offset_MaskOctree) : NULL;
    if (kids) {
        for (byte i = 0; i < octree_length; i++) {
            combine_volume_node(volume, octree_child((void*) kids, i, sizeof(MaskOctree)), depth + 1,
                octree_child_position_int3(position, i));
        }
        return;
    }
    if (!octree_value(node)) {
        return;
    }
    const int3 from = int3_scale(position, span);
    int low[2] = { INT_MAX, INT_MAX }, high[2] = { 0, 0 };
    const int start[2] = { from.x, from.z };
    for (byte a = 0; a < 2; a++) {
        for (int o = start[a]; o < start[a] + span; o++) {
            if (volume->low[a][o] < volume->high[a][o]) {
                low[a] = volume->low[a][o] < low[a] ? volume->low[a][o] : low[a];
                high[a] = volume->high[a][o] > high[a] ? volume->high[a][o] : high[a];
            }
        }
    }
    const int origin_y = parts->origins[volume->entry].y;
    const int y0 = int_max(0, origin_y + from.y), y1 = int_min(parts->size.y, origin_y + from.y + span);
    const byte open = volume->entry + 1;
    const int3 size = parts->size;
    // each way's cell index step (get_direction_int3's order)
    const int steps[6] = { -size.y * size.z, size.y * size.z, -size.z, size.z, -1, 1 };
    int3 q;
    for (q.x = low[0]; q.x < high[0]; q.x++)
    for (q.y = y0; q.y < y1; q.y++)
    for (q.z = low[1]; q.z < high[1]; q.z++) {
        const int at = (q.x * size.y + q.y) * size.z + q.z;
        // the cells it's the neighbour of (each way d, the one before it), in the grid
        const byte within[6] = { q.x < size.x - 1, q.x > 0, q.y < size.y - 1, q.y > 0, q.z < size.z - 1, q.z > 0 };
        for (byte d = 0; d < 6; d++) {
            const int i = at - steps[d];
            if (within[d] && parts->entries[i] == open && parts->cells[i] == combine_part_unset) {
                volume->sides[i] |= 1 << d;
            }
        }
    }
}

// each open cell's neighbours inside its volume (sides, a bit each way), its entry's MaskOctree walked once (all its
//  in-grid neighbours with none); they don't change as it grows
static inline void combine_parts_sides(const combine_parts* parts, byte* sides, const int* open, int open_count) {
    for (int n = 0; n < open_count; n++) {
        const int i = open[n];
        if (!parts->masks[parts->entries[i] - 1]) {
            const int3 p = combine_parts_position(parts, i);
            sides[i] = (p.x > 0) | (p.x < parts->size.x - 1) << 1 | (p.y > 0) << 2 | (p.y < parts->size.y - 1) << 3 |
                (p.z > 0) << 4 | (p.z < parts->size.z - 1) << 5;
        }
    }
    for (int entry = 0; entry < 256; entry++) {
        const MaskOctree* mask = parts->masks[entry];
        if (!mask) {
            continue;
        }
        const int length = octree_size(parts->depths[entry]);
        int low_x[length], high_x[length], low_z[length], high_z[length];
        for (int o = 0; o < length; o++) {
            low_x[o] = low_z[o] = INT_MAX;
            high_x[o] = high_z[o] = 0;
        }
        const int3 origin = parts->origins[entry], own = parts->sizes[entry], placed = parts->placed[entry];
        for (int x = 0; x < parts->size.x; x++) {
            const int o = combine_across(x - origin.x, own.x, placed.x);
            if (o >= 0 && o < length) {
                low_x[o] = x < low_x[o] ? x : low_x[o];
                high_x[o] = x + 1 > high_x[o] ? x + 1 : high_x[o];
            }
        }
        for (int z = 0; z < parts->size.z; z++) {
            const int o = combine_across(z - origin.z, own.z, placed.z);
            if (o >= 0 && o < length) {
                low_z[o] = z < low_z[o] ? z : low_z[o];
                high_z[o] = z + 1 > high_z[o] ? z + 1 : high_z[o];
            }
        }
        const combine_volume volume = {
            .parts = parts,
            .sides = sides,
            .entry = entry,
            .depth = parts->depths[entry],
            .low = { low_x, low_z },
            .high = { high_x, high_z },
        };
        combine_volume_node(&volume, mask, 0, int3_zero);
    }
}

// an open cell's part (i its index, offsets each way's index step, sides its neighbours inside: combine_parts_sides):
//  the most of its neighbours' that are set and covered (ties: the lower entry)
static inline byte combine_part_neighbours(const combine_parts* parts, const int* offsets, int i, byte sides) {
    const byte* covers = parts->covers + (parts->entries[i] - 1) * 256;
    byte found[6];
    byte counts[6];
    byte kinds = 0;
    for (byte d = 0; d < 6; d++) {
        if (!(sides & (1 << d))) {
            continue;
        }
        const byte part = parts->cells[i + offsets[d]];
        if (!part || part == combine_part_unset || !covers[part]) {
            continue;
        }
        byte k = 0;
        while (k < kinds && found[k] != part) {
            k++;
        }
        if (k == kinds) {
            found[kinds] = part;
            counts[kinds++] = 0;
        }
        counts[k]++;
    }
    byte best = 0;
    for (byte k = 0; k < kinds; k++) {
        if (!best || counts[k] > counts[best - 1] || (counts[k] == counts[best - 1] && found[k] < found[best - 1])) {
            best = k + 1;
        }
    }
    return best ? found[best - 1] : 0;
}
// what each entry covers (combine_part_covered), its 256 parts each, made once a stage
static inline byte* combine_covers(const CombineParents* parents, int entries) {
    byte* covers = malloc((size_t) entries * 256 + 1);
    for (int k = 0; k < entries * 256; k++) {
        covers[k] = combine_part_covered(parents, k / 256, k % 256);
    }
    return covers;
}

// open clothes cells grow the closest covered part reachable inside their volume, a cellular automaton through the
//  cloth and its hollow inside (a sleeve's outside its arm's, the shorts' legs their thighs'): each step every open cell
//  takes the most of its set neighbours' parts (combine_part_neighbours), reading only the steps before, so loop order
//  can't crawl a part along the clothes. Its neighbours inside its volume are read from its MaskOctree once
//  (combine_parts_sides); a step tries the open cells beside one grown the step before (the first, all): the rest's
//  neighbours didn't change. With no route, its own entry (its parent's bone)
static inline void combine_parts_resolve(combine_parts* parts, byte* voxels, int length) {
    const int cells = parts->size.x * parts->size.y * parts->size.z;
    const int offsets[6] = { -parts->size.y * parts->size.z, parts->size.y * parts->size.z, -parts->size.z,
        parts->size.z, -1, 1 };
    // the clothes cells (each made open once), the only cells the growth and the touches read
    int count = 0;
    for (int i = 0; i < cells; i++) {
        count += parts->entries[i] != 0;
    }
    int* clothes = malloc((count ? count : 1) * sizeof(int));
    int* open = malloc((count ? count : 1) * sizeof(int));
    int* next = malloc((count ? count : 1) * sizeof(int));
    byte* grown = malloc(count ? count : 1);
    byte* sides = calloc(cells ? cells : 1, 1);
    count = 0;
    int open_count = 0;
    for (int i = 0; i < cells; i++) {
        if (parts->entries[i]) {
            clothes[count++] = i;
            if (parts->cells[i] == combine_part_unset) {
                open[open_count++] = i;
            }
        }
    }
    combine_parts_sides(parts, sides, open, open_count);
    while (open_count) {
        for (int n = 0; n < open_count; n++) {
            grown[n] = combine_part_neighbours(parts, offsets, open[n], sides[open[n]]);
        }
        for (int n = 0; n < open_count; n++) {
            if (grown[n]) {
                parts->cells[open[n]] = grown[n];
            }
        }
        // the open cells beside one grown, once each (marked by their sides' bit 6)
        int next_count = 0;
        for (int n = 0; n < open_count; n++) {
            if (!grown[n]) {
                continue;
            }
            const int3 p = combine_parts_position(parts, open[n]);
            const byte within[6] = { p.x > 0, p.x < parts->size.x - 1, p.y > 0, p.y < parts->size.y - 1, p.z > 0,
                p.z < parts->size.z - 1 };
            for (byte d = 0; d < 6; d++) {
                const int j = open[n] + offsets[d];
                if (within[d] && parts->entries[j] && parts->cells[j] == combine_part_unset && !(sides[j] & 64)) {
                    sides[j] |= 64;
                    next[next_count++] = j;
                }
            }
        }
        for (int n = 0; n < next_count; n++) {
            sides[next[n]] &= 63;
        }
        int* swap = open;
        open = next;
        next = swap;
        open_count = next_count;
    }
    free(open);
    free(next);
    free(grown);
    free(sides);
    for (int n = 0; n < count; n++) {
        if (parts->cells[clothes[n]] == combine_part_unset) {
            parts->cells[clothes[n]] = parts->entries[clothes[n]];
        }
    }
    // then clothes touching a part they aren't joined to are left out (both sides, so it's the same either way round):
    //  found first, then removed
    int removed = 0;
    for (int n = 0; n < count; n++) {
        const int i = clothes[n];
        if (parts->cells[i] && combine_part_touches(parts, combine_parts_position(parts, i), parts->cells[i])) {
            clothes[removed++] = i;
        }
    }
    for (int n = 0; n < removed; n++) {
        const int3 q = combine_parts_position(parts, clothes[n]);
        voxels[((size_t) q.x * length + q.y) * length + q.z] = 0;
        parts->cells[clothes[n]] = 0;
    }
    free(clothes);
}

// the grid written to the BoneNode, its voxels' parts: into the body's grid (its voxels done with), built in one pass
static inline void combine_parts_write(const combine_parts* parts, byte* voxels, int length, BoneNode* nodes,
    byte depth)
{
    int3 p;
    for (p.x = 0; p.x < parts->size.x; p.x++)
    for (p.y = 0; p.y < parts->size.y; p.y++)
    for (p.z = 0; p.z < parts->size.z; p.z++) {
        byte* cell = voxels + ((size_t) p.x * length + p.y) * length + p.z;
        *cell = *cell ? combine_parts_get(parts, p) : 0;
    }
    octree_from_grid(nodes, sizeof(BoneNode), octree_type_offset_BoneNode, 0, depth, int3_zero, voxels, length,
        parts->size);
}

// a part placed into the body from its octree, no grid of it: each closed node (or one at its depth) a block of its
//  own cells, placed as the cells it covers (stretched: an own cell over many placed ones, or none)
typedef struct {
    combine_parts* parts;
    byte* body;
    int body_length;
    const byte* remap;
    byte entry;
    byte is_over;
    byte depth;                 // the depth it's read at (CombineDepths: coarser than its own)
    int3 own;                   // its own size, cells past it unplaced
    int3 origin;
    const int* low[3];          // each own cell's placed cells, x y z: low to high (none if low >= high)
    const int* high[3];
    int3* size;                 // the body's size, its flesh's bounds
    int3* flesh_low;
    int3* flesh_high;
} combine_place;

// a placed cell: its voxel (its part's colour there, 0 air) and if it's inside its clothes' volume
static inline void combine_place_cell(const combine_place* place, int3 position, byte voxel, byte inside) {
    combine_parts* parts = place->parts;
    if (!voxel) {
        // enclosed empty apparel is fitting information too, but adds no visible voxel
        if (inside) {
            combine_part_set(parts, position, place->entry, place->is_over, 0);
        }
        return;
    }
    // its colour in the body's palette (+ 1 for air), 0 past its max
    const byte value = place->remap[voxel];
    if (!value) {
        return;
    }
    if (parts && !place->is_over && combine_part_touches(parts, position, place->entry + 1)) {
        return;
    }
    place->body[((size_t) position.x * place->body_length + position.y) * place->body_length + position.z] = value;
    if (!place->is_over) {
        *place->flesh_low = int3_min_each(*place->flesh_low, position);
        *place->flesh_high = int3_max_each(*place->flesh_high, position);
    }
    if (parts) {
        combine_part_set(parts, position, place->entry, place->is_over, 1);
    }
    *place->size = int3_max_each(*place->size, position);
}

// a node of its voxels (and of its clothes' volume, mask, read alongside) placed: a block once both are closed or at
//  its depth, else its 8 (a closed one stands for each of its 8); air with nothing inside skipped whole
static inline void combine_place_node(const combine_place* place, const void* voxels, const void* mask, byte depth,
    int3 position)
{
    const int span = 1 << (place->depth - depth);
    const int3 from = int3_scale(position, span);
    if (from.x >= place->own.x || from.y >= place->own.y || from.z >= place->own.z) {
        return;
    }
    const void* voxel_kids = depth < place->depth ? octree_children(voxels, octree_type_offset_VoxelNode) : NULL;
    const void* mask_kids = mask && depth < place->depth ? octree_children(mask, octree_type_offset_MaskOctree) : NULL;
    if (!voxel_kids && !octree_value(voxels) && (!mask || (!mask_kids && !octree_value(mask)))) {
        return;
    }
    if (voxel_kids || mask_kids) {
        for (byte i = 0; i < octree_length; i++) {
            combine_place_node(place,
                voxel_kids ? octree_child((void*) voxel_kids, i, sizeof(VoxelNode)) : voxels,
                mask_kids ? octree_child((void*) mask_kids, i, sizeof(MaskOctree)) : mask,
                depth + 1, octree_child_position_int3(position, i));
        }
        return;
    }
    const byte voxel = octree_value(voxels);
    const byte inside = mask && octree_value(mask);
    // its own cells' placed ones, each axis (contiguous: an own cell's placed ones are, in order)
    const int own[3] = { place->own.x, place->own.y, place->own.z };
    const int start[3] = { from.x, from.y, from.z };
    int low[3], high[3];
    for (byte a = 0; a < 3; a++) {
        low[a] = INT_MAX;
        high[a] = 0;
        const int end = start[a] + span < own[a] ? start[a] + span : own[a];
        for (int o = start[a]; o < end; o++) {
            if (place->low[a][o] < place->high[a][o]) {
                low[a] = place->low[a][o] < low[a] ? place->low[a][o] : low[a];
                high[a] = place->high[a][o] > high[a] ? place->high[a][o] : high[a];
            }
        }
    }
    int3 p;
    for (p.x = low[0]; p.x < high[0]; p.x++)
    for (p.y = low[1]; p.y < high[1]; p.y++)
    for (p.z = low[2]; p.z < high[2]; p.z++) {
        combine_place_cell(place, int3_add(place->origin, p), voxel, inside);
    }
}

// each vox's palette onto the body's, 256 bytes a vox: its voxels' index in the body's (+ 1, 0 air), so a voxel's an array
//  read. Every colour the voxes use once, in their order, the closest ones merged when there are over 255
static byte* combine_remaps(ecs* world, const CombineList* voxes, ColorRGBs* colors) {
    const int max = 255, length = int_max(voxes->length, 1) * 256;
    byte* remaps = calloc(length, 1);
    int* places = calloc(length, sizeof(int));
    color_rgb* all = malloc(length * sizeof(color_rgb));
    int count = 0;
    for (int j = 0; j < voxes->length; j++) {
        const entity vox = voxes->value[j];
        if (!zox_valid(vox) || !zox_has(vox, NodeDepth) || !zox_has(vox, ChunkSize)) {
            continue;       // not placed
        }
        const ColorRGBs* palette = zox_get(vox, ColorRGBs);
        // its values, one walk: only colours inside the vox, as imported ones hold more
        byte values_in[256] = { 0 };
        octree_values_in(zox_get(vox, VoxelNode), sizeof(VoxelNode), octree_type_offset_VoxelNode, values_in);
        for (int k = 1; k < 256 && k <= palette->length; k++) {
            if (!values_in[k]) {
                continue;
            }
            int at = 0;
            while (at < count && !color_rgb_equals(all[at], palette->value[k - 1])) {
                at++;
            }
            if (at == count) {
                all[count++] = palette->value[k - 1];
            }
            places[j * 256 + k] = at + 1;
        }
    }
    int* merged = malloc(int_max(count, 1) * sizeof(int));
    const int left = color_rgbs_merge(all, count, max, merged);
    for (int i = 0; i < length; i++) {
        remaps[i] = places[i] ? merged[places[i] - 1] + 1 : 0;
    }
    resize_ColorRGBs(colors, left);
    if (left) {
        memcpy(colors->value, all, left * sizeof(color_rgb));
    }
    free(merged);
    free(all);
    free(places);
    return remaps;
}

void combine_vox_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(CombineList);
    zox_sys_in(CombinePositions);
    zox_sys_out(ChunkSize);
    zox_sys_out(NodeDepth);
    zox_sys_out(RenderDepth);
    zox_sys_out(VoxelNode);
    zox_sys_out(ColorRGBs);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(CombineList, voxes);
        zox_sys_i(CombinePositions, positions);
        zox_sys_o(ChunkSize, csize);
        zox_sys_o(NodeDepth, ndepth);
        zox_sys_o(RenderDepth, rdepth);
        zox_sys_o(VoxelNode, voctree);
        zox_sys_o(ColorRGBs, colors);
        zox_remove(e, CombineVox);
        if (voxes->length != positions->length) {
            zox_loge("Vox and Positions out of Sync, cannot combine.");
            continue;
        }
        // zox_log("Combining Voxes [%i]", voxes->length);
        // NOTE: Optional depths to sample each vox at, as models only store max depth voxels
        const CombineDepths* depths = zox_has(e, CombineDepths) ?
            zox_get(e, CombineDepths) : NULL;
        if (depths && depths->length != voxes->length) {
            depths = NULL;
        }
        const CombineHeights* heights = zox_has(e, CombineHeights) ? zox_get(e, CombineHeights) : NULL;
        if (heights && heights->length != voxes->length) {
            heights = NULL;
        }
        // TODO: calculate the overall size first
        // add each vox to the current node
        int3 new_csize = int3_zero;
        // set voctree here
        // TODO: set voctree depth and set to air
        // its parts' octrees and palettes read locked while they're copied: one still made or optimized would free the
        //  nodes walked (body_death crashed on 4 cores, 2026-12-25); then its own to write, never both (thread_safety.md)
        spinlock* locks[int_max(voxes->length, 1)];
        int locks_count = 0;
        for (int j = 0; j < voxes->length; j++) {
            locks_count = zox_octree_locks_add(locks, locks_count, zox_octree_lock(world, voxes->value[j]));
        }
        zox_octree_locks_read_begin(locks, locks_count);
        ColorRGBs palette = { 0 };
        byte* remaps = combine_remaps(world, voxes, &palette);
        // the body's voxels placed in a grid, built into its octree once at the end (octree_from_grid): a walk a
        //  voxel each way was half its combine
        const int body_length = octree_size(ndepth->value);
        byte* body = calloc((size_t) body_length * body_length * body_length, 1);
        // each voxel's part, for its bone (BoneNode, doc/features/skeletons.md)
        BoneNode* bone_nodes = zox_has(e, BoneNode) ? zox_getm(e, BoneNode) : NULL;
        const CombineOver* over = zox_has(e, CombineOver) ? zox_get(e, CombineOver) : NULL;
        if (over && over->length != voxes->length) {
            over = NULL;
        }
        // its flesh: the parts' voxels, clothes left out (FleshSize: its bounds collide by them, not a sleeve's)
        int3 flesh_low = int3_single(255), flesh_high = int3_single(-1);
        const CombineParents* parents = zox_has(e, CombineParents) ? zox_get(e, CombineParents) : NULL;
        if (parents && parents->length != voxes->length) {
            parents = NULL;
        }
        combine_parts parts_grid = { .parents = parents };
        combine_parts* parts = NULL;
        if (bone_nodes) {
            // the body's size from its entries (each placed at its position, its model's size)
            for (byte j = 0; j < voxes->length; j++) {
                const entity vox = voxes->value[j];
                if (!zox_valid(vox) || !zox_has(vox, ChunkSize) || !zox_has(vox, NodeDepth)) {
                    continue;
                }
                int3 vox_size = zox_getv(vox, ChunkSize);
                if (depths && depths->value[j] < zox_getv(vox, NodeDepth)) {
                    vox_size = get_vox_size_at_depth(vox_size, zox_getv(vox, NodeDepth), depths->value[j]);
                }
                if (heights && heights->value[j]) {
                    vox_size.y = heights->value[j];
                }
                vox_size = (over && (over->value[j] & combine_fitted) ? vox_size :
                combine_over_size(world, combine_over_part(voxes, over, parents, j), vox_size));
                parts_grid.size = int3_max_each(parts_grid.size, int3_add(byte3_to_int3(positions->value[j]), vox_size));
            }
            const int length = octree_size(ndepth->value);
            parts_grid.size = int3_min_each(parts_grid.size, (int3) { length, length, length });
            parts_grid.cells = calloc((size_t) parts_grid.size.x * parts_grid.size.y * parts_grid.size.z + 1, 1);
            parts_grid.entries = calloc((size_t) parts_grid.size.x * parts_grid.size.y * parts_grid.size.z + 1, 1);
            parts_grid.covers = combine_covers(parents, voxes->length);
            parts = &parts_grid;
        }
        for (byte j = 0; j < voxes->length; j++) {
            entity vox = voxes->value[j];
            if (!zox_valid(vox)) {
                continue;
            }
            if (!zox_has(vox, NodeDepth)) {
                zox_loge("Combining Vox [%s] has no [NodeDepth]", zox_get_name(vox));
                continue;
            }
            if (!zox_has(vox, ChunkSize)) {
                zox_loge("Combining Vox [%s] has no [ChunkSize]", zox_get_name(vox));
                continue;
            }
            const byte is_over = over && (over->value[j] & combine_over);
            const byte flipped = over && (over->value[j] & combine_flipped);
            const MaskOctree* cloth_volume = is_over && zox_has(vox, MaskOctree) ? zox_get(vox, MaskOctree) : NULL;
            /*if (ndepth->value != zox_getv(vox, NodeDepth)) {
                zox_logw("We don't support adding different depths yet");
                continue;
            }*/
            // NOTE: Colors, we will need to make a lookup table for index placement
            byte3 vposition = positions->value[j];
            byte vox_depth = zox_getv(vox, NodeDepth);
            int3 vox_size = zox_getv(vox, ChunkSize);
            if (depths && depths->value[j] < vox_depth) {
                vox_size = get_vox_size_at_depth(vox_size, vox_depth, depths->value[j]);
                vox_depth = depths->value[j];
            }
            if (parts) {
                parts->masks[j] = cloth_volume;
                parts->origins[j] = byte3_to_int3(vposition);
                parts->depths[j] = vox_depth;
            }
            const VoxelNode* vox_octree = zox_get(vox, VoxelNode);
            // NOTE: For now lets assume same depth
            // add aoctree into voctree
            // account for depth difference
            // position, size for placement into new grid?
            // combine colors too
            // its height placed: its rows repeated (or skipped) to it, an arm generated longer (parts/sys/combine.c)
            // its width and depth too (clothes over a part of another build)
            int3 placed = (over && (over->value[j] & combine_fitted) ? vox_size :
                combine_over_size(world, combine_over_part(voxes, over, parents, j), vox_size));
            placed.y = heights && heights->value[j] ? heights->value[j] : vox_size.y;
            if (parts) {
                parts->sizes[j] = vox_size;
                parts->placed[j] = placed;
            }
            // each own cell's placed cells, each axis: x and z stretched across (combine_across), its rows repeated
            //  or skipped to its height (flipped: upside down)
            const int3 placed_own = int3_max_each(vox_size, int3_one);
            int low_x[placed_own.x], high_x[placed_own.x], low_y[placed_own.y], high_y[placed_own.y],
                low_z[placed_own.z], high_z[placed_own.z];
            int* lows[3] = { low_x, low_y, low_z };
            int* highs[3] = { high_x, high_y, high_z };
            const int places[3] = { placed.x, placed.y, placed.z };
            const int owns[3] = { vox_size.x, vox_size.y, vox_size.z };
            for (byte a = 0; a < 3; a++) {
                for (int o = 0; o < owns[a]; o++) {
                    lows[a][o] = INT_MAX;
                    highs[a][o] = 0;
                }
                for (int at = 0; at < places[a]; at++) {
                    int o = a == 1 ? at * owns[a] / places[a] : combine_across(at, owns[a], places[a]);
                    if (a == 1 && flipped) {
                        o = owns[a] - 1 - o;
                    }
                    lows[a][o] = at < lows[a][o] ? at : lows[a][o];
                    highs[a][o] = at + 1 > highs[a][o] ? at + 1 : highs[a][o];
                }
            }
            const combine_place place = {
                .parts = parts,
                .body = body,
                .body_length = body_length,
                .remap = remaps + j * 256,
                .entry = j,
                .is_over = is_over,
                .depth = vox_depth,
                .own = vox_size,
                .origin = byte3_to_int3(vposition),
                .low = { low_x, low_y, low_z },
                .high = { high_x, high_y, high_z },
                .size = &new_csize,
                .flesh_low = &flesh_low,
                .flesh_high = &flesh_high,
            };
            combine_place_node(&place, vox_octree, parts ? cloth_volume : NULL, 0, int3_zero);
            // zox_log(" + vox %i [%s] c[%i] at [%ix%ix%i] of s[%ix%ix%i]", j, zox_get_name(vox), acolors->length, vposition.x, vposition.y, vposition.z, vox_size.x, vox_size.y, vox_size.z);
        }
        if (parts) {
            combine_parts_resolve(parts, body, body_length);
        }
        zox_octree_locks_read_end(locks, locks_count);
        // mesh readers take the same lock
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        dispose_ColorRGBs(colors);
        *colors = palette;
        voctree->value = 0;
        collapse_VoxelNode(voctree);
        octree_from_grid(voctree, sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, ndepth->value, int3_zero, body,
            body_length, int3_add(new_csize, int3_one));
        if (parts) {
            bone_nodes->value = 0;
            collapse_BoneNode(bone_nodes);
            combine_parts_write(parts, body, body_length, bone_nodes, ndepth->value);
            free(parts->cells);
            free(parts->entries);
            free(parts->covers);
        }
        free(body);
        free(remaps);
        zox_octree_lock_end(write_lock);
        csize->value = new_csize;
        if (zox_has(e, FleshSize)) {
            zox_setv(e, FleshSize, flesh_high.x >= 0 ? int3_sub(flesh_high, flesh_low) : new_csize);
        }
        // NOTE: Vox data is always at max depth, its owners RenderDepth picks the mesh
        rdepth->value = ndepth->value;
        zox_add(e, VoxelNodeDirty);
        /*zox_log(" - colors [%i]", colors->length);
        zox_log(" - vdepth [%i] - grid max [%i]", ndepth->value, powers_of_two_byte[ndepth->value]);
        zox_log(" - csize [%ix%ix%i]", csize->value.x, csize->value.y, csize->value.z);
        zox_log(" - bscale [%f]", bscale->value);*/
    }
    zox_sys_on_end();
} zoxd_system(combine_vox_system);

        /*byte new_depth = 0;
        // float new_scale = 0;
        for (byte j = 0; j < voxes->length; j++) {
            entity vox = voxes->value[j];
            if (!zox_valid(vox)) {
                continue;
            }
            byte vdepth = zox_getv(vox, NodeDepth);
            if (vdepth > new_depth) {
                new_depth = vdepth;
            }
            if (vdepth == new_depth) {
                int3 vox_size = zox_getv(vox, ChunkSize);
                if (vox_size.x > new_csize.x) new_csize.x = vox_size.x;
                if (vox_size.y > new_csize.y) new_csize.y = vox_size.y;
                if (vox_size.z > new_csize.z) new_csize.z = vox_size.z;
            }
        }
        ndepth->value = new_depth;*/
