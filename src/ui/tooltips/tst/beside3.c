// tst: tooltip3_beside, a 3D window's tooltip beside its window, at its ui's height (tooltip3_follow_system)
//  - a window 100 pixels wide, a metre high; a tooltip 60 wide, 10 high
//  - for an icon on its left edge or its middle: right of the window, 4 pixels off it (under its ui it covered the
//      next one, or spilled out of the window)
//  - at its ui's height; one at the window's bottom edge: kept within the window's height
//  - run: bash bsh/tst.sh tooltip3_beside
static float3 zox_tst_tooltip3_at(ecs* world, entity tooltip, entity ui, float x, float y) {
    zox_setv(ui, Position3D, ((float3) { x, y, 0 }));
    zox_run(world, zox_id(tooltip3_follow_system));
    return zox_getv(tooltip, Position3D);
}

static byte zox_tst_tooltip3_beside_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_tooltip3_beside_check(ecs* world) {
    const entity window = zox_new();
    zox_add(window, Canvas3);
    zox_setv(window, LayoutSize, ((int2) { 100, 100 }));
    zox_setv(window, Scale1, 1);
    zox_setv(window, Position3D, float3_zero);
    zox_setv(window, Rotation3D, float4_identity);
    const entity ui = zox_new();
    zox_setv(ui, LayoutSize, int2_single(10));
    zox_setv(ui, Position3D, float3_zero);
    const entity tooltip = zox_new();
    zox_add(tooltip, Tooltip);
    zox_add(tooltip, DisableParentTransform);
    zox_setv(tooltip, LayoutSize, ((int2) { 60, 10 }));
    zox_setv(tooltip, Position3D, float3_zero);
    zox_setv(tooltip, Rotation3D, float4_identity);
    zox_set_parent(world, tooltip, window);
    zox_set_link(world, tooltip, TooltipLink, ui);
    const float edge = zox_tst_tooltip3_at(world, tooltip, ui, -0.45f, 0).x;
    zox_tst_check(fabsf(edge - 0.84f) < 0.001f, "for the left edge's icon it's at [%.3f], not beside the window at 0.84", edge);
    const float3 middle = zox_tst_tooltip3_at(world, tooltip, ui, 0.1f, 0.2f);
    zox_tst_check(fabsf(middle.x - 0.84f) < 0.001f && fabsf(middle.y - 0.2f) < 0.001f,
        "for a middle icon it's at [%.3f %.3f], not beside the window at its height [0.84 0.2]", middle.x, middle.y);
    const float bottom = zox_tst_tooltip3_at(world, tooltip, ui, 0, -0.48f).y;
    zox_tst_check(fabsf(bottom + 0.45f) < 0.001f, "at the bottom edge it's at [%.3f] high, not within the window at -0.45", bottom);
    zox_delete(window);
    zox_delete(ui);
}

void zox_tsts_tooltip3_beside() {
    zox_tst_add("tooltip3_beside", zox_tst_tooltip3_beside_ready, zox_tst_tooltip3_beside_check, 10);
}
