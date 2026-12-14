// tst: window3_placed, a 3D window's parts (3D twins: header, body, buttons, their glyphs) are placed in the world
//  by its hierarchy, round the window, so it draws
//  - the twins took DisableTransform (their Position2 is layout3_system's), which kept the 3D hierarchy off them
//    too: every 3D window's parts stayed at the origin, a zero matrix, and drew nothing (the XR pause menu unseen)

int zox_tst_twins3_frames = 0;
entity zox_tst_twins3_window = 0;
int zox_tst_twins3_parts = 0;       // its parts, and those placed off it (a zero matrix, or far)
int zox_tst_twins3_off = 0;

static void zox_tst_twins3_count(ecs* world, entity e, float3 window) {
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity part = it.entities[i];
            if (zox_has(part, Invisible) && zox_getv(part, Invisible)) {
                continue;   // not drawn (its tooltip, till shown), nor what's in it: as canvas3_render_system
            }
            if (zox_has(part, Element3) && zox_has(part, TransformMatrix)) {
                const float4x4 matrix = zox_getv(part, TransformMatrix);
                const byte off = matrix.w.w == 0 || float3_distance(float4x4_get_position(matrix), window) > 1;
                zox_tst_twins3_parts++;
                zox_tst_twins3_off += off;
                if (off) {
                    zox_log("[tst] window3_placed: [%s] off it", zox_get_name(part));
                }
            }
            zox_tst_twins3_count(world, part, window);
        }
    }
}

static byte zox_tst_window3_placed_ready(ecs* world) {
    zox_tst_waiting = "the fixture canvas";
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    if (!zox_tst_twins3_window) {
        SpawnListElement rows[2] = { { .text = "One" }, { .text = "Two" } };
        const byte was3D = zox_huds3D;
        zox_huds3D = 1;
        zox_tst_twins3_window = spawn_window_list_on(world, prefab_window, canvas, "Placed", 12, 12,
            (ClickEvent) { button_event_close_window }, 1, 0, 0, zox_alignment_centre, float2_half, byte2_single(4),
            NULL, rows, 2, 2).x;
        zox_huds3D = was3D;
    }
    zox_tst_waiting = "its parts placed";
    if (++zox_tst_twins3_frames < 5) {
        return 0;
    }
    zox_tst_twins3_count(world, zox_tst_twins3_window, zox_getv(zox_tst_twins3_window, Position3D));
    zox_tst_check(zox_has(zox_tst_twins3_window, Canvas3), "the window isn't a 3D one");
    zox_tst_check(zox_tst_twins3_parts > 4, "the window has [%i] 3D parts", zox_tst_twins3_parts);
    zox_tst_check(zox_tst_twins3_off == 0, "[%i] of its [%i] parts aren't placed round it (a zero matrix, or far)",
        zox_tst_twins3_off, zox_tst_twins3_parts);
    return 1;
}
