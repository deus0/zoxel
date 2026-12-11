void link_dialogue_run_to_ui(
    ecs* world,
    entity run,
    entity ui)
{
    zox_link(world, ui, DialogueProcess, run);
    zox_link(world, run, DialogueUI, ui);
}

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
