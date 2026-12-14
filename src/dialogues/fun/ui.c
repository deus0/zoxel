void link_dialogue_run_to_ui(
    ecs* world,
    entity run,
    entity ui)
{
    zox_link(world, ui, DialogueProcess, run);
    zox_link(world, run, DialogueUI, ui);
}

// picks a choice of the line a dialogue is at (its option node, a DialogueOptionNode it links): it goes on to that reply
void dialogue_choose(ecs* world, entity process, entity option) {
    zox_link(world, process, NextNodeLink, option);
    delayed_node_end(world, process);
}

// removes a dialogue footer's choice buttons (those with a NodeLink)
void clear_dialogue_choices(ecs* world, entity footer) {
    iter it = zox_children(world, footer);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], DialogueButton) && zox_get_link(world, it.entities[i], NodeLink)) {
                zox_delete(it.entities[i]);
            }
        }
    }
}

// Next, or a choice (its NodeLink)
void on_click_dialogue_button(
    ecs *world,
    ClickEventData data)
{
    // get window
    entity window = zox_get_parent_by_id(
        world,
        data.clicked,
        zox_id(Window));
    if (!zox_valid(window)) {
        zox_loge("Invalid Dialogue Window [%s]",
            zox_getn(window));
        return;
    }
    entity process = zox_get_link(world, window, DialogueProcess);
    if (!zox_valid(process)) {
        zox_log("Window [%s] has Invalid dialogue_run [%s]",
            zox_getn(window),
            zox_getn(process));
        return;
    }
    const entity option = zox_get_link(world, data.clicked, NodeLink);
    if (option) {
        clear_dialogue_choices(world, zox_get_parent(world, data.clicked));
        dialogue_choose(world, process, option);
        return;
    }
    delayed_node_end(world, process);
}

void on_closed_dialogue_ui(ecs* world, ClickEventData data) {
    // get window
    entity window = zox_get_parent_by_id(
        world,
        data.clicked,
        zox_id(Window));
    if (!zox_valid(window)) {
        zox_loge("Invalid Dialogue Window [%s]",
            zox_getn(window));
        return;
    }
    entity runner = zox_get_link(world, window, DialogueProcess);
    // entity runner = zox_getv(window, DialogueProcessLink);
    if (!zox_valid(runner)) {
        zox_loge("[on_closed_dialogue_ui] runner Invalid");
        return;
    }
    // exit tree when closed window
    request_node_exit(world, runner);
}

// a speech line wrapped to a text box of box's size, cut to its rows (... if it doesn't fit), into out
static inline void dialogue_text_wrap(ecs* world, entity text_ui, int2 box, const char* text, char* out, int size) {
    snprintf(out, size, "%s", text);
    if (zox_has(text_ui, TextWrap)) {
        text_wrap(out, text_columns_in(world, text_ui, box));
        text_truncate(out, text_rows_in(world, text_ui, box));
    }
}
