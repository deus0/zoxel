// A mountain's ground at a column, wherever it's asked: the map system adds it to tunks (sys/maps.c), what crosses a
//  region asks it of a place
typedef struct {
    int2 position;
    byte radius;
    byte height;
    byte type;
} MountainShape;

static inline MountainShape mountain_shape_of(ecs* world, entity e) {
    return (MountainShape) { zox_getv(e, BlockPosition2), zox_getv(e, Radius), zox_getv(e, Height), zox_getv(e, MountainType) };
}

// the ground at a column with the mountain on it, as it is outside it; most is the world's top
static inline int mountain_ground_at(const MountainShape* m, int2 global_position, int ground, int most) {
    const int distance = int2_distance(global_position, m->position);
    if (distance > m->radius) {
        return ground;
    }
    if (m->type == zox_mountain_type_peak) {
        const double multiplier = 1 + m->height * ((m->radius - distance) / (float) m->radius);
        ground *= multiplier;
    } else {
        float t = 1.0f - (float) distance / m->radius;
        t = t * t * (3.0f - 2.0f * t); // smoothstep
        ground += (int) (m->height * t);
    }
    return int_clamp(ground, 0, most);
}
