// tst: texture_nodes, texture graphs' nodes on their own (gen/draw.c) and in a small graph built here
//  - fill shape2 over a region: an 8x8 texture from 1 deep, 2 deep: a ring, its edge and centre kept
//  - bevel: its region's first ring lighter at its top and left, darker at its bottom and right
//  - noise: within fill to fill + amount, the same seed the same pixels, another seed others
//  - outline: a fill's edge pixels, the texture's side its edge too
//  - a graph (fill, noise, output) on three textures, their own fill noised: two with seed 1 alike, seed 2 not; its "seed" each run's own
//  - a graph variable of the wrong type ("fill" a ByteValue): its pin ("color") refuses it (an error), its fallback
//    (white) used
//  - cleanup: a texture deleted while queued: nothing left of it; the rest deleted after theirs end, the graph
//    unchanged and deleted after
//  - run: bash bsh/tst.sh texture_nodes
static entity zox_tst_tn_graph;
static entity zox_tst_tn_wrong_graph;
static entity zox_tst_tn_textures[4];
static entity zox_tst_tn_dropped;
static int zox_tst_tn_frames;
static uint zox_tst_tn_errors;
static char* zox_tst_tn_before;
static const color zox_tst_tn_fill = { 100, 50, 200, 255 };

static void zox_tst_texture_nodes_pure(void) {
    const int2 size = int2_single(8);
    int depth[64];
    color data[64];
    shape2_depth_whole(size, 0, depth);
    TextureRegion ring = { size, depth, 1, 2 };
    generate_texture_fill(data, size, color_black);
    draw_texture_fill_region(data, &ring, color_white, 0);
    zox_tst_check(color_equal(data[0], color_black) && color_equal(data[9], color_white) &&
        color_equal(data[18], color_white) && color_equal(data[27], color_black), "a fill's ring is wrong");
    const color grey = { 100, 100, 100, 255 };
    generate_texture_fill(data, size, grey);
    TextureRegion first = { size, depth, 1, 255 };
    draw_texture_bevel(data, &first, 1.5f, 0.5f);
    zox_tst_check(data[1 * 8 + 3].r == 150 && data[3 * 8 + 1].r == 150 && data[6 * 8 + 3].r == 50 &&
        data[3 * 8 + 6].r == 50 && data[0].r == 100 && data[27].r == 100, "a bevel's shades are wrong");
    color a[64], b[64];
    TextureRegion all = { size, depth, 0, 255 };
    generate_texture_fill(a, size, grey);
    generate_texture_fill(b, size, grey);
    draw_texture_noise(a, &all, 30, 5);
    draw_texture_noise(b, &all, 30, 5);
    int out = 0;
    for (int i = 0; i < 64; i++) {
        out += a[i].r < 100 || a[i].r >= 130 || a[i].a != 255;
    }
    zox_tst_check(!out && !memcmp(a, b, sizeof(a)), "noise is out of its range or differs by the same seed");
    draw_texture_noise(b, &all, 30, 6);
    zox_tst_check(memcmp(a, b, sizeof(a)), "noise of another seed is the same");
    generate_texture_fill(data, size, color_white);
    draw_texture_outline(data, size, color_white, color_black, 1);
    zox_tst_check(color_equal(data[0], color_black) && color_equal(data[3 * 8 + 7], color_black) &&
        color_equal(data[27], color_white), "an outline is wrong");
}

// fill, noise, output; wrong: its "fill" a ByteValue, the colour pin wired to it the wrong type
static entity zox_tst_tn_spawn_graph(ecs* world, byte wrong) {
    const entity graph = spawn_nodegraph(world, 0, "texture_nodes_tst");
    zox_add(graph, TextureGraph);
    zox_add(graph, NodeGraphStacked);
    const entity target = spawn_node_variable(world, graph, node_graph_target);
    const entity color = spawn_node_variable(world, graph, "fill");
    if (wrong) {
        zox_setv(color, ByteValue, 3);
    } else {
        zox_setv(color, ColorValue, color_white);
    }
    const entity seed = spawn_node_variable(world, graph, "seed");
    zox_setv(seed, IntValue, 0);
    const entity fill = spawn_node_leaf(world, prefab_node);
    zox_add(fill, FillNode);
    wire_node_input(world, fill, zox_id(PinTexture), target);
    wire_node_input(world, fill, zox_id(PinColor), color);
    const entity filled = spawn_node_output_in_place(world, fill, zox_id(PinTexture));
    const entity noise = spawn_node_leaf(world, prefab_node);
    zox_add(noise, NoiseNode);
    wire_node_input(world, noise, zox_id(PinTexture), filled);
    wire_node_input(world, noise, zox_id(PinSeed), seed);
    const entity amount = spawn_node_input(world, noise, zox_id(PinAmount), 0, 0);
    zox_setv(amount, ByteValue, 40);
    const entity noised = spawn_node_output_in_place(world, noise, zox_id(PinTexture));
    const entity output = spawn_node_leaf(world, prefab_node);
    zox_add(output, TextureOutputNode);
    wire_node_input(world, output, zox_id(PinTexture), noised);
    new_link_single_node(world, graph, fill);
    new_link_single_node(world, fill, noise);
    new_link_single_node(world, noise, output);
    return graph;
}

