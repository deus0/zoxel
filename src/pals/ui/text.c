// what the window says of a pal, read off the character itself each time: nothing's kept beside it
static int pal_level(ecs* world, entity pal) {
    const entity soul = zox_get_child_by_id(world, pal, zox_id(StatSoul));
    return zox_valid(soul) ? (int) floorf(zox_getv(soul, StatValue)) : 0;
}

// /pal's (command.c), an icon says it by its overlay
// where it is, in a word or two
static const char* pal_status(ecs* world, entity pal, char* out, uint size) {
    const float rest = pal_rest_left(world, pal);
    if (zox_has(pal, PalSummoned)) {
        return zox_has(pal, CombatState) && zox_getv(pal, CombatState) == zox_combat_battle ? "Fighting" : "Out";
    }
    if (rest > 0) {
        snprintf(out, size, "Resting %i", (int) ceilf(rest));
        return out;
    }
    return "Stored";
}

static void pal_row_text(ecs* world, entity pal, char* out, uint size) {
    char name[64], status[32];
    snprintf(out, size, "%.12s L%i %s", pal_name(world, pal, name, sizeof(name)), pal_level(world, pal),
        pal_status(world, pal, status, sizeof(status)));
}

// its level and its skills, a line each
static void pal_facts_text(ecs* world, entity pal, char* out, uint size) {
    int at = snprintf(out, size, "Level %i", pal_level(world, pal));
    entity_array_d* skills = zox_children_collect(world, pal, zox_id(Skill));
    for (size_t i = 0; i < skills->size && i < 3 && at < (int) size; i++) {
        char name[64];
        if (zox_has(skills->data[i], ZoxName)) {
            at += snprintf(out + at, size - at, "\n%.14s", name_text(zox_getv(skills->data[i], ZoxName), name, sizeof(name)));
        }
    }
    dispose_entity_array_d(skills);
}

static entity spawn_pals_text(ecs* world, entity parent, int2 at, byte font, const char* text) {
    const entity e = spawn_text(world, prefab_text, parent, at, float2_half, font, zox_alignment_top_left, byte2_zero, text,
        style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_add(e, TextFit);
    zox_setv(e, TextFitFontSize, font);
    zox_setv(e, TextFitWidth, 0);
    return e;
}
