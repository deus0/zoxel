// The open windows kept to what's so: a few times a second their parts read the collection and the viewed pal; nothing runs
//  while it's shut
#define pals_window_frames 8

typedef struct {
    entity owner, pal;
    entity_array_d* pals;
    entity_array_d* shelf;      // those in the grid (pal_shelved)
} pals_shown;

static void pals_text(ecs* world, entity e, const char* text) {
    set_entity_text(world, e, text);
}

static void pals_cell_refresh(ecs* world, entity e, const pals_shown* shown) {
    const uint index = zox_getv(e, PalCell);
    const entity pal = index < shown->shelf->size ? shown->shelf->data[index] : 0;
    if (zox_get_link(world, e, DataLink) != pal) {
        zox_set_link(world, e, DataLink, pal);
        zox_add(e, DataDirty);
    }
}

static void pals_part_refresh(ecs* world, entity e, const pals_shown* shown) {
    char text[128], name[64];
    const entity pal = shown->pal;
    if (zox_has(e, PalCell)) {
        pals_cell_refresh(world, e, shown);
    } else if (zox_has(e, PalsCountText)) {
        snprintf(text, sizeof(text), shown->pals->size == 1 ? "%u pal, %u/%u out" : "%u pals, %u/%u out", (uint) shown->pals->size, pals_out(world, shown->owner),
            (uint) pal_limit_of(world, shown->owner));
        pals_text(world, e, text);
    } else if (zox_has(e, PalNameText)) {
        snprintf(text, sizeof(text), "%.16s", pal ? pal_name(world, pal, name, sizeof(name)) : shown->pals->size ? "No pal here" : "No pals yet");
        pals_text(world, e, text);
    } else if (zox_has(e, PalFactsText)) {
        if (pal) {
            pal_facts_text(world, pal, text, sizeof(text));
        }
        pals_text(world, e, pal ? text : shown->pals->size ? "Put one in\nthe slot below" : "Hurt a creature\nand throw a\nzoxball at it");
    } else if (zox_has(e, PalHealthBar) || zox_has(e, PalHealthText)) {
        const entity health = pal ? pal_health(world, pal) : 0;
        const float value = zox_valid(health) ? zox_getv(health, StatValue) : 0, most = zox_valid(health) ? zox_getv(health, StatValueMax) : 0;
        if (zox_has(e, PalHealthBar)) {
            zox_setv(e, BarLevel, most > 0 ? float_max(0, float_min(1, value / most)) : 0);
        } else {
            snprintf(text, sizeof(text), "%i/%i", (int) ceilf(value), (int) most);
            pals_text(world, e, text);
        }
    }
}

void pals_window_refresh(ecs* world, entity window) {
    const entity owner = pals_window_owner(world, window);
    if (!zox_valid(owner)) {
        return;
    }
    entity_array_d* pals = pals_collect(world, owner);
    const entity pal = zox_has(window, MenuPalViewer) ? pal_viewed(world, window) : 0;
    // one back from a save with no body yet has no icon: dressed for it, one a time
    byte dressing = 0;
    for (size_t i = 0; i < pals->size && !dressing; i++) {
        dressing = zox_has(pals->data[i], PalDressing);
    }
    for (size_t i = 0; i < pals->size && !dressing; i++) {
        if (zox_is_disabled(pals->data[i]) && !zox_has(pals->data[i], PalUndressable) && !pal_body_mesh(world, pals->data[i])) {
            pal_dress(world, pals->data[i]);
            dressing = 1;
        }
    }
    entity_array_d* shelf = create_entity_array_d(initial_dynamic_array_size);
    for (size_t i = 0; i < pals->size && zox_has(window, MenuPals); i++) {
        if (pal_shelved(world, pals->data[i])) {
            entity_array_d_add(shelf, pals->data[i]);
        }
    }
    const pals_shown shown = { owner, pal, pals, shelf };
    entity_array_d* parts = create_entity_array_d(initial_dynamic_array_size);
    pals_tree_collect(world, window, parts);
    for (size_t i = 0; i < parts->size; i++) {
        const entity e = parts->data[i];
        pals_part_refresh(world, e, &shown);
        if (zox_has(e, PalPortrait) && zox_get_link(world, window, PalPortrayed) != pal) {
            entity_array_d* old = zox_children_collect(world, e, zox_id(RenderTexture));
            for (size_t j = 0; j < old->size; j++) {
                zox_delete(old->data[j]);
            }
            dispose_entity_array_d(old);
            const int side = zox_getv(e, LayoutSize).x;
            if (!pal || spawn_pal_portrait(world, e, pal, int2_single(side - side / 16))) {
                zox_add(window, WindowLayerDirty);      // it's over its frame: layers are given as a window's stacked
                zox_set_link(world, window, PalPortrayed, pal);
            } else {
                pal_dress(world, pal);      // shown once it has a body
            }
        }
    }
    dispose_entity_array_d(parts);
    dispose_entity_array_d(shelf);
    dispose_entity_array_d(pals);
}

void pals_window_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_sys_turn(e, pals_window_frames)) {
            pals_window_refresh(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(pals_window_system);
