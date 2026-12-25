// the realm's potions (doc/design/items.md Potions): one a state stat (health, energy, mana), its liquid the stat's
//  colour; its glass the realm's sand made clear, its cork the realm's wood
#define realm_potion_restore 15

void spawn_realm_potions(ecs* world, entity realm, uint seed, byte depth) {
    const color glass = color_mix(realm_color(world, realm, (theme_pick) theme_pick_sand), color_white, 0.6f);
    const color cork = realm_color(world, realm, (theme_pick) theme_pick_wood);
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity stat = it.entities[i];
            if (!zox_has(stat, StatState) || !zox_has(stat, ColorRGB)) {
                continue;
            }
            char name[72];
            snprintf(name, sizeof(name), "%s potion", zox_getv(stat, ZoxName));
            spawn_item_potion(world, realm, name, stat, realm_potion_restore, glass, cork, depth, seed + i * 31);
        }
    }
}
