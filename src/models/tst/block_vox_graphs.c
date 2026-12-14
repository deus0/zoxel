// tst: block_vox_graphs, each block kind's vox from its node graph (models/ins/block_graphs.c, doc/plans/block_vox_nodes.md)
//  - each case: a vox of its kind (set_block_vox_graph), its settings its own components (colour, seed, range, regions)
//  - it has voxels, another of the same seed is the same voxel for voxel (its nodes draw from their process's random
//    state, not the thread's), and one of another seed differs (but furniture: its boxes the same)
//  - its look checked if it has one: road's cobbles, flowers and rubble on the ground, a lamp's glowing glass, an ore's veins (a
//    legendary one's more than a common one's, the same seed)
//  - blended (a grass block): a grass band 5 to 10 deep over soil in every column (inside the edges' outline), a seam
//    of the grass's dark between
//  - furniture (bed, door, lamp, chest, stairs) at the game's depths (a block 32 voxels); stairs two square steps: its
//    front half (+z) solid to half height, its back half to its top
//  - writes block_voxes.bmp: a row a case, its front and top, then another seed's (air black)
//  - run: bash bsh/tst.sh block_vox_graphs
#define zox_tst_block_vox_cases 19
#define zox_tst_block_vox_ore_case 15    // common, then legendary
#define zox_tst_block_vox_blended 14
entity zox_tst_block_vox_new[zox_tst_block_vox_cases], zox_tst_block_vox_again[zox_tst_block_vox_cases],
    zox_tst_block_vox_other[zox_tst_block_vox_cases];

typedef struct {
    const char* name;
    entity* graph;
    color fill;
    lint seed;
    float range;
    byte regions;
    color secondary;    // SecondaryColor if its alpha isn't 0 (bricks' mortar)
    byte depth;         // furniture: its depth (the game's, block_depth_limits.y 5 and up)
    byte (*look)(ecs* world, entity vox);   // its vox checked by this
    byte rarity;        // its vox's rarity tag, its level + 1 (an ore's), 0 none
} zox_tst_block_vox_case;

// an ore's voxels: of its ore colour (SecondaryColor, vivid: saturated, over grey stone)
static int zox_tst_block_vox_ore_voxels(ecs* world, entity vox, int* solid) {
    const byte depth = zox_getv(vox, NodeDepth), length = octree_size(depth);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    int ore = 0;
    *solid = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte v = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
        if (v && v <= colors->length) {
            (*solid)++;
            ore += color_rgb_to_saturation(colors->value[v - 1]) > 40;
        }
    }
    return ore;
}

// an ore: veins of its colour through the stone, a few percent to a third of it
byte zox_tst_block_vox_ore(ecs* world, entity vox) {
    int solid;
    const int ore = zox_tst_block_vox_ore_voxels(world, vox, &solid);
    zox_log("[tst] [metric] block_vox_graphs [ore] rarity [%i] [%i] of [%i] voxels ore", rarity_level(world, vox), ore,
        solid);
    return ore * 100 >= solid && ore * 3 <= solid;
}

// road: cobbles, every voxel solid, its top's dark (mortar, what shows of it) a few to 40% of the face
byte zox_tst_block_vox_road(ecs* world, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth), length = octree_size(depth);
    const byte dark = zox_getv(vox, VoxUniqueColors) + 1;
    int solid = 0, mortar = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte v = getv_VoxelNode(zox_get(vox, VoxelNode), depth, (byte3) { x, y, z });
        solid += v != 0;
        mortar += v == dark && y == length - 1;
    }
    const int face = length * length;
    zox_log("[tst] [metric] block_vox_graphs [road] [%i] solid, [%i] of [%i] mortar on top", solid, mortar, face);
    return solid == length * length * length && mortar * 20 >= face && mortar * 5 <= face * 2;
}

