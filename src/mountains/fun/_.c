// A mountain's ground at a column, wherever it's asked: the map system adds it to tunks (sys/maps.c), what crosses a
//  region asks it of a place
//  - a hill is a smooth rise; a peak comes to a point, its flanks cut by ridges and gullies (noise, by its seed)
#define mountain_gullies 0.7f       // how much of a peak's flank its deepest gully takes
typedef struct {
    int2 position;
    byte radius;
    byte height;        // blocks its top stands over the ground
    byte type;
    uint seed;
} MountainShape;

static inline MountainShape mountain_shape_of(ecs* world, entity e) {
    return (MountainShape) { zox_getv(e, BlockPosition2), zox_getv(e, Radius), zox_getv(e, Height), zox_getv(e, MountainType),
        (uint) zox_getv(e, Seed) };
}

// the ground at a column with the mountain on it, as it is outside it; most is the world's top
static inline int mountain_ground_at(const MountainShape* m, int2 global_position, int ground, int most) {
    const float2 out = { global_position.x - m->position.x, global_position.y - m->position.y };
    const float up = 1 - sqrtf(out.x * out.x + out.y * out.y) / m->radius;     // 0 its foot, 1 its top
    if (up <= 0) {
        return ground;
    }
    float rise = up * up * (3 - 2 * up);
    if (m->type == zox_mountain_type_peak) {
        const float ridge = 1 - fabsf((float) perlin_octaves(noise_positiver2 + out.x / m->radius, noise_positiver2 +
            out.y / m->radius, 2.5, m->seed, 3) * 2 - 1);       // 1 along its ridges
        rise = powf(up, 1.3f) * (1 - mountain_gullies * (1 - up) * (1 - ridge * ridge));
    }
    return int_clamp(ground + (int) (m->height * rise), 0, most);
}
