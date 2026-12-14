// a style change restyles open ui (Dirty on the ui style, its looks set first): each canvas it links, walked, its
//  styled elements (ElementStyleLink) take their style's colours, their texts its fonts
static void restyle_text(ecs* world, entity text, entity style) {
    if (!zox_has(style, FontFillColor)) {
        return;
    }
    set_entity_text_fill(world, text, zox_getv(style, FontFillColor));
    const color outline = zox_getv(style, FontOutlineColor);
    zox_setv(text, FontOutlineColor, outline);
    iter it = zox_children(world, text);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity glyph = it.entities[i];
            if (zox_has(glyph, GlyphIndex) && zox_has(glyph, OutlineColor)) {
                zox_setv(glyph, OutlineColor, outline);
                texture_recolor(world, glyph);
            }
        }
    }
}

static void restyle_element(ecs* world, entity e, entity style) {
    if (zox_has(e, FillColor)) {
        zox_setv(e, FillColor, zox_getv(style, FillColor));
        zox_setv(e, OutlineColor, zox_getv(style, OutlineColor));
        if (zox_has(e, ElementFillColor)) {
            zox_setv(e, ElementFillColor, zox_getv(style, FillColor));
            zox_setv(e, ElementOutlineColor, zox_getv(style, OutlineColor));
        }
        if (zox_has(e, SelectedFillColor) && zox_has(style, SelectedFillColor)) {
            zox_setv(e, SelectedFillColor, zox_getv(style, SelectedFillColor));
            zox_setv(e, SelectedOutlineColor, zox_getv(style, SelectedOutlineColor));
        }
        texture_recolor(world, e);
    }
    if (zox_has(e, TextData)) {
        restyle_text(world, e, style);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], TextData)) {
                restyle_text(world, it.entities[i], style);
            }
        }
    }
}

static void restyle_walk(ecs* world, entity e) {
    const entity style = zox_get_link(world, e, ElementStyleLink);
    if (style) {
        restyle_element(world, e, style);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            restyle_walk(world, it.entities[i]);
        }
    }
}

// an element style's pick (kind: Button..): its slot (FillColor, FontFillColor..) from a theme's colour with these
//  colour tags, its alpha this; a game's data, set from each theme (restyle_from_theme)
entity spawn_style_pick(ecs* world, entity kind, entity slot, entity harmony, entity lightness, entity chroma,
    byte alpha)
{
    const entity style = element_style(world, kind);
    if (!style) {
        return 0;
    }
    const entity e = zox_new();
    zox_add(e, StylePick);
    zox_add_id(e, harmony);
    zox_add_id(e, lightness);
    zox_add_id(e, chroma);
    const color value = { 255, 255, 255, alpha };
    zox_set_id(e, slot, color, value);
    zox_set_parent(world, e, style);
    zox_disable(e);
    return e;
}

// the colours an element style can hold, its picks one each
static inline byte style_slot_index(ecs* world, entity pick, entity* slot) {
    const entity slots[7] = { zox_id(FillColor), zox_id(OutlineColor), zox_id(FontFillColor), zox_id(FontOutlineColor),
        zox_id(SelectedFillColor), zox_id(SelectedOutlineColor), zox_id(ActiveColor) };
    for (byte i = 0; i < 7; i++) {
        if (zox_has_id(pick, slots[i])) {
            *slot = slots[i];
            return 1;
        }
    }
    return 0;
}

// every element style's picks from owner's theme (a realm's, a game's own), then the open ui restyled
void restyle_from_theme(ecs* world, entity owner) {
    iter it = zox_children(world, ui_style);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity style = it.entities[i];
            iter it2 = zox_children(world, style);
            while (zox_children_next(it2)) {
                for (int j = 0; j < it2.count; j++) {
                    const entity pick = it2.entities[j];
                    entity slot;
                    if (!zox_has(pick, StylePick) || !style_slot_index(world, pick, &slot)) {
                        continue;
                    }
                    color value = find_color_like(world, owner, pick, color_white);
                    value.a = ((const color*) zox_get_id(pick, slot))->a;
                    zox_set_id(style, slot, color, value);
                }
            }
        }
    }
    zox_add(ui_style, Dirty);
}

void ui_style_dirty_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_each_link(world, e, UiStyleLinks, canvas) {
            restyle_walk(world, canvas);
        }
    }
}
