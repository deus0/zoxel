// a merchant's suits (doc/design/shops.md), one a dye from the middling to the best, named by it: a tailed coat of the dye
//  over a waistcoat of the one under it, trousers a dark shade of the coat's; good shoes with any. Each made round the body
//  that wears it (doc/modules/parts.md), the other dyes in the first one's shape
#define suit_worst_dye 2

// a suit's graph as it's put together: its nodes in order
typedef struct {
    entity nodes[80];
    byte count;
} suit_graph;

static void suit_wear(ecs* world, suit_graph* g, byte voxel, WearLook look) {
    g->nodes[g->count++] = spawn_node_model_wear(world, voxel, look);
}

// voxel over what's made in a box of a part of the body (its share across, up and along it), 0 cuts it out
static void suit_mark(ecs* world, suit_graph* g, byte part, byte voxel, float3 from, float3 to) {
    entity shape;
    g->nodes[g->count++] = spawn_node_model_part(world, part, from, to, &shape);
    g->nodes[g->count++] = spawn_node_model_part_mark(world, shape, voxel);
}

static suit_graph suit_begin(ecs* world, garment_colors colors) {
    suit_graph g = { 0 };
    g.nodes[g.count++] = spawn_node_model_colors(world, colors.trim, 1);
    g.nodes[g.count++] = spawn_node_model_colors(world, colors.accent, 1);
    return g;
}

// open down its front from the neck to where it buttons, lapels turned back, cut away to two tails behind, a slit between
static entity spawn_blueprint_coat(ecs* world, garment_colors colors) {
    suit_graph g = suit_begin(world, colors);
    suit_wear(world, &g, 1, (WearLook) { .chest = 1, .hips = 1, .legs = 0.5f, .loose = 2, .fall = 0.8f, .joined = 1 });
    const byte rows = 6;
    const float button = 0.35f;
    for (byte i = 0; i < rows; i++) {
        const float y = (float) i / rows, top = (float) (i + 1) / rows;
        const float half = 0.04f + 0.12f * fabsf(y - button);
        if (y >= button) {
            suit_mark(world, &g, wear_chest, 2, (float3) { 0.5f - half - 0.09f, y, 0.5f }, (float3) { 0.5f + half + 0.09f, top + (i + 1 == rows), 2 });
        }
        suit_mark(world, &g, wear_chest, 0, (float3) { 0.5f - half, y, 0.5f }, (float3) { 0.5f + half, top + (i + 1 == rows), 2 });
    }
    for (byte i = 0; i < 2; i++) {
        const float x = i ? 0.62f : 0.35f;
        suit_mark(world, &g, wear_chest, 3, (float3) { x, button - 0.06f, 0.5f }, (float3) { x + 0.03f, button, 2 });
    }
    // further round to the back the lower
    suit_mark(world, &g, wear_hips, 0, (float3) { 0.3f, 0.5f, 0.6f }, (float3) { 0.7f, 1, 2 });
    suit_mark(world, &g, wear_hips, 0, (float3) { 0.1f, 0, 0.6f }, (float3) { 0.9f, 0.5f, 2 });
    for (byte i = 0; i < 3; i++) {
        suit_mark(world, &g, wear_leg, 0, (float3) { -1, 0.4f + 0.2f * i, 0.4f + 0.2f * i }, (float3) { 2, 0.6f + 0.2f * i, 3 });
    }
    suit_mark(world, &g, wear_leg, 0, (float3) { 0.47f, 0.4f, -1 }, (float3) { 0.53f, 0.9f, 0.5f });
    // its sleeves after what's cut, their cuffs under them
    suit_wear(world, &g, 2, (WearLook) { .arms = 1, .loose = 1, .fall = 0.6f });
    suit_wear(world, &g, 1, (WearLook) { .arms = 0.94f, .loose = 1, .fall = 0.6f });
    return link_blueprint_nodes(world, colors.cloth, g.nodes, g.count);
}

