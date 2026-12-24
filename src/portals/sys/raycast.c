// a ray into an open portal carries on out of the other: what's aimed at is what's seen through it
//  - after chunk3_raycast_system, which knows of no portals: its hit stands unless a portal's nearer
void portal_raycast_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RaycastRange);
    zox_sys_out(RaycastVoxelData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RaycastRange, range);
        zox_sys_o(RaycastVoxelData, data);
        const entity owner = raycast_owner(world, e);
        const entity terrain = zox_get_link(world, owner, TerrainLink);
        if (!zox_valid(terrain)) {
            continue;
        }
        float3 origin, normal;
        raycast_aim(world, e, &origin, &normal);
        const float reach = data->result ? float_min(data->distance, range->value) : range->value;
        quad3 in, out;
        const float along = portal_crossing(world, terrain, origin, float3_add(origin, float3_scale(normal, reach)), &in, &out);
        if (along < 0) {
            continue;
        }
        const float gone = along * reach;
        const float3 from = quad3_carry(&in, &out, float3_add(origin, float3_scale(normal, gone)));
        if (raycast_terrain(world, owner, terrain, from, float4_rotate_float3(quad3_turn(&in, &out), normal), range->value - gone, data)) {
            data->distance += gone;
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_raycast_system);
