// tst: texture_noise_graph, the noise graph's drawing (a block's plain texture) pixel for pixel as the old generator
//  drew it (gen/noise.c, removed: its pixels' hashes below, taken from it with zox_srand(seed))
//  - fills dark, mid and bright, three seeds: its graph's stack run on a texture (its edge black, the default)
//  - each edge shading (none, black, half) drawn by the vary step alone; faded not compared: the old one's channels
//    wrapped (times 5 in a byte), now five sixths of each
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
    for (int f = 0; f < 3; f++) {
        const int seed = 7 + f * 1000;
        const entity e = zox_new();
        zox_setv(e, TextureSize, size);
        zox_setv(e, FillColor, fills[f]);
        zox_setv(e, Seed, seed);
        TextureData data = { 0 };
        texture_stack_run(world, e, texture_graph_noise, &data, size);
        zox_tst_check(data.length == length && zox_tst_noise_hash(data.value, length) == before[f][zox_outline_type_full],
            "fill [%i] its graph's pixels differ from the old generator's", f);
        free(data.value);
        zox_delete(e);
        for (byte edge = zox_outline_type_none; edge <= zox_outline_type_half; edge++) {
            generate_texture_fill(vary, size, fills[f]);
            draw_texture_vary(vary, size, texture_noise_amount, seed, edge);
            zox_tst_check(zox_tst_noise_hash(vary, length) == before[f][edge], "fill [%i] edge [%i] pixels differ", f, edge);
        }
    }
}
