// a 2D body's box against solid tiles (colliders2/chunks2), its frame's move swept from where it was (LastPosition2)
//  - moved further than its speed could, it was put there: no sweep
void tile_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(Size2);
    zox_sys_out(LastPosition2);
    zox_sys_out(Position2);
    zox_sys_out(Velocity2D);
    zox_sys_out(Grounded);
    for (int i = 0; i < it->count;) {
        const entity terrain = zox_get_link(world, it->entities[i], TerrainLink);
        collider_tree2 trees[zox_get_children_count(world, terrain) + 1];
        collider_grid2 ground = tile_ground(world, terrain, trees);
        // the bodies on it
        for (; i < it->count && zox_get_link(world, it->entities[i], TerrainLink) == terrain; i++) {
            if (!(ground.scale > 0)) {
                continue;
            }
            zox_sys_i(Size2, size);
            zox_sys_o(LastPosition2, last);
            zox_sys_o(Position2, position);
            zox_sys_o(Velocity2D, velocity);
            zox_sys_o(Grounded, grounded);
            const float2 half = { size->value.x / 2, size->value.y / 2 };
            const float2 from = last->value;
            float2 to = position->value;
            const float reach = ground.scale + 2 * (float) delta_time * (float_abs(velocity->value.x) + float_abs(velocity->value.y));
            byte2 hit = byte2_zero;
            if (float_abs(to.x - from.x) <= reach && float_abs(to.y - from.y) <= reach) {
                to = collider_grid2_sweep(&ground, from, to, half, &hit);
            }
            physics2_land(velocity, grounded, hit, collider_grid2_stands(&ground, to, half));
            position->value = to;
            last->value = to;
        }
    }
    zox_sys_on_end();
} zoxd_system(tile_collision_system);
