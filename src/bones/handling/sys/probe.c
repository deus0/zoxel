// what a body's limbs ask, of what's loose round it: a crate holds it up as a wall does, as far as it stays put
void loose_probe_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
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
        const entity held = zox_valid(skeleton) && zox_has(skeleton, Handling) ? zox_get(skeleton, Handling)->value.body : 0;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            for (int j = 0; j < it2.count; j++) {
                const entity loose = it2.entities[j];
                const obb box = obb_new(zox_getv(loose, Position3D), zox_getv(loose, Rotation3D), zox_getv(loose, Bounds3D));
                float along;
                float3 normal;
                if (loose != held && obb_ray(&box, probe->from, probe->to, &along, &normal)) {
                    surface_probe_found(probe, loose, float3_lerp(probe->from, probe->to, along), normal);
                }
            }
        }
        zox_sys_query_end();
    }
    zox_sys_on_end();
} zoxd_system(loose_probe_system);
