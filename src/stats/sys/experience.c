
void experience_system(iter* it) {
    zox_sys_on_begin();
    const float popup_spawn_y = 0.34f;
    zox_sys_world();
    // zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity attacker = zox_get_link(world, e, AttackerLink);
        // a killer that died too gets none
        if (!zox_valid(attacker) || zox_has(attacker, Dead)) {
            continue;
        }
        entity my_soul = zox_get_child_by_id(
            world,
            e,
            zox_id(StatSoul));
        if (!zox_valid(my_soul)) {
            continue;
        }
        entity enemy_soul = zox_get_child_by_id(
            world,
            attacker,
            zox_id(StatSoul));
        if (!zox_valid(enemy_soul)) {
            continue;
        }
        // if either player has no soul, xp cannot be transferred
        const StatValue* my_level = zox_get(my_soul, StatValue);
        ExperienceValue* experience = zox_getm(enemy_soul, ExperienceValue);
        // base xp
        float experience_gain = experience_gain_base + my_level->value * randf_range(experience_per_level_min, experience_per_level_max);
        // add to victor
        experience->value += experience_gain;
        zox_add(enemy_soul, DataDirty);
        float3 bounds3D = zox_getv(e, Bounds3D);
        float3 position = zox_getv(e, Position3D);
        float3 popup_position = (float3) {
            position.x,
            position.y + bounds3D.y + popup_spawn_y,
            position.z
        };
        char popup_text[64];
        sprintf(popup_text, "+%i", (int) ceil(experience_gain));
        color popup_color = (color) { 255, 255, 0, 255 };
        spawn_popup3_easy(
            world,
            popup_text,
            popup_color,
            popup_position,
            zox_popup_scale * 2,
            7 + zox_rand() % 3);
        snprintf(popup_text, sizeof(popup_text), "You gained %i xp", (int) ceil(experience_gain));
        game_log_add(world, attacker, zox_id(GameLogLevel), popup_text, e);
    }
    zox_sys_on_end();
} zoxd_system(experience_system);
