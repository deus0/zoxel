// NOTE: Spawns a dungeon under regions
entity spawn_dungeon(ecs* world, entity prefab, entity parent, lint seed, int2 position, byte2 size) {
    zox_instance(prefab);
    {
        char id[64];
        snprintf(id, sizeof(id), "dungeon_%ix%i", position.x, position.y);
        zox_name(id);
    }
    zox_set_parent(world, e, parent);
    zox_set(e, Seed, { seed });
    char name[64];
    set_ZoxName(world, e, generate_grim_name((uint) seed, name, sizeof(name)));   // its name from its seed (names/sys/generate.c)
    zox_set(e, BlockPosition2, { position });
    zox_add(e, PlacementZone);   // a rect zone in its region (regions/fun/zones.c)
    zox_setv(e, ZoneSize, size);
    return e;
}
