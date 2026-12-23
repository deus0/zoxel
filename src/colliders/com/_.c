zox_tag(NoClip);
zoxc_byte(CollisionDisabled);
zox_tag(DynamicCollider);    // a moving solid body (a door): terrain collision pushes other bodies out of its current bounds
zoxc_float3(ColliderOffset); // its box's middle off its Position3D, in its own frame (a door's panel off its vox's middle)

void zox_components_colliders(ecs* world) {
    zoxd_tag(NoClip);
    zoxd_byte(CollisionDisabled);
    zoxd_tag(DynamicCollider);
    zoxd_float3(ColliderOffset);
}
