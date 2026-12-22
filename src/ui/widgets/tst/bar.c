// tst: ui_bars, a bar on a 2D canvas and on a 3D one: its front is its level wide and starts at its left edge, its
//  text there, both over the back in 3D
static byte zox_tst_ui_bars_ready(ecs* world) {
    static entity bars[2], fronts[2], texts[2];
    const int2 size = { 120, 24 };
    const float levels[2] = { 0.25f, 0.5f };
    static int step;
    if (!bars[0]) {
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        const entity3 flat = spawn_bar(world, prefab_bar2, canvas, int2_zero, size, float2_half, 12, byte2_single(2),
            color_black, color_black, color_red, color_white, color_white, color_black, "Mana");
        bars[0] = flat.x;
        const entity3 spawned = spawn_bar3(world, float3_zero, 1, size, 12, color_black, color_black, color_red, color_white,
            color_white, color_black, 0, 0);
        bars[1] = spawned.y;
        zox_tst_check(zox_has(spawned.x, Canvas3) && zox_get_parent(world, bars[1]) == spawned.x, "the 3D bar isn't on its canvas");
        for (int i = 0; i < 2; i++) {
            fronts[i] = zox_get_child_by_id(world, bars[i], zox_id(BarFront));
            texts[i] = zox_get_child_by_id(world, bars[i], zox_id(Text));
            zox_tst_check(zox_valid(fronts[i]) && zox_valid(texts[i]), "bar [%i] has no front or no text", i);
            zox_tst_check(zox_has(fronts[i], Element3) == i && zox_has(bars[i], Element3) == i, "bar [%i] is the wrong kind", i);
        }
        zox_tst_check(zox_getv(fronts[1], Layer) > zox_getv(bars[1], Layer), "the 3D bar's front isn't over its back");
    }
    zox_tst_progress(step);
    zox_tst_waiting = "the fronts to be as wide as their levels";
    for (int i = 0; i < 2; i++) {
        const int width = size.x * levels[step];
        zox_setv(bars[i], BarLevel, levels[step]);
        if (zox_getv(fronts[i], LayoutSize).x != width) {
            return 0;
        }
        zox_tst_check(zox_getv(fronts[i], LayoutPosition).x == -(size.x - width) / 2, "bar [%i]'s front left its left edge", i);
    }
    return ++step == 2;
}
