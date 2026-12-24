zox_tag(PortalCast);        // a skill: its user shoots portal balls (sys/cast.c)
zox_tag(PortalBall);        // a projectile: opens a portal where it lands (sys/ball.c)
zoxc_byte(PortalSlot);      // which of a caster's two: a portal's (its child), its ball's, a skill's next one

void zox_components_portal_skills(ecs* world) {
    zoxd_tag(PortalCast);
    zoxd_tag(PortalBall);
    zoxd_byte(PortalSlot);
    zox_add(zox_id(PortalSlot), Saved);
}
