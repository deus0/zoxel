// a picked slot's frame (LitFrame, ActiveState): the action bar's, a button whose window's open. It grows out of its row, filled with the strong colour of what's in it (its style's), its edge
//  breathing between that and its light; let go of, it sinks back. How far it is, its scale tells (LocalScale1)
#define frame_lit_speed 16.0f      // of what's left, a second
#define frame_lit_scale 0.16f      // how much bigger, the gap to the next slot's
#define frame_lit_breath 3.2f      // radians a second

void frame_lit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveState);
    zox_sys_in(ElementFillColor);
    zox_sys_in(ElementOutlineColor);
    zox_sys_out(FillColor);
    zox_sys_out(OutlineColor);
    const float step = 1 - expf(-frame_lit_speed * (float) zox_delta_time);
    const float breath = 0.5f + 0.5f * sinf((float) fmod(zox_current_time * frame_lit_breath, 2 * M_PI));
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveState, active);
        zox_sys_i(ElementFillColor, idle_fill);
        zox_sys_i(ElementOutlineColor, idle_outline);
        zox_sys_o(FillColor, fill);
        zox_sys_o(OutlineColor, outline);
        const float scale = zox_has(e, LocalScale1) ? zox_getv(e, LocalScale1) : 1, before = (scale - 1) / frame_lit_scale;
        if (!active->value && before <= 0) {
            continue;
        }
        const float to = active->value ? 1 : 0;
        float k = before + (to - before) * step;
        k = fabsf(to - k) < 0.01f ? to : k;
        const entity linked = zox_get_link(world, e, ElementStyleLink);
        const entity style = linked ? linked : element_style(world, zox_id(Frame));
        if (!style || !zox_has(style, SelectedFillColor) || !zox_has(style, ActiveColor)) {
            continue;
        }
        fill->value = color_mix(zox_getv(style, SelectedFillColor), idle_fill->value, k);
        outline->value = color_mix(color_mix(zox_getv(style, ActiveColor), zox_getv(style, SelectedFillColor), 0.4f + 0.6f * breath), idle_outline->value, k);
        zox_setv(e, LocalScale1, 1 + k * frame_lit_scale);
    }
    zox_sys_on_end();
} zoxd_system(frame_lit_system);
