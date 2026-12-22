entity dbg_ui_tests;

void zox_tst_toggle_red_sky(ecs* world, ClickEventData data) {
    if (!zox_valid(local_game)) {
        return;
    }
    const entity sky = zox_get_link(world, local_game, Skybox);
    if (!sky) {
        return;
    }
    const color_rgb current = zox_getv(sky, ColorRGB);
    const SkyPalette* palette = zox_getv(local_game, GameState) == zox_game_none ?
        zox_get(sky, SkyMenuPalette) : zox_get(sky, SkyGamePalette);
    const color_rgb red = color_rgb_red;
    if (palette && current.r == red.r && current.g == red.g && current.b == red.b) {
        set_skybox_colors(world, sky, palette->top, palette->bottom);
    } else {
        set_skybox_colors(world, sky, red, red);
    }
}

void zox_tst_toggle_low_fps(
    ecs* world,
    ClickEventData data)
{
    if (!target_fps) {
        target_fps = 120;
    } else if (target_fps == 120) {
        target_fps = 60;
    } else if (target_fps == 60) {
        target_fps = 45;
    }  else if (target_fps == 45) {
        target_fps = 30;
    } else if (target_fps == 30) {
        target_fps = 20;
    } else if (target_fps == 20) {
        target_fps = 12;
    } else if (target_fps == 12) {
        target_fps = 6;
    } else {
        target_fps = 0;
    }
    // NOTE: Had to use real_world
    ecs* real_world = (ecs*) ecs_get_world(world);
    ecs_set_target_fps(real_world, target_fps);
    zox_log("Set Target FPS to [%i]", target_fps);
}

void toggle_debug_manual_tests(ecs* world, entity player) {
    zox_log("Toggling Debug UI [Tests]: %s", dbg_ui_tests ? zox_get_name(dbg_ui_tests) : "None");
    if (zox_valid(dbg_ui_tests)) {
        zox_delete(dbg_ui_tests);
        dbg_ui_tests = 0;
        return;
    }
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    zox_log("   + spawning [dbg_ui_tests] on player %s on canvas %s", zox_get_name(player), zox_get_name(canvas));
    // # List #
    int elements_count = 0;
    byte visible_count = 6;
    SpawnListElement elements[zox_max_test_uis];
    byte alignment = zox_alignment_centre;
    byte can_close = 1;
    byte header_font_size = 6 * ui_scale;
    byte list_font_size = 4 * ui_scale;
    byte2 list_padding = byte2_single(2 * ui_scale);
    // UI
    elements[elements_count++] = (SpawnListElement) {
        .text = "Low FPS",
        .on_click = { &zox_tst_toggle_low_fps },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = "Red Sky",
        .on_click = { &zox_tst_toggle_red_sky },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = "Frame Drop",
        .on_click = { &zox_dbg_test_big_frame },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = "Refresh Terrain",
        .on_click = { &zox_dbg_terrain_refresh },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = "Rebuild Terrain Colors",
        .on_click = { &zox_dbg_terrain_refresh_mesh_colors },
    };
    elements[elements_count++] = (SpawnListElement) {
        .text = "Refresh Sunlights",
        .on_click = { &zox_dbg_lights3_refresh_sunlight },
    };
    // Test our uis
    entity spawned[elements_count];
    entity3 e3 = spawn_window_list(
        world,
        prefab_window,
        player,
        "Manual Tests",
        header_font_size,
        list_font_size,
        (ClickEvent) { NULL },
        can_close,
        0,
        0,
        alignment,
        float2_top_left,
        list_padding,
        spawned,
        elements,
        elements_count,
        visible_count);
    zox_set_unique_name(e3.x, "dbg_ui_tests");
    dbg_ui_tests = e3.x;
}
