// tst: block_motif, solid blocks on motifs (gen/motifs.c, ins/block_motif.c)
//  - each motif, two models of a seed: a solid cube in its palette, both the same voxels; no two motifs the same
//  - its shape shows on all 6 sides: 3 colours or more on each, none mostly gap (a side lying on a gap was all dark)
//  - a side read back as patches between its gaps: columns tall, slabs and flakes wide, cobbles and tiles about even
//  - its second and third colours show, its first still most of it; the three hues apart
//  - a kind's blocks each take another motif until all are used
//  - a graph is its model's: as many graphs as before once the models' owner is deleted (a realm made twice)
//  - run: bash bsh/tst.sh block_motif
static entity zox_tst_motif_owner = 0;
static entity zox_tst_motif_models[motif_end][2];
static int zox_tst_motif_graphs = 0;    // the graphs before them
static color zox_tst_motif_fill;        // their realm's soil

// a side's colours, and its percent of gap; its edges (the outline) left out
static int zox_tst_motif_side(ecs* world, entity model, byte side, int* gap) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth), in = 2, wide = length - in * 2;
    byte seen[256] = { 0 };
    int colors = 0, gaps = 0;
    for (int a = in; a < length - in; a++) for (int b = in; b < length - in; b++) {
        const byte end = side & 1 ? length - 1 : 0;
        const byte3 p = side < 2 ? (byte3) { end, a, b } : side < 4 ? (byte3) { a, end, b } : (byte3) { a, b, end };
        const byte v = getv_VoxelNode(zox_get(model, VoxelNode), depth, p);
        colors += !seen[v];
        seen[v] = 1;
        gaps += v == motif_gap;
    }
    *gap = gaps * 100 / (wide * wide);
    return colors;
}

// a side (x's low one) read back as its patches, what's joined between its gaps: how many, and how wide and tall they
//  are on average, by their voxels' boxes, specks of under 4 voxels left out
static int zox_tst_motif_patches(ecs* world, entity model, float2* average) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth), in = 1;
    byte done[64][64] = { 0 };
    short stack[64 * 64];
    int patches = 0;
    *average = float2_zero;
    for (int y = in; y < length - in; y++) for (int z = in; z < length - in; z++) {
        int2 low = { z, y }, high = low;
        int count = 0, voxels = 0;
        stack[count++] = y * 64 + z;
        while (count) {
            const int at = stack[--count], v = at / 64, u = at % 64;
            if (done[v][u] || getv_VoxelNode(zox_get(model, VoxelNode), depth, (byte3) { 0, v, u }) == motif_gap) {
                continue;
            }
            done[v][u] = 1;
            voxels++;
            low = (int2) { int_min(low.x, u), int_min(low.y, v) };
            high = (int2) { int_max(high.x, u), int_max(high.y, v) };
            const int2 next[4] = { { u + 1, v }, { u - 1, v }, { u, v + 1 }, { u, v - 1 } };
            for (byte i = 0; i < 4; i++) {
                if (next[i].x >= in && next[i].y >= in && next[i].x < length - in && next[i].y < length - in &&
                    !done[next[i].y][next[i].x] && count < 64 * 64 - 1) {
                    stack[count++] = next[i].y * 64 + next[i].x;
                }
            }
        }
        if (voxels >= 4) {
            patches++;
            average->x += high.x - low.x + 1;
            average->y += high.y - low.y + 1;
        }
    }
    average->x /= int_max(1, patches);
    average->y /= int_max(1, patches);
    return patches;
}

// percent of its outside in its second and third colours (its palette's last)
static int2 zox_tst_motif_colored(ecs* world, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    int2 colored = int2_zero;
    int all = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        if (x && y && z && x < length - 1 && y < length - 1 && z < length - 1) {
            continue;
        }
        const byte v = getv_VoxelNode(zox_get(model, VoxelNode), depth, (byte3) { x, y, z });
        all++;
        colored.x += v > motif_gap && v <= motif_gap + motif_accents;
        colored.y += v > motif_gap + motif_accents && v <= motif_gap + motif_accents * 2;
    }
    return (int2) { colored.x * 100 / all, colored.y * 100 / all };
}

