zox_tag(Moveable);
zox_tag(Frictioned);
zox_tag(NoClip);
zox_tag(DisableGravity);
zox_tag(DisableMovement);
zoxc_byte(MovementLocks);   // independent reasons DisableMovement is held (movement_lock/unlock)
zoxc_byte(CollisionDisabled);
zox_tag(DynamicCollider);    // a moving solid body (a door): terrain collision pushes other bodies out of its current bounds
zox_tag(InWater);            // a body's lower half is in liquid; swimming and movement use it
zoxc_byte(Grounded); // use for friction - todo: use bit operations to check what sides cause friction and apply like that

void zox_components_physics(ecs* world) {
    zoxd_tag(Moveable);
    zoxd_tag(Frictioned);
    zoxd_tag(NoClip);
    zoxd_tag(DisableGravity);
    zoxd_tag(DisableMovement);
    zoxd_byte(MovementLocks);
    zoxd_byte(CollisionDisabled);
    zoxd_tag(DynamicCollider);
    zoxd_tag(InWater);
    zoxd_byte(Grounded);
}
