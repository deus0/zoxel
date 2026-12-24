// Projectiles raycast along their velocity each frame, damaging the first character or terrain block hit
//  - the ray covers the distance moved this frame, so fast projectiles can't pass through things
//  - the user who fired it is never hit
//  - without terrain (the void or space), it raycasts characters directly; terrain adds voxel collision when linked
static CharacterRaycast projectile_raycast_void_characters(ecs* world, entity caster, float3 origin, float3 normal) {
    CharacterRaycast nearest = { .distance = FLT_MAX };
    zox_each_begin(Character3);
        const ChunkEntities candidates = {
            .value = (entity*) each_it.entities,
            .length = each_it.count
        };
        const CharacterRaycast hit = raycast_character(world, origin, normal, caster, &candidates);
        if (zox_valid(hit.e) && hit.distance < nearest.distance) {
            nearest = hit;
        }
    zox_each_end();
    return nearest;
}

static void projectile_damage_character(ecs* world, entity projectile, entity hit, float3 normal) {
    if (!zox_valid(hit) || !zox_has(hit, Character3) || zox_has(hit, Dead)) {
        return;
    }
    const entity user = zox_get_link(world, projectile, ProjectileUser);
    const entity skill = zox_get_link(world, projectile, ProjectileSkill);
    damage_character(world, user, hit, skill, zox_getv(projectile, Damage), normal);
    skill_on_hit(world, skill, user, hit);
}

void projectile_hit_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    const float min_speed = 0.01f;
    const float ray_margin = 0.05f;     // a little ahead, as the projectile has size
    const float max_delta = 0.1f;
    float delta = zox_delta_time;
    if (delta > max_delta) {
        delta = max_delta;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Damage);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Damage, damage);
        const float speed = float3_length(velocity->value);
        if (speed < min_speed) {
            continue;
        }
        const entity user = zox_get_link(world, e, ProjectileUser);
        const float3 ray_normal = float3_scale(velocity->value, 1.0f / speed);
        const float ray_length = speed * delta + ray_margin;
        entity terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_valid(terrain)) {
            const CharacterRaycast hit = projectile_raycast_void_characters(world, user, position->value, ray_normal);
            if (zox_valid(hit.e) && hit.distance <= ray_length) {
                projectile_damage_character(world, e, hit.e, ray_normal);
                zox_delete(e);
            }
            continue;
        }
        entity realm = zox_get_parent(world, terrain);
        if (!zox_valid(realm)) {
            continue;
        }
        const BlockLinks* voxels = zox_get(realm, BlockLinks);
        const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
        const float block_scale = zox_getv(terrain, BlockScale);
        const byte terrain_depth = zox_getv(terrain, NodeDepth);
        const int3 size = int3_single(octree_size(terrain_depth));
        RaycastVoxelData data = { 0 };
        CharacterRaycast character_raycast = { 0 };
        const byte result = raycast_voxel_node(
            world,
            user,
            voxels,
            chunks,
            int3_zero,
            float3_zero,
            terrain_depth,
            size,
            0,
            position->value,
            ray_normal,
            int3_zero,
            block_scale,
            ray_length,
            &data,
            &character_raycast);
        // a portal before what it hits: through it
        if (projectile_portal(world, e, terrain, position->value, ray_normal,
            result == rayhit_none ? ray_length : float_min(ray_length, float3_distance(position->value, data.hit))))
        {
            continue;
        }
        if (result == rayhit_none) {
            continue;
        }
        const entity hit = data.chunk;
        if (result == rayhit_character) {
            projectile_damage_character(world, e, hit, ray_normal);
        } else if (data.voxel &&
            zox_valid(data.hit_block) &&
            zox_valid(hit) &&
            zox_has(hit, TerrainChunk))
        {
            damage_terrain_block(world, hit, data.positionl, damage->value, data.hit, data.normal);
        }
        if (dbg_log) {
            zox_log("Projectile [%s] hit [%s] result [%i]",
                zox_getn(e),
                zox_getn(hit),
                result);
        }
        zox_delete(e);
    }
    zox_sys_on_end();
} zoxd_system(projectile_hit_system);
