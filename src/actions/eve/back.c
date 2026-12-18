// an action bar slot's item changed (DataDirty: picked up, given, moved): its items not held worn on the back again
//  (sys/hold.c held_wear_back), a sword given while punching on the back at once, not at the next pick
static void actionbar_back_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity actionbar = zox_get_parent(world, it->entities[i]);
        const entity character = zox_valid(actionbar) && zox_has(actionbar, Actionbar) ? zox_get_parent(world, actionbar) : 0;
        if (!zox_valid(character) || !zox_has(character, ActiveAction) || !zox_has(character, BodyDirty)) {
            continue;
        }
        if (held_wear_back(world, character, zox_getv(character, ActiveAction))) {
            zox_setv(character, BodyDirty, zox_generate_body_start);
        }
    }
}
