// Shared combat fixture: a stationary character in the void, with health and its own fixed-step clock
//  - no player, realm generation, terrain or model; later tests add the skill and targeting data they exercise
static entity zox_tst_combat_character(ecs* world, float3 position, float health_value) {
    const entity character = zox_new();
    zox_add(character, Character);
    zox_add(character, Character3);
    zox_setv(character, Position3D, position);
    zox_setv(character, Rotation3D, quaternion_identity);
    zox_setv(character, Bounds3D, float3_single(0.5f));
    zox_setv(character, Velocity3D, float3_zero);
    zox_setv(character, ClockTime, 0);
    zox_setv(character, ClockDelta, 0);
    zox_setv(character, CombatState, zox_combat_peace);
    zox_setv(character, LastCombatTime, 0);
    zox_add(character, DisableGravity);
    const entity health = spawn_stat_state(world, character, prefab_stat_state, health_value, health_value);
    zox_add(health, StatHealth);
    return character;
}

static float zox_tst_combat_health(ecs* world, entity character) {
    const entity health = zox_get_child_by_id(world, character, zox_id(StatHealth));
    return zox_valid(health) ? zox_getv(health, StatValue) : -1;
}
