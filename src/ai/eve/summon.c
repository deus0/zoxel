// /summon: spawn realm characters, a block apart, 2 ahead of the player's character
//  - /summon <kind> [count]; kind: a realm character's name (villager, slime), any case, _ for a space
//  - names as the realm's, any case, _ for a space (play_dead: name_is), found over the realm's CharacterLinks metas
//  - the terminal's and the control pipe's (debug/ins/control.c); a command owns no state, the reply says what it did
#define summon_usage "Usage: /summon <kind> [count]"
#define summon_ahead 2.0f        // blocks ahead of the player's character
#define summon_step 1.0f         // blocks between the summoned, in a row across its facing
#define summon_count_max 8

entity spawn_summon_arg(ecs* world, entity manager) {
    const entity arg = spawn_arg(world, manager, "summon");
    set_ArgUsage(world, arg, summon_usage);
    return arg;
}

// the realm character meta named kind, 0 if none: over the realm's CharacterLinks metas, its ZoxName with name_is
static entity summon_kind(ecs* world, entity realm, const char* kind) {
    entity metas[zox_realm_characters_max];
    const uint found = zox_get_links(world, realm, CharacterLinks, metas, zox_realm_characters_max);
    for (uint i = 0; i < found; i++) {
        if (zox_has(metas[i], ZoxName) && name_is(zox_getv(metas[i], ZoxName), kind)) {
            return metas[i];
        }
    }
    return 0;
}

// the reply: said is where it writes what it summoned
static const char* summon_run(ecs* world, entity request, char* said, uint size) {
    char kind[16] = "";
    int count = 1;
    if (sscanf(zox_get(request, ArgText)->value, "%15s %i", kind, &count) < 1) {
        return summon_usage;
    }
    count = int_min(int_max(count, 1), summon_count_max);
    const entity character = request_character(world, request);
    if (!zox_valid(character)) {
        return "No such character";
    }
    const entity realm = zox_get_link(world, character, RealmLink);
    const entity meta = summon_kind(world, realm, kind);
    if (!meta) {
        return "No such kind";
    }
    // a row ahead of the character, across its facing
    const float3 where = zox_getv(character, Position3D);
    const float4 rotation = zox_getv(character, Rotation3D);
    const float3 forward = float4_rotate_float3(rotation, (float3) { 0, 0, 1 });
    const float3 right = float4_rotate_float3(rotation, (float3) { 1, 0, 0 });
    const entity terrain = zox_get_link(world, character, TerrainLink);
    for (int i = 0; i < count; i++) {
        const float3 spot = float3_add(where,
            float3_add(float3_scale(forward, summon_ahead),
                float3_scale(right, (i - (count - 1) / 2.0f) * summon_step)));
        spawn_character3_npc(world, meta, realm, terrain, zox_rand(), 8, 0, spot, quaternion_identity, NULL);
    }
    // what was summoned, as game text names it ("Summoned 2 Villager")
    char shown[64];
    name_text(zox_getv(meta, ZoxName), shown, sizeof(shown));
    snprintf(said, size, "Summoned %i %s", count, shown);
    return said;
}

static void summon_app_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_summon_arg(world, it->entities[i]);
    }
}

static void summon_arg_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity arg = zox_get_link(world, request, ArgLink);
        if (zox_valid(arg) && !strcmp(zox_getv(arg, ZoxName), "summon")) {
            char said[96];
            finish_arg(world, request, summon_run(world, request, said, sizeof(said)));
        }
    }
}
