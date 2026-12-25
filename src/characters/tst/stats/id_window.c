// tst: id_window, the player's id window: who they are a line each, their name first (stats/ui/ins/id.c)
//  - unmade data reads none, a linked race reads its name (RaceLink)
//  - its mug shot, a render frame of its head (stats/ui/ins/mugshot.c)
//  - it opens without a flash (zox_frames_flash): its mug shot's camera drew onto the screen till its texture was
//    linked, its grey clear at the bottom left and the view blanked, its first two frames (vulkan; gl drew nowhere)
//  - saves tst/id_window.bmp to look at, its opening frames too if they flashed
//  - narrowed by its right handle, it's scaled to fit (ScaleToFit): its mug shot (its texture its size) and its text's
//    font smaller (tst/id_window_resized.bmp)
//  - run: bash bsh/tst.sh id_window
byte zox_tst_id_stage = 0;
double zox_tst_id_time = 0;
entity zox_tst_id_window = 0;
char zox_tst_id_before[256];
char zox_tst_id_after[256];
entity zox_tst_id_mug = 0, zox_tst_id_handle = 0;
int zox_tst_id_mug_before = 0, zox_tst_id_width = 0;
byte zox_tst_id_shrunk = 0;

// its lines' glyphs respawned at its font, uploaded (a new font respawns them: text_fit_system)
static byte zox_tst_id_glyphs_shown(ecs* world, entity lines) {
    int count = 0;
    iter it = zox_children(world, lines);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity glyph = it.entities[i];
            if (zox_has(glyph, Glyph)) {
                if (zox_getv(glyph, LayoutSize).y != zox_getv(lines, TextFontSize) || !zox_getv(glyph, TextureGPULink)) {
                    zox_children_end(it);
                    return 0;
                }
                count++;
            }
        }
    }
    return count > 0;
}

// its lines, the text on its body
static entity zox_tst_id_lines(ecs* world) {
    const entity body = zox_get_child_by_id(world, zox_tst_id_window, zox_id(WindowBody));
    return body ? zox_get_child_by_id(world, body, zox_id(TextData)) : 0;
}

static byte zox_tst_id_mesh_ready(ecs* world, entity character) {
    const entity skeleton = get_skeleton(world, character);
    const entity source = zox_valid(skeleton) ? zox_get_link(world, skeleton, ActiveMesh) : 0;
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    if (!zox_valid(source) || !zox_valid(head) || !zox_has(source, Mesh) || !mesh_index_count(world, source)) {
        return 0;
    }
    if (zox_has(source, GpuMesh)) {
        const guint2 buffers = zox_getv(source, MeshGPULink);
        return buffers.x && buffers.y && zox_getv(source, ColorsGPULink);
    }
    const MeshIndicies* indicies = zox_get(source, MeshIndicies);
    const MeshVertices* vertices = zox_get(source, MeshVertices);
    const MeshColors* colors = zox_get(source, MeshColors);
    return indicies && vertices && colors && indicies->value && vertices->value && colors->value;
}

