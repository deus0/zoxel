// XR stat bars over the left wrist (the right hand points and uses) (doc/design/vr.md Huds): the player's stat bars pane (StatBars, a 3D window) on
//  the body's left wrist, its hand bone's joint, lifted off it, facing the eyes as
//  a billboard (ElementBillboard: the view's turn without its roll); with no left wrist (no body, the
//  arm removed) it follows the head at the view's top left as it spawned (statbars3_offset)
#define xr_wrist_lift 0.05f     // metres over the wrist, the pane's middle

// the left wrist in the world, its hand bone's joint (bones sit at joints): 0 without one
static byte xr_wrist_at(ecs* world, float3* wrist) {
    const entity bone = zox_valid(xr_body_character(world)) ? xr_hands_bone(world, xr_hand_left) : 0;
    if (!zox_valid(bone) || !zox_has(bone, HandBone)) {
        return 0;
    }
    *wrist = zox_getv(bone, Position3D);
    return 1;
}

void xr_wrist_stats_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!zox_xr_active || !zox_valid(xr_camera)) {
        return;
    }
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_get_link(world, zox_get_parent(world, e), PlayerLink) != zox_players[0]) {
            continue;
        }
        float3 wrist;
        if (!xr_wrist_at(world, &wrist)) {
            if (!zox_is_linked_any(world, e, FollowTargetLink)) {
                zox_link(world, e, FollowTargetLink, xr_camera);
                zox_remove(e, RayThrough);
            }
            continue;
        }
        if (zox_is_linked_any(world, e, FollowTargetLink)) {
            zox_unlink_all(world, e, FollowTargetLink);
            zox_add(e, RayThrough);     // in a hand's ray's way (to the action bar)
        }
        const float lift = xr_wrist_lift * xr_body_scale(world, xr_body_character(world));
        zox_setv(e, Position3D, float3_add(wrist, (float3) { 0, lift, 0 }));
    }
    zox_sys_on_end();
} zoxd_system(xr_wrist_stats_system);

void zox_systems_xr_wrist(ecs* world) {
    zox_system_1(xr_wrist_stats_system, zoxp_spawn, [none] statsui.StatBars);
}