// flowers, rubble: on the ground (voxels in the bottom layer), mostly air, no voxel floating (one below it or beside it)
byte zox_tst_block_vox_flowers(ecs* world, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth), length = octree_size(depth);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    int solid = 0, ground = 0, floating = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        if (!getv_VoxelNode(voxels, depth, (byte3) { x, y, z })) {
            continue;
        }
        solid++;
        ground += y == 0;
        byte held = y == 0;
        const int3 sides[5] = { { 0, -1, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        for (int d = 0; d < 5 && !held; d++) {
            const int3 n = { x + sides[d].x, y + sides[d].y, z + sides[d].z };
            held = n.x >= 0 && n.y >= 0 && n.z >= 0 && n.x < length && n.y < length && n.z < length &&
                getv_VoxelNode(voxels, depth, (byte3) { n.x, n.y, n.z });
        }
        floating += !held;
    }
    zox_log("[tst] [metric] block_vox_graphs [flowers] [%i] solid, [%i] on the ground, [%i] floating", solid, ground,
        floating);
    return ground > 0 && solid * 3 < length * length * length && floating == 0;
}

// a lamp: its glass glows (ColorGlows)
byte zox_tst_block_vox_lamp(ecs* world, entity vox) {
    const ColorGlows* glows = zox_get(vox, ColorGlows);
    int lit = 0;
    for (int i = 0; i < glows->length; i++) {
        lit += glows->value[i] != 0;
    }
    zox_log("[tst] [metric] block_vox_graphs [lamp] [%i] of [%i] colours glow", lit, glows->length);
    return lit > 0;
}

// stairs: two square steps, its front half (+z) solid to half height and air over, its back half solid to its top
byte zox_tst_block_vox_stairs(ecs* world, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth), length = octree_size(depth);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    int wrong = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte solid = getv_VoxelNode(voxels, depth, (byte3) { x, y, z }) != 0;
        wrong += solid != (z < length / 2 || y < length / 2);
    }
    zox_log("[tst] [metric] block_vox_graphs [stairs] [%i] voxels not two square steps", wrong);
    return !wrong;
}

const zox_tst_block_vox_case zox_tst_block_vox_cases_data[zox_tst_block_vox_cases] = {
    { "dirt", &block_graph_soil, { 120, 80, 50, 255 }, 1234, 0.34f, 0 },
    { "stone", &block_graph_stone, { 110, 110, 120, 255 }, 0, 0.15f, 80 },
    { "leaves", &block_graph_leaves, { 40, 140, 50, 255 }, 777, 0.34f, 16 },
    { "noisey", &block_graph_noisey, { 90, 70, 60, 255 }, 4242, 0.3f, 0 },
    { "sand", &block_graph_sand, { 200, 180, 120, 255 }, 99, 0.34f, 0 },
    { "bricks", &block_graph_bricks, { 140, 60, 50, 255 }, 31, 0.2f, 0, { 20, 15, 25, 255 } },
    { "wood", &block_graph_wood, { 120, 80, 40, 255 }, 55, 0.34f, 0 },
    { "road", &block_graph_road, { 110, 105, 100, 255 }, 71, 0.24f, 0, { 0 }, 0, zox_tst_block_vox_road },
    { "flowers", &block_graph_flowers, { 60, 150, 50, 255 }, 13, 0.34f, 0, { 0 }, 0, zox_tst_block_vox_flowers },
    { "rubble", &block_graph_debris, { 120, 100, 80, 255 }, 31, 0.34f, 0, { 0 }, 0, zox_tst_block_vox_flowers },
    { "bed", &block_graph_bed, { 140, 90, 50, 255 }, 666, 0, 0, { 0 }, 6 },
    { "door", &block_graph_door, { 120, 80, 45, 255 }, 667, 0, 0, { 0 }, 6 },
    { "street lamp", &block_graph_lamp, { 70, 65, 60, 255 }, 668, 0, 0, { 0 }, 7, zox_tst_block_vox_lamp },
    { "chest", &block_graph_chest, { 110, 75, 45, 255 }, 669, 0, 0, { 0 }, 5 },
    { "blended", &block_graph_blended, { 60, 150, 50, 255 }, 0, 0.2f, 0, { 120, 80, 50, 255 } },
    { "ore", &block_graph_ore, { 110, 110, 120, 255 }, 4321, 0.15f, 80, { 60, 200, 220, 255 }, 0, zox_tst_block_vox_ore, 1 },
    { "ore legendary", &block_graph_ore, { 110, 110, 120, 255 }, 4321, 0.15f, 80, { 60, 200, 220, 255 }, 0,
        zox_tst_block_vox_ore, 5 },
    { "grass", &block_graph_rubble, { 60, 150, 50, 255 }, 31, 0.34f, 0 },
    { "stairs", &block_graph_stairs, { 120, 80, 45, 255 }, 670, 0, 0, { 0 }, 5, zox_tst_block_vox_stairs },
};

