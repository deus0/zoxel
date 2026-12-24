// tst: editor, opens and uses the editor tools on the ui fixture's canvas (no realm, so it's quick)
//  - hierarchy (y): lists scene roots in slots, each targeting a unique, valid entity
//  - clicking a hierarchy row opens the inspector on its entity
//  - inspector: a row for the name, parent, children, then one per id (component, tag, pair),
//      every row targeting the inspected entity, shown component rows show their live label
//  - inspect_entity retargets it: the old rows are replaced by the new entity's rows
//  - closing the inspector, then inspect_entity, doesn't touch the deleted window (no errors)
//  - fps display (z) and debug label toggle on and off; the label's glyphs match its text and have finished textures
//  - with every tool closed, only the persistent menubar remains from the editor
//  - each stage waits on what it checks, not frames; the inspector's rows capped at 30 frames for the checks to say
//  - run: bash bsh/tst.sh editor
int zox_tst_editor_stage = 0;
int zox_tst_editor_frames = 0;
int zox_tst_editor_baseline = 0;
uint zox_tst_editor_errors = 0;
entity zox_tst_editor_target = 0;

static inline void zox_tst_editor_next() {
    zox_tst_editor_stage++;
    zox_tst_editor_frames = 0;
}

void zox_tst_editor_key(ecs* world, entity player, int32_t keycode) {
    const entity keyboard = zox_get_child_by_id(world, player, zox_id(Keyboard));
    const entity key = keyboard_get_key(world, keyboard, keycode);
    keyboard_set_key(world, key, 0);
    keyboard_set_key(world, key, 1);
}

// the list of an editor window (hierarchy or inspector)
entity zox_tst_editor_list(ecs* world, entity window) {
    const entity scrollview = zox_valid(window) ? zox_get_link(world, window, ScrollviewLink) : 0;
    return zox_valid(scrollview) ? zox_get_link(world, scrollview, ListUILink) : 0;
}

// counts the list's rows, and the rows not targeting target (if target is set)
int zox_tst_editor_rows(ecs* world, entity list, entity target, int* wrong) {
    int count = 0;
    *wrong = 0;
    iter it2 = zox_children(world, list);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity row = it2.entities[j];
            if (!zox_has(row, Target)) {
                continue;
            }
            count++;
            if (target && zox_getv(row, Target) != target) {
                (*wrong)++;
            }
        }
    }
    return count;
}

