// tst: model_shapes, the shape nodes' models have the shapes they're meant to (their voxels, not the look), graphs of
//  its own at 32 a side (helpers in shapes.c)
//  - fills of an ellipsoid, a cylinder and a cone (a fill node linked to its kind) and a box: each in one piece and
//    mirrored left to right; the cylinder's layers all one size, the cone's narrowing to its top, the box its size
//  - lobes (create shape nodes, a fill each, as a body part's): a belly and ribs joined by a waist, a cylinder's yoke:
//    one piece, mirrored, no layer under 70% of the layers around it; the antithesis, its waist left out, pinches
//  - a head: a cranium, a neck's ellipsoid centred on the bottom edge (its lower half cut off), eyes painted from its
//    middle to its front: a neck at the bottom, centred, under half the head's width, the widest above a third; the
//    eyes on its face (paint colours only what's solid)
//  - a cookie (ins/cookie.c, its colours the test's): both chips' shades in it (speckle), crumbs on it (sprinkle),
//    in one piece, its two doughs and two chips
//  - run: bash bsh/tst.sh model_shapes
#define zox_tst_ms_count 8
static entity zox_tst_ms_models[zox_tst_ms_count];
static const char* zox_tst_ms_names[zox_tst_ms_count] = { "ellipsoid", "cylinder", "cone", "box", "lobes", "pinched",
    "head", "cookie" };

// a graph of one fill, its kind from a definition (0: an ellipsoid round its centre; a box node from its corner)
static entity zox_tst_ms_fill_graph(ecs* world, entity holder, entity node_kind, entity definition, byte3 at, byte3 size) {
    const entity colors = spawn_node_model_colors(world, color_white, 1);
    const entity fill = spawn_node_model_fit(world, node_kind, definition, at, size, 1, nodegraph_max_depth);
    new_link_single_node(world, colors, fill);
    new_link_single_node(world, fill, spawn_node_model_end(world));
    return spawn_model_graph(world, holder, "tst_fill", colors);
}

// lobes on create shape nodes (their boxes, centred), a fill each: the first count of belly, ribs, yoke, waist
//  (made undeferred: a fill's input finds its shape node's output)
static entity zox_tst_ms_lobes_graph(ecs* world, entity holder, entity cylinder, byte count) {
    const byte3 centres[] = { { 16, 5, 16 }, { 16, 18, 16 }, { 16, 23, 16 }, { 16, 11, 16 } };
    const byte3 sizes[] = { { 12, 10, 10 }, { 18, 12, 12 }, { 24, 6, 10 }, { 14, 10, 11 } };
    const entity colors = spawn_node_model_colors(world, color_white, 1);
    entity previous = colors;
    for (byte i = 0; i < count; i++) {
        const entity shape = spawn_node_model_shape(world, centres[i], sizes[i]);
        const entity fill = spawn_node_model(world, prefab_node_model, zox_id(ModelFillNode));
        zox_setv(fill, NodeVoxel, 1);
        zox_setv(fill, NodeDepth, nodegraph_max_depth);
        if (i == 2) {
            zox_link(world, fill, Shape3InputLink, cylinder);
        }
        spawn_node_input(world, fill, zox_id(PinShape), find_node_pin(world, shape, zox_id(NodeOutput), zox_id(PinShape)), 0);
        new_link_single_node(world, previous, shape);
        new_link_single_node(world, shape, fill);
        previous = fill;
    }
    new_link_single_node(world, previous, spawn_node_model_end(world));
    return spawn_model_graph(world, holder, "tst_lobes", colors);
}

// a cranium, a neck cut by the bottom edge, two eyes painted from its middle to its front
static entity zox_tst_ms_head_graph(ecs* world, entity holder) {
    const entity skin = spawn_node_model_colors(world, color_white, 1);
    const entity cranium = spawn_node_model_fit(world, zox_id(ModelFillNode), 0, (byte3) { 16, 20, 16 },
        (byte3) { 24, 22, 24 }, 1, nodegraph_max_depth);
    const entity neck = spawn_node_model_fit(world, zox_id(ModelFillNode), 0, (byte3) { 16, 0, 16 },
        (byte3) { 10, 22, 10 }, 1, nodegraph_max_depth);
    const entity eyes = spawn_node_model_colors(world, color_black, 1);
    const byte3 eye = { 4, 4, 16 };
    const entity left = spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), (byte3) { 9, 20, 16 }, eye, 2);
    const entity right = spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), (byte3) { 20, 20, 16 }, eye, 2);
    const entity end = spawn_node_model_end(world);
    new_link_single_node(world, skin, cranium);
    new_link_single_node(world, cranium, neck);
    new_link_single_node(world, neck, eyes);
    new_link_single_node(world, eyes, left);
    new_link_single_node(world, left, right);
    new_link_single_node(world, right, end);
    return spawn_model_graph(world, holder, "tst_head", skin);
}

