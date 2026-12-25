// is a realm generating, or held to start again: what waits on a done realm asks this
byte realm_generating(ecs* world, entity realm) {
    return zox_has(realm, Generating) || zox_has(realm, RealmGeneratePending);
}

// A realm starts generating (core Generating, src/_/fun/generate.c): each step's observer adds its work, a game's
//  steps in the game (gam/zoxel/<module>/sys)
//  - one still generating is held (RealmGeneratePending) and starts again once it's done
void realm_generate_start(ecs* world, entity realm) {
    if (realm_generating(world, realm)) {
        zox_add(realm, RealmGeneratePending);
        return;
    }
    zox_add(realm, Generating);
}
