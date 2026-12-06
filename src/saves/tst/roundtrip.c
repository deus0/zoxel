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
    zox_tst_check(read && !memcmp(payload, loaded, sizeof(payload)), "copied save did not round trip");
}