byte zox_tst_texture_nodes_ready(ecs* world) {
    if (!zox_tst_tn_frames++) {
        zox_tst_texture_nodes_pure();
        zox_tst_tn_errors = zox_log_errors_count;
        zox_tst_tn_graph = zox_tst_tn_spawn_graph(world, 0);
        zox_tst_tn_wrong_graph = zox_tst_tn_spawn_graph(world, 1);
        zox_tst_tn_before = zox_tst_graph_text(world, zox_tst_tn_graph, "graph_before.txt");
        const int seeds[4] = { 1, 1, 2, 1 };
        for (int i = 0; i < 4; i++) {
            const entity e = spawn_texture(world, prefab_texture, int2_single(6));
            zox_setv(e, FillColor, zox_tst_tn_fill);
            zox_setv(e, Seed, seeds[i]);
            set_texture_graph(world, e, i == 3 ? zox_tst_tn_wrong_graph : zox_tst_tn_graph);
            zox_tst_tn_textures[i] = e;
        }
        zox_tst_tn_dropped = spawn_texture(world, prefab_texture, int2_single(6));
        set_texture_graph(world, zox_tst_tn_dropped, zox_tst_tn_graph);
        return 0;
    }
    if (zox_tst_tn_frames == 2) {
        zox_delete(zox_tst_tn_dropped);
    }
    zox_tst_waiting = "the textures' graphs to end";
    if (zox_tst_tn_frames < 6) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        const entity e = zox_tst_tn_textures[i];
        if (!zox_has(e, TextureDirty) || texture_generating(world, e)) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_texture_nodes_check(ecs* world) {
    const TextureData* data[4];
    for (int i = 0; i < 4; i++) {
        data[i] = zox_get(zox_tst_tn_textures[i], TextureData);
    }
    zox_tst_check(data[0]->length == 36 && !memcmp(data[0]->value, data[1]->value, 36 * sizeof(color)),
        "two textures of one seed differ");
    zox_tst_check(memcmp(data[0]->value, data[2]->value, 36 * sizeof(color)), "textures of two seeds are the same");
    // its own fill, noised
    int noised = 0;
    for (int i = 0; i < 36; i++) {
        const color c = data[0]->value[i];
        noised += c.r >= zox_tst_tn_fill.r && c.r < zox_tst_tn_fill.r + 40 && c.b >= zox_tst_tn_fill.b && c.a == 255;
    }
    zox_tst_check(noised == 36, "[%i] of 36 pixels its fill noised", noised);
    // "fill" a ByteValue: errors, the fill node's fallback white (noise can't brighten it)
    int white = 0;
    for (int i = 0; i < 36; i++) {
        white += color_equal(data[3]->value[i], color_white);
    }
    zox_tst_check(white == 36 && zox_log_errors_count > zox_tst_tn_errors,
        "a wrong type wired to a pin wasn't refused ([%i] white pixels)", white);
    zox_tst_check(!zox_valid(zox_tst_tn_dropped), "a texture deleted while queued is left");
    zox_tst_graph_unchanged(world, zox_tst_tn_graph, zox_tst_tn_before);
    for (int i = 0; i < 4; i++) {
        zox_delete(zox_tst_tn_textures[i]);
    }
    zox_delete(zox_tst_tn_graph);
    zox_delete(zox_tst_tn_wrong_graph);
    int alive = 0;
    for (int i = 0; i < 4; i++) {
        alive += zox_valid(zox_tst_tn_textures[i]);
    }
    zox_tst_check(!alive && !zox_valid(zox_tst_tn_graph), "[%i] textures outlived their deletion", alive);
}
