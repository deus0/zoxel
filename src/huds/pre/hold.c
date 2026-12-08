entity spawn_prefab_hold_particle2(ecs* world) {
    entity e = zox_prefab_variant(world, prefab_element_frame);
    zox_prefab_name("hold_particle2");
    zox_add(e, Particle);
    zox_add(e, Particle2D);
    zox_add(e, DisableParentTransform);
    zox_setv(e, Position2, float2_zero);
    zox_setv(e, Rotation2, 0);
    zox_setv(e, Scale1, 1);
    zox_setv(e, Velocity2D, float2_zero);
    zox_setv(e, Acceleration2D, float2_zero);
    zox_setv(e, Torque2D, 0);
    zox_setv(e, DestroyInTime, 0);
    zox_setv(e, LayoutSize, int2_single(4 * ui_scale));
    zox_setv(e, TextureSize, int2_single(4 * ui_scale));
    zox_setv(e, FillColor, ((color) { 64, 240, 220, 220 }));
    zox_setv(e, OutlineColor, ((color) { 220, 255, 250, 240 }));
    zox_setv(e, FrameCorner, 2 * ui_scale);
    zox_setv(e, OutlineThickness, 1);
    zox_setv(e, Layer, max_layers2D - 2);
    return e;
}
