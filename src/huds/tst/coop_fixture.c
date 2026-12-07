void zox_tst_coop_level_setup() {
    zox_tst_level_setup();
    is_split_screen = 1;
}

void zox_tst_coop_setup() {
    is_split_screen = 1;
}

static inline entity zox_tst_coop_closest_home(ecs* world, entity terrain, float3 position, float* distance) {
    const float scale = zox_getv(terrain, BlockScale);
    const float2 at = { position.x / scale, position.z / scale };
    entity closest = 0;
    *distance = 99999;
    entity regions[zox_children_capacity];
    const uint regions_count = zox_get_children_by_id(world, terrain, regions, zox_children_capacity, zox_id(Region));
    for (uint r = 0; r < regions_count; r++) {
        entity towns[zox_children_capacity];
        const uint towns_count = zox_get_children_by_id(world, regions[r], towns, zox_children_capacity, zox_id(Town));
        for (uint t = 0; t < towns_count; t++) {
            entity homes[zox_children_capacity];
            const uint homes_count = zox_get_children_by_id(world, towns[t], homes, zox_children_capacity, zox_id(Home));
            for (uint h = 0; h < homes_count; h++) {
                const int2 door = home_door_front(world, homes[h]);
                const float dx = door.x + 0.5f - at.x, dz = door.y + 0.5f - at.y;
                const float d = sqrtf(dx * dx + dz * dz);
                if (d < *distance) {
                    *distance = d;
                    closest = homes[h];
                }
            }
        }
    }
    return closest;
}
