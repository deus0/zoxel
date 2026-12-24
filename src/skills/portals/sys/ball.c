// a portal ball lands: a portal opens there, or with no room for one it fizzles, and its skill shoots that one again
//  - it flies past people and grass, and through open portals
void portal_ball_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(PortalSlot);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(PortalSlot, slot);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const float speed = float3_length(velocity->value);
        if (!zox_valid(terrain) || speed <= 0) {
            continue;
        }
        const float3 way = float3_scale(velocity->value, 1 / speed);
        const float move = speed * float_min(zox_delta_time, 0.1f) + portal_ball_size;
        float3 point, normal;
        const byte landed = voxel_ground_ray(world, terrain, position->value, float3_add(position->value, float3_scale(way, move)), &point, &normal);
        if (projectile_portal(world, e, terrain, position->value, way, landed ? float3_distance(position->value, point) : move) || !landed) {
            continue;
        }
        const entity caster = zox_get_link(world, e, ProjectileUser), skill = zox_get_link(world, e, ProjectileSkill);
        const entity portal = zox_valid(caster) ? portal_cast_open(world, caster, slot->value, terrain, point, normal, way) : 0;
        if (!portal && zox_valid(skill)) {
            zox_setm(skill, PortalSlot, slot->value);
        }
        spawn_sound_effect(world, portal ? sound_effect_door_open : sound_effect_out_of_range, portal ? portal : caster);
        zox_delete(e);
    }
    zox_sys_on_end();
} zoxd_system(portal_ball_system);
