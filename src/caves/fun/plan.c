// A region's worms, from its terrain's seed and its own:
//  - joints: points on each edge where a tunnel crosses to the region beside it. Both regions work out the same ones,
//    from the noise at the middle of their two positions and the terrain's seed. A joint is a straight segment across
//    the edge, both hold it whole; the rest of their worms stay cave_joint_reach inside, so neither carves the other's
//  - through: a worm from a joint on a low edge to one on a high edge, across the region
//  - links: a worm from each through worm to the one before, so every tunnel is joined to every other
//  - mouths: a worm from dry ground down to the nearest tunnel far enough off to walk to
//  - a worm walks to its end a step at a time, noise turning it, lifting it and setting its radius. It keeps cave_cover
//    under the lowest ground over it, so never opens a sea's or a lake's floor, and over the world's bottom
typedef struct {
    const TerrainHeights* heights;
    uint seed;      // the terrain's: joints are its
    int sea;
    int bottom;     // the world's first block over its closed layer
    int2 position;  // the region's, in blocks
    int2 size;
} CavePlan;

typedef struct {
    float3 outer;   // its end in the region beside
    float3 inner;
    float radius;
} CaveJoint;

#define cave_joints_max (4 * cave_edge_joints)

static inline float cave_noise(double x, double y, double z, double frequency, uint seed) {
    return clampf((float) ((perlin3(x, y, z, frequency, seed) - 0.5) * cave_noise_spread + 0.5), 0, 1);
}

static inline float cave_radius(float noise) {
    return cave_radius_min + (cave_radius_max - cave_radius_min) * noise;
}

// the joints of the edge between a region and the one beside it, from the region's side
static inline CaveJoint cave_joint(const CavePlan* plan, int2 beside, byte index) {
    const int2 a = plan->position, size = plan->size;
    const byte along_z = a.x != beside.x;
    const double x = (a.x + beside.x) * 0.5 / size.x, z = (a.y + beside.y) * 0.5 / size.y;
    const float slice = (along_z ? size.y : size.x) / (float) cave_edge_joints;
    const float margin = cave_joint_reach * 2;
    float draws[3];
    for (byte i = 0; i < 3; i++) {
        draws[i] = cave_noise(x, index * 3 + i + 0.5, z, cave_joint_frequency, plan->seed);
    }
    const float along = slice * index + margin + draws[0] * (slice - margin * 2);
    const float radius = cave_radius(draws[1]);
    const float lowest = plan->bottom + radius, highest = -cave_cover - radius;   // no ground is under 0
    const float y = lowest + draws[2] * float_max(highest - lowest, 0);
    // the edge's first block, the later region's
    const float3 low = { int_max(a.x, beside.x), y, int_max(a.y, beside.y) };
    const float3 middle = float3_add(low, along_z ? (float3) { 0, 0, along } : (float3) { along, 0, 0 });
    const int2 out = { (beside.x - a.x) / size.x, (beside.y - a.y) / size.y };
    const float3 reach = { out.x * cave_joint_reach, 0, out.y * cave_joint_reach };
    return (CaveJoint) { float3_add(middle, reach), float3_sub(middle, reach), radius };
}

// a worm from one point to another. A mouth starts open and goes down as steep as it may, then on level
static inline void cave_walk(const CavePlan* plan, uint seed, float3 from, float3 to, byte mouth, CaveSegments* worm) {
    const float2 low = { plan->position.x + cave_joint_reach, plan->position.y + cave_joint_reach };
    const float2 high = { plan->position.x + plan->size.x - cave_joint_reach, plan->position.y + plan->size.y - cave_joint_reach };
    float3 at = from;
    float radius = cave_radius_min;
    for (;;) {
        const float dx = to.x - at.x, dz = to.z - at.z;
        const float distance = sqrtf(dx * dx + dz * dz);
        if (distance <= cave_step * 1.5f) {
            break;
        }
        const float settle = float_min(1, distance / cave_settle);
        const float turn = (cave_noise(at.x, at.y, at.z, cave_turn_frequency, seed) * 2 - 1) * cave_turn * settle;
        const float yaw = atan2f(dx, dz) + turn;
        float3 next = { clampf(at.x + sinf(yaw) * cave_step, low.x, high.x), 0, clampf(at.z + cosf(yaw) * cave_step, low.y, high.y) };
        radius = cave_radius(cave_noise(next.x, at.y, next.z, cave_radius_frequency, seed + 1));
        const float down = to.y - at.y;
        const float rise = mouth ? 0 : (cave_noise(at.x, at.y, at.z, cave_rise_frequency, seed + 2) * 2 - 1) * cave_rise * settle;
        next.y = at.y + clampf((mouth ? down : down * cave_step / distance) + rise * cave_step,
            -cave_slope * cave_step, cave_slope * cave_step);
        // the ground over it, asked only where it could be near enough (none is under 0)
        const byte open = mouth && float2_distance((float2) { from.x, from.z }, (float2) { next.x, next.z }) < cave_mouth_length;
        const float top = radius + cave_cover;
        if (!open && next.y + top > 0) {
            const int2 middle = { (int) floorf((at.x + next.x) * 0.5f), (int) floorf((at.z + next.z) * 0.5f) };
            const byte reach = (byte) (cave_step + radius * 2) + 2;
            next.y = float_min(next.y, terrain_rect_ground_low(plan->heights, middle, byte2_single(reach), cave_ground_step) - top);
        }
        next.y = float_max(next.y, plan->bottom + radius);
        add_to_CaveSegments(worm, (CaveSegment) { at, next, radius });
        at = next;
    }
    add_to_CaveSegments(worm, (CaveSegment) { at, to, radius });
}

// the nearest segment's start to a point, along the ground, no steeper from it than slope; 0 if none
static inline byte cave_nearest(const CaveSegments* worms, byte count, float3 from, float slope, float3* nearest) {
    float best = FLT_MAX;
    for (byte w = 0; w < count; w++) {
        for (int i = 1; i < worms[w].length; i++) {     // the first starts in the region beside
            const float3 to = worms[w].value[i].start;
            const float distance = float2_distance((float2) { from.x, from.z }, (float2) { to.x, to.z });
            if (distance < best && fabsf(to.y - from.y) <= distance * slope) {
                best = distance;
                *nearest = to;
            }
        }
    }
    return best < FLT_MAX;
}
