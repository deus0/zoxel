// the folder tests write to (screenshots, wavs, saves) and log to: the repo's tst/ (gitignored)
//  - bsh/tst.sh passes it absolute as zox_tst_dir, else from where the game runs (bin/<build>/)
//  - android uses its writable internal files folder
const char* zox_tst_dir() {
    const char* dir = getenv("zox_tst_dir");
    if (dir && dir[0]) {
        return dir;
    }
#ifdef zox_android
    static char android_dir[512];
    if (data_path) {
        snprintf(android_dir, sizeof(android_dir), "%s/tst", data_path);
        return android_dir;
    }
#endif
    static char repo_tst[1024];
    snprintf(repo_tst, sizeof(repo_tst), "%s/tst", zox_repo_dir());
    return repo_tst;
}

// a path in the tst folder, i.e. zox_tst_path("screenshot.bmp") (tst/<module>/<test>/screenshot.bmp) or "views/a.bmp"
//  - makes the folders on the way (zox_mkdir, saves/io), so a test can write to it straight away
//  - copy a file with zox_copy_file (saves/io)
//  - from a ring of buffers, a few can be held at once (copy one to keep it longer)
#define zox_tst_paths 8
const char* zox_tst_path(const char* name) {
    static char paths[zox_tst_paths][512];
    static int next = 0;
    char* path = paths[next];
    next = (next + 1) % zox_tst_paths;
    // in its module's and test's folder (tst/parts/held_view/held_view_level.bmp; one it names in its module's,
    //  tst/parts/walk_views/walk.gif): each test's files together, each module's tests together
    if (zox_tst_active && zox_tst_active->name) {
        const char* folder = zox_tst_folder(zox_tst_active);
        if (strchr(name, '/')) {
            snprintf(path, sizeof(paths[0]), "%s/%s/%s", zox_tst_dir(), folder, name);
        } else {
            snprintf(path, sizeof(paths[0]), "%s/%s/%s/%s", zox_tst_dir(), folder, zox_tst_active->name, name);
        }
    } else {
        snprintf(path, sizeof(paths[0]), "%s/%s", zox_tst_dir(), name);
    }
    // each folder on the way, the tst folder included
    const size_t start = strlen(zox_tst_dir());
    for (size_t i = start; path[i]; i++) {
        if (path[i] == '/' || i == start) {
            const char kept = path[i];
            path[i] = 0;
            zox_mkdir(path);
            path[i] = kept;
        }
    }
    return path;
}

// the rgb pixel at x, y (top row first, as zox_load_bmp loads) of a w wide image
static inline const byte* zox_tst_pixel(const byte* pixels, int2 size, int x, int y) {
    return &pixels[((size_t) y * size.x + x) * 3];
}
