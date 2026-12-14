// tst: texture_graph_fill, textures drawn by the fill graph's stack (ins/graph.c, sys/draw.c): fill node, end node
//  - two textures at once, each its own colour and size, the graph shared
//  - each a NodeGraphLinker, its stack draws it on core Generate (sys/draw.c)
//  - one an instance of a prefab linking the graph (as the ui's prefabs do): it runs too
//  - colours: each run's own "fill" value from its texture's FillColor (texture_stack_values), the fill node's "color"
//    pin; the graph never written: its text (save_nodegraph) the same before and after (zox_tst_graph_unchanged)
//  - texture 1 generated again at frame 3, a new colour: it ends the new colour
//  - done: marked TextureDirty (uploaded), every pixel its colour, no longer queued
//  - run: bash bsh/tst.sh texture_graph_fill
static entity zox_tst_tg_textures[3];
static color zox_tst_tg_colors[3] = { { 255, 0, 0, 255 }, { 0, 0, 255, 255 }, { 0, 200, 40, 255 } };
static const int2 zox_tst_tg_sizes[3] = { { 4, 4 }, { 8, 2 }, { 3, 5 } };
static int zox_tst_tg_frames;
static char* zox_tst_tg_graph_before;

static entity zox_tst_tg_spawn(ecs* world, entity prefab, int i) {
    const entity e = spawn_texture(world, prefab, zox_tst_tg_sizes[i]);
    zox_set(e, Generate, { 0 });
    zox_setv(e, FillColor, zox_tst_tg_colors[i]);
    zox_setv(e, Generate, zox_dirty_trigger);
    return e;
}

byte zox_tst_texture_graph_fill_ready(ecs* world) {
    if (!zox_tst_tg_frames++) {
        zox_tst_tg_graph_before = zox_tst_graph_text(world, texture_graph_fill, "graph_before.txt");
        for (int i = 0; i < 2; i++) {
            zox_tst_tg_textures[i] = zox_tst_tg_spawn(world, prefab_texture, i);
            zox_add(zox_tst_tg_textures[i], NodeGraphLinker);
            zox_link(world, zox_tst_tg_textures[i], NodeGraphLink, texture_graph_fill);
        }
        const entity prefab = zox_prefab_variant(world, prefab_texture);
        zox_add(prefab, NodeGraphLinker);
        zox_link(world, prefab, NodeGraphLink, texture_graph_fill);
        zox_tst_tg_textures[2] = zox_tst_tg_spawn(world, prefab, 2);
        return 0;
    }
    if (zox_tst_tg_frames == 3) {
        const entity e = zox_tst_tg_textures[1];
        zox_tst_tg_colors[1] = (color) { 200, 100, 0, 255 };
        zox_setv(e, FillColor, zox_tst_tg_colors[1]);
        zox_setv(e, Generate, zox_dirty_trigger);
    }
    zox_tst_waiting = "the textures' graphs to end";
    for (int i = 0; i < 3; i++) {
        const entity e = zox_tst_tg_textures[i];
        if (!zox_has(e, TextureDirty) || texture_generating(world, e) || zox_tst_tg_frames < 4) {
            return zox_tst_tg_frames > 120;
        }
    }
    return 1;
}

void zox_tst_texture_graph_fill_check(ecs* world) {
    zox_log("[tst] texture_graph_fill done in [%i] frames", zox_tst_tg_frames);
    // each colour its process's own "fill" (set from its texture), the graph never written: its text the same
    zox_tst_graph_unchanged(world, texture_graph_fill, zox_tst_tg_graph_before);
    for (int i = 0; i < 3; i++) {
        const entity e = zox_tst_tg_textures[i];
        zox_tst_check(zox_has(e, TextureDirty), "texture [%i] never reached its output node", i);
        zox_tst_check(!zox_has(e, NodeGraphQueued), "texture [%i] still queued", i);
        const TextureData* data = zox_get(e, TextureData);
        const int2 size = zox_tst_tg_sizes[i];
        zox_tst_check(data->length == size.x * size.y, "texture [%i] has [%i] pixels, not [%i]", i, data->length,
            size.x * size.y);
        int wrong = 0;
        for (int p = 0; p < data->length; p++) {
            wrong += !color_equal(data->value[p], zox_tst_tg_colors[i]);
        }
        zox_tst_check(!wrong, "texture [%i] has [%i] pixels not its fill", i, wrong);
    }
}
