// Counts the biomes used in a tunk's map and links it to the most used (once its map is made, biome_map_system)
void biome_map_link(ecs* world, entity e, const BiomeMap* biome_map) {
    if (zox_disable_biomes) {
        return;
    }
    if (!biome_map->value || !biome_map->length) {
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
    // TODO: Calculate most popular in bmp generically
    //   uint counts[biomes->length];
    uint used_0 = 0;
    uint used_1 = 0;
    for (int j = 0; j < biome_map->length; j++) {
        byte bindex = biome_map->value[j];
        if (bindex == 0) {
            used_0++;
        } else {
            used_1++;
        }
    }
    // NOTE: Links a chunk to a biome
    byte popular_biome = used_0 > used_1 ? 0 : 1;
    // link->value =
    entity new_biome = biomes->value[popular_biome];
    entity old_biome = zox_get_link(world, e, BiomeLink);
    if (old_biome != new_biome) {
        if (zox_valid(old_biome)) {
            zox_unlink(world, e, BiomeLink, old_biome);
        }
        if (zox_valid(new_biome)) {
            zox_link(world, e, BiomeLink, new_biome);
        }
    }
}
