// tst: texture_noise_graph, the noise graph's drawing (a block's plain texture) pixel for pixel as the old generator
//  drew it (gen/noise.c, removed: its pixels' hashes below, taken from it with zox_srand(seed))
//  - fills dark, mid and bright, three seeds: its graph's stack run on a texture (its edge black, the default)
//  - each border (none, black, half) drawn by the vary step and the border's alone
//  - run: bash bsh/tst.sh texture_noise_graph
static uint zox_tst_noise_hash(const color* data, int length) {
    uint hash = 2166136261u;
    for (int i = 0; i < length; i++) {
        hash = (hash ^ (data[i].r | data[i].g << 8 | data[i].b << 16 | (uint) data[i].a << 24)) * 16777619u;
    }
    return hash;
}

void zox_tst_texture_noise_graph_check(ecs* world) {
    const int2 size = int2_single(16);
    const int length = size.x * size.y;
    const color fills[] = { { 10, 200, 250, 255 }, { 128, 128, 128, 255 }, { 0, 255, 24, 255 } };
    const uint before[3][3] = { { 537250325u, 4004531261u, 3187369003u }, { 4280033811u, 122481738u, 2561687936u },
        { 2948239646u, 2537251896u, 3013524274u } };
    color vary[16 * 16];
    int depth[16 * 16];
    shape2_depth_whole(size, 0, depth);
    const TextureRegion border = { size, depth, 0, 1 };
    for (int f = 0; f < 3; f++) {
        const int seed = 7 + f * 1000;
        const entity e = zox_new();
        zox_setv(e, TextureSize, size);
        zox_setv(e, FillColor, fills[f]);
        zox_setv(e, Seed, seed);
        TextureData data = { 0 };
        texture_stack_run(world, e, texture_graph_noise, &data, size);
        zox_tst_check(data.length == length && zox_tst_noise_hash(data.value, length) == before[f][1],
            "fill [%i] its graph's pixels differ from the old generator's", f);
        free(data.value);
        zox_delete(e);
        // no border, black, half black
        const byte alphas[] = { 0, 255, 128 };
        for (byte edge = 0; edge < 3; edge++) {
            generate_texture_fill(vary, size, fills[f]);
            draw_texture_vary(vary, size, texture_noise_amount, seed);
            draw_texture_border(vary, &border, (color) { 0, 0, 0, alphas[edge] });
            zox_tst_check(zox_tst_noise_hash(vary, length) == before[f][edge], "fill [%i] edge [%i] pixels differ", f, edge);
        }
    }
}
