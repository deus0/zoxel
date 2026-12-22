// block pattern nodes (doc/plans/blocks.md): palette and voxel steps patterned blocks share (bricks; tiles, planks,
//  cobbles next), on the block convention of sys/block.c: its shades, its dark after them, the run's random state

// the palette's dark (after the shades) the vox's SecondaryColor: a mortar or crack colour of its own
static void block_node_dark(ecs* world, entity vox) {
    if (!zox_has(vox, SecondaryColor)) {
        return;
    }
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    const byte dark = block_vox_dark(world, vox);
    if (dark <= colors->length) {
        colors->value[dark - 1] = color_to_color_rgb(zox_getv(vox, SecondaryColor));
    }
}

// a cell's shade (its tone) from its place and the run's salt: one stone or brick lighter or darker than the next
static inline byte block_cell_shade(uint salt, int x, int y, int z, byte2 shades) {
    uint h = salt ^ (uint) x * 73856093u ^ (uint) y * 19349663u ^ (uint) z * 83492791u;
    noise_rand(&h);
    return shades.x + noise_rand(&h) % byte_max(1, shades.y - shades.x + 1);
}

// cells (grid: cells across each axis) a tone each, a voxel's shade near its cell's, a voxel's gap between them the
//  dark, every other row staggered half a cell, a cell's edge voxels chipped to the dark now and then (more on bigger
//  blocks)
static void block_node_cells(VoxelNode* voxels, byte depth, byte3 grid, byte2 shades, byte dark, uint* random) {
    const byte size = octree_size(depth);
    if (size == 1) {
        set_VoxelNode(voxels, depth, byte3_zero, dark);
        return;
    }
    const byte gap = 1;
    const byte w = byte_max(2, size / byte_max(1, grid.x));
    const byte h = byte_max(2, size / byte_max(1, grid.y));
    const byte d = byte_max(2, size / byte_max(1, grid.z));
    const byte chip_chance = byte_max(1, size / 8);   // percent
    const uint salt = noise_rand(random);
    byte3 p;
    for (p.y = 0; p.y < size; p.y++) {
        const byte row = p.y / (h + gap);
        const int stagger = row & 1 ? w / 2 + gap : 0;
        for (p.x = 0; p.x < size; p.x++) {
            const int x = (p.x + stagger) % (w + gap);
            const int cell_x = (p.x + stagger) / (w + gap);
            for (p.z = 0; p.z < size; p.z++) {
                const int z = p.z % (d + gap);
                const int cell_z = p.z / (d + gap);
                const byte in_cell = x < w && p.y % (h + gap) < h && z < d;
                byte voxel = dark;
                if (in_cell) {
                    const byte edge = x < 2 || x >= w - 2 || z < 1 || z >= d - 1;
                    const byte chip = noise_rand(random) % 100 < chip_chance && edge;
                    if (chip) {
                        voxel = dark;
                    } else {
                        const int v = block_cell_shade(salt, cell_x, row, cell_z, shades) + (int) (noise_rand(random) % 3) - 1;
                        voxel = v < shades.x ? shades.x : v > shades.y ? shades.y : v;
                    }
                }
                set_VoxelNode(voxels, depth, p, voxel);
            }
        }
    }
}

// the shades split in two (wood its rings below, its bark above): the lower half, the upper
static inline byte2 block_shades_lower(byte2 shades) {
    return (byte2) { shades.x, shades.y / 2 };
}

static inline byte2 block_shades_upper(byte2 shades) {
    return (byte2) { shades.y / 2 + 1, shades.y };
}

// rings about the y axis through the whole block: its shades (the lower half) brighter and darker by turns, a voxel's
//  shade nudged by its ring and a vertical grain
static void block_node_rings(ColorRGBs* colors, VoxelNode* voxels, byte depth, byte2 shades, uint* random) {
    for (byte k = shades.x; k < shades.y && k < colors->length; k++) {
        color_rgb_multiply_float(&colors->value[k], k % 2 == 0 ? 0.9f : 1.3f);
    }
    const byte size = octree_size(depth);
    const byte period = byte_max(2, size / 6);
    const byte range = byte_max(1, shades.y - shades.x + 1);
    const sbyte centre = size / 2;
    byte3 p;
    for (p.y = 0; p.y < size; p.y++) for (p.x = 0; p.x < size; p.x++) for (p.z = 0; p.z < size; p.z++) {
        const sbyte dx = (sbyte) p.x - centre, dz = (sbyte) p.z - centre;
        const byte ring = ((byte) (dx * dx + dz * dz) / period) & 1;
        byte v = shades.x + noise_rand(random) % range;
        if (ring) {
            v -= v > shades.x;
        } else {
            v += v < shades.y;
        }
        if ((p.y + noise_rand(random)) & 1) {
            v -= v > shades.x;
        }
        set_VoxelNode(voxels, depth, p, v);
    }
}

