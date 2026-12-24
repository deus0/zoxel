// a portal back from a save is on no land yet: it takes its caster's once they have one (a restored character waits for
//  its chunk), till then nothing goes in it or looks for its surface
void portal_land_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_get_link(world, e, TerrainLink)) {
            continue;
        }
        const entity terrain = zox_get_link(world, zox_get_parent(world, e), TerrainLink);
        if (zox_valid(terrain)) {
            zox_link(world, e, TerrainLink, terrain);
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_land_system);