byte zox_tst_editor_ready(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    zox_tst_editor_frames++;
    const entity hierarchy = zox_tst_menu(world, canvas, zox_id(HierarchyUI));
    const entity inspector = zox_tst_menu(world, canvas, zox_id(InspectorUI));
    switch (zox_tst_editor_stage) {
        case 0:
            zox_tst_waiting = "the ui fixture's canvas";
            if (!zox_tst_ui_fixture_canvas(world)) {
                return 0;
            }
            break;
        case 1:
            zox_tst_editor_baseline = zox_tst_count_descendants(world, canvas);
            zox_log("[tst] canvas starts with [%i] entities, opening the hierarchy", zox_tst_editor_baseline);
            zox_tst_editor_key(world, player, zox_key_y);
            break;
        case 2: {
            zox_tst_waiting = "the hierarchy's rows";
            const entity list = zox_tst_editor_list(world, hierarchy);
            if (!list) {
                return 0;
            }
            entity slots[UINT8_MAX + 1];
            const int count = get_list_children_ordered(world, list, slots, UINT8_MAX + 1);
            if (!count || !zox_get_link(world, slots[0], RowTargetLink)) {
                return 0;
            }
            zox_tst_check(count == zox_getv(list, ListVisible) + 1, "wrong hierarchy slot count");
            for (int i = 0; i < count; i++) {
                const entity target = zox_get_link(world, slots[i], RowTargetLink);
                for (int j = 0; target && j < i; j++) {
                    zox_tst_check(target != zox_get_link(world, slots[j], RowTargetLink), "duplicate hierarchy target");
                }
            }
            const entity clickable = slots[0];
            zox_tst_check(zox_getv(clickable, ChildIndex) == 0 && !zox_has(clickable, Invisible),
                "first hierarchy slot is unavailable");
            zox_tst_editor_target = zox_get_link(world, clickable, RowTargetLink);
            zox_log("[tst] clicking hierarchy row [%s]", zox_getn(zox_tst_editor_target));
            zox_tst_click(world, player, clickable);
            break;
        }
        case 3:
        case 5: {
            // inspector rows: name, parent, children, then one per id, all targeting the entity
            zox_tst_waiting = zox_tst_editor_stage == 3 ? "the inspector, from the hierarchy" : "the inspector, retargeted";
            const entity list = zox_tst_editor_list(world, inspector);
            if (!zox_valid(list) || zox_getv(inspector, Target) != zox_tst_editor_target) {
                return 0;
            }
            int wrong;
            const int rows = zox_tst_editor_rows(world, list, zox_tst_editor_target, &wrong);
            const int expected = 3 + zox_get_ids_count(world, zox_tst_editor_target);
            if (rows != expected && zox_tst_editor_frames < 30) {
                return 0;
            }
            zox_log("[tst] inspector of [%s] has [%i] rows", zox_getn(zox_tst_editor_target), rows);
            zox_tst_check(rows == expected, "inspector of [%s] has [%i] rows, expected [%i]", zox_getn(zox_tst_editor_target), rows, expected);
            zox_tst_check(wrong == 0, "inspector of [%s] has [%i] rows targeting another entity", zox_getn(zox_tst_editor_target), wrong);
            if (zox_tst_editor_stage == 3) {
                zox_tst_editor_target = canvas;
                inspect_entity(world, canvas);
            } else {
                // shown component rows show their component's live label (inspector_label_system)
                int checked = 0;
                int stale = 0;
                iter it2 = zox_children(world, list);
                while (zox_children_next(it2)) {
                    for (int j = 0; j < it2.count; j++) {
                        const entity row = it2.entities[j];
                        if (!zox_has(row, ComponentTarget) || zox_has(row, Invisible)) {
                            continue;
                        }
                        const entity component = zox_getv(row, ComponentTarget);
                        const entity text = zox_get_child_by_id(world, row, zox_id(TextData));
                        if (!component || !zox_valid(text)) {
                            continue;
                        }
                        char* label = fetch_component_label(world, zox_tst_editor_target, component);
                        if (!is_zext((TextData*) zox_get(text, TextData), label)) {
                            stale++;
                        }
                        free(label);
                        checked++;
                    }
                }
                zox_tst_check(checked > 0, "inspector shows no component rows");
                zox_tst_check(stale == 0, "[%i] of [%i] shown component rows don't show their component's label", stale, checked);
            }
            break;
        }
        case 4:
            // waits a stage, so the retarget above goes through
            break;
        case 6:
            zox_log("[tst] closing the inspector");
            zox_tst_editor_key(world, player, zox_key_u);
            break;
        case 7:
            zox_tst_waiting = "the inspector to close";
            if (inspector) {
                return 0;
            }
            // inspecting with the inspector closed must not touch the deleted window
            zox_tst_editor_errors = zox_log_errors_count;
            inspect_entity(world, canvas);
            break;
        case 8:
            zox_tst_check(zox_log_errors_count == zox_tst_editor_errors,
                "inspect_entity with the inspector closed logged [%u] errors", zox_log_errors_count - zox_tst_editor_errors);
            zox_tst_editor_key(world, player, zox_key_z);
            canvas_toggle_ui(world, canvas, 0, spawn_game_debug_label);
            break;
        case 9: {
            zox_tst_waiting = "the fps display and debug label's finished font textures";
            const entity debug_label = zox_tst_menu(world, canvas, zox_id(GameDebugLabel));
            if (!zox_tst_menu(world, canvas, zox_id(FPSDisplay)) || !debug_label) {
                return 0;
            }
            const TextData* debug_text = zox_get(debug_label, TextData);
            const uint debug_glyphs = calculate_total_zigels(debug_text->value, debug_text->length);
            if (!debug_glyphs || zox_get_children_count_by_id(world, debug_label, zox_id(Glyph)) != debug_glyphs ||
                !zox_tst_text_drawn(world, debug_label)) {
                return 0;
            }
            zox_tst_text_verify(world, debug_label, "debug label");
            zox_tst_check(zox_tst_menu(world, canvas, zox_id(FPSDisplay)), "fps display didn't open");
            zox_tst_check(debug_label, "debug label didn't open");
            zox_tst_editor_key(world, player, zox_key_z);
            canvas_toggle_ui(world, canvas, debug_label, spawn_game_debug_label);
            zox_tst_editor_key(world, player, zox_key_y);
            break;
        }
        default: {
            zox_tst_waiting = "every editor tool to close";
            if (hierarchy ||
                inspector ||
                zox_tst_menu(world, canvas, zox_id(FPSDisplay)) ||
                zox_tst_menu(world, canvas, zox_id(GameDebugLabel)))
            {
                return 0;
            }
            const entity bar = zox_get_child_by_id(world, canvas, zox_id(Menubar));
            const int entities = zox_tst_count_descendants(world, canvas) - 1 - zox_tst_count_descendants(world, bar);            zox_tst_check(entities == zox_tst_editor_baseline,
                "with the editor closed the canvas has [%i] entities, it started with [%i]", entities, zox_tst_editor_baseline);
            return 1;
        }
    }
    zox_tst_editor_next();
    return 0;
}

