zox_tag(Moveable);
zox_tag(Frictioned);
zox_tag(DisableGravity);
zox_tag(DisableMovement);
zoxc_ushort(MovementLocks); // independent reasons DisableMovement is held (movement_lock/unlock)
zox_tag(InWater);            // a body's lower half is in liquid; swimming and movement use it
zoxc_byte(Grounded); // use for friction - todo: use bit operations to check what sides cause friction and apply like that
#define ground_state_air 0
#define ground_state_grounded 1
#define ground_state_leaving 2
zoxc_float(GroundFriction);   // the grip of the ground under it: its ground drag and push scaled by it, 1 normal (terrain
                             //  collision sets it from the block it stands on, blocks' BlockFriction); none: 1
zoxc_float(Bounce);  // what a landing keeps of its speed, back up (a coin's); without one landings don't bounce
zox_tag(SimulationNear);     // a body nearer than the simulation distance (physics3/set): its parts are bodies (bones/fun/bodies.c)
zoxc_float(Mass);            // kg: a bone's its part's voxels, a skeleton's its bones' (bones/sys/bodies.c)

void zox_components_physics(ecs* world) {
    zoxd_tag(Moveable);
    zoxd_tag(Frictioned);
    zoxd_tag(DisableGravity);
    zoxd_tag(DisableMovement);
    zoxd_ushort(MovementLocks);
    zoxd_tag(InWater);
    zoxd_byte(Grounded);
    zoxd_float(GroundFriction);
    zoxd_float(Bounce);
    zoxd_tag(SimulationNear);
    zoxd_float(Mass);
}