byte zox_tst_id_window_ready(ecs* world) {
    if (!zox_tst_id_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        const entity character = zox_tst_player_character(world);
        if (!zox_tst_id_mesh_ready(world, character)) {
            zox_tst_waiting = "the character mesh for the mug shot";
            return 0;
        }
        // recorded from the frame before it opens (zox_frames_record)
        if (!zox_frames.wanted) {
            zox_frames_record(8);
            return 0;
        }
        if (!zox_frames.count) {
            return 0;
        }
        character_id_text(world, character, zox_tst_id_before, sizeof(zox_tst_id_before));
        zox_tst_id_window = spawn_player_menu_id(world, dbg_player);
        zox_tst_id_stage = 1;
        zox_tst_id_time = zox_current_time;
        return 0;
    }
    zox_tst_progress(zox_tst_id_stage);
    zox_tst_waiting = "the id window";
    if (zox_tst_id_stage == 1) {
        if (zox_current_time - zox_tst_id_time < 1.5 || zox_frames_recording()) {
            return 0;
        }
        // over 5% of the screen: the mug shot's grey was 9%, the view blanked 64%; its window laid out a frame late, its
        //  text a few pixels off for a frame, is 0.7% (3% on a small screen; todo: placed as it spawns)
        const zox_frames_flashed flashed = zox_frames_flash(24, 90);
        const int most = zox_frames.size.x * zox_frames.size.y / 20;
        if (flashed.pixels > most) {
            zox_frames_save(zox_tst_path("opening"));
        }
        zox_tst_check(flashed.pixels <= most, "its opening frame [%i] flashed [%i] pixels in [%i,%i]-[%i,%i] (saved as opening_*.png)",
            flashed.frame, flashed.pixels, flashed.box.x, flashed.box.y, flashed.box.z, flashed.box.w);
        zox_frames_clear();
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("id_window.bmp"));
        zox_tst_id_stage = 2;
        return 0;
    }
    if (zox_tst_id_stage == 2) {
        int count;
        zox_tst_id_handle = zox_tst_window_resize_handle(world, zox_tst_id_window, (float2) { 1, 0.5f }, &count);
        zox_tst_id_mug = zox_get_child_by_id_recursive(world, zox_tst_id_window, zox_id(RenderTexture));
        if (zox_screenshot_request[0] || !zox_tst_id_handle || !zox_tst_id_mug) {
            return 0;
        }
        // narrowed by a third
        zox_tst_id_mug_before = zox_getv(zox_tst_id_mug, LayoutSize).x;
        zox_tst_id_width = zox_getv(zox_tst_id_window, LayoutSize).x;
        zox_setv(zox_tst_id_handle, DraggingDelta, ((int2) { -zox_tst_id_width / 3, 0 }));
        zox_setv(zox_tst_id_handle, DraggableState, 1);
        zox_tst_id_stage = 3;
        return 0;
    }
    if (zox_tst_id_stage == 3) {
        zox_tst_waiting = "the id window narrowed";
        if (zox_getv(zox_tst_id_window, LayoutSize).x == zox_tst_id_width) {
            return 0;
        }
        zox_setv(zox_tst_id_handle, DraggableState, 0);
        zox_setv(zox_tst_id_handle, DraggingDelta, int2_zero);
        zox_tst_id_stage = 4;
        return 0;
    }
    if (zox_tst_id_stage == 4) {
        zox_tst_waiting = "its mug shot and text scaled to fit, its texture resized";
        const entity lines = zox_tst_id_lines(world);
        const int2 mug = zox_getv(zox_tst_id_mug, LayoutSize);
        if (mug.x >= zox_tst_id_mug_before || !int2_equals(zox_getv(zox_tst_id_mug, TextureSize), mug) || !lines ||
            !zox_has(lines, PanFontSize) || zox_getv(lines, TextFontSize) >= zox_getv(lines, PanFontSize).x ||
            !zox_tst_id_glyphs_shown(world, lines)) {
            return 0;
        }
        zox_tst_id_shrunk = 1;
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("id_window_resized.bmp"));
        zox_tst_id_stage = 5;
        return 0;
    }
    if (zox_tst_id_stage == 5) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        // a race made up for it, linked
        const entity character = zox_tst_player_character(world);
        const entity race = zox_new();
        set_ZoxName(world, race, "Elf");
        zox_link(world, character, RaceLink, race);
        zox_tst_id_stage = 6;
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    character_id_text(world, character, zox_tst_id_after, sizeof(zox_tst_id_after));
    return 1;
}

void zox_tst_id_window_check(ecs* world) {
    zox_log("[tst] id before [%s]", zox_tst_id_before);
    zox_tst_check(zox_valid(zox_tst_id_window) && zox_has(zox_tst_id_window, MenuId), "no id window");
    // its mug shot, a render frame on its body
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    zox_tst_check(zox_valid(skeleton) && zox_valid(zox_tst_id_window) &&
        zox_valid(zox_get_child_by_id_recursive(world, zox_tst_id_window, zox_id(RenderTexture))), "the id window has no mug shot");
    zox_tst_check(strstr(zox_tst_id_before, "name ") == zox_tst_id_before && !strstr(zox_tst_id_before, "name none") && strstr(zox_tst_id_before, "\nlevel "), "it doesn't start with its name (from its seed) and level [%s]", zox_tst_id_before);
    zox_tst_check(strstr(zox_tst_id_before, "race none") && strstr(zox_tst_id_before, "class none") &&
        strstr(zox_tst_id_before, "job none") && strstr(zox_tst_id_before, "clan none"), "unmade data doesn't read none");
    zox_tst_check(zox_tst_id_shrunk, "narrowed, its mug shot and text didn't shrink");
    zox_tst_check(strstr(zox_tst_id_after, "race Elf") != NULL, "a linked race reads [%s], not its name", zox_tst_id_after);
}
