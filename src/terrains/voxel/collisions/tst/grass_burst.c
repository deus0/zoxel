// tst: grass_burst, the burst spawned inside a block takes that block's own colours (its model's ColorRGBs),
//  not the fallback green: an entity with one red palette colour, three particles, all red
//  - run: bash bsh/tst.sh grass_burst

#define zox_tst_gb_red (color) { 220, 30, 30, 255 }
#define zox_tst_gb_fallback (color) { 0, 220, 150, 105 }

static byte zox_tst_gb_spawned = 0;

byte zox_tst_grass_burst_ready(ecs* world) {
    if (!zox_tst_gb_spawned) {
        zox_tst_gb_spawned = 1;
        const entity model = zox_new();
        ColorRGBs colors = { 0 };
        initialize_ColorRGBs(&colors, 1);
        colors.value[0] = (color_rgb) { 220, 30, 30 };
        zox_set_ptr(model, ColorRGBs, colors);
        dispose_ColorRGBs(&colors);
        const particle3_burst burst = {
            .position = { 1, 2, 3 },
            .velocity = float3_zero,
            .spread = { 0.3f, 0.2f, 0.3f },
            .gravity = { 0, -6, 0 },
            .life = 0.3f,
            .fallback = { 0, 220, 150, 105 },
            .count = 3 };
        spawn_particle3_burst(world, model, &burst, 1);
    }
    return 1;
}

void zox_tst_grass_burst_check(ecs* world) {
    int red = 0, fallback = 0;
    zox_each_begin(Particle3D);
        const color c = zox_getv(e, Color);
        red += color_equals(c, zox_tst_gb_red);
        fallback += color_equals(c, zox_tst_gb_fallback);
    zox_each_end();
    zox_tst_check(red == 3, "the burst spawned [%i] red particles, not 3", red);
    zox_tst_check(!fallback, "the burst spawned [%i] fallback-coloured particles", fallback);
}
