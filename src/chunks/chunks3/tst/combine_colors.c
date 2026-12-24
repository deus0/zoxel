// tst: combine_colors, two voxes combined into a body: its palette is theirs, each of its voxels its own colour
//  - 200 reds beside 200 greens, more than a palette's 255: the closest merge to 255, every voxel is still there and no
//    more than 4 from the colour it was
//  - 3 colours beside 3 with one shared: the 5 in their order, none merged
//  - run: bash bsh/tst.sh combine_colors
#define combine_colors_depth 3
#define combine_colors_length 8

// where a voxel of its row is
static inline byte3 zox_tst_combine_colors_at(int i) {
    return (byte3) { i / (combine_colors_length * combine_colors_length), i / combine_colors_length % combine_colors_length,
        i % combine_colors_length };
}

// a vox of this many voxels in a row, each another colour: its red or its green from start up
static entity zox_tst_combine_colors_vox(ecs* world, int count, byte start, byte is_green) {
    const entity e = zox_new();
    zox_setv(e, NodeDepth, combine_colors_depth);
    zox_setv(e, ChunkSize, int3_single(combine_colors_length));
    zox_add(e, ColorRGBs);
    zox_add(e, VoxelNode);
    ColorRGBs* colors = zox_getm(e, ColorRGBs);
    resize_ColorRGBs(colors, count);
    VoxelNode* node = zox_getm(e, VoxelNode);
    for (int i = 0; i < count; i++) {
        const byte value = start + i;
        colors->value[i] = (color_rgb) { is_green ? 0 : value, is_green ? value : 0, 0 };
        set_VoxelNode(node, combine_colors_depth, zox_tst_combine_colors_at(i), i + 1);
    }
    return e;
}

// the two side by side in a body, combined
static entity zox_tst_combine_colors_body(ecs* world, entity a, entity b) {
    const entity e = zox_new();
    zox_add(e, Chunk3);
    zox_setv(e, NodeDepth, combine_colors_depth + 1);
    zox_setv(e, RenderDepth, 0);
    zox_setv(e, ChunkSize, int3_zero);
    zox_add(e, VoxelNode);
    zox_add(e, ColorRGBs);
    zox_add(e, CombineList);
    zox_add(e, CombinePositions);
    CombineList* voxes = zox_getm(e, CombineList);
    resize_CombineList(voxes, 2);
    voxes->value[0] = a;
    voxes->value[1] = b;
    CombinePositions* positions = zox_getm(e, CombinePositions);
    resize_CombinePositions(positions, 2);
    positions->value[0] = byte3_zero;
    positions->value[1] = (byte3) { combine_colors_length, 0, 0 };
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    return e;
}

// how many of a vox's voxels are air in the body, and the most any's colour changed by
static int zox_tst_combine_colors_gone(ecs* world, entity body, entity vox, byte x, int* most) {
    const ColorRGBs* from = zox_get(vox, ColorRGBs);
    const ColorRGBs* colors = zox_get(body, ColorRGBs);
    int gone = 0;
    for (int i = 0; i < from->length; i++) {
        byte3 at = zox_tst_combine_colors_at(i);
        at.x += x;
        const VoxelNode* node = get_VoxelNode(zox_get(body, VoxelNode), combine_colors_depth + 1, at);
        if (!node || !node->value || node->value > colors->length) {
            gone++;
            continue;
        }
        const color_rgb a = from->value[i], b = colors->value[node->value - 1];
        *most = int_max(*most, int_max(abs(a.r - b.r), int_max(abs(a.g - b.g), abs(a.b - b.b))));
    }
    return gone;
}

static void zox_tst_combine_colors_check(ecs* world) {
    const entity red = zox_tst_combine_colors_vox(world, 200, 56, 0);
    const entity green = zox_tst_combine_colors_vox(world, 200, 56, 1);
    const entity many = zox_tst_combine_colors_body(world, red, green);
    int most = 0;
    const int gone = zox_tst_combine_colors_gone(world, many, red, 0, &most)
        + zox_tst_combine_colors_gone(world, many, green, combine_colors_length, &most);
    zox_tst_check(zox_get(many, ColorRGBs)->length == 255, "400 colours became [%i], not 255", zox_get(many, ColorRGBs)->length);
    zox_tst_check(gone == 0, "[%i] of 400 voxels are gone from the body", gone);
    zox_tst_check(most <= 4, "a voxel's colour is [%i] from its own", most);
    // black is the first of both
    const entity a = zox_tst_combine_colors_vox(world, 3, 0, 0);
    const entity b = zox_tst_combine_colors_vox(world, 3, 0, 1);
    const entity few = zox_tst_combine_colors_body(world, a, b);
    const color_rgb expected[5] = { { 0, 0, 0 }, { 1, 0, 0 }, { 2, 0, 0 }, { 0, 1, 0 }, { 0, 2, 0 } };
    const ColorRGBs* colors = zox_get(few, ColorRGBs);
    int wrong = colors->length != 5;
    for (int i = 0; i < 5 && !wrong; i++) {
        wrong = !color_rgb_equals(colors->value[i], expected[i]);
    }
    zox_tst_check(!wrong, "3 colours and 3 with one shared aren't the 5 in their order, [%i] of them", colors->length);
    most = 0;
    const int few_gone = zox_tst_combine_colors_gone(world, few, a, 0, &most)
        + zox_tst_combine_colors_gone(world, few, b, combine_colors_length, &most);
    zox_tst_check(few_gone == 0 && most == 0, "[%i] of 6 voxels gone, a colour [%i] from its own", few_gone, most);
    zox_delete(many);
    zox_delete(few);
    zox_delete(red);
    zox_delete(green);
    zox_delete(a);
    zox_delete(b);
}

void zox_tsts_combine_colors() {
    zox_tst_add("combine_colors", zox_tst_chunk_io_ready, zox_tst_combine_colors_check, 30);
}
