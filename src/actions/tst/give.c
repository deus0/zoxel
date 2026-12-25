// tst: give_command, /give (eve/give.c) on a hand built character: a realm with a skill and a stackable item, a player
//  as the reply's, 2 actionbar slots; no game, terminal or ui
//  - /give skill me play_dead: the realm's "play dead" learnt (its own instance) in the actionbar's first slot; again: known
//  - /give item me Stone 5: 5 stones (its name found in any case) in the next slot, the reply names them as game text
//    ("Given 5 Stone"); unknown names and kinds say so
static const char* zox_tst_give(ecs* world, entity arg, entity reply, const char* text) {
    static char result[96];
    const entity request = invoke_arg(world, arg, reply, text);
    snprintf(result, sizeof(result), "%s", zox_has(request, ArgResultReady) ? zox_get(request, ArgResult)->value : "");
    zox_delete(request);
    return result;
}

static entity zox_tst_give_realm_data(ecs* world, entity realm, entity prefab, const char* name) {
    const entity e = zox_ins_named(world, prefab);
    zox_make_prefab(e);
    set_ZoxName(world, e, name);
    zox_set_parent(world, e, realm);
    return e;
}

static byte zox_tst_give_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_give_check(ecs* world) {
    const entity manager = zox_new();
    const entity arg = spawn_give_arg(world, manager);
    const entity realm = zox_new();
    const entity rskill = zox_tst_give_realm_data(world, realm, prefab_skill, "play dead");
    const entity ritem = zox_tst_give_realm_data(world, realm, prefab_item_stackable, "stone");
    const entity character = zox_new();
    zox_set_link(world, character, RealmLink, realm);
    const entity actionbar = spawn_slots(world, character, 2);
    zox_add(actionbar, Actionbar);
    const entity player = zox_new();
    zox_set_link(world, player, CharacterLink, character);
    const entity panel = zox_new();
    zox_set_link(world, panel, PlayerLink, player);
    const entity slot0 = zox_get_empty_slot(world, actionbar), slot1 = zox_get_empty_slot_n(world, actionbar, 1);
    const char* reply = zox_tst_give(world, arg, panel, "skill me play_dead");
    const entity skill = zox_get_link(world, slot0, DataLink);
    zox_tst_check(!strcmp(reply, "Given Play Dead") && zox_valid(skill) && zox_get_prefab(world, skill) == rskill &&
        zox_get_parent(world, skill) == character && zox_has(slot0, DataDirty),
        "/give skill me play_dead gave [%s], its first slot's [%llu]", reply, (ulong) skill);
    reply = zox_tst_give(world, arg, panel, "skill me play_dead");
    zox_tst_check(!strcmp(reply, "Already known") && !zox_get_link(world, slot1, DataLink), "giving it again gave [%s]", reply);
    reply = zox_tst_give(world, arg, panel, "item me Stone 5");
    const entity item = zox_get_link(world, slot1, DataLink);
    zox_tst_check(!strcmp(reply, "Given 5 Stone") && zox_valid(item) && zox_get_prefab(world, item) == ritem && zox_getv(item, Quantity) == 5,
        "/give item me Stone 5 gave [%s], [%i]", reply, zox_valid(item) ? zox_getv(item, Quantity) : -1);
    zox_set_persistent_name(world, ritem, "stone_key");
    reply = zox_tst_give(world, arg, panel, "item me stone_key");
    zox_tst_check(!strcmp(reply, "Given 1 Stone"), "/give item me stone_key, what it's saved by, gave [%s]", reply);
    reply = zox_tst_give(world, arg, panel, "skill me fly");
    zox_tst_check(!strcmp(reply, "No such skill"), "an unknown skill gave [%s]", reply);
    reply = zox_tst_give(world, arg, panel, "skill you play_dead");
    zox_tst_check(!strcmp(reply, "No such character (me)"), "an unknown who gave [%s]", reply);
    reply = zox_tst_give(world, arg, panel, "spell me play_dead");
    zox_tst_check(!strcmp(reply, give_usage), "an unknown kind gave [%s]", reply);
    zox_delete(panel);
    zox_delete(player);
    zox_delete(character);
    zox_delete(realm);
    zox_delete(manager);
}

void zox_tsts_give(ecs* world) {
    zox_tst_add("give_command", zox_tst_give_ready, zox_tst_give_check, 10);
    zox_tst_set_setup("give_command", NULL, 1);
}