static void zox_tst_motifs_check(ecs* world) {
    // a patch's width over its height, those whose gaps part their features
    const float2 shapes[motif_end] = { [motif_cobbles] = { 0.6f, 1.6f }, [motif_columns] = { 0, 0.7f }, [motif_slabs] = { 1.4f, 9 },
        [motif_flakes] = { 1.6f, 99 }, [motif_mosaic] = { 0.7f, 1.4f } };
    for (int i = 0; i < motif_end; i++) {
        const entity model = zox_tst_motif_models[i][0];
        int solid, other;
        const int differ = zox_tst_block_vox_diff(world, model, zox_tst_motif_models[i][1], &solid);
        const int length = octree_size(zox_getv(model, NodeDepth)), volume = length * length * length;
        zox_tst_check(solid == volume, "motif [%i] has [%i] solid voxels", i, solid);
        zox_tst_check(!zox_tst_block_vox_unpainted(world, model), "motif [%i] has voxels past its palette", i);
        zox_tst_check(!differ, "motif [%i] differs in [%i] voxels from itself", i, differ);
        int least = 100, most = 0;
        for (byte side = 0; side < 6; side++) {
            int gap;
            least = int_min(least, zox_tst_motif_side(world, model, side, &gap));
            most = int_max(most, gap);
        }
        zox_log("[tst] [metric] block_motif [%i] its plainest side [%i] colours, its darkest [%i] percent gap", i, least, most);
        zox_tst_check(least >= 3 && most < 55, "motif [%i] has a side of [%i] colours, one [%i] percent gap", i, least, most);
        float2 patch;
        const int patches = zox_tst_motif_patches(world, model, &patch);
        const float shape = patch.x / float_max(1, patch.y);
        zox_log("[tst] [metric] block_motif [%i] read back: [%i] patches, [%.1f] wide and [%.1f] tall", i, patches, patch.x, patch.y);
        zox_tst_check(!shapes[i].y || (patches >= 4 && shape >= shapes[i].x && shape <= shapes[i].y),
            "motif [%i] reads as [%i] patches [%.1f] times as wide as tall, not [%.1f] to [%.1f]", i, patches, shape, shapes[i].x, shapes[i].y);
        const int2 colored = zox_tst_motif_colored(world, model);
        zox_log("[tst] [metric] block_motif [%i] its second colour [%i] percent, its third [%i]", i, colored.x, colored.y);
        zox_tst_check(colored.x >= 4 && colored.x + colored.y <= 60, "motif [%i] is [%i] and [%i] percent its other colours, its first not most",
            i, colored.x, colored.y);
        const float3 first = color_rgb_to_oklch(color_to_color_rgb(zox_getv(model, Color)));
        const float3 second = color_rgb_to_oklch(color_to_color_rgb(zox_getv(model, SecondaryColor)));
        const float3 third = color_rgb_to_oklch(color_to_color_rgb(zox_getv(model, TertiaryColor)));
        zox_tst_check(hues_apart(first.z, second.z) > 60 && hues_apart(first.z, third.z) > 60 && hues_apart(second.z, third.z) > 30,
            "motif [%i]'s hues [%.0f] [%.0f] [%.0f] aren't apart", i, first.z, second.z, third.z);
        for (int j = 0; j < i; j++) {
            const int shared = volume - zox_tst_block_vox_diff(world, model, zox_tst_motif_models[j][0], &other);
            zox_tst_check(shared < volume * 3 / 4, "motifs [%i] and [%i] share [%i] of [%i] voxels", i, j, shared, volume);
        }
    }
    const BlockMotifs kind = { { motif_web, motif_spots, motif_weave, motif_slabs }, 4 };
    for (int seed = 0; seed < 5; seed++) {
        int taken = 0;
        for (int i = 0; i < 4; i++) {
            taken |= 1 << block_motif_turn(&kind, seed, i);
        }
        zox_tst_check(taken == (1 << motif_web | 1 << motif_spots | 1 << motif_weave | 1 << motif_slabs),
            "seed [%i]'s four blocks don't take a motif each", seed);
    }
}

// each motif at its largest, a small share: seeds none of whose features take the second colour
static int zox_tst_motif_plain_seeds() {
    int plain = 0;
    for (int i = 0; i < motif_end * 20; i++) {
        const BlockMotif motif = { i % motif_end, 130, 50, 74, 20, 12, 0, 5, 1 };
        uint random = seed_of(i, "motifs", 0);
        const uint salt = noise_rand(&random);
        int colored = 0;
        for (int v = 0; v < 16 * 16 * 16; v++) {
            const float3 p = { v % 16 + 0.5f, v / 16 % 16 + 0.5f, v / 256 + 0.5f };
            colored += motif_voxel(&motif, p, salt, &random) > motif_gap;
        }
        if (!colored) {
            zox_log("[tst] [metric] block_motif [%i] of seed [%i] shows no second colour", motif.motif, i);
            plain++;
        }
    }
    return plain;
}

byte zox_tst_block_motif_ready(ecs* world) {
    if (!zox_tst_motif_owner) {
        zox_tst_motif_graphs = zox_count_types(ModelGraph);
        zox_tst_motif_owner = zox_new();
        spawn_color_theme(world, zox_tst_motif_owner, 3);
        zox_tst_motif_fill = find_color(world, zox_tst_motif_owner, zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorMuted), color_white);
        for (int i = 0; i < motif_end * 2; i++) {
            zox_tst_motif_models[i / 2][i % 2] = spawn_model_motif(world, "motif", zox_tst_motif_owner, seed_of(i / 2, "motif", 0),
                zox_tst_motif_fill, (BlockMotif) { i / 2, 100, 60, 45, 30, 20, 10, 5, 1 }, 80);
        }
        return 0;
    }
    if (!zox_valid(zox_tst_motif_owner)) {
        zox_tst_waiting = "the motifs' graphs gone with their owner";
        return zox_count_types(ModelGraph) == zox_tst_motif_graphs;
    }
    zox_tst_waiting = "the blocks to generate";
    for (int i = 0; i < motif_end * 2; i++) {
        if (zox_has(zox_tst_motif_models[i / 2][i % 2], Generating)) {
            return 0;
        }
    }
    zox_tst_motifs_check(world);
    zox_delete(zox_tst_motif_owner);
    return 0;
}

void zox_tst_block_motif_check(ecs* world) {
    const int plain = zox_tst_motif_plain_seeds();
    zox_tst_check(!plain, "[%i] of [%i] blocks show no second colour", plain, motif_end * 20);
    zox_tst_check(zox_count_types(ModelGraph) == zox_tst_motif_graphs, "graphs left by a deleted owner");
}
