// a block graph's input (its swatch's name) and the realm's theme pick for it
typedef struct {
    const char* name;
    theme_pick pick;
} block_pick;
#define block_picks(picks) picks, sizeof(picks) / sizeof(block_pick)

// model's own colours of its graph's inputs, its realm's picks (model_run_set: its run reads them)
static inline void set_block_picks(ecs* world, entity realm, entity model, entity graph, const block_pick* picks, byte count) {
    for (byte i = 0; i < count; i++) {
        model_run_set(world, model, graph, picks[i].name, zox_id(ColorValue),
            (StackData) { .c = realm_color(world, realm, picks[i].pick) });
    }
}

// a home's single block model (a table, a lamp, stairs, a window), facing its placer, light passing it, its graph's
//  inputs its picks; a window's glass see through (its palette's furniture_glass)
static inline entity spawn_home_block(ecs* world, entity realm, lint seed, const char* name, entity graph, color fill,
    entity tag, const block_pick* picks, byte count)
{
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, realm, name, graph, fill, max_depth, seed);
    set_block_picks(world, realm, model, graph, picks, count);
    if (graph == block_graph_window) {
        const byte s = zox_block_material_solid, ids[furniture_colors] = { s, s, s, s, s, s, zox_block_material_liquid };
        const entity glass = spawn_vox_material_see_through(world, 0.35f);
        zox_set_parent(world, glass, model);    // goes with its model (it outlived its realm)
        set_new_vox_lods_materials(world, model, max_depth, ids, furniture_colors, glass, NULL);
    }
    const entity e = spawn_realm_block_model(world, realm, seed, name, fill, 1, max_depth, model, model, direction_front);
    zox_add_id(e, tag);
    zox_add(e, BlockFacing);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}

// one that smashes: its health, hits of 1 to 3 (skills melee), and the sound it breaks with
static inline void set_smash_block(ecs* world, entity e, entity realm, float2 health, const SoundEffect* sound) {
    zox_add(e, BlockSmash);
    zox_setv(e, BlockHealth, health);
    link_break_sound(world, e, realm, sound);
}

// the first home blocks' seeds: the realm's home seed, then one up a block (a new one takes its own, seed_of)
static inline lint home_block_seed(lint realm_seed, byte index) {
    return seed_of(realm_seed, "home", 0) + index;
}
