// tst: zixel_grid, the 2D world grid draws lines without filling the cells
extern char zox_screenshot_request[256];
extern byte noskybox;
extern byte zox_disable_post_processing;

static void zox_tst_zixel_grid_setup(void) {
    noskybox = 1;
    zox_disable_post_processing = 1;
}

static byte zox_tst_zixel_grid_ready(ecs* world) {
    static int frames;
    (void) world;
    if (!zox_valid(world_grid2D)) {
        zox_tst_waiting = "the 2D grid";
        return 0;
    }
    if (++frames < 20) {
        return 0;
    }
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "the grid capture";
        return 0;
    }
    if (frames == 20) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("zixel_grid.bmp"));
        return 0;
    }
    return 1;
}

static void zox_tst_zixel_grid_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_valid(world_grid2D) && zox_get_children_count(world, world_grid2D) > 0,
        "the grid spawned no lines");
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("zixel_grid.bmp"), &size);
    zox_tst_check(pixels, "the grid capture is missing");
    if (!pixels) {
        return;
    }
    const byte* clear = zox_tst_pixel(pixels, size, size.x / 4, size.y / 4);
    int open = 0, lines = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const byte* pixel = zox_tst_pixel(pixels, size, x, y);
            const int difference = zox_tst_pixel_difference(pixel, clear);
            open += difference <= 12;
            lines += difference > 12;
        }
    }
    zox_tst_check(lines > 10, "only [%i] dark grid pixels were drawn", lines);
    zox_tst_check(open > size.x * size.y / 4, "grid lines covered the cells; only [%i] open pixels remain", open);
    free(pixels);
}

#include "lifecycle.c"

void zox_tsts_zixel(void) {
    zox_tst_add("zixel_tilemap_lifecycle", zixel_lifecycle_ready, zixel_lifecycle_check, 45);
    zox_tst_add("zixel_grid", zox_tst_zixel_grid_ready, zox_tst_zixel_grid_check, 30);
    zox_tst_set_setup("zixel_grid", zox_tst_zixel_grid_setup, 0);
}
