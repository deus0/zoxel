// a pal's icon, wherever it is (the action bar, the windows), as a skill's (skills/ui/sys/overlay.c): out, blocks march
//  round it (IconOn); resting, overlaid, shrinking as it's nearly ready, as a cooldown; stored, neither; the party's are all
//  out, theirs are left plain
void pal_overlay_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity data = zox_get_link(world, e, DataLink), overlay = zox_get_child_by_id(world, e, zox_id(IconOverlay));
        const byte owned = zox_has(e, IconOverlayOwn), pal = zox_valid(data) && zox_has(data, PalOrder) && !zox_has(e, PalPartyIcon);
        if (!zox_valid(overlay) || (!pal && !owned)) {
            continue;
        }
        if (pal != owned) {
            zox_set_tag(e, IconOverlayOwn, pal);
        }
        const byte on = pal && zox_has(data, PalSummoned);
        if (on != zox_has(e, IconOn)) {
            zox_set_tag(e, IconOn, on);
        }
        const float scale = !pal || on ? 0 : float_min(1, pal_rest_left(world, data) / (float) pal_faint_rest);
        if ((zox_getv(overlay, Alpha) > 0) != (scale > 0)) {
            set_icon_overlay_visible(world, overlay, scale > 0);
        }
        if (zox_has(overlay, LocalScale2)) {
            zox_setm(overlay, LocalScale2, float2_single(scale * 1.2f));
        } else if (zox_has(overlay, LocalScale1)) {
            zox_setm(overlay, LocalScale1, scale * 1.2f);
        }
    }
    zox_sys_on_end();
} zoxd_system(pal_overlay_system);
