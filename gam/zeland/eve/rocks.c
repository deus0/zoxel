// the island's rocks, by its seed: one of each size by the start, the rest scattered on land that isn't steep
//  - pebbles for one hand, boulders for two arms, and some too heavy to lift; their mass from their size
#define zeland_rocks 600         // places tried: those in the sea or too steep get none
#define zeland_rock_density 700.0f      // kg a cubic metre of its box: stone's 2600, light to carry
#define zeland_rock_sizes 3
static const float2 zeland_rock_size[zeland_rock_sizes] = { { 0.04f, 0.048f }, { 0.11f, 0.15f }, { 0.3f, 0.55f } };  // half, metres

// 0: no rock, it's too steep or under the sea there
static byte zeland_rock_spawn(ecs* world, entity terrain, uint* state, int size, float x, float z) {
    collider_heights3 ground;
    if (!poly_ground(world, terrain, &ground)) {
        return 0;
    }
    const float3 origin = zox_getv(terrain, Position3D);
    const float height = collider_height_at(ground.heights, ground.cells, ground.size, x - origin.x, z - origin.z);
    const float3 normal = collider_height_normal(ground.heights, ground.cells, ground.size, x - origin.x, z - origin.z);
    const float least = zeland_rock_size[size].x, more = zeland_rock_size[size].y - least;
    float3 half;
    half.x = least + more * seed_next_range(state, 0, 101) / 100.0f;
    half.y = (least + more * seed_next_range(state, 0, 101) / 100.0f) * 0.85f;
    half.z = least + more * seed_next_range(state, 0, 101) / 100.0f;
    const uint shape = seed_next(state);
    const float turn = seed_next_range(state, 0, 628) / 100.0f;
    if (normal.y < 0.94f || height + origin.y < poly_terrain_sea + 1) {
        return 0;
    }
    const entity e = spawn_rock_mesh(world, terrain, float3_zero, shape, half);
    zox_add(e, DisableParentTransform);     // its own place, not its island's
    loose_body_add(world, e, (float3) { x, height + origin.y + half.y, z }, half, 8 * half.x * half.y * half.z * zeland_rock_density);
    zox_setv(e, Rotation3D, quaternion_rotate(quaternion_from_to(float3_up, normal), quaternion_from_axis_angle(float3_up, turn)));
    zox_link(world, e, TerrainLink, terrain);
    return 1;
}

static void zeland_rocks_scatter(ecs* world, entity terrain, lint seed, float3 start) {
    uint state = seed_stream((uint) seed_of(seed, "rock", 0), 0);
    const float2 size = zox_getv(terrain, Size2);
    for (int i = 0; i < zeland_rock_sizes; i++) {
        // a third of the way round it each, then spiralling out till it's gentle enough
        for (int k = 0; k < 60; k++) {
            const float way = (i / (float) zeland_rock_sizes + k * 0.382f) * 2 * (float) M_PI, off = 1.6f + k * 0.1f;
            if (zeland_rock_spawn(world, terrain, &state, i, start.x + off * sinf(way), start.z - off * cosf(way))) {
                break;
            }
        }
    }
    for (int i = zeland_rock_sizes; i < zeland_rocks; i++) {
        const float x = (seed_next_range(&state, 0, 1001) / 1000.0f - 0.5f) * size.x;
        const float z = (seed_next_range(&state, 0, 1001) / 1000.0f - 0.5f) * size.y;
        zeland_rock_spawn(world, terrain, &state, i % zeland_rock_sizes, x, z);
    }
}
