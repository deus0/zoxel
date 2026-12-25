// what a body's limbs ask of its ground, a smooth one (SurfaceProbe, bones/handling)
void poly_surface_probe_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(SurfaceProbe);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(SurfaceProbe, probes);
        surface_probe* probe = &probes->value;
        if (!probe->asks) {
            continue;
        }
        const entity terrain = surface_probe_terrain(world, e);
        collider_heights3 ground;
        if (!poly_ground(world, terrain, &ground) || !zox_has(terrain, Position3D)) {
            continue;
        }
        const float3 origin = zox_getv(terrain, Position3D);
        float along;
        float3 normal;
        if (collider_heights_ray(ground, float3_sub(probe->from, origin), float3_sub(probe->to, origin), &along, &normal)) {
            surface_probe_found(probe, 0, float3_lerp(probe->from, probe->to, along), normal);
        }
    }
    zox_sys_on_end();
} zoxd_system(poly_surface_probe_system);
