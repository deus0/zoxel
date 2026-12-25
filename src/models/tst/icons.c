// tst: model_icons, real models' icons as their graph draws them (meshing3's pre/model_icon.c) beside their plain sides
//  (prefab_vox_texture, as block faces are), to look at
//  - a cookie, a coin, a potion, a sword: each icon the size of its model, 32, one of them with a glow too
//  - each icon has its model's pixels in the middle of it, some lighter and some darker than its voxels' own colours
//  - saves tst/models/model_icons/icons_plain.bmp and icons.bmp, all in a row
//  - run: bash bsh/tst.sh model_icons, then look at them
#define zox_tst_icons_kinds 4
static entity zox_tst_micon_textures[2][zox_tst_icons_kinds + 1];     // plain, icons (the last a potion's with a glow)

static entity zox_tst_micon_plain(ecs* world, entity model, int size) {
    const entity e = spawn_texture(world, prefab_vox_texture, int2_single(size));
    zox_setv(e, VoxBakeSide, direction_front);
    zox_set_link(world, e, ModelLink, model);
    generate_begin(world, e, zox_id(GenerateVoxTexture));
    return e;
}

static byte zox_tst_model_icons_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        const entity graphs[zox_tst_icons_kinds] = {
            spawn_model_nodegraph_cookie(world, holder, (color) { 205, 170, 105, 255 }, (color) { 70, 42, 24, 255 }),
            spawn_model_nodegraph_coin(world, holder, (color) { 214, 168, 62, 255 }),
            spawn_model_nodegraph_potion(world, holder, (color) { 226, 232, 236, 255 }, (color) { 196, 40, 48, 255 },
                (color) { 130, 88, 52, 255 }),
            spawn_model_nodegraph_sword(world, holder, 20, 4, 10, 6, (color) { 168, 176, 190, 255 },
                (color) { 120, 92, 50, 255 }, (color) { 84, 54, 36, 255 }) };
        const int size = octree_size(nodegraph_max_depth);
        for (int i = 0; i <= zox_tst_icons_kinds; i++) {
            const entity model = spawn_vox_lods(world, holder, "tst_icon", nodegraph_max_depth, NULL);
            zox_setv(model, Seed, 4242 + i);
            const byte potion = i == 2 || i == zox_tst_icons_kinds;
            if (potion) {
                const MaterialIDs ids = { .value = (byte*) potion_materials, .length = sizeof(potion_materials) };
                zox_set_ptr(model, MaterialIDs, ids);
            }
            model_graph_run(world, graphs[potion ? 2 : i], model);
            zox_tst_micon_textures[0][i] = zox_tst_micon_plain(world, model, size);
            zox_tst_micon_textures[1][i] = spawn_model_icon(world, model, byte2_single(size), direction_front,
                i == zox_tst_icons_kinds ? (color) { 90, 200, 255, 200 } : color_clear);
        }
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the icons drawn";
    for (int i = 0; i <= zox_tst_icons_kinds; i++) {
        if (texture_generating(world, zox_tst_micon_textures[0][i]) || texture_generating(world, zox_tst_micon_textures[1][i])) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_model_icons_check(ecs* world) {
    const int side = octree_size(nodegraph_max_depth), kinds = zox_tst_icons_kinds + 1;
    TextureData sheets[2] = { { 0 }, { 0 } };
    for (int s = 0; s < 2; s++) {
        initialize_TextureData(&sheets[s], side * side * kinds);
        for (int i = 0; i < kinds; i++) {
            const TextureData* data = zox_get(zox_tst_micon_textures[s][i], TextureData);
            zox_tst_check(data->length == side * side, "icon [%i] has [%i] pixels", i, data->length);
            for (int y = 0; y < side && data->length == side * side; y++) {
                memcpy(&sheets[s].value[y * side * kinds + i * side], &data->value[y * side], side * sizeof(color));
            }
        }
    }
    for (int i = 0; i < kinds; i++) {
        const TextureData* plain = zox_get(zox_tst_micon_textures[0][i], TextureData);
        const TextureData* icon = zox_get(zox_tst_micon_textures[1][i], TextureData);
        const TextureDepth* depths = zox_get(zox_tst_micon_textures[1][i], TextureDepth);
        if (plain->length != side * side || icon->length != plain->length || depths->length != plain->length) {
            zox_tst_check(0, "icon [%i] kept [%i] depths", i, depths->length);
            continue;
        }
        int pixels = 0, lost = 0, lighter = 0, darker = 0;
        for (int j = 0; j < plain->length; j++) {
            const byte drawn = depths->value[j] != 0;
            pixels += drawn;
            lost += drawn && !icon->value[j].a;
            const int was = plain->value[j].r + plain->value[j].g + plain->value[j].b;
            const int now = icon->value[j].r + icon->value[j].g + icon->value[j].b;
            // its plain side's is a fifth darker, not on its box's front
            lighter += drawn && now > was * 5 / 4;
            darker += drawn && now < was * 5 / 4;
        }
        zox_log("[tst] [metric] model_icons [%i]: [%i] pixels, [%i] lighter than plain, [%i] darker", i, pixels, lighter, darker);
        zox_tst_check(pixels > 60 && !lost, "icon [%i] has [%i] pixels of its model, [%i] clear", i, pixels, lost);
        zox_tst_check(lighter > 0 && darker > 0, "icon [%i] has [%i] lit and [%i] dark pixels", i, lighter, darker);
    }
    save_texture_to_bmp(zox_tst_path("icons_plain.bmp"), &sheets[0], (int2) { side * kinds, side });
    save_texture_to_bmp(zox_tst_path("icons.bmp"), &sheets[1], (int2) { side * kinds, side });
    dispose_TextureData(&sheets[0]);
    dispose_TextureData(&sheets[1]);
}
