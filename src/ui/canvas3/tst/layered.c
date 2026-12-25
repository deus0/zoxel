// tst: ui3_layered, a 3D ui lying on a wall (a sign's words) is over it, wherever in the world and from wherever it's seen
//  - half a centimetre off a red wall, as on_wall.c in geometry/tst has it: none of the wall in its middle
//  - run: bash bsh/tst.sh ui3_layered (--vulkan)
#define zox_tst_uly_lift 0.005f     // a sign's words off their board (sign_text_lift of a half metre block)

static entity zox_tst_uly_spawn(ecs* world, const quad3* q) {
    const entity canvas = spawn_canvas3(world, prefab_canvas3, quad3_world(q, (float3) { 0, 0, zox_tst_uly_lift }), q->half.y * 2, int2_single(64));
    zox_remove(canvas, ElementBillboard);
    zox_setv(canvas, Rotation3D, q->rotation);
    const entity e = spawn_element3(world, prefab_frame3, canvas, float2_centre, int2_zero, int2_single(64));
    zox_setv(e, FillColor, ((color) { 0, 0, 255, 255 }));
    zox_setv(e, OutlineColor, ((color) { 0, 0, 255, 255 }));
    return e;
}

static byte zox_tst_uly_ready(ecs* world) {
    if (!zox_tst_wall_camera) {
        zox_tst_waiting = "the app and its shaders";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !material_element3) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        nohud = 1;
    }
    return zox_tst_wall_ready(world, "ui3_layered", zox_tst_uly_spawn);
}

static void zox_tst_uly_check(ecs* world) {
    (void) world;
    zox_tst_wall_check("ui3_layered");
}