// a case's settings on a vox (its own components), then its graph run on it (the block_views tool's too)
void zox_tst_block_vox_set(ecs* world, entity e, const zox_tst_block_vox_case* c, lint seed) {
    zox_setv(e, Seed, seed);
    zox_setv(e, VoxUniqueColors, 8);
    zox_setv(e, VoxColorRange, c->range);
    zox_setv(e, VRegions, c->regions);
    if (c->secondary.a) {
        zox_setv(e, SecondaryColor, c->secondary);
    }
    zox_setv(e, RubbleHeight, 15);
    zox_setv(e, RubbleCount, 40);
    if (c->rarity) {
        zox_add_id(e, rarity_tag(c->rarity - 1));
    }
    set_block_vox_graph(world, e, *c->graph);
}

static entity zox_tst_block_vox_spawn(ecs* world, const zox_tst_block_vox_case* c, lint seed) {
    const entity e = spawn_vox_generated_invisible(world, prefab_vox_generated, c->fill);
    zox_add(e, BakeModel);
    if (c->depth) {
        zox_setv(e, NodeDepth, c->depth);
        zox_setv(e, ChunkSize, int3_single(octree_size(c->depth)));    // as spawn_vox_lods
    }
    zox_tst_block_vox_set(world, e, c, seed);
    return e;
}

byte zox_tst_block_vox_graphs_ready(ecs* world) {
    if (!zox_tst_block_vox_new[0]) {
        for (int i = 0; i < zox_tst_block_vox_cases; i++) {
            const zox_tst_block_vox_case* c = &zox_tst_block_vox_cases_data[i];
            zox_tst_block_vox_new[i] = zox_tst_block_vox_spawn(world, c, c->seed);
            zox_tst_block_vox_again[i] = zox_tst_block_vox_spawn(world, c, c->seed);
            zox_tst_block_vox_other[i] = zox_tst_block_vox_spawn(world, c, c->seed + 1);
        }
        return 0;
    }
    zox_tst_waiting = "the block voxes to generate";
    for (int i = 0; i < zox_tst_block_vox_cases; i++) {
        if (zox_has(zox_tst_block_vox_new[i], Generating) || zox_has(zox_tst_block_vox_again[i], Generating) ||
                zox_has(zox_tst_block_vox_other[i], Generating)) {
            return 0;
        }
    }
    return 1;
}

// a voxel's colour, black for air or a voxel past the palette
static inline color_rgb zox_tst_block_vox_color(const ColorRGBs* colors, byte voxel) {
    return voxel && voxel <= colors->length ? colors->value[voxel - 1] : (color_rgb) { 0 };
}

