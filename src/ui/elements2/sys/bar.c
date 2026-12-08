void elementbar_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    zox_sys_in(BarLevel);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, parent_size);
        zox_sys_i(BarLevel, percentage);
        entity frontbar = zox_get_child_by_id(world, e, zox_id(BarFront));
        if (!zox_valid(frontbar)) {
            zox_logw("Frontbar not found in [%s]", zox_getn(e));
            continue;
        }
#ifdef zox_safety_checks
        if (!zox_has(frontbar, LayoutPosition)) {
            zox_loge("frontbar missing LayoutPosition");
            continue;
        }
#endif
        // # Important: Check if busy still
        if (zox_has(frontbar, Initialize)) {
            continue;
        }
        if (zox_has(frontbar, MeshDirty)) {
            if (dbg_log >= 2) {
                zox_log("Frontbar [%s] busy", zox_getn(e));
            }
            continue;
        }
        if (zox_has(frontbar, GenerateTexture) && zox_getv(frontbar, GenerateTexture)) {
            if (dbg_log >= 2) {
                zox_log("Frontbar [%s] busy", zox_getn(e));
            }
            continue;
        }
        if (zox_has(frontbar, TextureDirty)) {
            if (dbg_log >= 2) {
                zox_log("Frontbar [%s] busy", zox_getn(e));
            }
            continue;
        }
        zox_muter(frontbar, LayoutSize, size);
        int new_size = (int) floor(parent_size->value.x * percentage->value);
        if (size->value.x != new_size) {
            size->value.x = new_size;
            int2 new_position = { -(parent_size->value.x - new_size) / 2, 0 };
            // left aligned inside parent
            zox_setv(frontbar, LayoutPosition, new_position);
            zox_add(frontbar, LayoutSizeDirty);
            if (dbg_log) {
                zox_log("Frontbar Dirty [%s] Size [%i] Parent Width [%i] Percentage [%f]",
                    zox_getn(e),
                    new_size,
                    parent_size->value.x,
                    percentage->value);
            }
        } else {
            if (dbg_log >= 2) {
                zox_log("Frontbar Same [%s] Size [%i] Parent Width [%i] Percentage [%f]", zox_getn(e), new_size, parent_size->value.x, percentage->value);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(elementbar_system);

void hold_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (hold_progress_bar(world, e)) {
            continue;
        }
        const int2 size = zox_has(e, LayoutSize) ? zox_getv(e, LayoutSize) : int2_single(64);
        const entity bar = spawn_uic(world, prefab_element_frame, e, float2_centre, int2_zero,
            size, size, (color) { 64, 240, 220, 255 }, color_black);
        zox_name("hold_progress");
        zox_setv(bar, Invisible, 1);
        zox_add(bar, HoldProgress);
        zox_setv(bar, BarLevel, 0);
        zox_setv(bar, Layer, (zox_has(e, Layer) ? zox_getv(e, Layer) : 0) + 1);
    }
}

void hold_end_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity bar = hold_progress_bar(world, e);
        if (zox_valid(bar)) {
            zox_delete(bar);
        }
        const entity effect = zox_has(e, HoldEffectLink) ? zox_getv(e, HoldEffectLink) : 0;
        if (zox_valid(effect)) {
            zox_delete(effect);
            zox_setv(e, HoldEffectLink, 0);
        }
    }
}

        // we should also set LayoutSize here and dirty for it
        // float2 scale = elementBarSize->value; scale.x *  * scale.x
        // const float left_offset = - scale.x * (1.0f - percentage) * 0.5f;
        // int2 front_size = parent_size->value; // zox_getv(e, LayoutSize)
        // calculate margin cause im too lazy to put it here as component yet
        // int offset_x = (front_size.x - (front_size.x)) / 2;
        // float percecentage_2 = ((int) (percentage->value * 100)) / 100.0f; // only update per 100 units
        // int new_size = (int) floor(parent_size->value.x * percecentage_2);
