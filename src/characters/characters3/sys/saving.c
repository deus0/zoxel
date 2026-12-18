static inline float float_to_precision(const float v, const float precision) {
    return (float) ( (int) (v * precision) ) / precision;
}

// Tells saves when a saved character moved: physics writes its transform without notifying
//  - once a second at most, and only past 10 cm or a turn: a standing character's physics jitter (a few mm)
//    writes nothing, its unload saves its exact place
//  - its journal (saves) writes the change at the save phase; its unload saves its last place
double character_save_next_check = 0;

void character_save_system(iter* it) {
    if (zox_current_time < character_save_next_check) {
        return;
    }
    zox_sys_on_begin();
    const float precision_level = 10.0f;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_out(SaveHash);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_o(SaveHash, hash);
        SaveDataCharacter data = {
            .position = position->value,
            .euler = { 0, quaternion_to_euler_y2(rotation->value), 0 },   // its heading as physics turned it
        };
        data.position.x = float_to_precision(data.position.x, precision_level);
        data.position.y = float_to_precision(data.position.y, precision_level);
        data.position.z = float_to_precision(data.position.z, precision_level);
        data.euler.y = float_to_precision(data.euler.y, precision_level);
        const ulong new_hash = compute_character_hash(&data);
        if (new_hash == hash->value) {
            continue;
        }
        hash->value = new_hash;
        zox_modified(e, Position3D);
        zox_modified(e, Rotation3D);
    }
    zox_sys_on_end();
} zoxd_system(character_save_system);

// the checks above run once a second, after every chunk of the frame's characters
void character_save_interval_system(iter* it) {
    (void) it;
    if (zox_current_time >= character_save_next_check) {
        character_save_next_check = zox_current_time + 1;
    }
} zoxd_system(character_save_interval_system);
