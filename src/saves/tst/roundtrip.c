// Exercise the save format and filesystem helpers in a standalone Saves world.
static byte zox_tst_save_roundtrip_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_save_roundtrip_check(ecs* world) {
    (void) world;
    const char* source = zox_tst_path("source");
    const char* copy = zox_tst_path("copy");
    const byte payload[] = { 0, 255, 42, 13 };
    byte loaded[sizeof(payload)] = { 0 };
    const byte saved = save_file_struct(source, "test.dat", payload, sizeof(payload));
    zox_tst_check(saved, "could not save the test payload");
    if (!saved) return;
    const byte copied = zox_copy_directory(source, copy);
    zox_tst_check(copied, "could not copy the save directory");
    if (!copied) return;
    const byte read = load_file_struct(copy, "test.dat", loaded, sizeof(loaded));
    zox_tst_check(read && !memcmp(payload, loaded, sizeof(loaded)), "copied save did not round trip");
    // an empty game folder is not a save; one realm folder is
    char previous_root[256];
    snprintf(previous_root, sizeof(previous_root), "%s", zox_saves_root);
    snprintf(zox_saves_root, sizeof(zox_saves_root), "%s", zox_tst_path("save_presence"));
    const char* game = "empty_game";
    char* root = join_path(zox_saves_root, game);
    zox_mkdirs(root);
    zox_tst_check(!has_save_game_directory(game), "an empty game folder offered Continue");
    char* save = join_path(root, "realm_000");
    zox_mkdirs(save);
    zox_tst_check(has_save_game_directory(game), "a save folder wasn't found");
    free(save);
    delete_dir(root);
    free(root);
    snprintf(zox_saves_root, sizeof(zox_saves_root), "%s", previous_root);
    // a corrupted float (nan) is rejected, the previous value kept
    const entity app = zox_new();
    const entity setting = zox_new();
    set_ZoxName(world, setting, "Music");
    zox_add(setting, SettingFloat);
    zox_setv(setting, SettingFloat, 0.5f);
    zox_setv(setting, SettingFloatBounds, float2_one);
    zox_set_parent(world, setting, app);
    const byte accepted = set_app_setting_float(world, app, "Music", NAN);
    zox_tst_check(!accepted && zox_getv(setting, SettingFloat) == 0.5f, "a nan setting replaced the last good value");
    zox_delete(app);
}
