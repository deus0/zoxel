// what a body's limbs ask of its ground (SurfaceProbe: an arm looking for a wall to catch itself on, bones/handling)
void surface_probe_system(iter* it) {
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
        float3 point, normal;
        if (zox_valid(terrain) && voxel_ground_ray(world, terrain, probe->from, probe->to, &point, &normal)) {
            surface_probe_found(probe, 0, point, normal);
        }
    }
    zox_sys_on_end();
} zoxd_system(surface_probe_system);
