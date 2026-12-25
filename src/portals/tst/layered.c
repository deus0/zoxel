// tst: portal_layered, a portal is over the wall it's on, wherever in the world and from wherever it's seen
//  - a shut one on a red wall, as on_wall.c in geometry/tst has it: a picture from each place, none of the wall in its middle
//  - run: bash bsh/tst.sh portal_layered --module portals (--vulkan)
static entity zox_tst_ply_spawn(ecs* world, const quad3* q) {
    quad3 on = *q;
    on.position = quad3_world(q, (float3) { 0, 0, portal_surface_offset });
    return zox_tst_pv_portal(world, &on, (color) { 60, 140, 255, 255 });
}

byte zox_tst_portal_layered_ready(ecs* world) {
    if (!zox_tst_wall_camera) {
        zox_tst_waiting = "the app and its shaders";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(shader_basic3) ||
            !zox_getv(shader_basic3, ShaderGPULink).x || !zox_getv(zox_get_link(world, prefab_portal, MaterialLink), MaterialGPULink)) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
    }
    return zox_tst_wall_ready(world, "portal_layered", zox_tst_ply_spawn);
}

void zox_tst_portal_layered_check(ecs* world) {
    (void) world;
    zox_tst_wall_check("portal_layered");
}
