// tst: window_restyle, an open window restyled when its style changes (ui eve/style.c), on the ui fixture's canvas
//  - a window's body, header (its title) and close button linked to their element styles as they spawn
//  - their styles set new colours and the ui style dirtied (as a realm's theme does): each takes them
static entity zox_tst_wr_window;
static const color zox_tst_wr_body = { 1, 2, 3, 200 };
static const color zox_tst_wr_title = { 4, 5, 6, 255 };
static const color zox_tst_wr_close = { 7, 8, 9, 222 };

static byte zox_tst_window_restyle_ready(ecs* world) {
    static entity canvas;
    static int stage;
    zox_tst_progress(stage);
    if (!canvas) {
        canvas = zox_tst_ui_fixture_canvas(world);
        return 0;
    }
    if (stage == 0) {
        zox_tst_wr_window = spawn_window(world, prefab_window, prefab_body, "Restyle", canvas, int2_zero,
            (int2) { 160, 100 }, float2_half, 6, byte2_single(3), &button_event_close_window).x;
        stage = 1;
        return 0;
    }
    if (stage == 1) {
        zox_tst_waiting = "the window's close button";
        if (!zox_get_child_by_id_recursive(world, zox_tst_wr_window, zox_id(CloseButton))) {
            return 0;
        }
        zox_setv(element_style(world, zox_id(Window)), FillColor, zox_tst_wr_body);
        zox_setv(element_style(world, zox_id(Header)), FontFillColor, zox_tst_wr_title);
        zox_setv(element_style(world, zox_id(CloseButton)), FillColor, zox_tst_wr_close);
        zox_add(ui_style, Dirty);
        stage = 2;
        return 0;
    }
    return 1;
}

static void zox_tst_window_restyle_check(ecs* world) {
    const entity window = zox_tst_wr_window;
    const entity body = zox_get_child_by_id_recursive(world, window, zox_id(WindowBody));
    const entity header = zox_get_child_by_id_recursive(world, window, zox_id(Header));
    const entity title = header ? zox_get_child_by_id(world, header, zox_id(TextData)) : 0;
    const entity close = zox_get_child_by_id_recursive(world, window, zox_id(CloseButton));
    zox_tst_check(body && color_equal(zox_getv(body, FillColor), zox_tst_wr_body), "its body wasn't restyled");
    zox_tst_check(title && color_equal(zox_getv(title, FontFillColor), zox_tst_wr_title), "its title wasn't restyled");
    zox_tst_check(close && color_equal(zox_getv(close, FillColor), zox_tst_wr_close),
        "its close button wasn't restyled");
}

// tst: ui_style_seeds, a theme's ui style is its seed's: restyled from a theme (restyle_from_theme, its picks), the
//  same seed gives the same colours, another seed others (each realm's ui its own)
static color zox_tst_uss_colors(ecs* world, lint seed, entity kind, entity owner) {
    spawn_color_theme(world, owner, seed);
    restyle_from_theme(world, owner);
    return style_fill(world, kind);
}

static byte zox_tst_ui_style_seeds_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_ui_style_seeds_check(ecs* world) {
    const entity owner = zox_new();
    // picks of its own (a game's data), on the button's and the header's styles
    spawn_style_pick(world, zox_id(Button), zox_id(FillColor), zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorVivid),
        255);
    spawn_style_pick(world, zox_id(Header), zox_id(FillColor), zox_id(ColorComplement), zox_id(ColorDark),
        zox_id(ColorMuted), 255);
    const color a = zox_tst_uss_colors(world, 11, zox_id(Button), owner);
    const color b = zox_tst_uss_colors(world, 11, zox_id(Button), owner);
    const color c = zox_tst_uss_colors(world, 12, zox_id(Button), owner);
    const color h1 = zox_tst_uss_colors(world, 11, zox_id(Header), owner);
    const color h2 = zox_tst_uss_colors(world, 12, zox_id(Header), owner);
    zox_log("[tst] [metric] ui_style_seeds button seed 11 [%i %i %i] again [%i %i %i] seed 12 [%i %i %i]",
        a.r, a.g, a.b, b.r, b.g, b.b, c.r, c.g, c.b);
    zox_tst_check(color_equal(a, b), "the same seed gave another button colour");
    zox_tst_check(!color_equal(a, c), "another seed gave the same button colour");
    zox_tst_check(!color_equal(h1, h2), "another seed gave the same header colour");
}
