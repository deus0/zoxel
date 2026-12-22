// A continent's maps (GenerateLand): its own plates and those round it, planned from the world's seed (fun/plates.c), its
//  land from them, its climate from the land up the wind of each cell (fun/climate.c)
void continent_land_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ContinentPosition);
    zox_sys_out(GenerateCounter);
    zox_sys_out(LandMap);
    zox_sys_out(UpliftMap);
    zox_sys_out(TemperatureMap);
    zox_sys_out(HumidityMap);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ContinentPosition, position);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(LandMap, land);
        zox_sys_o(UpliftMap, uplift);
        zox_sys_o(TemperatureMap, temperature);
        zox_sys_o(HumidityMap, humidity);
        const uint seed = (uint) zox_getv(zox_get_parent(world, e), Seed);
        ContinentPlate plates[continent_plates_near];
        const byte count = continent_plates_round(seed, position->value, plates);
        byte lands[continent_dividor * continent_dividor], uplifts[continent_dividor * continent_dividor];
        byte temperatures[continent_dividor * continent_dividor], humidities[continent_dividor * continent_dividor];
        for (int y = 0; y < continent_dividor; y++) for (int x = 0; x < continent_dividor; x++) {
            const int cell = x + y * continent_dividor;
            continent_land_at(plates, count, seed, position->value, (int2) { x, y }, &lands[cell], &uplifts[cell]);
        }
        const int2 wind = continent_wind(seed);
        for (int y = 0; y < continent_dividor; y++) for (int x = 0; x < continent_dividor; x++) {
            ContinentWindLands up;
            byte unused;
            for (byte line = 0; line < 3; line++) for (byte k = 0; k <= continent_rain_reach; k++) {
                const int2 at = continent_wind_cell(wind, (int2) { x, y }, line, k);
                if (at.x >= 0 && at.y >= 0 && at.x < continent_dividor && at.y < continent_dividor) {
                    up.lands[line][k] = lands[at.x + at.y * continent_dividor];
                } else {
                    continent_land_at(plates, count, seed, position->value, at, &up.lands[line][k], &unused);
                }
            }
            const byte2 climate = continent_climate_at(seed, position->value, (int2) { x, y }, &up);
            temperatures[x + y * continent_dividor] = climate.x;
            humidities[x + y * continent_dividor] = climate.y;
        }
        from_array_LandMap(land, continent_map_depth, lands);
        from_array_UpliftMap(uplift, continent_map_depth, uplifts);
        from_array_TemperatureMap(temperature, continent_map_depth, temperatures);
        from_array_HumidityMap(humidity, continent_map_depth, humidities);
        generate_step_end(world, e, zox_id(GenerateLand), counter);
    }
    zox_sys_on_end();
} zoxd_system(continent_land_system);

void continent_land_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateLand));
}
