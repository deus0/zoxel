// tst: sky_blend, the sky fades to a new colour (sky_blend_system, blend_sky_to), its fog with it: walking into
//  another biome it snapped
//  - a bare skybox (its sky components, no mesh or material); a bare main camera with fog, else the app's
//  - its blend set to a quarter: the sky, its bottom, the fog and game_sky_color are a quarter way, rounded
//  - its blend past 1: clamped, the sky is at its target
//  - SkyBlendStart (as biome_link_system sets it): a tween of SkyBlend from 0 over sky_blend_seconds, linked, from
//      its colour now; it hasn't snapped; blending again while it runs restarts that tween, not a second one
//  - its tween's start moved back its length (it's tested in animations), the sky lands on its target, the fog too
static entity zox_tst_sky, zox_tst_sky_tween;
static int zox_tst_sky_stage;
static const color_rgb zox_tst_sky_from = { 10, 20, 30 }, zox_tst_sky_to = { 210, 120, 30 };
static const color_rgb zox_tst_sky_quarter = { 60, 45, 30 }, zox_tst_sky_next = { 0, 255, 0 };

static byte zox_tst_sky_is(color_rgb a, color_rgb b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

static void zox_tst_sky_expect(ecs* world, color_rgb expected, const char* when) {
    const color_rgb top = zox_getv(zox_tst_sky, ColorRGB), bottom = zox_getv(zox_tst_sky, SecondaryColorRGB);
    const color_rgb fog = zox_getv(main_cameras[0], FogColor);
    zox_tst_check(zox_tst_sky_is(top, expected) && zox_tst_sky_is(bottom, expected),
        "%s, the sky is [%i %i %i] and [%i %i %i], not [%i %i %i]", when, top.r, top.g, top.b, bottom.r, bottom.g,
        bottom.b, expected.r, expected.g, expected.b);
    zox_tst_check(zox_tst_sky_is(fog, expected) && zox_tst_sky_is(game_sky_color, expected),
        "%s, the fog is [%i %i %i] and game sky [%i %i %i], not the sky's", when, fog.r, fog.g, fog.b,
        game_sky_color.r, game_sky_color.g, game_sky_color.b);
}

static byte zox_tst_sky_blend_ready(ecs* world) {
    zox_tst_progress(zox_tst_sky_stage);
    const entity e = zox_tst_sky;
    if (zox_tst_sky_stage == 0) {
        // the app's main camera has its fog, else (no app, its module's build) a bare one
        if (zox_valid(main_app)) {
            zox_tst_waiting = "the app's main camera";
            if (!zox_valid(main_cameras[0])) {
                return 0;
            }
        } else {
            main_cameras[0] = zox_new();
            zox_setv(main_cameras[0], FogColor, color_rgb_white);
            main_cameras_count = 1;
        }
        zox_tst_sky = zox_new();
        zox_add(zox_tst_sky, Skybox);
        zox_setv(zox_tst_sky, MaterialGPULink, 0);
        zox_setv(zox_tst_sky, ColorRGB, zox_tst_sky_from);
        zox_setv(zox_tst_sky, SecondaryColorRGB, zox_tst_sky_from);
        zox_setv(zox_tst_sky, SkyColorFrom, zox_tst_sky_from);
        zox_setv(zox_tst_sky, SkyColorTarget, zox_tst_sky_to);
        zox_setv(zox_tst_sky, SkyBlend, 0.25f);
        zox_tst_sky_stage = 1;
        return 0;
    }
    if (zox_tst_sky_stage == 1) {
        zox_tst_sky_expect(world, zox_tst_sky_quarter, "blended a quarter");
        zox_setv(e, SkyBlend, 7);
        zox_tst_sky_stage = 2;
        return 0;
    }
    if (zox_tst_sky_stage == 2) {
        zox_tst_sky_expect(world, zox_tst_sky_to, "blended past its end");
        zox_setv(e, SkyColorTarget, zox_tst_sky_next);
        zox_add(e, SkyBlendStart);
        zox_tst_sky_stage = 3;
        return 0;
    }
    if (zox_tst_sky_stage == 3) {
        zox_tst_sky_tween = zox_get_link(world, e, SkyBlendLink);
        const entity tween = zox_tst_sky_tween;
        zox_tst_check(zox_valid(tween), "SkyBlendStart started no tween");
        if (!zox_valid(tween)) {
            return 1;
        }
        zox_tst_check(!zox_has(e, SkyBlendStart), "SkyBlendStart stayed on the sky");
        zox_tst_check(zox_tst_sky_is(zox_getv(e, SkyColorFrom), zox_tst_sky_to), "the blend isn't from the sky's colour");
        zox_tst_check(zox_getv(tween, AnimationTarget) == e && zox_getv(tween, AnimationTargetComponent) == zox_id(SkyBlend),
            "the tween isn't the sky's SkyBlend");
        zox_tst_check(zox_getv(tween, LerpFloatFrom) == 0 && zox_getv(tween, LerpFloatTo) == 1 &&
            zox_getv(tween, AnimationDuration) == sky_blend_seconds, "the tween isn't 0 to 1 over sky_blend_seconds");
        zox_tst_check(!zox_tst_sky_is(zox_getv(e, ColorRGB), zox_tst_sky_next), "the sky snapped to its new colour");
        zox_tst_check(blend_sky_to(world, e, zox_tst_sky_next) == tween, "blending again started a second tween");
        zox_setv(tween, AnimationStartTime, zox_current_time - sky_blend_seconds);
        zox_tst_sky_stage = 4;
        return 0;
    }
    zox_tst_waiting = "the sky at its target, its tween ended";
    return zox_tst_sky_is(zox_getv(e, ColorRGB), zox_tst_sky_next);
}

static void zox_tst_sky_blend_check(ecs* world) {
    zox_tst_check(zox_tst_sky_stage == 4, "stopped at stage [%i]", zox_tst_sky_stage);
    zox_tst_check(zox_getv(zox_tst_sky, SkyBlend) == 1, "its blend ended at [%.3f]", zox_getv(zox_tst_sky, SkyBlend));
    zox_tst_sky_expect(world, zox_tst_sky_next, "its tween ended");
}

void zox_tsts_weathers() {
    zox_tst_add("sky_blend", zox_tst_sky_blend_ready, zox_tst_sky_blend_check, 10);
    zox_tst_set_setup("sky_blend", NULL, 1);
}
