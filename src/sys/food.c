//  NOTE: Spawns the food items as children of Realm
void food_generate_system(iter* it) {
    byte dbg_log = 0;
    byte depth = block_model_depth();
    uint seed_shift = 236913;
    byte variants = 1;
    float cookie_heal = 5;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(GenerateRealm);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, realm_seed);
        zox_sys_i(GenerateRealm, state);
        if (state->value != zox_generate_realm_items) {
            continue;
        }
        uint seed = realm_seed->value + seed_shift;
        // cookies restore health
        entity realm_health = zox_get_child_by_id(world, e, zox_id(StatHealth));
        if (!zox_valid(realm_health)) {
            zox_logw("Realm has no health stat for [cookie]");
        }
        // dough the realm's sand colour, chips its wood darkened: each realm's cookies its own (alien ones too)
        const color dough = realm_color(world, e, (theme_pick) theme_pick_sand);
        const color chips = color_mix(realm_color(world, e, (theme_pick) theme_pick_wood), color_black, 0.45f);
        entity cookie_nodegraph = spawn_model_nodegraph_cookie(world, e, dough, chips);
        // Spawn a Cookies Item
        {
            entity2 models = spawn_blueprint_models(
                world,
                e,
                cookie_nodegraph,
                seed,
                "cookie",
                depth,
                variants);
            entity model = models.y;
            entity texture_vox = models.y;
            spawn_item_consumable(
                world,
                e,
                "cookie",
                model,
                depth,
                texture_vox,
                direction_front,
                realm_health,
                cookie_heal,
                dbg_log);
        }
        spawn_realm_potions(world, e, seed + 2, depth);
        spawn_realm_coins(world, e, seed + 1, depth);
    }
    zox_sys_on_end();
} zoxd_system(food_generate_system);
