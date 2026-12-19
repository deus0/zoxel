// Tells saves when a saved character moved: physics writes its transform without notifying
//  - once a second at most, and only 10 cm or a turn away from the place its journal last heard of (SavedPlace):
//    a standing character's few mm of physics jitter writes nothing, its unload saves its exact place
//  - its journal (saves) writes the change at the save phase, comparing it with what it holds
//  - saves alone is told (save_member_changed), no set: a set of Position3D reads as a placement (xr's view snaps
//    to its body, tst xr_body's walk bumped)
//  - main thread (its journal's pending list), with the spawn phase's; its once a second the clock crossing one
#define character_save_distance 0.1f
#define character_save_turn 0.02f

void character_save_system(iter* it) {
    if ((long) zox_current_time == (long) (zox_current_time - zox_delta_time)) {
        return;
    }
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_out(SavedPlace);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_o(SavedPlace, place);
        const float heading = quaternion_to_euler_y2(rotation->value);   // its heading as physics turned it
        const float3 moved = float3_subtract(position->value, (float3) { place->value.x, place->value.y, place->value.z });
        if (float3_dot(moved, moved) < character_save_distance * character_save_distance &&
            fabsf(heading - place->value.w) < character_save_turn)
        {
            continue;
        }
        place->value = (float4) { position->value.x, position->value.y, position->value.z, heading };
        save_member_changed(world, e, zox_id(Position3D));
        save_member_changed(world, e, zox_id(Rotation3D));
    }
    zox_sys_on_end();
} zoxd_system(character_save_system);
