zox_tag(Stat);
zox_tag(GenerateStats);  // a realm's stats to make: its work
zox_tag(StatLink);
zox_tag(StatScaleLink);      // realm stat -> realm attribute that boosts it
zox_tag(StatDefenceLink);    // realm damage stat -> realm stat that reduces it
// Types
zox_tag(StatBase);
zox_tag(StatState);
zox_tag(StatRegen);
zox_tag(StatAttribute);
zox_tag(StatLevel);
zox_tag(StatCurrency);   // points spent on things, ie stat point
zox_tag(StatDisabled);  // stat stops processing, ie regen on death
// Data
zoxc_float(StatValue);
zoxc_float(StatValueMax);
zoxc_float(ExperienceValue);
zoxc_float(ExperienceMax);
zoxc_float(StatLevelReward);    // currency gained per level up
zoxc_float(StatScaleAmount);    // bonus per point of the StatScaleLink attribute
zoxc_float(StatBonus);          // attribute bonus currently applied to a users stat
zoxc_byte(LevelsRaise);         // levels a new npc is over its kind's, given to its stats once they're there (levels_raise_system)
// special stats
zox_tag(StatHealth);
zox_tag(StatSoul);
zox_tag(StatPoint);     // currency spent on attributes
zox_tag(SkillPoint);    // currency spent on skills
zox_tag(StatDamage);    // base stat added to skill damage, ie physical damage
zox_tag(StatDefence);   // base stat that reduces damage, ie physical defence
zox_tag(StatSpeed);     // movement speed, a base stat: how fast an npc moves and pounces, agility raises it (fun/speed.c)
zox_tag(StatAgility);   // the agility attribute, raises movement speed (and energy)
zox_tag(StatIntelligence); // the intelligence attribute: an npc's quickens its attacks (fun/speed.c)
zox_tag(SpawnNameLabel);   // has a name label near players (character_name_labels_system)
zox_tag(NameLabelLink);
zox_tag(Faints);                // its health gone it faints (Fainted), it doesn't die: a pal (pre_death_system)
zox_tag(Fainted);


void zox_components_stats(ecs *world) {
    zoxd_tag(Stat);
    zoxd_tag_event(GenerateStats);
    zoxd_nf_link(StatLink);
    zoxd_nf_link(StatScaleLink);
    zoxd_nf_link(StatDefenceLink);
    zoxd_tag(SpawnNameLabel);
    zoxd_nf_link(NameLabelLink);
    zoxd_tag(Faints);
    zoxd_tag(Fainted);
    // Types
    zoxd_tag(StatBase);
    zoxd_tag(StatState);
    zoxd_tag(StatRegen);
    zoxd_tag(StatAttribute);
    zoxd_tag(StatLevel);
    zoxd_tag(StatDisabled);
    zoxd_tag(StatCurrency);
    // Data
    zoxd_float(StatValue);
    zoxd_float(StatValueMax);
    zoxd_float(ExperienceValue);
    zoxd_float(ExperienceMax);
    zoxd_float(StatLevelReward);
    zoxd_float(StatScaleAmount);
    zoxd_byte(LevelsRaise);
    zoxd_float(StatBonus);
    // special stats
    zoxd_tag(StatHealth);
    zoxd_tag(StatSoul);
    zoxd_tag(StatPoint);
    zoxd_tag(SkillPoint);
    zoxd_tag(StatDamage);
    zoxd_tag(StatSpeed);
    zoxd_tag(StatAgility);
    zoxd_tag(StatIntelligence);
    zoxd_tag(StatDefence);
    // a character's progress, saved in its journal (saves)
    zox_add(zox_id(StatValue), Saved);
    zox_add(zox_id(StatValueMax), Saved);
    zox_add(zox_id(ExperienceValue), Saved);
    zox_add(zox_id(ExperienceMax), Saved);
    zox_add(zox_id(StatBonus), Saved);
}
