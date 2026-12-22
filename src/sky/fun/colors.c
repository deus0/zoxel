const float sky_blend_seconds = 2.5f;

static byte sky_color_equals(color_rgb a, color_rgb b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

static void add_sky_components(ecs* world, entity e) {
    const SkyPalette white = { color_rgb_white, color_rgb_white };
    zox_add(e, Skybox);
    zox_add(e, MaterialSky);
    zox_setv(e, ColorRGB, white.top);
    zox_setv(e, SecondaryColorRGB, white.bottom);
    zox_set_ptr(e, SkyColorFrom, white);
    zox_set_ptr(e, SkyColorTarget, white);
    zox_setv(e, SkyBlend, 1);
}

static void apply_sky_colors(ecs* world, entity e, SkyPalette colors) {
    byte changed = 0;
    if (!sky_color_equals(zox_getv(e, ColorRGB), colors.top)) {
        zox_setv(e, ColorRGB, colors.top);
        changed = 1;
    }
    if (!sky_color_equals(zox_getv(e, SecondaryColorRGB), colors.bottom)) {
        zox_setv(e, SecondaryColorRGB, colors.bottom);
        if (zox_has(e, GameSky)) {
            set_camera_fog_color(world, colors.bottom);
        }
        changed = 1;
    }
    const MaterialGPULink* program = changed ? zox_get(e, MaterialGPULink) : NULL;
    if (program && program->value) {
        zox_add(e, SkyColorsDirty);
    }
}

void set_skybox_colors(ecs* world, entity skybox, color_rgb top, color_rgb bottom) {
    const SkyPalette colors = { top, bottom };
    const entity tween = zox_get_link(world, skybox, SkyBlendLink);
    if (tween) {
        zox_unlink(world, skybox, SkyBlendLink, tween);
        zox_delete(tween);
    }
    zox_set_ptr(skybox, SkyColorFrom, colors);
    zox_set_ptr(skybox, SkyColorTarget, colors);
    zox_setv(skybox, SkyBlend, 1);
    apply_sky_colors(world, skybox, colors);
}

void request_sky_blend(ecs* world, entity skybox, color_rgb top, color_rgb bottom) {
    const SkyPalette colors = { top, bottom };
    zox_set_ptr(skybox, SkyColorTarget, colors);
    zox_add(skybox, SkyBlendStart);
}

static color_rgb sky_lerp_color(color_rgb from, color_rgb to, float t) {
    return (color_rgb) {
        from.r + (to.r - from.r) * t + 0.5f,
        from.g + (to.g - from.g) * t + 0.5f,
        from.b + (to.b - from.b) * t + 0.5f
    };
}

// Set the game-owned sky's initial palette before its deferred spawn is merged.
void initialize_game_sky(ecs* world, entity game, entity sky, SkyPalette menu, SkyPalette playing) {
    zox_set_ptr(sky, SkyMenuPalette, menu);
    zox_set_ptr(sky, SkyGamePalette, playing);
    zox_set_ptr(sky, SkyColorFrom, menu);
    zox_set_ptr(sky, SkyColorTarget, menu);
    zox_setv(sky, ColorRGB, menu.top);
    zox_setv(sky, SecondaryColorRGB, menu.bottom);
    zox_add(sky, GameSky);
    zox_link(world, game, Skybox, sky);
    set_camera_fog_color(world, menu.bottom);
}