// how many voxels of b differ from a's: air or not, or their colour
static int zox_tst_block_vox_diff(ecs* world, entity a, entity b, int* solid) {
    const byte depth = zox_getv(a, NodeDepth);
    const int length = octree_size(depth);
    const VoxelNode* voxels_a = zox_get(a, VoxelNode);
    const VoxelNode* voxels_b = zox_get(b, VoxelNode);
    const ColorRGBs* colors_a = zox_get(a, ColorRGBs);
    const ColorRGBs* colors_b = zox_get(b, ColorRGBs);
    int diff = 0;
    *solid = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte va = getv_VoxelNode(voxels_a, depth, (byte3) { x, y, z });
        const byte vb = getv_VoxelNode(voxels_b, depth, (byte3) { x, y, z });
        const color_rgb ca = zox_tst_block_vox_color(colors_a, va), cb = zox_tst_block_vox_color(colors_b, vb);
        *solid += va != 0;
        diff += (!va != !vb) || ca.r != cb.r || ca.g != cb.g || ca.b != cb.b;
    }
    return diff;
}

// how many voxels are past its palette (no colour of its own: drawn as some other's)
static int zox_tst_block_vox_unpainted(ecs* world, entity vox) {
    const byte depth = zox_getv(vox, NodeDepth);
    const int length = octree_size(depth);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    const int colors = zox_get(vox, ColorRGBs)->length;
    int past = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        past += getv_VoxelNode(voxels, depth, (byte3) { x, y, z }) > colors;
    }
    return past;
}

// a grass block's voxels: how many are grass (nearer its Color than its soil), and of the columns inside its edges
//  how many have grass on top and soil at the bottom; how many are the seam's dark (darker than either)
static int zox_tst_block_vox_grass(ecs* world, entity vox, int* layered, int* seam) {
    const byte depth = zox_getv(vox, NodeDepth);
    const int length = octree_size(depth);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    const color_rgb grass = color_to_color_rgb(zox_getv(vox, Color)), soil = color_to_color_rgb(zox_getv(vox, SecondaryColor));
    int count = 0;
    *layered = *seam = 0;
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        byte top = 0, bottom = 0;
        for (int y = 0; y < length; y++) {
            const color_rgb c = zox_tst_block_vox_color(colors, getv_VoxelNode(voxels, depth, (byte3) { x, y, z }));
            const int to_grass = abs(c.r * grass.g - c.g * grass.r), to_soil = abs(c.r * soil.g - c.g * soil.r);
            const byte is_grass = to_grass < to_soil;
            count += is_grass;
            *seam += is_grass && c.g < grass.g * (1 - zox_getv(vox, VoxColorRange)) * 0.9f;
            top = y == length - 1 ? is_grass : top;
            bottom = y == 0 ? !is_grass : bottom;
        }
        *layered += x && z && x < length - 1 && z < length - 1 && top && bottom;
    }
    return count;
}

// a vox's front (the first solid along z) or top (along -y) at a picture's spot, scale pixels a voxel
static void zox_tst_block_vox_draw(ecs* world, entity vox, byte top, byte* rgb, int2 size, int2 at, int scale) {
    const byte depth = zox_getv(vox, NodeDepth), length = octree_size(depth);
    const VoxelNode* voxels = zox_get(vox, VoxelNode);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    for (int u = 0; u < length; u++) for (int w = 0; w < length; w++) {
        color_rgb c = { 0 };
        for (int k = 0; k < length; k++) {
            const byte3 p = top ? (byte3) { u, length - 1 - k, w } : (byte3) { u, length - 1 - w, k };
            const byte v = getv_VoxelNode(voxels, depth, p);
            if (v) {
                c = zox_tst_block_vox_color(colors, v);
                break;
            }
        }
        for (int py = 0; py < scale; py++) for (int px = 0; px < scale; px++) {
            const int x = at.x + u * scale + px, y = at.y + w * scale + py;
            byte* pixel = &rgb[((size_t) y * size.x + x) * 3];
            pixel[0] = c.r; pixel[1] = c.g; pixel[2] = c.b;
        }
    }
}

