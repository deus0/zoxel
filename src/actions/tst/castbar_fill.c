// tst: castbar_fill, a castbar fills over its character's cast (actions/ui/sys/castbar.c)
//  - an action with WarmupTime 2, a character with it as ActiveAction, a bar linked to the character
//  - the system runs directly: no cast begun leaves the bar empty, a warmup in the past fills it, past the end it is full
//  - run: bash bsh/tst.sh castbar_fill
static byte zox_tst_castbar_fill_ready(ecs* world) {
    const double previous_time = zox_current_time;
    if (!zox_current_time) {
        zox_current_time = 100;
    }

    const entity action = zox_new();
    zox_setv(action, WarmupTime, 2.0);
    zox_setv(action, WarmupAt, 0);
    const entity character = zox_new();
    zox_setv(character, ActiveAction, action);
    const entity bar = zox_new();
    zox_add(bar, Castbar);
    zox_setv(bar, CastAction, 0);
    zox_setv(bar, BarLevel, 0);
    zox_setv(bar, AutoHideTime, 0);
    zox_link(world, bar, CharacterLink, character);

    // no cast begun: the bar stays empty
    zox_run(world, zox_id(castbar_system));
    zox_tst_check(zox_getv(bar, BarLevel) == 0 && zox_getv(bar, CastAction) == 0,
        "no cast begun but the bar is [%f] full with cast [%llu]",
        zox_getv(bar, BarLevel), (unsigned long long) zox_getv(bar, CastAction));

    // half a second into a 2s warmup: a quarter full, the cast is the action
    zox_setv(action, WarmupAt, zox_current_time - 0.5);
    zox_run(world, zox_id(castbar_system));
    zox_tst_check(fabsf(zox_getv(bar, BarLevel) - 0.25f) < 0.01f && zox_getv(bar, CastAction) == action,
        "0.5s into a 2s warmup the bar is [%f] and the cast is [%llu]",
        zox_getv(bar, BarLevel), (unsigned long long) zox_getv(bar, CastAction));

    // 1.8s into a 2s warmup: 0.9 full
    zox_setv(action, WarmupAt, zox_current_time - 1.8);
    zox_run(world, zox_id(castbar_system));
    zox_tst_check(fabsf(zox_getv(bar, BarLevel) - 0.9f) < 0.01f,
        "1.8s into a 2s warmup the bar is [%f], not 0.9", zox_getv(bar, BarLevel));

    // past the end: full, not more
    zox_setv(action, WarmupAt, zox_current_time - 9);
    zox_run(world, zox_id(castbar_system));
    zox_tst_check(zox_getv(bar, BarLevel) == 1,
        "9s into a 2s warmup the bar is [%f], not 1", zox_getv(bar, BarLevel));

    zox_current_time = previous_time;
    return 1;
}
