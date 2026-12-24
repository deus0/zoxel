// a player's character going into a dungeon (InDungeon, in_dungeon_system) sees its name (a toast)
void dungeon_entered_toast(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        place_toast(world, e, zox_get_link(world, e, DungeonLink), "Entering", "a Dungeon");
    }
}

void zox_events_dungeons(ecs* world) {
    zox_on_add(dungeon_entered_toast, [none] dungeons.InDungeon, [none] players.PlayerCharacter);
}
