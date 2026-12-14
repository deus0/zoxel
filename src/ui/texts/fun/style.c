// an element style's text colours (ui fun/style.c)
color style_font(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e && zox_has(e, FontFillColor) ? zox_getv(e, FontFillColor) : color_white;
}

color style_font_outline(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e && zox_has(e, FontOutlineColor) ? zox_getv(e, FontOutlineColor) : color_black;
}

void set_style_fonts(ecs* world, entity style, color font, color font_outline) {
    zox_setv(style, FontFillColor, font);
    zox_setv(style, FontOutlineColor, font_outline);
}
