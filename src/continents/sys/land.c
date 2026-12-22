// A continent's maps (GenerateLand): its own plates and those round it, planned from the world's seed (fun/plates.c)
void continent_land_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ContinentPosition);
    zox_sys_out(GenerateCounter);
    zox_sys_out(LandMap);
    zox_sys_out(UpliftMap);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ContinentPosition, position);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(LandMap, land);
        zox_sys_o(UpliftMap, uplift);
        const lint seed = zox_getv(zox_get_parent(world, e), Seed);
        ContinentPlate plates[continent_plates_near];
        const byte count = continent_plates_round(seed, position->value, plates);
        byte lands[continent_dividor * continent_dividor], uplifts[continent_dividor * continent_dividor];
        for (int y = 0; y < continent_dividor; y++) for (int x = 0; x < continent_dividor; x++) {
            const int cell = x + y * continent_dividor;
            continent_land_at(plates, count, (uint) seed, position->value, (int2) { x, y }, &lands[cell], &uplifts[cell]);
        }
        from_array_LandMap(land, continent_map_depth, lands);
        from_array_UpliftMap(uplift, continent_map_depth, uplifts);
        generate_step_end(world, e, zox_id(GenerateLand), counter);
    }
    zox_sys_on_end();
} zoxd_system(continent_land_system);

void continent_land_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateLand));
}
