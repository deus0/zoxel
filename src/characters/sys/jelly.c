// a jelly: a soft bell that floats, a core glowing in it, thin strands off its rim and thicker arms from under its middle
//  (doc/design/animations.md, a floating jelly)
//  - its bell and strands one see through body on the limbs its graph grows (models/limbs), its core a solid model in it
//  - a few looks, each its own bell, strands and shade of the realm's colours by its seed
#define jelly_depth 7               // its cube 2 metres a side, its voxels a block's: its bell a quarter of it
#define jelly_core_depth 4          // a quarter of a metre
#define jelly_looks 4
#define jelly_alpha 0.42f           // its gel's: clearly see through
#define jelly_height 1.1f           // metres over the ground its bell floats, its strands just off it

static entity spawn_model_graph_jelly(ecs* world, entity realm) {
    const BellLook bell = { .size = { 0.12f, 0.15f }, .lobes = { 6, 10 }, .height = 0.95f, .skirt = 0.55f, .rim = 0.82f, .rough = 0.2f, .wall = 1.2f };
    const LimbsLook arms = {
        .count = { 3, 4 }, .length = { 1.7f, 2.3f }, .length_vary = 0.3f, .radius = 0.17f, .tip = 0.35f, .from = { -0.1f, -0.1f },
        .spread = { 4, 9 }, .spread_vary = 3, .rise = -0.05f, .wander = 0.16f, .pieces = 4, .bones = 4, .ring = 0.2f };
    const LimbsLook strands = {
        .count = { 6, 8 }, .length = { 2.2f, 2.9f }, .length_vary = 0.4f, .radius = 0.075f, .tip = 0.6f, .from = { -0.5f, -0.5f },
        .spread = { 12, 22 }, .spread_vary = 4, .rise = -0.08f, .wander = 0.12f, .pieces = 5, .bones = 5, .ring = 0.78f };
    const entity graph = spawn_model_graph(world, realm, "jelly", 0);
    entity last = graph;
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1, 0, 70 });
    const entity bells = block_graph_bell(world, &last, &bell);
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1, 1, 90 });
    block_graph_limbs(world, &last, bells, &arms);
    block_graph_limbs(world, &last, bells, &strands);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// its core: a round thing in three lobes, glowing
static entity spawn_model_jelly_core(ecs* world, entity realm, color fill, lint seed) {
    const BellLook look = { .size = { 0.34f, 0.34f }, .lobes = { 3, 3 }, .height = 0.9f, .skirt = 1.1f, .rim = 0, .rough = 0.18f, .wall = 99 };
    const entity graph = spawn_model_graph(world, realm, "jelly core", 0);
    entity last = graph;
    block_graph_node_set(world, &last, zox_id(ModelShadesNode), (byte3) { 1, 0, 160 });
    block_graph_bell(world, &last, &look);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    const entity e = spawn_vox_lods(world, realm, "jelly core", jelly_core_depth, NULL);
    zox_setv(e, Seed, seed);
    zox_setv(e, Color, fill);
    zox_setv(e, VoxUniqueColors, 6);
    zox_setv(e, VoxColorRange, 0.25f);
    model_graph_run(world, graph, e);
    return e;
}

// a realm's kind of them, it spawns nowhere by itself
static entity spawn_realm_jelly(ecs* world, entity realm, entity prefab, lint seed) {
    // its strands lighter than its bell, on the way to another of the realm's hues
    const color gel = realm_color(world, realm, (theme_pick) theme_pick_magic);
    const color trails = color_mix(gel, realm_color(world, realm, (theme_pick) theme_pick_ore), 0.6f);
    const entity graph = spawn_model_graph_jelly(world, realm);
    const entity looks = zox_ins(world, prefab_model_group);
    zox_set_unique_name(looks, "jelly");
    zox_set_parent(world, looks, realm);
    for (byte i = 0; i < jelly_looks; i++) {
        const lint own = seed_of(seed, "jelly", i);
        const entity model = spawn_vox_unmeshed(world, looks, "jelly", jelly_depth);
        zox_setv(model, Seed, own);
        zox_setv(model, Color, vary_color(gel, own, 0.8f));
        zox_setv(model, SecondaryColor, vary_color(trails, own, 0.8f));
        zox_setv(model, VoxUniqueColors, 10);
        zox_setv(model, VoxColorRange, 0.3f);
        model_graph_run(world, graph, model);
    }
    const entity e = spawn_character3_meta(world, prefab, realm, seed, "jelly", 0);
    zox_add(e, CharacterJelly);
    zox_add(e, SkeletonOwner);
    float_begin(world, e, jelly_height);
    zox_set_link(world, e, ModelLink, looks);
    zox_link(world, e, CoreLink, spawn_model_jelly_core(world, realm, realm_color(world, realm, (theme_pick) theme_pick_glow), seed));
    const entity material = spawn_vox_material_see_through(world, jelly_alpha);
    zox_set_parent(world, material, realm);
    zox_link(world, e, MaterialLink, material);
    link_hit_sound(world, e, realm, &hit_sound_slime);
    fill_character_base_stats(world, e, realm, 1, 6, 0);
    zox_link(world, realm, CharacterLinks, e);
    return e;
}
