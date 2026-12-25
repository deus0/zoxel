// tst: ui_bars, a bar on a 2D canvas and on a 3D one: its front is its level wide and starts at its left edge, its
//  text there, both over the back in 3D; and over an owner, its child (canvas3_follow), laid out and as big as without one
static byte zox_tst_ui_bars_ready(ecs* world) {
    static entity bars[3], fronts[3], texts[3];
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
        const entity owner = zox_new();
        zox_setv(owner, Position3D, ((float3) { 3, 1, 2 }));
        zox_setv(owner, Rotation3D, quaternion_from_euler((float3) { 0, 1, 0 }));
        zox_setv(owner, Bounds3D, float3_single(0.5f));
        zox_setv(owner, Scale1, 2);
        const entity3 owned = spawn_bar3(world, float3_zero, 1, size, 12, color_black, color_black, color_red, color_white,
            color_white, color_black, owner, overhead_health);
        bars[2] = owned.y;
        zox_tst_check(zox_get_parent(world, owned.x) == owner, "an owned bar isn't its owner's child");
        zox_tst_check(zox_has(spawned.x, Canvas3) && zox_get_parent(world, bars[1]) == spawned.x, "the 3D bar isn't on its canvas");
        for (int i = 0; i < 3; i++) {
            fronts[i] = zox_get_child_by_id(world, bars[i], zox_id(BarFront));
            texts[i] = zox_get_child_by_id(world, bars[i], zox_id(Text));
            zox_tst_check(zox_valid(fronts[i]) && zox_valid(texts[i]), "bar [%i] has no front or no text", i);
            zox_tst_check(zox_has(fronts[i], Element3) == (i > 0) && zox_has(bars[i], Element3) == (i > 0), "bar [%i] is the wrong kind", i);
        }
        zox_tst_check(zox_getv(fronts[1], Layer) > zox_getv(bars[1], Layer), "the 3D bar's front isn't over its back");
    }
    zox_tst_progress(step);
    zox_tst_waiting = "the fronts to be as wide as their levels";
    for (int i = 0; i < 3; i++) {
        const int width = size.x * levels[step];
        zox_setv(bars[i], BarLevel, levels[step]);
        if (zox_getv(fronts[i], LayoutSize).x != width) {
            return 0;
        }
        zox_tst_check(zox_getv(fronts[i], LayoutPosition).x == -(size.x - width) / 2, "bar [%i]'s front left its left edge", i);
    }
    // the owned one's front laid out as the other's, a frame or more on (layout3_system, its mesh)
    const float3 at = zox_getv(fronts[1], LocalPosition3D), owned_at = zox_getv(fronts[2], LocalPosition3D);
    if (at.x >= 0 || !float3_equals(at, owned_at)) {
        zox_tst_waiting = "an owned bar's front laid out as one's without an owner";
        return 0;
    }
    const MeshVertices* mesh = zox_get(bars[1], MeshVertices);
    const MeshVertices* owned_mesh = zox_get(bars[2], MeshVertices);
    if (!mesh->length || !owned_mesh->length) {
        return 0;
    }
    zox_tst_check(mesh->length == owned_mesh->length && !memcmp(mesh->value, owned_mesh->value, mesh->length * sizeof(float3)),
        "an owned bar's quad isn't the same as one's without an owner");
    const float scale = zox_getv(zox_get_parent(world, bars[2]), Scale1);
    zox_tst_check(scale == 1, "an owned bar's canvas took its owner's scale [%.2f]", scale);
    return ++step == 2;
}
