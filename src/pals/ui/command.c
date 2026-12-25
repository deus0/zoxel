// /pal: the player's pals from the terminal, the control pipe too
//  - /pal: each, its number, level, health and where it is; /pal <number>: summoned, or called in; /pal all: as the key
#define pal_command_usage "Usage: /pal [number|all]"

static const char* pal_command_list(ecs* world, entity owner, char* said, uint size) {
    entity_array_d* pals = pals_collect(world, owner);
    int at = 0;
    for (size_t i = 0; i < pals->size && at < (int) size; i++) {
        char row[96];
        pal_row_text(world, pals->data[i], row, sizeof(row));
        at += snprintf(said + at, size - at, "%s%i %s", i ? ", " : "", (int) i + 1, row);
    }
    const byte none = !pals->size;
    dispose_entity_array_d(pals);
    return none ? "You have no pals yet" : said;
}

static entity pal_command_nth(ecs* world, entity owner, uint index) {
    entity_array_d* pals = pals_collect(world, owner);
    const entity pal = index < pals->size ? pals->data[index] : 0;
    dispose_entity_array_d(pals);
    return pal;
}

static const char* pal_command_run(ecs* world, entity request, char* said, uint size) {
    const entity character = request_character(world, request);
    if (!zox_valid(character)) {
        return "No such character";
    }
    const entity owner = pal_owner_of(world, character);
    char word[16] = "";
    if (sscanf(zox_get(request, ArgText)->value, "%15s", word) < 1) {
        return pal_command_list(world, owner, said, size);
    }
    if (!strcmp(word, "all")) {
        const byte in = pals_out(world, owner) > 0;
        const uint count = pals_call(world, owner);
        if (!count) {
            return pals_none_came(world, owner);
        }
        snprintf(said, size, "%u %s", count, in ? "called in" : "summoned");
        return said;
    }
    const int number = atoi(word);
    if (number < 1) {
        return pal_command_usage;
    }
    const entity pal = pal_command_nth(world, owner, number - 1);
    if (!zox_valid(pal)) {
        return "No such pal";
    }
    const byte in = zox_has(pal, PalSummoned);
    const char* why = pal_toggle(world, owner, pal);
    char name[64];
    snprintf(said, size, "%s %s", pal_name(world, pal, name, sizeof(name)), in ? "called in" : "summoned");
    return why ? why : said;
}

static void pal_command_app_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        set_ArgUsage(world, spawn_arg(world, it->entities[i], "pal"), pal_command_usage);
    }
}

static void pal_command_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i], arg = zox_get_link(world, request, ArgLink);
        if (zox_valid(arg) && !strcmp(zox_getv(arg, ZoxName), "pal")) {
            char said[256];
            finish_arg(world, request, pal_command_run(world, request, said, sizeof(said)));
        }
    }
}
