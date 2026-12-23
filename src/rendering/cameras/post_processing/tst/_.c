// tst: noise_setting, the Noise setting sets the grain's strength (post_processing_settings_on_dirty)
//  - a bare app with the post processing settings: Noise at 0 then 0.5, the strength read a frame after each
//  - run: bash bsh/tst.sh noise_setting
static entity zox_tst_noise = 0;
static int zox_tst_noise_frames = 0;
static float zox_tst_noise_off = -1;

static void zox_tst_noise_set(ecs* world, float strength) {
    zox_setv(zox_tst_noise, SettingFloat, strength);
    zox_add(zox_tst_noise, Dirty);
}

static byte zox_tst_noise_setting_ready(ecs* world) {
    zox_tst_progress(++zox_tst_noise_frames);
    if (zox_tst_noise_frames == 1) {
        const entity app = zox_new();
        app_initialize_post_processing(world, app);
        zox_tst_noise = zox_get_child_by_id(world, app, zox_id(SettingNoise));
        if (zox_valid(zox_tst_noise)) {
            zox_tst_noise_set(world, 0);
        }
    } else if (zox_tst_noise_frames == 5 && zox_valid(zox_tst_noise)) {
        zox_tst_noise_off = zox_noise_strength;
        zox_remove(zox_tst_noise, Dirty);
        zox_tst_noise_set(world, 0.5f);
    }
    return zox_tst_noise_frames >= 10;
}

static void zox_tst_noise_setting_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_noise), "the app has no Noise setting");
    zox_tst_check(zox_tst_noise_off == 0, "Noise at 0 left the grain at [%f]", zox_tst_noise_off);
    zox_tst_check(zox_noise_strength == 0.5f, "Noise at 0.5 left the grain at [%f]", zox_noise_strength);
}

void zox_tsts_noise_setting(ecs* world) {
    (void) world;
    zox_tst_add("noise_setting", zox_tst_noise_setting_ready, zox_tst_noise_setting_check, 10);
    zox_tst_set_setup("noise_setting", NULL, 1);
}
