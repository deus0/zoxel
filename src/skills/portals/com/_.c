zox_tag(PortalCast);        // a skill: its user shoots portal balls (sys/cast.c)
zox_tag(PortalBall);        // a projectile: opens a portal where it lands (sys/ball.c)
zox_tag(PortalCaster);      // portal -> who cast it, gone with them
zoxc_byte(PortalSlot);      // which of a caster's two: a portal's, its ball's, a skill's next one

void zox_components_portal_skills(ecs* world) {
    zoxd_tag(PortalCast);
    zoxd_tag(PortalBall);
    zoxd_nf_link_owned(PortalCaster);
    zoxd_byte(PortalSlot);
}
