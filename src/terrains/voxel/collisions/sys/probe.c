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
        const entity skeleton = zox_get_link(world, e, SkeletonLink);
        const entity body = zox_valid(skeleton) ? zox_get_parent(world, skeleton) : 0;
        const entity terrain = zox_valid(body) ? zox_get_link(world, body, TerrainLink) : 0;
        probe->hit = zox_valid(terrain) && voxel_ground_ray(world, terrain, probe->from, probe->to, &probe->point, &probe->normal);
    }
    zox_sys_on_end();
} zoxd_system(surface_probe_system);
