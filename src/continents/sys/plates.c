void continent_plates_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ContinentPosition);
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ContinentPosition, position);
        zox_sys_o(GenerateCounter, counter);
        ContinentPlate plates[continent_plates_max];
        const byte count = continent_plates_plan(zox_getv(zox_get_parent(world, e), Seed), position->value, plates);
        for (byte j = 0; j < count; j++) {
            spawn_plate(world, prefab_plate, e, plates[j].position, plates[j].drift, plates[j].height);
        }
        generate_step_end(world, e, zox_id(GeneratePlates), counter);
    }
    zox_sys_on_end();
} zoxd_system(continent_plates_system);

// a continent starts generating (core Generating): its plates and its maps are work to do
void continent_plates_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GeneratePlates));
}
