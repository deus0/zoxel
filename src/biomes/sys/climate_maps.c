// A region's temperature and humidity (GenerateClimate, its lod set): made whole at its lod's detail, its climate at each
//  cell's first corner as the land has it. Tunks work out their own columns, so what a region holds changes no block
#define region_climate_depth 5      // in full, 32 x 32 cells a region

static inline byte region_climate_lod_depth(byte lod) {
    return lod >= region_climate_depth ? 0 : region_climate_depth - lod;
}

void region_climate_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SimulationLod);
    zox_sys_in(BlockPosition2);
    zox_sys_in(BlockSize2);
    zox_sys_out(TemperatureMap);
    zox_sys_out(HumidityMap);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SimulationLod, lod);
        zox_sys_i(BlockPosition2, position);
        zox_sys_i(BlockSize2, size);
        zox_sys_o(TemperatureMap, temperature);
        zox_sys_o(HumidityMap, humidity);
        const entity terrain = zox_get_parent(world, e);
        const byte depth = region_climate_lod_depth(lod->value);
        const int length = octree_size(depth);
        const byte terrain_length = octree_size(zox_getv(terrain, NodeDepth));
        const lint seed = zox_getv(terrain, Seed);
        TerrainClimate at = terrain_climate_begin(world, terrain, seed, terrain_length);
        byte temperatures[length * length], humidities[length * length];
        for (int y = 0; y < length; y++) for (int x = 0; x < length; x++) {
            const float2 climate = get_biome_climate(&at, (int2) {
                position->value.x + x * size->value.x / length, position->value.y + y * size->value.y / length
            });
            temperatures[x + y * length] = (byte) (clampf(climate.x, 0, 1) * 255);
            humidities[x + y * length] = (byte) (clampf(climate.y, 0, 1) * 255);
        }
        from_array_TemperatureMap(temperature, depth, temperatures);
        from_array_HumidityMap(humidity, depth, humidities);
        zox_remove(e, GenerateClimate);
    }
    zox_sys_on_end();
} zoxd_system(region_climate_system);

void region_climate_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_add(e, GenerateClimate);
    }
}
