// Each loose body looks for who's near it, across threads: its own list alone is written (LooseNear3D). What they do to each
//  other is worked out after, all together (sys/loose.c), from those pairs alone
//  - near: their boxes' spheres would touch this frame as they go, and a little more, for what pushes them in it
#define loose_near_more 0.25f       // metres

void loose_near_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_query();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(Velocity3D);
    zox_sys_out(LooseNear3D);
    const float dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, half);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_o(LooseNear3D, near_ones);
        if (near_ones->length) {
            resize_LooseNear3D(near_ones, 0);
        }
        const float radius = float3_length(half->value) + loose_near_more;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position3D);
            zox_sys_in_2(Bounds3D);
            zox_sys_in_2(Velocity3D);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_e_2();
                zox_sys_i_2(Position3D, position2);
                zox_sys_i_2(Bounds3D, half2);
                zox_sys_i_2(Velocity3D, velocity2);
                const float3 apart = float3_sub(position->value, position2->value);
                const float goes = float3_length(float3_sub(velocity->value, velocity2->value)) * dt;
                const float reach = radius + float3_length(half2->value) + goes;
                if (e != e2 && float3_dot(apart, apart) < reach * reach) {
                    add_to_LooseNear3D(near_ones, e2);
                }
            }
        }
        zox_sys_query_end();
    }
    zox_sys_on_end();
} zoxd_system(loose_near_system);
