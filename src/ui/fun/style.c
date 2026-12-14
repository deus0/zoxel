// the ui style (doc/modules/uis.md): its children are element styles, each tagged as the element it styles (Element,
//  Button, Header..) and holding its colours (FillColor, OutlineColor, FontFillColor..)
//  - each ui module spawns its elements' styles at its import, before its prefabs read them
//  - a styled element reads its style as it spawns and links it (ElementStyleLink); the ui style links its canvases
//    (UiStyleLinks), and a change (Dirty on it) restyles the ui there (eve/style.c)
entity ui_style = 0;

entity spawn_ui_style(ecs* world) {
    const entity e = zox_new();
    zox_add(e, UiStyle);
    zox_set_unique_name(e, "ui_style");
    return e;
}

// an element's style, tagged as it (kind): disabled, so no element system or observer matches it
entity spawn_element_style(ecs* world, entity kind, color fill, color outline) {
    const entity e = zox_new();
    zox_add_id(e, kind);
    zox_setv(e, FillColor, fill);
    zox_setv(e, OutlineColor, outline);
    zox_set_parent(world, e, ui_style);
    zox_disable(e);
    return e;
}

entity element_style(ecs* world, entity kind) {
    return zox_valid(ui_style) ? zox_get_child_by_id(world, ui_style, kind) : 0;
}

color style_fill(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e ? zox_getv(e, FillColor) : color_white;
}

color style_outline(ecs* world, entity kind) {
    const entity e = element_style(world, kind);
    return e ? zox_getv(e, OutlineColor) : color_black;
}

// e follows its kind's style: a style change restyles it
void link_element_style(ecs* world, entity e, entity kind) {
    const entity style = element_style(world, kind);
    if (style) {
        zox_link(world, e, ElementStyleLink, style);
    }
}
