// tst: load_lids, loading closes the player's eyes and opens them once playing (load_lids_system, CameraLids, 2D)
//  - from boot into a new game: its camera's lids watched each frame
//  - while loading (load_dark) they reach shut (1), the "Loading" ui up; once playing and the player spawned, they
//    open (0) and loading lets go of them (load_lids 0)
//  - the load ui's second text, under it: Chunks [loaded/near] counting (load_ui_chunks_system), a shot of it in
//    tst/load_ui.bmp
//  - run: bash bsh/tst.sh load_lids
extern char zox_screenshot_request[256];
float zox_tst_lload_max = 0;
byte zox_tst_lload_shut_loading = 0;
byte zox_tst_lload_ui_shut = 0;
double zox_tst_lload_spawned = 0;
byte zox_tst_lload_chunks_counted = 0;  // its chunks text read a count past 0, under the load ui
byte zox_tst_lload_shot = 0;
byte zox_tst_lload_bar_found = 0;
byte zox_tst_lload_bar_bounds_valid = 0;
int4 zox_tst_lload_bar_bounds = { 0 };
int4 zox_tst_lload_chunks_bounds = { 0 };

byte zox_tst_load_lids_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
    if (zox_valid(camera) && zox_has(camera, CameraLids)) {
        const float lids = zox_getv(camera, CameraLids);
        zox_tst_lload_max = float_max(zox_tst_lload_max, lids);
        zox_tst_lload_shut_loading |= load_dark && lids >= 1;
        const entity canvas = zox_get_link(world, player, CanvasLink);
        const entity load_ui = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(LoadUI)) : 0;
        zox_tst_lload_ui_shut |= lids >= 1 && zox_valid(load_ui);
        zox_tst_lload_bar_found |= zox_valid(load_ui) && zox_valid(zox_get_child_by_id(world, load_ui, zox_id(LoadUIBar)));
        const entity chunks = zox_valid(load_ui) ? zox_get_child_by_id(world, load_ui, zox_id(LoadUIChunks)) : 0;
        if (zox_valid(chunks) && zox_has(chunks, TextData) && zox_stream_end_loaded > 0 && !zox_tst_lload_chunks_counted) {
            char* text = get_zext_text(zox_get(chunks, TextData));
            uint loaded = 0, total = 0;
            if (text && sscanf(text, "Chunks [%u/%u]", &loaded, &total) == 2 && loaded > 0 && total > 0) {
                zox_tst_lload_chunks_counted = 1;
                zox_log("[tst] load_lids: the load ui reads [%s]", text);
            }
            free(text);
        }
        if (zox_tst_lload_chunks_counted && !zox_tst_lload_shot && !zox_screenshot_request[0]) {
            const entity bar = zox_get_child_by_id(world, load_ui, zox_id(LoadUIBar));
            CanvasViewport viewport;
            zox_tst_lload_bar_bounds_valid = get_canvas_viewport(world, canvas, &viewport) && zox_valid(bar) &&
                zox_valid(chunks) && zox_has(bar, Position2) && zox_has(chunks, Position2);
            if (zox_tst_lload_bar_bounds_valid) {
                zox_tst_lload_bar_bounds = get_element_pointer_bounds(world, &viewport, bar, zox_getv(bar, Position2),
                    zox_getv(bar, LayoutSize));
                zox_tst_lload_chunks_bounds = get_element_pointer_bounds(world, &viewport, chunks, zox_getv(chunks, Position2),
                    zox_getv(chunks, LayoutSize));
            }
            zox_tst_lload_shot = 1;
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("load_ui.bmp"));
        }
    }
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the eyes to open playing";
    if (!zox_tst_lload_spawned) {
        zox_tst_lload_spawned = zox_current_time;
    }
    zox_tst_progress(zox_valid(camera) ? zox_getv(camera, CameraLids) : -1);
    return zox_valid(camera) && !load_lids && zox_getv(camera, CameraLids) == 0;
}

void zox_tst_load_lids_check(ecs* world) {
    const entity player = zox_players[0];
    const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
    const float lids = zox_valid(camera) && zox_has(camera, CameraLids) ? zox_getv(camera, CameraLids) : -1;
    zox_log("[tst] load_lids: most shut [%.2f], shut loading [%i], with the load ui [%i], now [%.2f]", zox_tst_lload_max,
        zox_tst_lload_shut_loading, zox_tst_lload_ui_shut, lids);
    zox_tst_check(zox_tst_lload_shut_loading, "the eyes never shut loading (most [%.2f])", zox_tst_lload_max);
    zox_tst_check(zox_tst_lload_ui_shut, "the load ui was never up with the eyes shut");
    zox_tst_check(zox_tst_lload_chunks_counted, "the load ui's chunks text, under it, never counted chunks loaded");
    zox_tst_check(zox_tst_lload_bar_found, "the load ui has no loading bar");
    zox_tst_check(zox_tst_lload_bar_bounds_valid, "the loading bar and chunk text had no screen bounds");
    if (zox_tst_lload_bar_bounds_valid) {
        const int bar_height = zox_tst_lload_bar_bounds.w - zox_tst_lload_bar_bounds.z;
        const int text_height = zox_tst_lload_chunks_bounds.w - zox_tst_lload_chunks_bounds.z;
        zox_tst_check(bar_height >= text_height * 3 / 4, "the loading bar is [%i] high next to [%i] text", bar_height, text_height);
        zox_tst_check(zox_tst_lload_bar_bounds.w <= zox_tst_lload_chunks_bounds.z,
            "the loading bar overlaps the chunk text");
    }
    int2 shot_size = int2_zero;
    byte* pixels = zox_load_bmp(zox_tst_path("load_ui.bmp"), &shot_size);
    int bright = 0;
    if (pixels && zox_tst_lload_bar_bounds_valid) {
        for (int y = zox_tst_lload_bar_bounds.z; y <= zox_tst_lload_bar_bounds.w; y++) {
            for (int x = zox_tst_lload_bar_bounds.x; x <= zox_tst_lload_bar_bounds.y; x++) {
                if (x < 0 || y < 0 || x >= shot_size.x || y >= shot_size.y) {
                    continue;
                }
                const byte* pixel = zox_tst_pixel(pixels, shot_size, x, shot_size.y - 1 - y);
                bright += pixel[0] < 180 && pixel[1] > 80 && pixel[2] > 80;
            }
        }
    }
    zox_tst_check(bright > 20, "only [%i] visible loading-bar pixels in its screen region", bright);
    free(pixels);
    zox_tst_check(lids == 0 && !load_lids && !load_dark, "playing, the eyes aren't open [%.2f] (loading has them [%i])", lids, load_lids);
}

void zox_tsts_huds_load_lids() {
    zox_tst_add("load_lids", zox_tst_load_lids_ready, zox_tst_load_lids_check, 120);
    zox_tst_set_args("load_lids", "--window 256x256");
    zox_tst_set_app("load_lids");
}
