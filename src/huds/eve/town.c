// a toast naming a place a player's character came to, i.e. "Welcome to Monnfay"
void place_toast(ecs* world, entity character, entity place, const char* greeting, const char* unnamed) {
    const entity player = zox_get_link(world, character, PlayerLink);
    if (!zox_valid(place) || !zox_valid(player)) {
        return;
    }
    char text[96];
    const char* name = zox_has(place, ZoxName) ? zox_getv(place, ZoxName) : NULL;
    snprintf(text, sizeof(text), "%s %s", greeting, name && name[0] ? name : unnamed);
    spawn_toast(world, zox_get_link(world, player, CanvasLink), text);
}

// a player's character entering a town (InTown, in_town_system) is greeted with its name
void town_entered_toast(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        place_toast(world, e, zox_get_link(world, e, TownLink), "Welcome to", "Town");
    }
}
