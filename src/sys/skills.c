void skills_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    float base_death_aura_damage = 1;
    float base_death_aura_range = 3;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateSkills), counter);
        // aura - damage one
        // char *name = generate_name();
        // todo: perhaps life aura can effect character themself!
        entity health = 0;
        entity energy = 0;
        entity mana = 0;
        entity physical_damage = 0;
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                entity stat = it2.entities[j];
                if (!zox_has(stat, Stat)) {
                    continue;
                }
                if (!physical_damage && zox_has(stat, StatDamage)) {
                    physical_damage = stat;
                }
                if (zox_has(stat, StatState)) {
                    if (!health && zox_has(stat, StatHealth)) {
                        health = stat;
                    } else if (!energy) {
                        energy = stat;
                    } else if (!mana) {
                        mana = stat;
                    }
                }
            }
        }
        // the realm's debuffs, its skills link the ones they put on
        const entity burn = spawn_realm_debuff(world, e, prefab_burn, "burn", 0.5f, 1, 5, (color) { 255, 140, 50, 255 });
        const entity poison = spawn_realm_debuff(world, e, prefab_poison, "poison", base_death_aura_damage, 1, 0, (color) { 120, 60, 160, 255 });
        // Punch
        {
            color ecolor = (color) { 155, 155, 155, 255 };
            float punch_cost = 0.5f;
            float range = 1.5f;
            float2 damage = (float2) { 1, 2 };
            entity e2 = spawn_realm_skill_melee(
                world,
                e,
                prefab_skill_melee,
                "punch",
                "punch",
                ecolor,
                damage.x,
                damage.y,
                range,
                energy,
                punch_cost,
                0,          // no cast: its windup is the swing's, it hits at the swing's hit
                0.5f,       // its cooldown
                0.5f);      // its swing (attack speed), the hit halfway
            // strength boosts physical damage, which boosts punch
            if (zox_valid(physical_damage)) {
                zox_link(world, e2, SkillDamageStat, physical_damage);
            }
            zox_link(world, e, StartingSkillLink, e2);
            // Slash: a sword's (doc/design/items.md Swords), drawn from the back as it's picked, a cut or a stab at
            //  random each use, its hit at the swing's; harder and further than a fist
            const entity slash = spawn_realm_skill_melee(world, e, prefab_skill_melee, "slash", "slash", ecolor,
                3, 5, 2, energy, 0.7f, 0, 0.6f, 0.55f);
            zox_setv(slash, SkillSwings, (1 << zox_swing_cut) | (1 << zox_swing_stab));
            if (zox_valid(physical_damage)) {
                zox_link(world, slash, SkillDamageStat, physical_damage);
            }
        }
        // Shoot
        {
            color ecolor = (color) { 125, 175, 175, 255 };
            float range = 1.5f;
            float2 damage = (float2) { 1, 2 };
            const entity shoot = spawn_realm_skill_shoot(
                world,
                e,
                prefab_skill_shoot,
                "shoot",
                "shoot",
                ecolor,
                damage.x,
                damage.y,
                range,
                mana,
                1,          // its mana
                0.5f,
                0.5f);
            // its hits burn: 0.5 a second for 5s
            zox_link(world, shoot, OnHitLinks, burn);
            zox_link(world, e, VillagerSkillLink, shoot);
        }
        // Tentacle: a slime's whip, now and then (its long cooldown), more than its pounce
        {
            const entity tentacle = spawn_realm_skill(world, e, prefab_skill_tentacle, "tentacle", "tentacle",
                realm_color(world, e, (theme_pick) theme_pick_plant));
            zox_link(world, tentacle, SkillResource, energy);
            zox_setv(tentacle, SkillCost, 2);
            zox_setv(tentacle, SkillDamage, 2);
            zox_setv(tentacle, SkillDamageMax, 3);
            zox_setv(tentacle, SkillRange, 4);
            skill_set_cast(world, tentacle, 0, 5);
            zox_link(world, e, MonsterSkillLink, tentacle);
        }
        // Play dead: lie still till you move or use it again, hostile npcs leave you be (/give skill me play_dead)
        {
            const entity play_dead = spawn_realm_skill(world, e, prefab_skill_play_dead, "play dead", "play_dead",
                realm_color(world, e, (theme_pick) theme_pick_magic));
            skill_set_cast(world, play_dead, 0, 1);
        }
        // Portal: a ball that opens a portal where it lands, the first and the second linked (/give skill me portal)
        {
            const entity portal = spawn_realm_skill(world, e, prefab_skill_portal, "portal", "portal", (color) { 90, 110, 255, 255 });
            zox_link(world, portal, SkillResource, mana);
            zox_setv(portal, SkillCost, 1);
            skill_set_cast(world, portal, 0, 0.4f);
        }
        // Aura Skill
        {
            color ecolor = (color) { 5, 5, 5, 122 };
            float damage = -base_death_aura_damage;
            float range = base_death_aura_range;
            entity e2 = spawn_realm_skill_aura(
                world,
                e,
                prefab_skill_aura,
                "death aura",
                "aura_death",
                ecolor,
                damage,
                range,
                0.5f,
                0.5f);
            // it poisons who's in it
            zox_link(world, e2, OnHitLinks, poison);
        }

        // testing
        /*{
            entity mana_punch = spawn_skill_melee_t(
                world,
                "mana punch",
                2,
                6,
                4,
                mana,
                3,
                "punch",
                1,
                2);
        }*/

        /*meta_skill_aura_life = spawn_skill_aura_t(world,
            "life aura",
            base_death_aura_damage,
            base_death_aura_range,
            (color) { 255, 255, 255, 88 },
            "aura_life",
            0.5f,
            0.5f
        );
        meta_skill_aura_fire = spawn_skill_aura_t(world,
            "fire aura",
            -base_death_aura_damage * 0.5f,
            base_death_aura_range * 4,
            (color) { 255, 22, 22, 144 },
            "aura_fire",
            0.5f,
            0.5f
        );*/
        zox_logv("Realm [skills] [X] spawned.");
    }
    zox_sys_on_end();
} zoxd_system(skills_realm_spawn_system);

// a realm starts generating (core Generating): its skills are work to do
void realm_skills_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateSkills));
}