// a shell on the 4 sides (2 thick past 16 voxels): its shades (the upper half) darkened, streaked down the sides
static void block_node_band(ColorRGBs* colors, VoxelNode* voxels, byte depth, byte2 shades, uint* random) {
    for (byte k = shades.x; k < shades.y && k < colors->length; k++) {
        color_rgb_multiply_float(&colors->value[k], 0.6f);
    }
    const byte size = octree_size(depth);
    const byte thickness = size > 16 ? 2 : 1;
    const byte range = byte_max(1, shades.y - shades.x + 1);
    byte3 p;
    for (p.y = 0; p.y < size; p.y++) for (p.x = 0; p.x < size; p.x++) for (p.z = 0; p.z < size; p.z++) {
        if (p.x >= thickness && p.x < size - thickness && p.z >= thickness && p.z < size - thickness) {
            continue;
        }
        byte v = shades.x + noise_rand(random) % range;
        if ((p.y + noise_rand(random)) & 1) {
            v -= v > shades.x;
        }
        set_VoxelNode(voxels, depth, p, v);
    }
}

// the shades' upper half one hue (random), each shade within 20 of it, more saturated and brighter: flower petals
// the shades' upper half the hue of tint (the vox's SecondaryColor: its realm's petals), else a random one, each shade
//  within 15 of it, its lightness and chroma near the tint's (OKLCH): flower petals
static void block_node_hue(ColorRGBs* colors, byte2 shades, const color* tint, uint* random) {
    const float3 base = tint ? color_rgb_to_oklch(color_to_color_rgb(*tint)) : (float3) { 0.72f, 0.16f, noise_rand(random) % 360 };
    for (byte k = shades.x; k <= shades.y && k <= colors->length; k++) {
        const float3 lch = {
            base.x + ((noise_rand(random) % 101) / 100.0f - 0.5f) * 0.16f,
            base.y * (0.8f + (noise_rand(random) % 41) / 100.0f),
            hue_wrap(base.z + (float) (noise_rand(random) % 31) - 15) };
        colors->value[k - 1] = oklch_to_color_rgb(lch);
    }
}

static inline void block_set_inside(VoxelNode* voxels, byte depth, int x, int y, int z, byte voxel) {
    const int size = octree_size(depth);
    if (x >= 0 && y >= 0 && z >= 0 && x < size && y < size && z < size) {
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, voxel);
    }
}

// stems up from the bottom (a quarter to a whole block high, leaning now and then) in the lower shades, each its top
//  (a cross, a cluster, a ring or a bud) one upper shade, now and then withered (the dark); small blocks stalks only
static void block_node_stems(VoxelNode* voxels, byte depth, byte2 stem, byte2 top, byte dark, uint* random) {
    if (depth == 0) {
        set_VoxelNode(voxels, depth, byte3_zero, dark);
        return;
    }
    fill_octree(voxels, 0, depth);   // air (a regenerate's old stems gone)
    const byte size = octree_size(depth);
    const byte stalks_only = depth <= 2;
    const byte margin = stalks_only ? 0 : byte_max(1, size / 8);
    const int area = size * size;
    const int count = 1 + area / 64 + noise_rand(random) % (1 + area / 24);
    const byte stem_range = byte_max(1, stem.y - stem.x + 1), top_range = byte_max(1, top.y - top.x + 1);
    for (int i = 0; i < count; i++) {
        int x = margin + noise_rand(random) % byte_max(1, size - margin * 2);
        int z = margin + noise_rand(random) % byte_max(1, size - margin * 2);
        const int height = byte_max(1, size / 4) + noise_rand(random) % byte_max(1, size - size / 4);
        for (int y = 0; y < height; y++) {
            const byte shade = stem.x + noise_rand(random) % stem_range;
            if (y > 2 && noise_rand(random) % 8 == 0) {   // a lean: a step sideways, joined by its face
                block_set_inside(voxels, depth, x, y, z, shade);
                x += noise_rand(random) % 2 ? 1 : -1;
                x = x < 0 ? 1 : x >= size ? size - 2 : x;   // off the side: back the other way
            }
            block_set_inside(voxels, depth, x, y, z, shade);
        }
        const byte kind = stalks_only ? 3 : noise_rand(random) % 5;
        const byte petal = noise_rand(random) % 10 == 0 ? dark : top.x + noise_rand(random) % top_range;
        const int y = height;
        block_set_inside(voxels, depth, x, y, z, petal);
        if (kind <= 2) {            // a cross, a cluster (a cross, corners now and then, its middle raised), a disc
            block_set_inside(voxels, depth, x + 1, y, z, petal);
            block_set_inside(voxels, depth, x - 1, y, z, petal);
            block_set_inside(voxels, depth, x, y, z + 1, petal);
            block_set_inside(voxels, depth, x, y, z - 1, petal);
        }
        if (kind >= 1 && kind <= 2) {
            for (int dx = -1; dx <= 1; dx += 2) for (int dz = -1; dz <= 1; dz += 2) {
                if (kind == 2 || noise_rand(random) % 2) {
                    block_set_inside(voxels, depth, x + dx, y, z + dz, petal);
                }
            }
        }
        if (kind == 1) {
            block_set_inside(voxels, depth, x, y + 1, z, petal);
        }                           // kinds 3 and 4: a bud, its one voxel
    }
}

