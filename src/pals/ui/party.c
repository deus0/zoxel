// The pals that are out, a panel each under their player's stats (stats/ui): its icon, name and health. There while the stats
//  are; not on 3D huds, those stats are on the wrist
static void spawn_pal_party_panel(ecs* world, entity canvas, entity pal, int2 at, int2 size) {
    const float s = ui_scale;
    const int margin = 3 * s, side = size.y - margin * 2;
    const entity kind = zox_id(MenuPals), health = pal_health(world, pal);
    const entity e = spawn_uic(world, prefab_element_frame, canvas, float2_top_left, at, size, size, style_fill(world, kind),
        style_outline(world, kind));
    zox_set_unique_name(e, "pal_party_panel");
    link_element_style(world, e, kind);
    zox_add(e, PalPartyPanel);
    zox_link(world, e, PalPartyOf, pal);
    zox_setv(e, Layer, 1);     // under the windows, its parts over it
    const entity3 frame = spawn_frame(world, prefab_frame, prefab_icon, 0, e, (int2) { -size.x / 2 + margin + side / 2, 0 },
        int2_single(side), int2_single(side - 2 * s), 5 * s, 0);
    const entity icon = frame.y;
    zox_setv(frame.x, Layer, 2);
    zox_setv(icon, Layer, 3);
    zox_add(icon, DataUI);
    zox_add(icon, PickupDisabled);
    zox_add(icon, PalPartyIcon);
    zox_set_link(world, icon, DataLink, pal);
    zox_add(icon, DataDirty);
    const int left = -size.x / 2 + margin * 2 + side;
    const int2 bar = { size.x - side - margin * 3, 10 * s };
    char name[64], cut[16];
    snprintf(cut, sizeof(cut), "%.13s", pal_name(world, pal, name, sizeof(name)));
    zox_setv(spawn_pals_text(world, e, (int2) { left, size.y / 2 - margin - s }, 6 * s, cut), Layer, 2);
    if (zox_valid(health) && zox_has(health, ColorRGB)) {
        const color_rgb c = zox_getv(health, ColorRGB);
        const entity3 shown = spawn_bar(world, prefab_statbar2, e, (int2) { left + bar.x / 2, -size.y / 2 + margin + bar.y / 2 },
            bar, float2_half, 5 * s, byte2_zero, (color) { c.r / 2, c.g / 2, c.b / 2, 155 }, color_black,
            (color) { c.r, c.g, c.b, 155 }, color_black, bar_font_fill, bar_font_outline, "");
        zox_link(world, shown.x, StatLink, health);
        zox_link(world, shown.y, StatLink, health);
        zox_add(shown.y, StatsLabel);
        zox_setv(shown.x, Layer, 2);
        zox_setv(shown.z, Layer, 3);
        zox_setv(shown.y, Layer, 4);
    }
}

static entity pal_party_panel(ecs* world, const entity_array_d* panels, entity pal) {
    for (size_t i = 0; i < panels->size; i++) {
        if (zox_get_link(world, panels->data[i], PalPartyOf) == pal) {
            return panels->data[i];
        }
    }
    return 0;
}

void pals_party_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity canvas = zox_get_link(world, e, CanvasLink);
        if (!zox_valid(canvas)) {
            continue;
        }
        const entity stats = zox_huds3D ? 0 : zox_get_child_by_id(world, canvas, zox_id(StatBars));
        entity_array_d* panels = zox_children_collect(world, canvas, zox_id(PalPartyPanel));
        for (size_t j = 0; j < panels->size; j++) {
            const entity pal = zox_get_link(world, panels->data[j], PalPartyOf);
            if (!zox_valid(stats) || !zox_valid(pal) || !zox_has(pal, PalSummoned)) {
                zox_delete(panels->data[j]);
            }
        }
        if (zox_valid(stats)) {
            const int2 above = zox_getv(stats, LayoutPosition), above_size = zox_getv(stats, LayoutSize);
            const int2 size = { above_size.x, 26 * ui_scale };
            int2 at = { size.x / 2, above.y - above_size.y / 2 - size.y / 2 - 2 * ui_scale };
            entity_array_d* pals = pals_collect(world, e);
            for (size_t j = 0; j < pals->size; j++) {
                if (!zox_has(pals->data[j], PalSummoned)) {
                    continue;
                }
                const entity panel = pal_party_panel(world, panels, pals->data[j]);
                if (!panel) {
                    spawn_pal_party_panel(world, canvas, pals->data[j], at, size);
                } else if (!int2_equals(zox_getv(panel, LayoutPosition), at)) {
                    zox_setv(panel, LayoutPosition, at);
                }
                at.y -= size.y + 2 * ui_scale;
            }
            dispose_entity_array_d(pals);
        }
        dispose_entity_array_d(panels);
    }
    zox_sys_on_end();
} zoxd_system(pals_party_system);
