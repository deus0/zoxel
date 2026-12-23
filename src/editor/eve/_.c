#include "menubar.c"
#include "input.c"

static void editor_menubar_spawn_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, EditorMenubarDirty);
        if (!zox_get_child_by_id(world, e, zox_id(Menubar))) {
            spawn_editor_menubar(world, e);
        }
    }
}

// a hierarchy row's right click: a menu for its entity (a graph's, or a node's in one: open it, save it)
static void editor_context_open_graph(ecs* world, ClickEventData event) {
    const entity graph = context_menu_target(world, event.clicked);
    const entity canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    if (zox_valid(graph) && canvas) {
        editor_open_graph(world, event.clicker, canvas, graph);
    }
}

static void editor_context_save_graph(ecs* world, ClickEventData event) {
    const entity graph = context_menu_target(world, event.clicked);
    if (zox_valid(graph)) {
        char* path = nodegraph_file(world, graph);
        if (save_nodegraph(world, graph, path)) {
            zox_log("+ saved graph [%s]", path);
        }
        free(path);
    }
}

// a right click on a nodegraph's view (its pan input, PanMenuPoint where): its menu, once its panels are placed (none is
//  under a click between, and a redraw would take the menu)
static void nodegraph_view_menu_delayed(ecs* world, entity list) {
    const entity window = zox_valid(list) ? zox_get_parent_by_id(world, list, zox_id(NodegraphUI)) : 0;
    if (!window) {
        return;
    }
    if (zox_getv(window, NodegraphRedraw)) {
        delay_event(world, &nodegraph_view_menu_delayed, list, 0);
        return;
    }
    nodegraph_view_menu(world, list, zox_getv(list, Clicker), zox_getv(list, PanMenuPoint));
}

static void nodegraph_view_right_click_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        nodegraph_view_menu_delayed(world, e);
    }
}

static void hierarchy_right_click_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity row = it->entities[i];
        const entity graph = get_nodegraph_root(world, zox_get_link(world, row, RowTargetLink));
        const entity canvas = zox_get_parent_by_id(world, row, zox_id(Canvas));
        if (!graph || !canvas) {
            continue;   // only graphs have one yet
        }
        char title[64];
        get_editor_entity_label(world, graph, title, sizeof(title));
        const entity menu = spawn_context_menu(world, canvas, zox_getv(row, Clicker), title, graph, 2);
        spawn_menu_item(world, menu, "open graph", (ClickEvent) { editor_context_open_graph });
        spawn_menu_item(world, menu, "save graph", (ClickEvent) { editor_context_save_graph });
        zox_add(menu, EditorThemeDirty);
    }
}

static void editor_theme_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        editor_theme(world, it->entities[i]);
        zox_remove(it->entities[i], EditorThemeDirty);
    }
}

static void editor_window_menu_hover_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        editor_window_menu_refresh(world, it->entities[i]);
    }
}

// the "FPS" setting (Video tab): the fps display top right, in every build
void app_initialize_editor(ecs* world, entity app) {
    setting_tags(world, spawn_setting_byte(world, app, "FPS", zox_fps_display), zox_id(SettingTabVideo),
        zox_id(SettingFPSDisplay));
}

void editor_settings_observer_callback(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, SettingFPSDisplay) && zox_has(e, SettingByte)) {
            zox_fps_display = zox_getv(e, SettingByte);
        }
    }
}

static void app_initialize_editor_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        app_initialize_editor(world, it->entities[i]);
    }
}

void zox_events_editor(ecs* world) {
    zox_on_add(editor_key_down_event, [in] inputs.DeviceButtonType, [none] inputs.KeyDown);
    zox_on_add(editor_menubar_spawn_event, [none] layouts.Canvas, [none] editor.EditorMenubarDirty);
    zox_on_add(editor_theme_event, [none] editor.EditorThemeDirty);
    zox_on_add(hierarchy_right_click_event, [none] interactions.RightClick, [none] editor.HierarchySlot);
    zox_on_add(nodegraph_view_right_click_event, [none] interactions.RightClick, [none] editor.NodegraphView);
    zox_on_add(nodegraph_value_submit_event, [none] texts.TextInputSubmitted, [none] editor.NodegraphValueField);
    zox_on_add(editor_window_menu_hover_event, [none] editor.EditorWindowMenu, [none] interactions.TriggerSelect);
    zox_on_add(nodegraph_play_select_event, [none] editor.NodegraphPlay, [none] interactions.TriggerSelect);
    zox_on_add(nodegraph_play_deselect_event, [none] editor.NodegraphPlay, [none] interactions.Deselect);
    zox_observer(music_editor_closed_event, EcsOnRemove, [in] core.Target, [none] editor.MusicEditor);
    zox_on_add(app_initialize_editor_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        editor_settings_observer_callback,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