// a v at the neck, the shirt and a cravat seen in it, buttoned below, a hem
static entity spawn_blueprint_waistcoat(ecs* world, garment_colors colors) {
    suit_graph g = suit_begin(world, colors);
    suit_wear(world, &g, 1, (WearLook) { .chest = 1, .hips = 0.3f, .loose = 1, .fall = 0.8f });
    const byte rows = 5;
    for (byte i = 0; i < rows; i++) {
        const float half = 0.03f + 0.04f * i, y = 0.55f + 0.09f * i;
        suit_mark(world, &g, wear_chest, 3, (float3) { 0.5f - half, y, 0.5f }, (float3) { 0.5f + half, i + 1 == rows ? 2 : y + 0.09f, 2 });
    }
    suit_mark(world, &g, wear_chest, 2, (float3) { 0.48f, 0, 0.5f }, (float3) { 0.52f, 0.95f, 2 });
    return link_blueprint_nodes(world, colors.cloth, g.nodes, g.count);
}

// up over the waist, a leg to each ankle, a band and hems
static entity spawn_blueprint_trousers(ecs* world, garment_colors colors) {
    suit_graph g = suit_begin(world, colors);
    suit_wear(world, &g, 1, (WearLook) { .chest = 0.12f, .hips = 1, .legs = 1, .loose = 1, .fall = 0.7f });
    suit_mark(world, &g, wear_leg, 2, (float3) { -1, 0, -1 }, (float3) { 2, 0.04f, 2 });
    suit_mark(world, &g, wear_chest, 2, (float3) { -1, 0.09f, -1 }, (float3) { 2, 0.12f, 2 });
    return link_blueprint_nodes(world, colors.cloth, g.nodes, g.count);
}

typedef entity (*suit_blueprint)(ecs* world, garment_colors colors);

// model: the first dye's, its shape for the rest
static void spawn_realm_suit(ecs* world, entity realm, entity dye, entity made_of, const char* piece, byte slot, lint seed,
    suit_blueprint blueprint, garment_colors colors, entity* model)
{
    char name[64];
    ore_thing_name(world, dye, piece, name, sizeof(name));
    const color all[] = { colors.cloth, colors.trim, colors.accent };
    const entity graph = *model ? spawn_blueprint_recolour(world, all, 3) : blueprint(world, colors);
    thing_made_of(world, spawn_realm_item_wear(world, realm, seed, name, slot, graph, *model, *model ? NULL : model), made_of);
}

static color shade_color(color c, float lightness, float chroma) {
    float3 lch = color_rgb_to_oklch(color_to_color_rgb(c));
    lch.x *= lightness;
    lch.y *= chroma;
    return color_rgb_to_color(oklch_to_color_rgb(lch));
}

static void spawn_realm_suits(ecs* world, entity realm, lint seed) {
    const color linen = realm_color(world, realm, (theme_pick) theme_pick_linen);
    const color gold = realm_color(world, realm, (theme_pick) theme_pick_gold);
    const color leather = realm_color(world, realm, (theme_pick) theme_pick_leather);
    entity coats = 0, waistcoats = 0, trousers = 0;
    for (byte tier = suit_worst_dye; tier < 5; tier++) {
        const entity dye = find_dye(world, realm, tier), under_dye = find_dye(world, realm, tier - 1);
        if (!dye || !under_dye) {
            continue;
        }
        const color coat = zox_getv(dye, Color), under = zox_getv(under_dye, Color), cloth = shade_color(coat, 0.6f, 0.4f);
        spawn_realm_suit(world, realm, dye, dye, "coat", zox_slot_armour, seed + tier, spawn_blueprint_coat,
            (garment_colors) { coat, shade_color(coat, 0.6f, 0.8f), gold }, &coats);
        spawn_realm_suit(world, realm, dye, under_dye, "waistcoat", zox_slot_shirt, seed + 8 + tier, spawn_blueprint_waistcoat,
            (garment_colors) { under, shade_color(coat, 0.8f, 1), linen }, &waistcoats);
        spawn_realm_suit(world, realm, dye, dye, "trousers", zox_slot_shorts, seed + 16 + tier, spawn_blueprint_trousers,
            (garment_colors) { cloth, shade_color(cloth, 0.8f, 1), linen }, &trousers);
    }
    const byte3 foot = body_part_voxels(player_foot_scale, 1);
    spawn_realm_gear(world, realm, seed + 24, "good shoes", zox_slot_shoes, spawn_blueprint_shoe(world, realm, foot, nodegraph_max_depth,
        shade_color(leather, 1, 0.5f), gold, 1, foot.y + 1));
}
