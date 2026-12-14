// a ghost floats (doc/design/ghosts.md, no gravity: fun/ghost.c): its bottom eased to ghost_hover over the ground
//  under it (the first solid block's top, up to ghost_hover_reach blocks down), sinking slowly over none; a placed one
//  (DisableMovement: XR's, at its view) is left be
#define ghost_hover 0.25f           // metres over the ground
#define ghost_hover_reach 4         // blocks down
#define ghost_hover_rate 4.0f       // a second, of its gap
#define ghost_hover_sink 0.5f       // metres a second, over no ground
void ghost_hover_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_out(Velocity3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, bounds);
        zox_sys_o(Velocity3D, velocity);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_valid(terrain) || !zox_has(terrain, BlockScale)) {
            continue;
        }
        const entity realm = zox_get_link(world, terrain, RealmLink);
        const float scale = zox_getv(terrain, BlockScale);
        const float bottom = position->value.y - bounds->value.y;
        const int3 at = real_position_to_block_position((float3) { position->value.x, bottom, position->value.z }, scale);
        velocity->value.y = -ghost_hover_sink;
        for (int down = 0; down <= ghost_hover_reach; down++) {
            const int3 block = { at.x, at.y - down, at.z };
            if (block_is_solid_at(world, terrain, realm, block)) {
                const float top = (block.y + 1) * scale;
                velocity->value.y = (top + ghost_hover - bottom) * ghost_hover_rate;
                break;
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(ghost_hover_system);
