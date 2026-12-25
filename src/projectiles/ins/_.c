// Launches a projectile (one just spawned, or one held till now): who shot it with what, its velocity, and the world it
//  flies in, its user's: the terrain it collides with and the clock it moves by
void launch_projectile(ecs* world, entity e, entity user, entity skill, float3 velocity) {
    zox_set(e, Velocity3D, { velocity });
    zox_set_link(world, e, ProjectileUser, user);
    zox_set_link(world, e, ProjectileSkill, skill);
    const entity terrain = zox_valid(user) ? zox_get_link(world, user, TerrainLink) : 0;
    zox_set_link(world, e, TerrainLink, terrain);
    if (terrain) {
        zox_link(world, e, ClockLink, terrain);
    }
}

// Spawns a projectile flying forward from rotation, at speed (units a second)
//  - hits are handled by projectile_hit_system (skills), raycasting along its velocity each frame
entity spawn_projectile(
    ecs* world,
    entity prefab,
    entity user,
    entity skill,
    float3 position,
    float4 rotation,
    float scale,
    float speed,
    float damage,
    color projectile_color)
{
    entity e = spawn_cube(
        world,
        prefab,
        position,
        scale);
    if (!e) {
        return 0;
    }
    zox_set(e, Rotation3D, { rotation });
    zox_setv(e, Color, projectile_color);
    zox_set(e, Damage, { damage });
    // launched at its speed: a force for a frame was slow (1.4 a second) and its frame rate's
    launch_projectile(world, e, user, skill, float4_rotate_float3(rotation, (float3) { 0, 0, -speed }));
    return e;
}
