// a player's character entering a town (InTown, in_town_system) is greeted with its name (a toast)
void town_entered_toast(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        place_toast(world, e, zox_get_link(world, e, TownLink), "Welcome to", "Town");
    }
}

void zox_events_towns(ecs* world) {
    zox_on_add(town_entered_toast, [none] towns.InTown, [none] players.PlayerCharacter);
}
