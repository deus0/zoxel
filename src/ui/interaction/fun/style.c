// an element style's selected and active colours (ui fun/style.c)
color style_selected_fill(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e && zox_has(e, SelectedFillColor) ? zox_getv(e, SelectedFillColor) : color_white;
}

color style_selected_outline(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e && zox_has(e, SelectedOutlineColor) ? zox_getv(e, SelectedOutlineColor) : color_white;
}

color style_active(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e && zox_has(e, ActiveColor) ? zox_getv(e, ActiveColor) : color_white;
}

void set_style_selected(ecs* world, entity style, color fill, color outline, color active) {
    zox_setv(style, SelectedFillColor, fill);
    zox_setv(style, SelectedOutlineColor, outline);
    zox_setv(style, ActiveColor, active);
}