// block_voxes.bmp: a row a case, its front and top then another seed's, a gap between
static void zox_tst_block_vox_picture(ecs* world) {
    const int length = octree_size(zox_getv(zox_tst_block_vox_new[0], NodeDepth)), scale = 8, cell = length * scale + 8;
    const int2 size = { cell * 4, cell * zox_tst_block_vox_cases };
    byte* rgb = calloc((size_t) size.x * size.y, 3);
    memset(rgb, 40, (size_t) size.x * size.y * 3);
    for (int i = 0; i < zox_tst_block_vox_cases; i++) {
        const entity voxes[2] = { zox_tst_block_vox_new[i], zox_tst_block_vox_other[i] };
        for (int j = 0; j < 4; j++) {
            if (octree_size(zox_getv(voxes[j / 2], NodeDepth)) == length) {    // furniture's bigger cubes left out
                zox_tst_block_vox_draw(world, voxes[j / 2], j % 2, rgb, size, (int2) { j * cell + 4, i * cell + 4 }, scale);
            }
        }
    }
    zox_save_bmp(zox_tst_path("block_voxes.bmp"), rgb, size);
    free(rgb);
}

void zox_tst_block_vox_graphs_check(ecs* world) {
    zox_tst_block_vox_picture(world);
    const int inside = (octree_size(block_depth) - 2) * (octree_size(block_depth) - 2);
    int layered, seam;
    const int grass_new = zox_tst_block_vox_grass(world, zox_tst_block_vox_new[zox_tst_block_vox_blended], &layered, &seam);
    zox_log("[tst] [metric] block_vox_graphs [blended] grass voxels [%i], layered columns [%i] of [%i], seam [%i]",
        grass_new, layered, inside, seam);
    zox_tst_check(grass_new >= 5 * 256 && grass_new <= 11 * 256, "[blended] [%i] grass voxels, not a band 5 to 10 deep", grass_new);
    zox_tst_check(layered == inside, "[blended] [%i] of [%i] columns aren't grass over soil", inside - layered, inside);
    zox_tst_check(seam > 0, "[blended] has no dark seam between grass and soil");
    for (int i = 0; i < zox_tst_block_vox_cases; i++) {
        const zox_tst_block_vox_case* c = &zox_tst_block_vox_cases_data[i];
        int solid, other_solid;
        const int same = zox_tst_block_vox_diff(world, zox_tst_block_vox_new[i], zox_tst_block_vox_again[i], &solid);
        const int other = zox_tst_block_vox_diff(world, zox_tst_block_vox_new[i], zox_tst_block_vox_other[i], &other_solid);
        zox_log("[tst] [metric] block_vox_graphs [%s] [%i] solid voxels, [%i] differ from its seed's, [%i] from another's",
            c->name, solid, same, other);
        zox_tst_check(solid > 0, "[%s] its vox has no voxels", c->name);
        zox_tst_check(same == 0, "[%s] [%i] voxels differ from another of the same seed", c->name, same);
        zox_tst_check(c->depth || other > 0, "[%s] another seed's vox is the same", c->name);
        const int unpainted = zox_tst_block_vox_unpainted(world, zox_tst_block_vox_new[i]);
        zox_tst_check(!unpainted, "[%s] [%i] voxels past its palette", c->name, unpainted);
        if (c->look) {
            zox_tst_check(c->look(world, zox_tst_block_vox_new[i]), "[%s] its vox doesn't look as it should (its metric above)",
                c->name);
        }
    }
    // a rarer ore has more of it: the same seed, legendary over common
    int solid;
    const int common = zox_tst_block_vox_ore_voxels(world, zox_tst_block_vox_new[zox_tst_block_vox_ore_case], &solid);
    const int legendary = zox_tst_block_vox_ore_voxels(world, zox_tst_block_vox_new[zox_tst_block_vox_ore_case + 1], &solid);
    zox_tst_check(legendary > common, "a legendary ore has [%i] ore voxels, no more than a common one's [%i]", legendary, common);
}
