//  NOTE: Spawns the food items as children of Realm
void food_generate_system(iter* it) {
    byte dbg_log = 0;
    byte depth = block_model_depth();
    uint seed_shift = 236913;
    float cookie_heal = 5;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, realm_seed);
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateConsumables), counter);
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
        // the cookie item: its model, icon and item made by the consumable item graph
        const StackValue values[] = { { "depth", { .b = depth } },
            { "icon", { .b = small_model_icon_depth(depth) } }, { "value", { .f = cookie_heal } },
            { "blueprint", { .e = cookie_nodegraph } }, { "stat", { .e = realm_health } } };
        if (!item_graph_run(world, item_graph_consumable, e, "cookie", seed, values, 5) && dbg_log) {
            zox_log("- no cookie made");
        }
        spawn_realm_potions(world, e, seed + 2, depth);
        spawn_realm_coins(world, e, seed + 1, depth);
        // thrown at a character it catches it, a pal then (/give item me zoxball 10)
        spawn_realm_zoxballs(world, e, seed + 3, depth);
    }
    zox_sys_on_end();
} zoxd_system(food_generate_system);

// a realm starts generating (core Generating): its food, potions, coins and zoxballs are work to do
void realm_consumables_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateConsumables));
}
