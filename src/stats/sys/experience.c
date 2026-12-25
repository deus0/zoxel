
#define experience_popup_y 0.34f

// what one gets for e's death: its experience, seen over the body and in a player's log
static void experience_give(ecs* world, entity e, entity to) {
    // a killer that died too gets none, nor one with no soul: xp can't be transferred
    const entity from = zox_get_child_by_id(world, e, zox_id(StatSoul));
    if (!zox_valid(to) || zox_has(to, Dead) || !zox_valid(from)) {
        return;
    }
    const entity soul = zox_get_child_by_id(world, to, zox_id(StatSoul));
    if (!zox_valid(soul)) {
        return;
    }
    const float gain = experience_gain_base + zox_getv(from, StatValue) * randf_range(experience_per_level_min, experience_per_level_max);
    ExperienceValue* experience = zox_getm(soul, ExperienceValue);
    experience->value += gain;
    zox_add(soul, DataDirty);
    float3 position = zox_getv(e, Position3D);
    position.y += zox_getv(e, Bounds3D).y + experience_popup_y;
    char text[64];
    sprintf(text, "+%i", (int) ceil(gain));
    spawn_popup3_easy(world, text, (color) { 255, 255, 0, 255 }, position, zox_popup_scale * 2, 7 + zox_rand() % 3);
    snprintf(text, sizeof(text), "You gained %i xp", (int) ceil(gain));
    game_log_add(world, to, zox_id(GameLogLevel), text, e);
}

// its killer's, and who the killer fights beside (AllyLink: a pal's owner)
void experience_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity attacker = zox_get_link(world, e, AttackerLink);
        experience_give(world, e, attacker);
        if (zox_valid(attacker)) {
            experience_give(world, e, zox_get_link(world, attacker, AllyLink));
        }
    }
    zox_sys_on_end();
} zoxd_system(experience_system);
