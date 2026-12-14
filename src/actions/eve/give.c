// /give: a realm's skill or item to a character, as play gives them (the actionbar first)
//  - /give skill <who> <skill>, /give item <who> <item> [count]; who: me, the player's character
//  - names as the realm's, any case, _ for a space (play_dead: child_named)
//  - the terminal's and the control pipe's (debug/ins/control.c); a command owns no state, the reply says what it did
#define give_usage "Usage: /give skill|item me <name> [count]"

entity spawn_give_arg(ecs* world, entity manager) {
    const entity arg = spawn_arg(world, manager, "give");
    set_ArgUsage(world, arg, give_usage);
    return arg;
}

// me: the player the reply goes to (a terminal's), else the first player (the control pipe's)
static entity give_character(ecs* world, entity request, const char* who) {
    if (strcmp(who, "me")) {
        return 0;
    }
    const entity reply = zox_get_link(world, request, ArgReplyLink);
    entity player = zox_valid(reply) ? zox_get_link(world, reply, PlayerLink) : 0;
    if (!zox_valid(player)) {
        player = zox_players[0];
    }
    return zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
}

static byte character_knows(ecs* world, entity character, entity rskill) {
    byte knows = 0;
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            knows |= zox_has(it.entities[i], Skill) && zox_get_prefab(world, it.entities[i]) == rskill;
        }
    }
    return knows;
}

// the character's first empty slot of a slot manager (its actionbar, its skillbook)
static entity give_slot(ecs* world, entity character, ecs_id_t manager) {
    const entity slots = zox_get_child_by_id(world, character, manager);
    return zox_valid(slots) ? zox_get_empty_slot(world, slots) : 0;
}

static const char* give_skill(ecs* world, entity character, entity rskill) {
    if (character_knows(world, character, rskill)) {
        return "Already known";
    }
    entity slot = give_slot(world, character, zox_id(Actionbar));
    if (!slot) {
        slot = give_slot(world, character, zox_id(Skillbook));
    }
    if (!slot) {
        return "No empty slot";
    }
    zox_set_link(world, slot, DataLink, spawn_user_skill(world, character, rskill));
    zox_add(slot, DataDirty);
    return "Given";
}

// as a pickup's: stacked or a new one, the actionbar first, else the inventory
static const char* give_item(ecs* world, entity character, entity item, int count) {
    const byte value = zox_has(item, Quantity) ? count : 1;
    return add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(Actionbar)), character, item, value) ||
        add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(Inventory)), character, item, value) ?
        "Given" : "No empty slot";
}

static const char* give_run(ecs* world, entity request) {
    char kind[16] = "", who[32] = "", name[64] = "";
    int count = 1;
    if (sscanf(zox_get(request, ArgText)->value, "%15s %31s %63s %i", kind, who, name, &count) < 3) {
        return give_usage;
    }
    count = int_min(int_max(count, 1), max_stack_quantity);
    const byte skill = !strcmp(kind, "skill");
    if (!skill && strcmp(kind, "item")) {
        return give_usage;
    }
    const entity character = give_character(world, request, who);
    if (!zox_valid(character)) {
        return "No such character (me)";
    }
    const entity found = child_named(world, zox_get_link(world, character, RealmLink), skill ? zox_id(Skill) : zox_id(Item), name);
    if (!found) {
        return skill ? "No such skill" : "No such item";
    }
    const char* result = skill ? give_skill(world, character, found) : give_item(world, character, found, count);
    if (strcmp(result, "Given")) {
        return result;
    }
    // what was given, as game text names it ("Given Play Dead", "Given 5 Stone")
    static char given[96];
    char shown[64];
    name_text(zox_getv(found, ZoxName), shown, sizeof(shown));
    if (skill || !zox_has(found, Quantity)) {
        snprintf(given, sizeof(given), "Given %s", shown);
    } else {
        snprintf(given, sizeof(given), "Given %i %s", count, shown);
    }
    return given;
}

static void give_app_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_give_arg(world, it->entities[i]);
    }
}

static void give_arg_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity arg = zox_get_link(world, request, ArgLink);
        if (zox_valid(arg) && !strcmp(zox_getv(arg, ZoxName), "give")) {
            finish_arg(world, request, give_run(world, request));
        }
    }
}
