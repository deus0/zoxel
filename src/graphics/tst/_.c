// tst: image_files, screenshots' bmp and png writers read back (fun/bmp.c, fun/png.c), headless, no frames
//  - bmp: a 5x3 image (rows padded to 4 bytes) saved and loaded back pixel for pixel, its colours not swapped
//  - png: every chunk's crc right (IEND's is the known AE426082), IHDR its size, its stored deflate blocks
//      unpacked to each row's filter byte then its pixels, the zlib adler32 right
//  - run: bash bsh/tst.sh image_files

static inline uint zox_tst_png_u32(const byte* at) {
    return ((uint) at[0] << 24) | ((uint) at[1] << 16) | ((uint) at[2] << 8) | at[3];
}

static inline byte* zox_tst_read_file(const char* path, size_t* length) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    *length = (size_t) ftell(file);
    fseek(file, 0, SEEK_SET);
    byte* data = malloc(*length);
    if (data && fread(data, 1, *length, file) != *length) {
        free(data);
        data = NULL;
    }
    fclose(file);
    return data;
}

static byte zox_tst_image_files_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_image_files_check(ecs* world) {
    (void) world;
    const int2 size = { 5, 3 };
    byte rgb[5 * 3 * 3];
    for (int i = 0; i < 5 * 3 * 3; i++) {
        rgb[i] = (byte) (i * 17 + 3);
    }
    // bmp
    // in the folder tst.sh gives tests (zox_tst_dir and zox_tst_path are saves', above graphics)
    const char* dir = getenv("zox_tst_dir");
    dir = dir && dir[0] ? dir : ".";
    char bmp_path[512], png_path[512];
    snprintf(bmp_path, sizeof(bmp_path), "%s/image_files.bmp", dir);
    snprintf(png_path, sizeof(png_path), "%s/image_files.png", dir);
    zox_tst_check(zox_save_bmp(bmp_path, rgb, size), "the bmp didn't save");
    int2 loaded_size = int2_zero;
    byte* loaded = zox_load_bmp(bmp_path, &loaded_size);
    zox_tst_check(loaded != NULL, "the bmp didn't load back");
    zox_tst_check(!loaded || int2_equals(loaded_size, size), "the bmp loaded [%ix%i], saved [%ix%i]", loaded_size.x,
        loaded_size.y, size.x, size.y);
    if (loaded && int2_equals(loaded_size, size)) {
        int wrong = 0, first = -1;
        for (int i = 0; i < 5 * 3 * 3; i++) {
            if (loaded[i] != rgb[i]) {
                wrong++;
                first = first < 0 ? i : first;
            }
        }
        zox_tst_check(!wrong, "[%i] of 45 bmp bytes came back different, first at [%i]", wrong, first);
    }
    free(loaded);
    // png
    zox_tst_check(zox_png_crc(0, (const byte*) "IEND", 4) == 0xAE426082u, "IEND's crc is [%08X], not AE426082",
        zox_png_crc(0, (const byte*) "IEND", 4));
    zox_tst_check(zox_save_png(png_path, rgb, size.x, size.y), "the png didn't save");
    size_t length = 0;
    byte* png = zox_tst_read_file(png_path, &length);
    static const byte signature[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    zox_tst_check(png && length > 8 && !memcmp(png, signature, 8), "the png has no png signature");
    if (!png || length <= 8) {
        free(png);
        return;
    }
    byte idat[512];
    size_t idat_length = 0, at = 8;
    byte ended = 0, bad_crc = 0;
    while (at + 12 <= length && !ended) {
        const uint chunk_length = zox_tst_png_u32(&png[at]);
        const byte* type = &png[at + 4];
        if (at + 12 + chunk_length > length) {
            break;
        }
        bad_crc += zox_png_crc(0, type, 4 + chunk_length) != zox_tst_png_u32(&png[at + 8 + chunk_length]);
        if (!memcmp(type, "IHDR", 4)) {
            zox_tst_check(zox_tst_png_u32(&png[at + 8]) == 5 && zox_tst_png_u32(&png[at + 12]) == 3,
                "its IHDR says [%ux%u], not [5x3]", zox_tst_png_u32(&png[at + 8]), zox_tst_png_u32(&png[at + 12]));
        } else if (!memcmp(type, "IDAT", 4) && idat_length + chunk_length <= sizeof(idat)) {
            memcpy(&idat[idat_length], &png[at + 8], chunk_length);
            idat_length += chunk_length;
        }
        ended = !memcmp(type, "IEND", 4);
        at += 12 + chunk_length;
    }
    free(png);
    zox_tst_check(ended, "the png has no IEND");
    zox_tst_check(!bad_crc, "[%i] png chunks have a wrong crc", bad_crc);
    // zlib: 2 byte header, stored blocks (final bit, then length and its complement), adler32 last
    byte raw[256];
    size_t raw_length = 0, z = 2;
    byte final = 0, bad_block = 0;
    while (!final && z + 5 <= idat_length) {
        final = idat[z] & 1;
        const uint block = idat[z + 1] | (idat[z + 2] << 8);
        bad_block += (block ^ 0xffff) != (uint) (idat[z + 3] | (idat[z + 4] << 8));
        z += 5;
        if (z + block > idat_length || raw_length + block > sizeof(raw)) {
            bad_block++;
            break;
        }
        memcpy(&raw[raw_length], &idat[z], block);
        raw_length += block;
        z += block;
    }
    zox_tst_check(final && !bad_block, "its deflate blocks don't read back (final [%i] bad [%i])", final, bad_block);
    const size_t row = 5 * 3 + 1;
    zox_tst_check(raw_length == row * 3, "it unpacked [%zu] bytes, not [%zu]", raw_length, row * 3);
    int wrong = 0;
    uint a = 1, b = 0;
    for (size_t i = 0; i < raw_length && raw_length == row * 3; i++) {
        const byte expected = i % row == 0 ? 0 : rgb[(i / row) * 15 + i % row - 1];
        wrong += raw[i] != expected;
        a = (a + raw[i]) % 65521;
        b = (b + a) % 65521;
    }
    zox_tst_check(!wrong, "[%i] of its [%zu] unpacked bytes aren't each row's filter byte then its pixels", wrong,
        raw_length);
    zox_tst_check(z + 4 <= idat_length && zox_tst_png_u32(&idat[z]) == ((b << 16) | a), "its adler32 is wrong");
}

// the live gpu counts on the tests' "still waiting" line
int zox_tst_graphics_status(char* text, int size) {
    return snprintf(text, size, "gpu buffers [%i] freed [%i] textures [%i]",
        zox_gpu_buffers_live, zox_gpu_buffers_freed, zox_gpu_textures_live);
}

#ifndef zox_headless
// the runner's recording of a test (bsh/tst.sh --record), its frames a second zox_tst_record_fps, else 60
static int zox_tst_graphics_record = 0;     // its number, a test's own recording ends it
static char zox_tst_graphics_record_path[1024];

static byte zox_tst_graphics_record_start(const char* path) {
    const char* fps = getenv("zox_tst_record_fps");
    snprintf(zox_tst_graphics_record_path, sizeof(zox_tst_graphics_record_path), "%s", path);
    const byte began = zox_gif_record(path, fps && fps[0] ? atof(fps) : 60);
    zox_tst_graphics_record = zox_gif_recorder.number;
    return began;
}

static int zox_tst_graphics_record_stop() {
    const byte own = zox_gif_recorder.number != zox_tst_graphics_record;
    const int frames = zox_gif_stop();
    if (own || !frames) {
        remove(zox_tst_graphics_record_path);
    }
    return own ? -1 : frames;
}
#endif

void zox_tsts_graphics() {
#ifndef zox_headless
    zox_tst_set_recorder(zox_tst_graphics_record_start, zox_tst_graphics_record_stop);
#endif
    zox_tst_add_status(zox_tst_graphics_status);
    zox_tst_add("image_files", zox_tst_image_files_ready, zox_tst_image_files_check, 10);
}
