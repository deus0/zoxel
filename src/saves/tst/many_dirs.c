// tst: many_dirs, a folder of 300 folders lists them all (get_dirs): counted in a byte the listing failed past 255, and a
//  player with that many saves had none to load
//  - its own folder in tst/, made and removed by the test, a folder at a time
//  - run: bash bsh/tst.sh many_dirs
#define zox_tst_many_dirs_count 300

static byte zox_tst_many_dirs_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_many_dirs_check(ecs* world) {
    (void) world;
    char base[512];
    snprintf(base, sizeof(base), "%s", zox_tst_path("many_dirs"));
    zox_mkdir(base);
    char path[600];
    for (int i = 0; i < zox_tst_many_dirs_count; i++) {
        snprintf(path, sizeof(path), "%s/realm_%03i", base, i);
        zox_mkdir(path);
    }
    char** dirs = NULL;
    int count = 0;
    const int result = get_dirs(base, &dirs, &count);
    zox_tst_check(!result, "listing them failed [%i]", result);
    zox_tst_check(count == zox_tst_many_dirs_count, "[%i] folders listed, not the [%i] in it", count, zox_tst_many_dirs_count);
    free_dirs(dirs, count);
    for (int i = 0; i < zox_tst_many_dirs_count; i++) {
        snprintf(path, sizeof(path), "%s/realm_%03i", base, i);
        rmdir(path);
    }
    rmdir(base);
}

static void zox_tst_many_dirs_register() {
    zox_tst_add("many_dirs", zox_tst_many_dirs_ready, zox_tst_many_dirs_check, 30);
}
