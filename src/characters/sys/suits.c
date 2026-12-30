// a merchant's suits (doc/design/shops.md), one a dye from the middling to the best, named by it: a tailed coat of the dye
//  over a waistcoat of the one under it, trousers a dark shade of the coat's; good shoes with any. Each a cloth file
//  (res/graphs/clothes) made round the body that wears it (doc/modules/parts.md), the other dyes in the first one's shape
#define suit_worst_dye 2

// model: the first dye's, its shape for the rest
static void spawn_realm_suit(ecs* world, entity realm, entity dye, entity made_of, const char* piece, byte slot, lint seed, color cloth, color trim, entity* model) {
    const entity graph = find_item_graph(world, piece);
    if (!graph) {
        zox_loge("[suits] no file for a [%s]", piece);
        return;
    }
    char name[64];
    ore_thing_name(world, dye, piece, name, sizeof(name));
    const GraphColor colors[] = { { "trim", trim } };
    thing_made_of(world, spawn_realm_cloth(world, realm, seed, name, slot, graph, &cloth, colors, 1, *model, *model ? NULL : model), made_of);
}

static color shade_color(color c, float lightness, float chroma) {
    float3 lch = color_rgb_to_oklch(color_to_color_rgb(c));
    lch.x *= lightness;
    lch.y *= chroma;
    return color_rgb_to_color(oklch_to_color_rgb(lch));
}

static void spawn_realm_suits(ecs* world, entity realm, lint seed) {
    const color gold = realm_color(world, realm, (theme_pick) theme_pick_gold);
    const color leather = realm_color(world, realm, (theme_pick) theme_pick_leather);
    entity coats = 0, waistcoats = 0, trousers = 0;
    for (byte tier = suit_worst_dye; tier < 5; tier++) {
        const entity dye = find_dye(world, realm, tier), under_dye = find_dye(world, realm, tier - 1);
        if (!dye || !under_dye) {
            continue;
        }
        const color coat = zox_getv(dye, Color), under = zox_getv(under_dye, Color), cloth = shade_color(coat, 0.6f, 0.4f);
        spawn_realm_suit(world, realm, dye, dye, "coat", zox_slot_armour, seed + tier, coat, shade_color(coat, 0.6f, 0.8f), &coats);
        spawn_realm_suit(world, realm, dye, under_dye, "waistcoat", zox_slot_shirt, seed + 8 + tier, under, shade_color(coat, 0.8f, 1), &waistcoats);
        spawn_realm_suit(world, realm, dye, dye, "trousers", zox_slot_shorts, seed + 16 + tier, cloth, shade_color(cloth, 0.8f, 1), &trousers);
    }
    const byte3 foot = body_part_voxels(player_foot_scale, 1);
    spawn_realm_gear(world, realm, seed + 24, "good shoes", zox_slot_shoes, spawn_blueprint_shoe(world, realm, foot, nodegraph_max_depth,
        shade_color(leather, 1, 0.5f), gold, 1, foot.y + 1));
}
