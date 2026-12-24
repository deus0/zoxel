// portals on a surface (PortalAttached) go when it does: a block behind one dug away
//  - each looked at every portal_surface_rate seconds, one whose blocks aren't loaded waits
void portal_surface_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PortalAttached);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PortalAttached, looked);
        if (zox_current_time - looked->value < portal_surface_rate) {
            continue;
        }
        looked->value = zox_current_time;
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const quad3 q = portal_quad(world, e);
        if (zox_valid(terrain) && portal_surface(world, terrain, &q) == portal_surface_none) {
            portal_close(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_surface_system);
