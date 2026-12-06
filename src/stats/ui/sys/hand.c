// 3D stats: hidden until the player looks at their right hand for a moment, then over it and fading after a short hold
#define stats_hand_look_delay 1.5
#define stats_hand_hold_time 4.0
#define stats_hand_height 0.12f
#define stats_hand_look_dot 0.85f

void stat_hand_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!zox_huds3D) {
        return;
    }
    zox_sys_begin();
    zox_sys_out(StatHandLookAt);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(StatHandLookAt, look_at);
        const entity canvas = zox_get_parent(world, e);
        const entity player = zox_get_link(world, canvas, PlayerLink);
        const entity camera = zox_get_link(world, player, CameraLink);
        entity hand = 0;
        entity devices[zox_children_capacity];
        const uint devices_count = zox_get_children_by_id(world, player, devices, zox_children_capacity, zox_id(Device));
        for (uint j = 0; j < devices_count; j++) {
            if (zox_has(devices[j], RightHand)) {
                hand = devices[j];
                break;
            }
        }
        if (!zox_valid(camera) || !zox_has(camera, Position3D) || !zox_has(camera, Rotation3D) ||
            !zox_valid(hand) || !zox_has(hand, Position3D))
        {
            continue;
        }
        const float3 head = zox_getv(camera, Position3D);
        const float3 hand_at = zox_getv(hand, Position3D);
        const float3 towards = float3_sub(hand_at, head);
        if (float3_length_squared(towards) < 0.0001f) {
            continue;
        }
        const float4 head_rotation = zox_getv(camera, Rotation3D);
        const float3 forward = float4_rotate_float3(head_rotation, (float3) { 0, 0, -1 });
        const byte looking = float3_dot(forward, float3_normalize(towards)) >= stats_hand_look_dot;
        const byte hidden = zox_has(e, AutoHidden);
        if (!looking) {
            look_at->value = 0;
            continue;
        }
        if (look_at->value < 0) {
            continue;
        }
        if (!look_at->value) {
            look_at->value = zox_current_time;
        }
        if (hidden) {
            const double looked = zox_current_time - look_at->value;
            if (looked >= stats_hand_look_delay + stats_hand_hold_time) {
                look_at->value = -1;
                continue;
            }
            if (looked >= stats_hand_look_delay) {
                zox_setv(e, AutoHideTime, zox_current_time);
                zox_remove(e, AutoHidden);
                ui_pop_in(world, e);
            } else {
                continue;
            }
        } else if (zox_current_time - look_at->value > stats_hand_look_delay + stats_hand_hold_time) {
            look_at->value = -1;
            continue;
        }
        zox_setv(e, Position3D, float3_add(hand_at, (float3) { 0, stats_hand_height, 0 }));
        zox_setv(e, Rotation3D, quaternion_without_roll(head_rotation));
    }
    zox_sys_on_end();
} zoxd_system(stat_hand_system);
