static void sky_blend_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const SkyPalette from = { zox_getv(e, ColorRGB), zox_getv(e, SecondaryColorRGB) };
        zox_set_ptr(e, SkyColorFrom, from);
        zox_setv(e, SkyBlend, 0);
        entity tween = zox_get_link(world, e, SkyBlendLink);
        if (tween && !zox_has(tween, AnimationEnded)) {
            zox_setv(tween, AnimationStartTime, zox_current_time);
        } else {
            tween = zox_lerp_float_ins(e, SkyBlend, 0, 1, sky_blend_seconds);
            zox_link(world, e, SkyBlendLink, tween);
        }
        zox_remove(e, SkyBlendStart);
    }
}

static void sky_blend_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SkyBlend);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SkyBlend, blend);
        const SkyColorFrom* from = zox_get(e, SkyColorFrom);
        const SkyColorTarget* to = zox_get(e, SkyColorTarget);
        const float t = clampf(blend->value, 0, 1);
        apply_sky_colors(world, e, (SkyPalette) {
            sky_lerp_color(from->top, to->top, t),
            sky_lerp_color(from->bottom, to->bottom, t)
        });
    }
}

MaterialSky create_MaterialSky(guint material) {
    return (MaterialSky) {
        zox_gpu_get_material_property(material, "sky_top_color"),
        zox_gpu_get_material_property(material, "sky_bottom_color"),
        zox_gpu_get_material_property(material, "daylight")
    };
}

static void material_sky_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialSky data = create_MaterialSky(zox_getv(e, MaterialGPULink));
        zox_set_ptr(e, MaterialSky, data);
        zox_add(e, SkyColorsDirty);
    }
}

static void sky_restore_event(iter* it) {
    zox_sys_world();
    zox_gpu_relocate(MaterialSky);
    zox_each_add(MaterialSky, SkyColorsDirty);
}

// the menu's palette with no game, the game's while its loading is dark: before its land, so a biome's blend comes
//  after it and stays
static void game_sky_state_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        const entity sky = zox_get_link(world, e, Skybox);
        if (sky && (state->value == zox_game_none || state->value == zox_game_load_faded)) {
            const SkyPalette* colors = state->value == zox_game_none ?
                zox_get(sky, SkyMenuPalette) : zox_get(sky, SkyGamePalette);
            if (colors) {
                set_skybox_colors(world, sky, colors->top, colors->bottom);
            }
        }
    }
}

static void zox_events_sky(ecs* world) {
    zox_on_add(sky_blend_start_event, [none] sky.SkyBlendStart);
    zox_observer(sky_blend_event, EcsOnSet, [in] sky.SkyBlend);
    zox_on_add(material_sky_ready_event, [none] rendering.MaterialReady, [none] sky.MaterialSky);
    zox_on_add(sky_restore_event, [none] rendering.RenderingRestored);
    zox_on_add(game_sky_state_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
