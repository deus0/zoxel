// tst: crosshair_scale, NPC and terrain transitions ease from the current scale, including a quick reversal
static entity zox_tst_crosshair_tween(ecs* world, entity crosshair) {
    entity found = 0;
    zox_each_link(world, crosshair, TweenLink, tween) {
        if (zox_getv(tween, AnimationTargetComponent) == zox_id(Scale1) && !zox_has(tween, AnimationEnded)) {
            found = tween;
        }
    }
    return found;
}

static byte zox_tst_crosshair_ready(ecs* world) {
    (void) world;
    return zox_valid(prefab_crosshair);
}

static void zox_tst_crosshair_check(ecs* world) {
    const entity crosshair = zox_ins(world, prefab_crosshair);
    zox_tst_check(fabsf(zox_getv(crosshair, Scale1) - crosshair_air_scale) < 0.001f, "the crosshair's initial scale changed");
    crosshair_set_type(world, crosshair, rayhit_character);
    const entity npc_tween = zox_tst_crosshair_tween(world, crosshair);
    zox_tst_check(npc_tween != 0, "aiming at an NPC started no scale tween");
    zox_tst_check(fabsf(zox_getv(crosshair, Scale1) - crosshair_air_scale) < 0.001f,
        "the NPC scale jumped instead of easing");
    if (npc_tween) {
        zox_setv(npc_tween, AnimationStartTime, 100.0);
        zox_tst_animation_run_at(world, zox_id(lerp_float_system), 100 + crosshair_scale_time * 0.5);
        const float middle = zox_getv(crosshair, Scale1);
        zox_tst_check(fabsf(middle - (crosshair_air_scale + crosshair_target_scale) * 0.5f) < 0.001f,
            "the NPC tween's midpoint is [%.3f]", middle);
        zox_tst_animation_run_at(world, zox_id(lerp_float_system), 100 + crosshair_scale_time + 0.01);
        zox_tst_check(fabsf(zox_getv(crosshair, Scale1) - crosshair_target_scale) < 0.001f,
            "the NPC tween did not reach [%.2f]", crosshair_target_scale);
    }

    crosshair_set_type(world, crosshair, rayhit_terrain);
    const entity terrain_tween = zox_tst_crosshair_tween(world, crosshair);
    zox_tst_check(terrain_tween != 0 && terrain_tween != npc_tween, "returning to terrain started no replacement tween");
    zox_tst_check(fabsf(zox_getv(crosshair, Scale1) - crosshair_target_scale) < 0.001f,
        "the terrain transition did not start from the current NPC scale");
    if (terrain_tween) {
        zox_setv(terrain_tween, AnimationStartTime, 200.0);
        zox_tst_animation_run_at(world, zox_id(lerp_float_system), 200 + crosshair_scale_time * 0.5);
        const float middle = zox_getv(crosshair, Scale1);
        zox_tst_check(fabsf(middle - (crosshair_target_scale + crosshair_terrain_scale) * 0.5f) < 0.001f,
            "the terrain tween's midpoint is [%.3f]", middle);
        zox_tst_animation_run_at(world, zox_id(lerp_float_system), 200 + crosshair_scale_time + 0.01);
        zox_tst_check(fabsf(zox_getv(crosshair, Scale1) - crosshair_terrain_scale) < 0.001f,
            "the terrain tween did not return to [%.2f]", crosshair_terrain_scale);
    }
    zox_delete(crosshair);
}
