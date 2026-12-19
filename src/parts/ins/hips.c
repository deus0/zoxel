// even (down), so a lobe round the middle halves evenly (mirrored left to right, tst realm_models)
static inline byte hips_even(int size) {
    return (byte) int_max(2, 2 * (size / 2));
}

// the hips' lobes at a build: fat widens the pelvis (0.75 to 1.25 times) and rounds it and the sockets back (its
//  weight: how much shows); its core and its sockets as wide (its thighs hang from them), from 0 across
#define hips_lobes_count 4
byte hips_lobes(part_shape shape, float2 build, byte3* centres, byte3* sizes, byte capacity) {
    if (!part_lobes_fit("hips", hips_lobes_count, capacity)) {
        return 0;
    }
    const byte3 nsize = shape.nsize;
    const float fat = build.y * shape.weight.y;
    const byte dx = 2 * (nsize.x / 8), third = nsize.y / 3;
    byte3 upper, upper_size;
    upper_lobe(nsize, &upper, &upper_size);
    sizes[0] = body_lobe_scale(nsize, upper_size.y, 0.75f + 0.5f * fat, 0.78f + 0.44f * fat);
    sizes[0].x = hips_even(sizes[0].x);
    sizes[1] = (byte3) { nsize.x / 2, nsize.y, (4 * nsize.z) / 5 };
    sizes[2] = body_lobe_scale(nsize, 2 * third, 0, 0.68f + 0.28f * fat);
    sizes[2].x = 2 * dx;
    sizes[3] = sizes[2];
    const byte middle = hips_even(int_max(sizes[0].x, 4 * dx)) / 2;
    const byte cz = byte_max(sizes[0].z, byte_max(sizes[1].z, sizes[2].z)) / 2;
    centres[0] = (byte3) { middle, upper.y, cz };
    centres[1] = (byte3) { middle, nsize.y / 2, cz };
    centres[2] = (byte3) { middle - dx, third, cz };
    centres[3] = (byte3) { middle + dx, third, cz };
    return hips_lobes_count;
}

// hips: a pelvis, the full width up high where the chest's waist sits in it, a narrower core its full height between
//  the legs, and a socket each side below where the thighs hang (mirrored left to right, tst realm_models); its lobes
//  at a build (hips_lobes, its other builds' models part_builds_spawn)
entity spawn_blueprint_hips(ecs* world, part_shape shape, byte depth, color skin_color, float2 build) {
    byte3 centres[hips_lobes_count], sizes[hips_lobes_count];
    hips_lobes(shape, build, centres, sizes, hips_lobes_count);
    const entity shapes[hips_lobes_count] = { 0 };
    return spawn_blueprint_build_lobes(world, "hips", skin_color, shapes, depth, centres, sizes, hips_lobes_count);
}
