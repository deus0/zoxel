// tst: summon, /summon (eve/summon.c) on a hand built character: a realm with a villager meta, a player
//  as the reply's; no game, terminal or ui
//  - /summon villager: 1 villager spawned, the reply names it ("Summoned 1 Villager")
//  - a count over 8 clamped to 8; an unknown kind says so and spawns nothing; no kind: the usage
static const char* zox_tst_summon(ecs* world, entity arg, entity reply, const char* text) {
    static char result[96];
    const entity request = invoke_arg(world, arg, reply, text);
    snprintf(result, sizeof(result), "%s", zox_has(request, ArgResultReady) ? zox_get(request, ArgResult)->value : "");
    zox_delete(request);
    return result;
}

// the realm's spawned children made from the meta
static int zox_tst_summon_count(ecs* world, entity realm, entity meta) {
    int count = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_get_prefab(world, it.entities[i]) == meta;
        }
    }
    return count;
}

static byte zox_tst_summon_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_summon_check(ecs* world) {
    const entity manager = zox_new();
    const entity arg = spawn_summon_arg(world, manager);
    const entity realm = zox_new();
    const entity meta = zox_new();
    set_ZoxName(world, meta, "villager");
    zox_set_link(world, realm, CharacterLinks, meta);
    const entity character = zox_new();
    zox_set_link(world, character, RealmLink, realm);
    zox_setv(character, Position3D, float3_zero);
    zox_setv(character, Rotation3D, quaternion_identity);
    const entity player = zox_new();
    zox_set_link(world, player, CharacterLink, character);
    const entity panel = zox_new();
    zox_set_link(world, panel, PlayerLink, player);
    const char* reply = zox_tst_summon(world, arg, panel, "villager");
    zox_tst_check(!strcmp(reply, "Summoned 1 Villager") && zox_tst_summon_count(world, realm, meta) == 1,
        "/summon villager gave [%s], spawned [%i]", reply, zox_tst_summon_count(world, realm, meta));
    reply = zox_tst_summon(world, arg, panel, "villager 20");
    zox_tst_check(!strcmp(reply, "Summoned 8 Villager") && zox_tst_summon_count(world, realm, meta) == 9,
        "/summon villager 20 gave [%s], spawned [%i]", reply, zox_tst_summon_count(world, realm, meta));
    reply = zox_tst_summon(world, arg, panel, "slime");
    zox_tst_check(!strcmp(reply, "No such kind") && zox_tst_summon_count(world, realm, meta) == 9,
        "an unknown kind gave [%s], spawned [%i]", reply, zox_tst_summon_count(world, realm, meta));
    reply = zox_tst_summon(world, arg, panel, "");
    zox_tst_check(!strcmp(reply, summon_usage), "no kind gave [%s]", reply);
    zox_delete(panel);
    zox_delete(player);
    zox_delete(character);
    zox_delete(realm);
    zox_delete(meta);
    zox_delete(manager);
}
