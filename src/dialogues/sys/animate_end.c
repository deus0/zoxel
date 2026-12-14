// on the text entity, main thread: the next button, or the line's choices, pops in (ui_pop_in spawns a tween)
// an observer on AnimateTextEnded (non fragmenting, removed after)
void animate_text_end_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, AnimateTextEnded);
        entity window = zox_get_parent_by_id(
            world,
            e,
            zox_id(Window));
        entity next_button = zox_get_child_by_id_recursive(
            world,
            window,
            zox_id(DialogueButton));
        if (!zox_valid(next_button)) {
            zox_loge("Could not find next_button for Dialogue Text [%s]", zox_get_name(e));
            continue;
        }
        // a line with choices: their buttons, not Next
        const entity process = zox_get_link(world, window, DialogueProcess);
        const entity node = zox_valid(process) ? zox_get_link(world, process, CurrentNodeLink) : 0;
        if (node && spawn_dialogue_choices(world, zox_get_parent(world, next_button), node)) {
            continue;
        }
        set_children_by_id_byte(
            world,
            next_button,
            zox_id(Invisible),
            0);
        ui_pop_in(world, next_button);
    }
}
