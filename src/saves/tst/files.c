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
    return "../../tst";
}

// a path in the tst folder, i.e. zox_tst_path("screenshot.ppm") or "models/cokie.ppm"
//  - makes the folders on the way (zox_mkdir, saves/io), so a test can write to it straight away
//  - copy a file with zox_copy_file (saves/io)
//  - from a ring of buffers, a few can be held at once (copy one to keep it longer)
#define zox_tst_paths 8
const char* zox_tst_path(const char* name) {
    static char paths[zox_tst_paths][512];
    static int next = 0;
    char* path = paths[next];
    next = (next + 1) % zox_tst_paths;
    // in its test's folder (tst/held_view/held_view_level.ppm), unless it names one: each test's files together
    if (!strchr(name, '/') && zox_tst_active && zox_tst_active->name) {
        snprintf(path, sizeof(paths[0]), "%s/%s/%s", zox_tst_dir(), zox_tst_active->name, name);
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

// loads a binary ppm (zox_gpu_save_screenshot's), returns rgb pixels top row first, free it after
byte* zox_tst_load_ppm(const char* path, int2* size) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    int max_value = 0;
    if (fscanf(file, "P6 %i %i %i", &size->x, &size->y, &max_value) != 3 || size->x <= 0 || size->y <= 0) {
        fclose(file);
        return NULL;
    }
    fgetc(file);  // the one whitespace after the header
    const size_t length = (size_t) size->x * size->y * 3;
    byte* pixels = malloc(length);
    if (pixels && fread(pixels, 1, length, file) != length) {
        free(pixels);
        pixels = NULL;
    }
    fclose(file);
    return pixels;
}

// saves rgb pixels (top row first) as a binary ppm, the screenshots' format
byte zox_tst_save_ppm(const char* path, const byte* pixels, int2 size) {
    FILE* file = fopen(path, "wb");
    if (!file) {
        return 0;
    }
    fprintf(file, "P6\n%i %i\n255\n", size.x, size.y);
    fwrite(pixels, 1, (size_t) size.x * size.y * 3, file);
    fclose(file);
    return 1;
}

// the rgb pixel at x, y (top row first, as zox_tst_load_ppm loads) of a w wide image
static inline const byte* zox_tst_ppm_pixel(const byte* pixels, int2 size, int x, int y) {
    return &pixels[((size_t) y * size.x + x) * 3];
}
