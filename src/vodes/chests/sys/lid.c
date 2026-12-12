// NOTE: Swings a chest's lid to its open state, chest_swing_time to open or shut (fun/lid.c chest_lid_pose); lights it
//  as its body (relight_block_voxes lights its chunk's children, the lid is its body's)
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
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ChestOpen, open);
        zox_sys_i(ChestRestPosition, rest);
        zox_sys_i(ChestRestRotation, rest_rotation);
        zox_sys_i(ChestScale, scale);
        zox_sys_i(Brightness, brightness);
        zox_sys_i(BlockBrightness, glow);
        zox_sys_e();
        const entity lid = zox_get_link(world, e, ChestLidLink);
        zox_sys_o(ChestSwing, swing);
        if (zox_valid(lid) && (zox_getv(lid, Brightness) != brightness->value || zox_getv(lid, BlockBrightness) != glow->value)) {
            zox_setv(lid, Brightness, brightness->value);
            zox_setv(lid, BlockBrightness, glow->value);
        }
        const float target = open->value ? 1 : 0;
        if (swing->value == target || !zox_valid(lid)) {
            continue;
        }
        swing->value = target > swing->value ? fminf(target, swing->value + step) : fmaxf(target, swing->value - step);
        float3 position;
        float4 rotation;
        chest_lid_pose(rest->value, rest_rotation->value, scale->value, swing->value, &position, &rotation);
        zox_setv(lid, Position3D, position);
        zox_setv(lid, Rotation3D, rotation);
        zox_setv(lid, TransformMatrix, float4x4_transform_scale(position, rotation, 1));
    }
    zox_sys_on_end();
} zoxd_system(chest_lid_system);
