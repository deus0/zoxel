// Saves the frame being drawn, its format from the path's extension: .png to look at, .bmp for tests to read back
//  (zox_load_bmp); returns 1 on success
static inline byte zox_gpu_save_screenshot(const char* path, int2 size) {
    const size_t length = strlen(path);
    const byte png = length > 4 && !strcmp(path + length - 4, ".png");
    if (!png && !(length > 4 && !strcmp(path + length - 4, ".bmp"))) {
        zox_loge("a screenshot is a .png or a .bmp, not [%s]", path);
        return 0;
    }
    byte* pixels = zox_gpu_read_screen(size);
    if (!pixels) {
        return 0;
    }
    const byte saved = png ? zox_save_png(path, pixels, size.x, size.y) : zox_save_bmp(path, pixels, size);
    free(pixels);
    return saved;
}
