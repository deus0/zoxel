zox_tag(Statbar);
zox_tag(MenuStats);
zox_tag(StatFrame);         // the style of a frame with a stat in it
zox_tag(MenuId);           // a character's id window: who they are (ins/id.c)
zox_tag(StatsLabel);
zox_tag(Healthbar);         // over a fighting character, its back's style kind too
zox_tag(HealthbarFront);    // its front's style kind
zox_tag(StatIconLabel);
zox_tag(StatBars);
zox_tag(HealthbarLink);
zox_tag(StatPlusButton);    // spends a stat point on an attribute

void zox_components_stats_ui(ecs* world) {
    zoxd_tag(Statbar);
    zoxd_tag(MenuStats);
    zoxd_tag(StatFrame);
    zoxd_tag(MenuId);
    zoxd_tag(StatsLabel);
    zoxd_tag(Healthbar);
    zoxd_tag(HealthbarFront);
    zoxd_tag(StatIconLabel);
    zoxd_tag(StatBars);
    zoxd_nf_link(HealthbarLink);
    zoxd_tag(StatPlusButton);
}
