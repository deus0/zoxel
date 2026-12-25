// a pal's portrait: its own model turning slowly in a frame, a copy of its mesh far under the world with a camera on it
//  (as the mirror's, huds/dbg/mirror.c)
#define pal_portrait_turn 24.0f     // degrees a second

static entity spawn_pal_portrait(ecs* world, entity parent, entity pal, int2 size) {
    const entity source = pal_body_mesh(world, pal);
    const entity copy = zox_valid(source) ? spawn_mesh3_clone(world, source) : 0;
    if (!copy) {
        return 0;
    }
    const float3 at = { randf_range(-100, 100), -240, randf_range(-100, 100) };
    zox_add(copy, VoxMesh);
    zox_set_unique_name(copy, "pal_portrait_mesh");
    zox_setv(copy, Position3D, at);
    zox_setv(copy, Rotation3D, quaternion_identity);
    add_eternal_euler(world, copy, (float3) { 0, pal_portrait_turn, 0 });
    const float3 half = zox_has(pal, Bounds3D) ? zox_getv(pal, Bounds3D) : float3_single(0.5f);
    const float away = fmaxf(half.y, fmaxf(half.x, half.z)) * 3.6f;
    const entity frame = spawn_render_frame(world, parent, float2_half, int2_zero, size, copy,
        float3_add(at, (float3) { 0, 0, away }), quaternion_identity, 0.95f);
    if (!frame) {
        zox_delete(copy);   // none in a 3D window yet (spawn_render_frame)
        return 0;
    }
    zox_set_unique_name(frame, "pal_portrait");
    zox_set_parent(world, copy, frame);
    return frame;
}
