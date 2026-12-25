// manual test: dialogue_choices, a gamepad selects a line's choices (ins/ui.c spawn_dialogue_choices)
//  - a dialogue window on the fixture canvas, its pad on Next; a line with two choices typed out: the pad moves to the
//      first of them
//  - the choices cleared, as the next line does: the pad's back on Next
//  - before: it stayed on Next, hidden while there are choices, and A did nothing (tst npc_talk, 2026-12-25)
//  - run: bash bsh/tst.sh dialogue_choices
static byte zox_tst_dialogue_choices_ready(ecs* world) {
    static int step;
    static entity pad, window, next, footer;
    zox_tst_progress(step);
    switch (step) {
        case 0: {
            zox_tst_waiting = "the fixture canvas";
            const entity canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            pad = zox_ins(world, prefab_device);
            zox_add(pad, Gamepad);
            zox_setv(pad, Target, 0);
            prefab_add_navigator(world, pad);
            zox_set_parent(world, pad, dbg_player);
            zox_remove(pad, Disabled);
            zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
            window = spawn_dialogue_ui(world, canvas, 0, 0);
            zox_add(pad, Navigator);
            break;
        }
        case 1: {
            zox_tst_waiting = "the pad on Next";
            next = zox_get_child_by_id_recursive(world, window, zox_id(DialogueButton));
            if (!zox_valid(next) || zox_getv(pad, Target) != next) {
                return 0;
            }
            footer = zox_get_parent(world, next);
            const entity line = zox_new();
            zox_link(world, line, NodeLink, spawn_node_option(world, "Yes"));
            zox_link(world, line, NodeLink, spawn_node_option(world, "No"));
            // said to its end, its choices come as they do in a game: mid frame, from the text's observer
            const entity process = zox_new();
            zox_link(world, process, CurrentNodeLink, line);
            zox_link(world, window, DialogueProcess, process);
            const entity text = zox_get_link(world, window, DialogueLabel);
            set_TargetText(world, text, "Well");
            zox_setv(text, AnimateTextBegin, zox_current_time);
            break;
        }
        case 2: {
            zox_tst_waiting = "the pad on the first choice";
            const entity target = zox_getv(pad, Target);
            const entity option = zox_valid(target) ? zox_get_link(world, target, NodeLink) : 0;
            if (!option) {
                return 0;
            }
            zox_tst_check(!strcmp(zox_getv(option, ZoxName), "Yes"), "the pad's on [%s], not the first choice",
                zox_getv(option, ZoxName));
            clear_dialogue_choices(world, footer);
            break;
        }
        case 3:
            zox_tst_waiting = "the pad back on Next";
            return zox_getv(pad, Target) == next;
    }
    step++;
    return 0;
}
