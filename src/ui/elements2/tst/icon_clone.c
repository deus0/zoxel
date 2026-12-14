// tst: icon_clone, an icon keeps the texture cloned into it (its data's, a file's): through its spawn's frames and a select's redraw
//  - its prefab's own graph drew its circle over the clone frames later (every game icon blank, play test 2026-12-13)
static entity zox_tst_icon_clone_texture(ecs* world, color fill) {
    const entity e = zox_new();
    TextureData data = { 0 };
    initialize_TextureData(&data, 16);
    for (int i = 0; i < data.length; i++) {
        data.value[i] = fill;
    }
    zox_set_ptr(e, TextureData, data);
    dispose_TextureData(&data);
    zox_set(e, TextureSize, { int2_single(4) });
    return e;
}

static byte zox_tst_icon_clone_ready(ecs* world) {
    static int frame = 0;
    static entity icon = 0;
    zox_tst_progress(frame);
    if (!icon) {
        zox_tst_waiting = "the fixture canvas";
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        icon = spawn_icon(world, prefab_icon, canvas, int2_zero, int2_single(32), color_white, color_black, 0).x;
        clone_texture_data(world, icon, zox_tst_icon_clone_texture(world, zox_tst_ui_red));
        return 0;
    }
    if (++frame == 15) {
        texture_generate(world, icon);  // a select's redraw (ui/interaction/sys/selected.c)
    }
    if (frame < 30) {
        return 0;
    }
    const TextureData* data = zox_get(icon, TextureData);
    int wrong = data->length ? 0 : 1;
    for (int i = 0; i < data->length; i++) {
        wrong += !color_equals(data->value[i], zox_tst_ui_red);
    }
    zox_tst_check(data->length == 16 && !wrong, "the icon's cloned texture was drawn over: [%i] of [%i] pixels", wrong, data->length);
    return 1;
}