static byte zox_tst_model_shapes_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const entity holder = zox_new();
        const entity cylinder = spawn_shape3_primitive(world, shape3_cylinder, byte3_zero, byte3_single(16));
        const entity lobes[2] = { zox_tst_ms_lobes_graph(world, holder, cylinder, 4),
            zox_tst_ms_lobes_graph(world, holder, cylinder, 3) };
        zox_defer_begin();     // the rest made in a system, as a realm's are
        const entity cone = spawn_shape3_primitive(world, shape3_cone, byte3_zero, byte3_single(16));
        const byte3 middle = byte3_single(16);
        const entity graphs[zox_tst_ms_count] = {
            zox_tst_ms_fill_graph(world, holder, zox_id(ModelFillNode), 0, middle, (byte3) { 20, 24, 16 }),
            zox_tst_ms_fill_graph(world, holder, zox_id(ModelFillNode), cylinder, middle, (byte3) { 16, 24, 16 }),
            zox_tst_ms_fill_graph(world, holder, zox_id(ModelFillNode), cone, middle, (byte3) { 20, 24, 20 }),
            zox_tst_ms_fill_graph(world, holder, zox_id(ModelBoxNode), 0, (byte3) { 8, 8, 8 }, (byte3) { 16, 12, 10 }),
            lobes[0],
            lobes[1],
            zox_tst_ms_head_graph(world, holder),
            spawn_model_nodegraph_cookie(world, holder, (color) { 214, 170, 110, 255 }, (color) { 70, 40, 20, 255 }),
        };
        for (int i = 0; i < zox_tst_ms_count; i++) {
            zox_tst_ms_models[i] = spawn_vox_lods(world, holder, zox_tst_ms_names[i], nodegraph_max_depth, NULL);
            zox_setv(zox_tst_ms_models[i], Seed, 666 + i);
            model_graph_run(world, graphs[i], zox_tst_ms_models[i]);
        }
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the models generated";
    for (int i = 0; i < zox_tst_ms_count; i++) {
        if (zox_has(zox_tst_ms_models[i], Generating)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_model_shapes_check(ecs* world) {
    zox_tst_grid g[zox_tst_ms_count];
    for (int i = 0; i < zox_tst_ms_count; i++) {
        g[i] = zox_tst_grid_read(world, zox_tst_ms_models[i]);
        zox_tst_check(g[i].voxels, "model [%s] has no voxels", zox_tst_ms_names[i]);
        if (!g[i].voxels) {
            g[i].length = 0;
            continue;
        }
        // the pinched lobes: the antithesis; the cookie's bite isn't mirrored
        if (i != 5) {
            zox_tst_shape_whole(&g[i], zox_tst_ms_names[i], i != 7);
        }
    }
    // the cylinder's layers all one size, the cone's narrowing up to its point
    int cylinder_lower = 0, cylinder_upper = 0, cone_widen = 0, cone_bottom = 0, cone_top = 0, last = -1;
    for (int y = 0; y < g[1].length; y++) {
        int area = 0, cone_area = 0;
        for (int x = 0; x < g[1].length; x++)
        for (int z = 0; z < g[1].length; z++) {
            area += zox_tst_grid_get(&g[1], x, y, z) != 0;
            cone_area += zox_tst_grid_get(&g[2], x, y, z) != 0;
        }
        if (area) {
            cylinder_lower = cylinder_lower ? int_min(cylinder_lower, area) : area;
            cylinder_upper = int_max(cylinder_upper, area);
        }
        if (cone_area) {
            cone_bottom = cone_bottom ? cone_bottom : cone_area;
            cone_top = cone_area;
            cone_widen += last >= 0 && cone_area > last;
            last = cone_area;
        }
    }
    zox_log("[tst] cylinder layers [%i] to [%i], cone [%i] at its bottom to [%i] at its top", cylinder_lower,
        cylinder_upper, cone_bottom, cone_top);
    zox_tst_check(cylinder_lower == cylinder_upper, "the cylinder's layers are [%i] to [%i] voxels, not one size",
        cylinder_lower, cylinder_upper);
    zox_tst_check(!cone_widen && cone_top * 4 < cone_bottom, "the cone widens [%i] times going up, [%i] at its bottom to [%i]",
        cone_widen, cone_bottom, cone_top);
    const int box = zox_tst_grid_count(&g[3], 1);
    zox_tst_check(box == 16 * 12 * 10, "the box has [%i] voxels, not [%i]", box, 16 * 12 * 10);
    int worst_y;
    const int worst = zox_tst_shape_pinch(&g[4], "lobes", &worst_y);
    zox_tst_check(worst >= 70, "the lobes pinch to [%i]%% at layer [%i]: they don't join", worst, worst_y);
    const int pinched = zox_tst_shape_pinch(&g[5], "pinched", &worst_y);
    zox_tst_check(pinched < 70, "the lobes without their waist don't pinch ([%i]%%): the check can't see one", pinched);
    zox_tst_shape_head(&g[6], "head");
    // the cookie: 1 dough, 2 crumbs (the dough's second shade), 3 and 4 chips (their two shades)
    const int chips[2] = { zox_tst_grid_count(&g[7], 3), zox_tst_grid_count(&g[7], 4) };
    const int crumbs = zox_tst_shape_specks(&g[7], 2);
    zox_log("[tst] cookie: chips [%i] [%i], crumbs [%i]", chips[0], chips[1], crumbs);
    zox_tst_check(chips[0] > 0 && chips[1] > 0, "the cookie has [%i] and [%i] chips of its two shades", chips[0], chips[1]);
    zox_tst_check(crumbs > 0, "the cookie has no crumbs on it");
    const int colors = zox_get(zox_tst_ms_models[7], ColorRGBs)->length;
    zox_tst_check(colors >= 4, "the cookie has [%i] colours, not its two doughs and two chips", colors);
    for (int i = 0; i < zox_tst_ms_count; i++) {
        free(g[i].voxels);
    }
}
