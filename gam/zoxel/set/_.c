float2 zoxel_start_cube_scales = { 1.0f, 1.4f };     // the start screen's cube, its size picked between (2.6 at most
                                                    //  filled a headset's view)

// ui colours are the realm's theme's (sys/colors.c zoxel_ui_style), set as it's made; its look here
void zoxel_settings_uis() {
    header_fonto_thickness = 3;
    header_font_thickness = 1;
    close_button_fonto_thickness = 2;
    close_button_font_thickness = 2;
    button_font_thickness_fill = 2;
    button_font_thickness_outline = 3;
    // fades
    is_start_game_delays = 1;
    is_end_game_delays = 1;
}

void initialize_zoxel_settings(ecs* world) {
    target_fps = 0;
    terrain_depth = 4;
    game_ui_has_taskbar = 1;
    block_vox_render_at_lod = 0; // now using lod minimum
    // fog_density = 0.034f;
    menu_sky_color = color_rgb_grayscale(36);
    menu_sky_bottom_color = color_rgb_grayscale(63);
    // art
    grayscale_mode = 0; // todo: make a grayscale biome
    // game
    zox_game_type = zox_game_mode_3D;
    game_rule_attach_to_character = 1;
    zox_experience_max_start = 10;
    // graphs
    zox_visualize_sounds = 0;
    // logs
    // regen_rate = 10;
    // zox_camera_state_free | zox_camera_state_first_person | zox_camera_state_third_person | zox_camera_state_ortho | zox_camera_state_topdown | zox_camera_state_2D
    zox_game_camera_mode = zox_camera_state_first_person;
    // issue: npcs can walk outside the bounds of the spawn zone atm, thus making them not be destroyed properly when moving away
    // NPCs
    is_characters_instanced = 1;
    disable_npc_hooks = 0;
    disable_npc_positioner = 0;
    // Physics
    {
        // friction3D = 9; // 560;
        //air_friction3D = 1; // 40;
        // zox_jump_power = 4;
        run_accceleration = 2.2;
        backwards_multiplier = 0.7f;
        player_movement_power = (float2) { 14, 14 };
        max_velocity3D = (float2) { 1.08f, 1.28f };     // the old move reached these at 60fps (tst move_feel_zoxel)
    }
    zoxel_settings_uis();
    // Gameplay
    // hit_terrain_color = (color) { 2, 2, 2, 255 };
    hit_character_color = (color) { 155, 45, 45, 255 };
    hit_block_vox_color = (color) { 55, 135, 185, 255 };
}

// todo: spawn_prefab_hook -> spawn after settings are set here in GameModule
// log types
// #define zox_enable_log_ios
// #define zox_enable_log_input
// #define zox_enable_log_ui
// #define zox_enable_log_shader
// set_prefab_debug_label(world, &zox_dbg_ui_canvas);
// set_prefab_debug_label(world, &debug_ui_raycast_chunk3);
// set_prefab_debug_label(world, &debug_ui_player);
// set_prefab_debug_label(world, &debug_label_chunk_link);
// set_prefab_debug_label(world, &debug_ui_raycasting);
// set_prefab_debug_label(world, &debug_ui_system_times);
// get_debug_label_app
// set_prefab_debug_label(world, &debug_ui_memory);
// set_prefab_debug_label(world, &get_label_realm_colors);
// set_prefab_debug_label(world, &get_label_player_element_links);
// set_prefab_debug_label(world, &get_label_player_stats);
// set_prefab_debug_label(world, &get_label_player_items);
// set_prefab_debug_label(world, &get_label_player_skills);
// set_prefab_debug_label(world, &get_label_player_actions);
// set_prefab_debug_label(world, &get_label_player_quests);
// set_prefab_debug_label(world, &debug_label_lods);
// set_prefab_debug_label(world, &debug_label_collisions);
// set_prefab_debug_label(world, &debug_label_app);
// set_prefab_debug_label(world, &debug_ui_single_npc);

