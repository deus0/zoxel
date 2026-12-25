#include "allies.c"

// zox_current_time
void combat_on_hit(
    ecs* world,
    entity e,
    entity attacker)
{
    if (!zox_valid(e) || combat_allies(world, e, attacker)) {
        return;
    }
    // NOTE: AttackerLink is exclusive, linking replaces the old attacker
    if (zox_get_link(world, e, AttackerLink) != attacker) {
        zox_set_link(world, e, AttackerLink, attacker);
    }
    byte combat_state = zox_getv(e, CombatState);
    if (!(combat_state == zox_combat_battle ||
        combat_state == zox_combat_enter_battle))
    {
        zox_setv(e, CombatState, zox_combat_trigger_battle);
    }
    // any exchanges we update their timer
    // on their clocks (ClockTime: paused it doesn't run out)
    zox_setv(e, LastCombatTime, clock_time_of(world, e));
    zox_setv(attacker, LastCombatTime, clock_time_of(world, attacker));
}

// Present a resolved hit on the target and record its attacker when still present.
void combat_present_hit(ecs* world, entity hit, entity user, float damage, float3 knockback_normal) {
    const color popup_color = { 255, 0, 0, 255 };
    if (zox_valid(user)) {
        combat_on_hit(world, hit, user);
    }
    zox_add(hit, JustHit);
    // hit sound
    spawn_character_hit_sound(world, hit);
    // knockback
    float3 hit_impulse = float3_scale(
        knockback_normal,
        randf_range(1.5f, 3.5f));
    physics3_kick(world, hit, hit_impulse);
    // damage popup
    float3 bounds3D = zox_getv(hit, Bounds3D);
    float3 hit_character_position = zox_getv(hit, Position3D);
    float3 popup_position = (float3) {
        hit_character_position.x,
        hit_character_position.y + bounds3D.y + 0.18f,
        hit_character_position.z
    };
    char popup_text[64];
    sprintf(popup_text, "%i", (int) floor(damage));
    spawn_popup3_easy(
        world,
        popup_text,
        popup_color,
        popup_position,
        zox_popup_scale,
        randf_range(4, 8));
}
