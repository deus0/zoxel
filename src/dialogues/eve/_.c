#include "look.c"
#include "layout.c"
// TODO: Add dialogue condition node

// a choice taken: its option node moves straight on to its reply
void dialogue_option_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity node = zox_get_link(world, e, CurrentNodeLink);
        if (node && zox_has(node, DialogueOptionNode)) {
            delay_event(world, &delayed_node_end, e, 0.05);
        }
    }
}

void zox_events_dialogues(ecs* world) {
    zox_on_add(dialogue_option_event, [none] nodes.NodeRun, [none] core.Begin);
    zox_observe(on_removed_dialogue_process, EcsOnRemove, [none] dialogues.DialogueProcess);
    // a window's body sized (window_layout adds it after it sets the size)
    zox_on_add(dialogue_ui_layout_event, [none] windows.WindowBody, [none] layouts.LayoutSizeDirty);
}
