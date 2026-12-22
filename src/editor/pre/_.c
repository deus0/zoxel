#include "hierarchy.c"
#include "files.c"
#include "inspector.c"
#include "label.c"

entity prefab_inspector;
entity prefab_nodegraph_window;
entity prefab_nodegraph_wave;
entity prefab_hierarchy;
entity prefab_files;
entity prefab_button_hierarchy;
entity prefab_game_debug_label;

void prefab_add_active_state(ecs* world, entity e, color active) {
    zox_set(e, ActiveState, { 0 });
    color base = zox_getv(e, OutlineColor);
    zox_set(e, ElementOutlineColor, { base });
    zox_set(e, ActiveColor, { active });
    // zox_log("Set prefab [%s] outline color [%ix%ix%ix%i]", zox_get_name(e), base.r, base.g, base.b, base.a);
}


entity spawn_prefab_button_hierarchy(ecs* world, entity p) {
    zox_prefab_child(p);
    zox_prefab_name("button_hierarchy");
    prefab_add_active_state(world, e, style_active(world, zox_id(Button)));
    return e;
}

// a sound node's wave: a button with no click of its own over what it plays
entity spawn_prefab_nodegraph_wave(ecs* world) {
    const entity e = spawn_prefab_button(world, prefab_element_frame);
    zox_prefab_name("nodegraph_wave");
    zox_remove(e, ClickMakeSound);
    zox_add(e, NodegraphStepIcon);
    zox_add(e, NodegraphPlay);
    zox_setv(e, FrameCorner, 5);
    zox_setv(e, OutlineThickness, 2);
    return e;
}

void spawn_prefabs_editor(ecs* world) {
    prefab_hierarchy = spawn_prefab_hierarchy(world, prefab_window_textured);
    prefab_files = spawn_prefab_files(world, prefab_window_textured);
    prefab_inspector = spawn_prefab_inspector(world, prefab_window_textured);
    prefab_nodegraph_window = spawn_prefab_nodegraph_window(world, prefab_window_textured);
    prefab_nodegraph_wave = spawn_prefab_nodegraph_wave(world);
    prefab_button_hierarchy = spawn_prefab_button_hierarchy(world, prefab_button);
    prefab_game_debug_label = spawn_prefab_game_debug_label(world, prefab_label2t);
}
