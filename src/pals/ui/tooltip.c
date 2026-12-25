// a pal's icon hovered, in the window or the action bar: its name and level
void pal_icon_tooltip_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SelectState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SelectState, state);
        const entity pal = state->value == zox_state_select_active ? zox_get_link(world, e, DataLink) : 0;
        if (!zox_valid(pal) || !zox_has(pal, PalOrder)) {
            continue;
        }
        const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
        const entity tooltip = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(Tooltip)) : 0;
        if (zox_valid(tooltip)) {
            char text[128], name[64];
            snprintf(text, sizeof(text), "[%s] lvl [%i]", pal_name(world, pal, name, sizeof(name)), pal_level(world, pal));
            set_tooltip_text(world, e, tooltip, text);
        }
    }
    zox_sys_on_end();
} zoxd_system(pal_icon_tooltip_system);