void zox_tst_editor_check(ecs* world) {
    (void) world;
}

#if defined(zox_module_universe) && defined(zox_sdl)
// the ui fixture, its player a Player as a game's: the fps display shows on players' canvases (fps_display_show_system)
void zox_tst_editor_setup(void) {
    zox_tst_ui_fixture_setup();
    ecs* world = zox_tst_world;
    zox_add(dbg_player, Player);
    zox_setv(dbg_player, PlayerState, zox_player_state_main_menu);   // the menus; players' systems read it (virtual_joystick_system)
}
#endif

#include "hierarchy_fold.c"
#include "file_window.c"
#include "search.c"

#include "hierarchy_big.c"
#include "menubar.c"
#include "realm.c"
#include "hierarchy_spawned.c"
#include "inspector_shrink.c"
#include "files_move.c"
#include "hierarchy_prefabs.c"
#include "inspector_tooltip.c"
#include "nodegraph_view.c"
#include "nodegraph_sounds.c"
#include "nodegraph_capture.c"
#include "music_editor.c"
#include "title_icon.c"

void zox_tsts_editor() {
    zox_tst_add("editor_menubar", zox_tst_editor_menubar_ready, zox_tst_ui_fixture_check, 20);
#ifndef zox_module_universe
    // its realm is a game's (local_game): the full app
    zox_tst_add("editor_realm", zox_tst_editor_realm_ready, zox_tst_ui_fixture_check, 60);
    zox_tst_set_setup("editor_realm", NULL, 1);
    zox_tst_set_full("editor_realm");
#endif
    zox_tst_add("hierarchy_big", zox_tst_hierarchy_big_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("hierarchy_spawned", zox_tst_hierarchy_spawned_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("hierarchy_slots_hidden", zox_tst_hierarchy_slots_hidden_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("inspector_shrink", zox_tst_inspector_shrink_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("files_move", zox_tst_files_move_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("hierarchy_prefabs", zox_tst_hierarchy_prefabs_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("inspector_tooltip", zox_tst_inspector_tooltip_ready, zox_tst_ui_fixture_check, 15);
    zox_tst_add("nodegraph_capture", nodegraph_capture_ready, NULL, 120);
    zox_tst_set_tool("nodegraph_capture");
    zox_tst_set_app("nodegraph_capture");
    zox_tst_add("nodegraph_view", zox_tst_nodegraph_view_ready, zox_tst_nodegraph_view_check, 30);
    zox_tst_set_args("nodegraph_view", "--window 640x360");    // its layout needs the room
    zox_tst_add("nodegraph_layout", zox_tst_nodegraph_layout_ready, zox_tst_nodegraph_layout_check, 20);
    zox_tst_add("nodegraph_format", zox_tst_nodegraph_layout_ready, zox_tst_nodegraph_format_check, 20);
    zox_tst_add("nodegraph_pins", zox_tst_nodegraph_layout_ready, zox_tst_nodegraph_pins_check, 20);
    zox_tst_add("nodegraph_entries", zox_tst_nodegraph_layout_ready, zox_tst_nodegraph_entries_check, 20);
    zox_tst_add("nodegraph_regeneration", zox_tst_nodegraph_regeneration_ready, NULL, 40);
    zox_tst_add("nodegraph_edit", zox_tst_nodegraph_edit_ready, zox_tst_nodegraph_edit_check, 40);
    zox_tst_add("nodegraph_values", zox_tst_nodegraph_values_ready, zox_tst_nodegraph_values_check, 40);
    zox_tst_add("nodegraph_save", zox_tst_nodegraph_save_ready, zox_tst_nodegraph_save_check, 30);
    zox_tst_add("nodegraph_sounds", zox_tst_nodegraph_sounds_ready, NULL, 40);
    zox_tst_add("music_editor", zox_tst_music_editor_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args("music_editor", "--window 640x360");    // its layout needs the room
    zox_tst_add("graph_files", zox_tst_graph_files_ready, zox_tst_graph_files_check, 30);
    zox_tst_set_setup("nodegraph_layout", NULL, 1);
    zox_tst_add("title_icon", zox_tst_title_icon_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("editor", zox_tst_editor_ready, zox_tst_editor_check, 60);
    zox_tst_add("hierarchy_fold", zox_tst_hierarchy_fold_ready, zox_tst_hierarchy_fold_check, 20);
    zox_tst_add("hierarchy_roots", zox_tst_hierarchy_roots_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("file_window", zox_tst_file_window_ready, zox_tst_file_window_check, 20);
    zox_tst_add("file_window_resources", zox_tst_file_window_resources_ready, zox_tst_file_window_resources_check, 20);
    zox_tst_add("hierarchy_search", zox_tst_hierarchy_search_ready, zox_tst_hierarchy_search_check, 20);
    zox_tst_add("files_search", zox_tst_files_search_ready, zox_tst_files_search_check, 20);
    zox_tst_add("inspector_search", zox_tst_inspector_search_ready, zox_tst_hierarchy_search_check, 20);
    static const char* app_tests[] = {
        "editor_menubar", "hierarchy_big", "hierarchy_spawned", "hierarchy_slots_hidden",
        "inspector_shrink", "files_move", "hierarchy_prefabs", "inspector_tooltip", "nodegraph_view", "nodegraph_edit", "nodegraph_values", "nodegraph_save", "nodegraph_sounds", "music_editor", "nodegraph_regeneration", "graph_files", "title_icon", "editor",
        "hierarchy_fold", "hierarchy_roots", "file_window", "file_window_resources", "hierarchy_search",
        "files_search", "inspector_search"
    };
    // the menus, no game; in editor's own build the ui fixture
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_setup(app_tests[i], zox_tst_ui_setup_or(NULL), 1);
        zox_tst_ui_set_app(app_tests[i]);
    }
    zox_tst_set_args("nodegraph_sounds", "--window 1600x480");     // its three nodes in view
#if defined(zox_module_universe) && defined(zox_sdl)
    zox_tst_set_setup("editor", zox_tst_editor_setup, 1);
#endif
}
