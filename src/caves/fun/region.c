// a region's segments reaching blocks low to high (inclusive), added to found, which the caller disposes
static inline void cave_segments_in(ecs* world, entity region, int3 low, int3 high, CaveSegments* found) {
    if (!zox_valid(region)) {
        return;
    }
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const CaveSegments* segments = zox_get(it.entities[i], CaveSegments);
            for (int j = 0; segments && j < segments->length; j++) {
                if (cave_segment_reaches(&segments->value[j], low, high)) {
                    add_to_CaveSegments(found, segments->value[j]);
                }
            }
        }
    }
}
