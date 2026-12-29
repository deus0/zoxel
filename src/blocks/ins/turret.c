// the realm's turrets (doc/design/turrets.md in the engine): one an ore's metal, named after it, its colour the ore's, its eye
//  and its shots the realm's magic
//  - how good its metal is, its ore's rarity, makes it better at everything alike: one curve, a kind has no numbers of its own
#define turret_better 0.25f             // more of each a rarity up: the rarest twice the commonest
#define turret_range 8.0f               // blocks it sees and shoots
#define turret_motor ((float2) { 2, 8 })    // radians a second it turns, and a second it gains
#define turret_damage ((float2) { 1.5f, 2.5f })
#define turret_shot 4.0f                // its shots' SkillRange, metres: four times it a second
#define turret_cooldown 1.2f            // seconds between its shots
#define turret_laser_rarity 3           // from this rarity up it shoots a laser, not bullets
#define turret_block_health ((float2) { 12, 16 })

static inline float turret_times(byte rarity) {
    return 1 + turret_better * rarity;
}

// its kind's own, the block's child: not one of the realm's, that anyone may be given
//  - bullet: its shots' model, 0 for a laser
static entity spawn_zoxel_turret_skill(ecs* world, entity block, const char* name, color fill, float times, entity bullet) {
    const entity e = spawn_realm_skill(world, block, bullet ? prefab_skill_shoot : prefab_skill_laser, name, "shoot", fill);
    const float2 damage = float2_multiply_float(turret_damage, times);
    zox_setv(e, SkillDamage, damage.x);
    zox_setv(e, SkillDamageMax, damage.y);
    zox_setv(e, SkillRange, (bullet ? turret_shot : turret_range) * times);
    if (bullet) {
        zox_link(world, e, ModelLink, bullet);
    }
    skill_set_cast(world, e, 0, turret_cooldown / times);
    return e;
}

static entity spawn_zoxel_block_turret(ecs* world, entity realm, const ore_metal* metal, entity base, entity head, entity bullet) {
    const float times = turret_times(metal->rarity);
    const byte depth = block_model_depth();
    const color magic = realm_color(world, realm, (theme_pick) theme_pick_magic);
    const lint seed = seed_of(metal->seed, "turret", 0);
    char name[48];
    snprintf(name, sizeof(name), "%s turret", metal->name);
    const entity base_model = spawn_model_lods_generated(world, realm, "turret base", base, metal->fill, depth, seed);
    const entity head_model = spawn_model_lods_generated(world, realm, "turret head", head, metal->fill, depth, seed);
    model_run_set(world, head_model, head, "eye", zox_id(ColorValue), (StackData) { .c = magic });
    const entity bullet_model = metal->rarity >= turret_laser_rarity ? 0 : spawn_model_lods_generated(world, realm, "turret bullet", bullet, metal->fill, depth, seed);
    const entity e = spawn_realm_block_model(world, realm, seed, name, metal->fill, 1, depth, base_model, head_model, direction_left);
    // its icon its head from the side: its barrel shows
    zox_setv(e, BlockLightPass, 1);
    zox_setv(e, BlockHealth, float2_multiply_float(turret_block_health, times));
    zox_add_id(e, rarity_tag(metal->rarity));
    link_hit_sound(world, e, realm, &hit_sound_stone);
    block_set_turret(world, e, head_model, spawn_zoxel_turret_skill(world, e, name, magic, times, bullet_model), turret_range * times,
        float2_multiply_float(turret_motor, times));
    return e;
}

void spawn_zoxel_block_turrets(ecs* world, entity realm, const ore_metal* metals, byte count) {
    const entity base = spawn_block_graph_turret_base(world, realm);
    const entity head = spawn_block_graph_turret_head(world, realm);
    const entity bullet = spawn_block_graph_turret_bullet(world, realm);
    for (byte i = 0; i < count; i++) {
        spawn_zoxel_block_turret(world, realm, &metals[i], base, head, bullet);
    }
}
