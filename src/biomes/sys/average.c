// Counts the biomes used in a tunk's map (its columns' biomes) and links it to the most used (once it's made, biome_map_system)
void biome_map_link(ecs* world, entity e, const byte* map, int count) {
    if (zox_disable_biomes) {
        return;
    }
    entity terrain = zox_get_parent(world, e);
    if (!zox_valid(terrain)) {
        zox_logw("Invalid [Terrain] in Tunks [%s]", zox_get_name(terrain));
        return;
    }
    entity realm = zox_get_link(world, terrain, RealmLink);
    if (!zox_valid(realm) || !zox_has(realm, BiomeLinks)) {
        zox_logw("Invalid [Realm] in Tunks");
        return;
    }
    const BiomeLinks* biomes = zox_get(realm, BiomeLinks);
    if (biomes->length < 2) {
        zox_loge("No biomes on realm");
        return;
    }
    uint used[256] = { 0 };
    byte popular_biome = 0;
    for (int j = 0; j < count; j++) {
        used[map[j]]++;
        popular_biome = used[map[j]] > used[popular_biome] ? map[j] : popular_biome;
    }
    entity new_biome = biomes->value[popular_biome];
    entity old_biome = zox_get_link(world, e, BiomeLink);
    if (old_biome != new_biome) {
        zox_set_link(world, e, BiomeLink, new_biome);    // replaces the old one (doc/patterns/links.md)
    }
}
