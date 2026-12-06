zox_tag(Statbar);
zox_tag(MenuStats);
zox_tag(MenuId);           // a character's id window: who they are (ins/id.c)
zox_tag(StatsLabel);
zox_tag(Healthbar);
zox_tag(StatIconLabel);
zox_tag(StatBars);
zox_tag(HealthbarLink);
zox_tag(StatPlusButton);    // spends a stat point on an attribute
zoxc_double(StatHandLookAt); // 3D: when looking at the right hand began, -1 after fading until the look away

void zox_components_stats_ui(ecs* world) {
    zoxd_tag(Statbar);
    zoxd_tag(MenuStats);
    zoxd_tag(MenuId);
    zoxd_tag(StatsLabel);
    zoxd_tag(Healthbar);
    zoxd_tag(StatIconLabel);
    zoxd_tag(StatBars);
    zoxd_nf_link(HealthbarLink);
    zoxd_tag(StatPlusButton);
    zoxd_double(StatHandLookAt);
}

// quick fix for now
entity zox_get_id_statbars(ecs* world) {
    return zox_id(StatBars);
}