// its palette, even shades of the vox's Color, the gaps', its SecondaryColor's and TertiaryColor's, then each voxel in its NodeMotif's pattern
static void block_node_motif(ecs* world, ModelRun* run, entity node, entity vox, VoxelNode* voxels, byte depth, uint* random) {
    const BlockMotif* m = &zox_get(node, NodeMotif)->value;
    const color_rgb fill = color_to_color_rgb(zox_getv(vox, Color));
    const color_rgb second = zox_has(vox, SecondaryColor) ? color_to_color_rgb(zox_getv(vox, SecondaryColor)) : fill;
    const color_rgb third = zox_has(vox, TertiaryColor) ? color_to_color_rgb(zox_getv(vox, TertiaryColor)) : second;
    ColorRGBs* colors = block_node_palette(world, run, vox);
    const byte first = colors->length;
    for (byte i = 0; i < motif_shades; i++) {
        add_to_ColorRGBs(colors, block_shade(fill, 1 + m->contrast / 100.0f * (i * 2.0f / (motif_shades - 1) - 1)));
    }
    add_to_ColorRGBs(colors, block_shade(fill, m->dark / 100.0f));
    for (byte i = 0; i < motif_accents * 2; i++) {
        add_to_ColorRGBs(colors, block_shade(i < motif_accents ? second : third, 0.8f + 0.2f * (i % motif_accents)));
    }
    block_shades_glow(world, node, vox, first + motif_gap + motif_accents, motif_accents);
    model_run_range(run, (byte2) { first + 1, first + motif_shades });
    model_run_dark(run, first + motif_gap);
    const byte length = octree_size(depth);
    const float u = 16.0f / length;
    const uint salt = noise_rand(random);
    byte3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const float3 at = { (p.x + 0.5f) * u, (p.y + 0.5f) * u, (p.z + 0.5f) * u };
        set_VoxelNode(voxels, depth, p, first + motif_voxel(m, at, salt, random));
    }
}

byte block_pattern_node(ecs* world, entity node) {
    return zox_has(node, ModelDarkNode) || zox_has(node, ModelCellsNode) || zox_has(node, ModelMotifNode) || zox_has(node, ModelRingsNode) ||
        zox_has(node, ModelBandNode) || zox_has(node, ModelHueNode) || zox_has(node, ModelStemsNode);
}

// a block pattern node's step on its run's vox (sys/block.c's)
void model_block_pattern_step(ecs* world, ModelRun* run, entity node, entity vox) {
    if (!zox_has(vox, VoxelNode) || !zox_has(vox, ColorRGBs)) {
        zox_loge("[block_pattern] model [%s] has no vox", zox_getn(vox));
        return;
    }
    if (zox_has(node, ModelDarkNode)) {
        block_node_dark(world, vox);
        return;
    }
    uint random = block_node_random(world, run, vox);
    VoxelNode* voxels = zox_getm(vox, VoxelNode);
    const byte depth = zox_getv(vox, NodeDepth);
    const byte2 shades = block_vox_shades(world, vox);
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    if (zox_has(node, ModelCellsNode)) {
        const byte3 grid = zox_has(node, CellGrid) ? zox_getv(node, CellGrid) : (byte3) { 4, 8, 4 };
        block_node_cells(voxels, depth, grid, shades, block_vox_dark(world, vox), &random);
    } else if (zox_has(node, ModelMotifNode)) {
        block_node_motif(world, run, node, vox, voxels, depth, &random);
    } else if (zox_has(node, ModelHueNode)) {
        const byte tinted = zox_has(vox, SecondaryColor);  // its own, set where it's spawned (a realm's petals)
        const color tint = tinted ? zox_getv(vox, SecondaryColor) : color_white;
        block_node_hue(zox_getm(vox, ColorRGBs), block_shades_upper(shades), tinted ? &tint : NULL, &random);
    } else if (zox_has(node, ModelStemsNode)) {
        block_node_stems(voxels, depth, block_shades_lower(shades), block_shades_upper(shades),
            block_vox_dark(world, vox), &random);
    } else if (zox_has(node, ModelRingsNode)) {
        block_node_rings(zox_getm(vox, ColorRGBs), voxels, depth, block_shades_lower(shades), &random);
    } else {
        block_node_band(zox_getm(vox, ColorRGBs), voxels, depth, block_shades_upper(shades), &random);
    }
    zox_octree_lock_end(write_lock);
    run->seed = random;
}
