zox_tag(Skill);
zox_tag(GenerateSkills);  // a realm's skills to make: its work
zox_tag(SkillToggleable);
zox_tag(SkillInstant);       // no cast (no warmup): it happens on the press, its swing's hit lands it; else it's cast (a castbar)
zox_tag(Skillbook);
zox_tag(Dot);
zox_tag(Melee);
zox_tag(Shoot);
zox_tag(Tentacle);           // a whip of particles from its user's body, out at its aim and back (sys/tentacle.c)
zox_tag(AuraDot);
zox_tag(Poison);
zox_tag(Spawner);
zox_tag(SkillResource);
zox_tag(StartingSkillLink);   // a realm -> the skill each of its characters starts with
zox_tag(VillagerSkillLink);   // a realm -> what its villagers know besides
zox_tag(MonsterSkillLink);    // a realm -> what its monsters know besides
zox_tag(SkillDamageStat);    // realm stat added to skill damage, ie physical damage
zoxc_byte(SkillActive);
zoxc_float(SkillDamage);
zoxc_float(SkillDamageMax);
zoxc_float(SkillRange);
zoxc_float(SkillCost);
zoxc_byte(SkillSwings);       // the swings a melee skill picks from at random each use, a bit a kind (bones/dat/swings.c: a
                                //  slash's cut or stab), 0 a punch
zoxc_float2(SkillReach);     // the distances it lands at (min, max): an npc picks its skill by it (ai/fun/skills.c)
zox_tag(Burn);               // a dot that burns (pre/burn.c)
zoxc_double(DamageTime);     // seconds a debuff's damage goes on, 0 for as long as it's on (an aura's)
zox_tag(OnHitLinks);         // skill -> its realm's debuffs it puts on who it hits or touches (fun/on_hit.c)
zoxc_entity(SkillUsing);     // a user's skill in progress over time (a pounce, a tentacle), one at a time
zoxc_double(SkillUsedAt);    // its start
zox_tag(SkillReleased);      // a skill in use let go (a pounce leapt)
zox_tag(SkillHit);           // a skill in use tried its hit, once
zoxc_float3(SkillTarget);
zox_tag(PlayDead);           // a skill: its user plays dead (pre/play_dead.c)
zox_tag(PlayingDead);        // a character playing dead: a state of its own (not Sleeping, Dead), its add and remove the
                             //  events its pose, npcs and later a ragdoll hook (eve/play_dead.c, doc/modules/skills.md)    // where it's aimed, set as it starts (a tentacle's tip: a step aside dodges it)

void zox_components_skills(ecs* world) {
    zoxd_tag(Skill);
    zoxd_tag_event(GenerateSkills);
    zoxd_tag(SkillResource);
    zoxd_nf_link(StartingSkillLink);
    zoxd_nf_link(VillagerSkillLink);
    zoxd_nf_link(MonsterSkillLink);
    zoxd_nf_link(SkillDamageStat);
    zoxd_tag(Dot);
    zoxd_tag(Poison);
    zoxd_tag(SkillToggleable);
    zoxd_tag(SkillInstant);
    zoxd_tag(Skillbook);
    zoxd_tag(Melee);
    zoxd_byte(SkillSwings);
    zoxd_tag(Shoot);
    zoxd_tag(Tentacle);
    zoxd_tag(AuraDot);
    zoxd_tag(Spawner);
    zoxd_float(SkillDamage);
    zoxd_float(SkillDamageMax);
    zoxd_float(SkillRange);
    zoxd_float(SkillCost);
    zoxd_float2(SkillReach);
    zoxd_tag(Burn);
    zoxd_double(DamageTime);
    zoxd_nf_links(OnHitLinks);
    zoxd_entity(SkillUsing);
    zoxd_double(SkillUsedAt);
    zoxd_tag(SkillReleased);
    zoxd_tag(SkillHit);
    zoxd_float3(SkillTarget);
    zoxd_byte(SkillActive);
    zoxd_tag(PlayDead);
    zoxd_nf_tag(PlayingDead);
    // a character's progress, saved in its journal (saves)
    zox_add(zox_id(SkillActive), Saved);
}
