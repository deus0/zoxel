// NOTE: Swings a chest's lid to its open state, chest_swing_time to open or shut (fun/lid.c chest_lid_pose)
//  - shut (swing 0), its whole model shown; past it, its parts (cut and meshed) in its place, its lid swung: it waits
//    shut till they're ready, so it never shows a gap
//  - its parts lit as it (relight_block_voxes lights its chunk's children, its parts are its)
void chest_lid_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float step = zox_delta_time / chest_swing_time;
    zox_sys_begin();
    zox_sys_in(ChestOpen);
    zox_sys_in(ChestRestPosition);
    zox_sys_in(ChestRestRotation);
    zox_sys_in(ChestScale);
    zox_sys_in(Brightness);
    zox_sys_in(BlockBrightness);
    zox_sys_out(ChestSwing);
    zox_sys_out(Invisible);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChestOpen, open);
        zox_sys_i(ChestRestPosition, rest);
        zox_sys_i(ChestRestRotation, rest_rotation);
        zox_sys_i(ChestScale, scale);
        zox_sys_i(Brightness, brightness);
        zox_sys_i(BlockBrightness, glow);
        zox_sys_o(ChestSwing, swing);
        zox_sys_o(Invisible, hidden);
        const entity lid = zox_get_link(world, e, ChestLidLink);
        const entity body = zox_get_link(world, e, ChestBodyLink);
        if (!zox_valid(lid) || !zox_valid(body)) {
            continue;
        }
        const entity parts[2] = { body, lid };
        for (byte p = 0; p < 2; p++) {
            if (zox_getv(parts[p], Brightness) != brightness->value || zox_getv(parts[p], BlockBrightness) != glow->value) {
                zox_setv(parts[p], Brightness, brightness->value);
                zox_setv(parts[p], BlockBrightness, glow->value);
            }
        }
        const float target = open->value && chest_part_ready(world, body) && chest_part_ready(world, lid) ? 1 : 0;
        if (swing->value != target) {
            swing->value = target > swing->value ? fminf(target, swing->value + step) : fmaxf(target, swing->value - step);
            float3 position;
            float4 rotation;
            chest_lid_pose(rest->value, rest_rotation->value, scale->value, swing->value, &position, &rotation);
            zox_setv(lid, Position3D, position);
            zox_setv(lid, Rotation3D, rotation);
        }
        // shut, whole; else its parts
        const byte split = swing->value > 0;
        if (hidden->value != split) {
            hidden->value = split;
            zox_setv(body, Invisible, !split);
            zox_setv(lid, Invisible, !split);
        }
    }
    zox_sys_on_end();
} zoxd_system(chest_lid_system);
