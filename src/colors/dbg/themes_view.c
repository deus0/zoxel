// --color-themes <seed>: realms' colour themes from a seed on as a grid, then quits (bsh/tools/color_themes.sh)
//  - --color-themes-out <folder>: its color_themes.bmp there, else here
//  - a row a seed, a block a harmony (base, analogous, complement, split, triadic, neutral), in it dark mid light down,
//    muted then vivid across
#define themes_view_count 12

typedef struct {
    char out[200];
    int seed;
    entity themes[themes_view_count];
} themes_view;
zoxc(ThemesView, themes_view);
zox_tag(ViewThemes);        // drawing its picture (--color-themes): its system runs only then

// a theme's colour by its grid place: harmony 0 to 5, lightness 0 to 2, chroma 0 to 1
static inline color_rgb themes_view_color(ecs* world, entity theme, byte h, byte l, byte c) {
    return color_to_color_rgb(find_color(world, theme, color_harmony_tag(world, h), color_lightness_tag(world, l),
        color_chroma_tag(world, c), color_black));
}

// cells of 40 pixels, gaps between
static void themes_view_write(ecs* world, const themes_view* view) {
    const int cell = 40, gap = 12;
    const int block = cell * 2 + gap, row = cell * 3 + gap;
    const int2 size = { gap + block * 6, gap + row * themes_view_count };
    byte* rgb = malloc((size_t) size.x * size.y * 3);
    memset(rgb, 24, (size_t) size.x * size.y * 3);
    for (int i = 0; i < themes_view_count; i++)
    for (byte h = 0; h < 6; h++)
    for (byte l = 0; l < 3; l++)
    for (byte c = 0; c < 2; c++) {
        const color_rgb value = themes_view_color(world, view->themes[i], h, l, c);
        const int x0 = gap + h * block + c * cell, y0 = gap + i * row + (2 - l) * cell;
        for (int y = 0; y < cell; y++) for (int x = 0; x < cell; x++) {
            byte* p = &rgb[((size_t) (y0 + y) * size.x + x0 + x) * 3];
            p[0] = value.r; p[1] = value.g; p[2] = value.b;
        }
    }
    char path[220];
    snprintf(path, sizeof(path), "%s/color_themes.bmp", view->out);
    if (zox_save_bmp(path, rgb, size)) {
        zox_log("[colors] seeds [%i] to [%i]'s themes in [%s]", view->seed, view->seed + themes_view_count - 1, path);
    } else {
        zox_loge("couldn't write [%s]", path);
    }
    free(rgb);
}

void themes_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ThemesView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ThemesView, component);
        themes_view* view = &component->value;
        if (view->themes[0]) {
            themes_view_write(world, view);
            zox_remove(e, ViewThemes);
            engine_end();
            continue;
        }
        // their colours are there the next frame
        for (int j = 0; j < themes_view_count; j++) {
            const entity owner = zox_new();
            zox_set_parent(world, owner, e);
            view->themes[j] = spawn_color_theme(world, owner, view->seed + j);
        }
    }
    zox_sys_on_end();
} zoxd_system(themes_view_system);

static void process_launch_themes_view(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "colorz"), argv)) {
            continue;
        }
        const entity e = zox_lookup(world, "themes_view");
        themes_view* view = &zox_getm(e, ThemesView)->value;
        if (!strcmp(argv[1], "--color-themes")) {
            view->seed = int_max(1, atoi(argv[2]));
            zox_add(e, ViewThemes);
        } else if (!strcmp(argv[1], "--color-themes-out")) {
            snprintf(view->out, sizeof(view->out), "%s", argv[2]);
        }
    }
}

static void spawn_themes_view(ecs* world) {
    zoxd(ThemesView);
    zoxd_tag(ViewThemes);
    zox_system_1(
        themes_view_system,
        zoxp_dbg_end,
        [out] colorz.ThemesView,
        [none] colorz.ViewThemes
    );
    static const char* launch_args[] = { "--color-themes", "--color-themes-out" };
    spawn_launch_args(world, zox_lookup(world, "colorz"), launch_args, 2);
    zox_on_add(process_launch_themes_view, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "themes_view");
    zox_set(e, ThemesView, { { .out = "." } });
}
