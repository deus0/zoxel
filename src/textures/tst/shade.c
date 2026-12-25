// tst: texture_shade, the nodes shading a model's picture by its depths (gen/shade.c), on hand made ones
//  - a slab with a lower half: 8 x 8 in the middle of 12 x 12, its right half 3 voxels further in
//  - shade: no depth, no change; its top left lighter than its bottom right; the pixels at the step's foot darker than
//    those past it; its silhouette's edge lighter with a rim than without, on both sides; its alpha kept
//  - no amounts, no change
//  - outline: a ring round it (36 pixels), over a glow, none of the picture's own pixels
//  - glow: strongest in the middle, softer out, none in the corners; over what's drawn no less opaque; no alpha, none
//  - run: bash bsh/tst.sh texture_shade
#define zox_tst_shade_side 12

static void zox_tst_shade_picture(color* data, byte* depths) {
    memset(data, 0, sizeof(color) * zox_tst_shade_side * zox_tst_shade_side);
    memset(depths, 0, zox_tst_shade_side * zox_tst_shade_side);
    for (int y = 2; y < 10; y++) {
        for (int x = 2; x < 10; x++) {
            data[y * zox_tst_shade_side + x] = (color) { 120, 120, 120, 200 };
            depths[y * zox_tst_shade_side + x] = x < 6 ? 1 : 4;
        }
    }
}

static inline int zox_tst_shade_at(const color* data, int x, int y) {
    return data[y * zox_tst_shade_side + x].r;
}

void zox_tst_texture_shade_check(ecs* world) {
    (void) world;
    enum { count = zox_tst_shade_side * zox_tst_shade_side };
    const int2 size = int2_single(zox_tst_shade_side);
    color plain[count], shaded[count], rimmed[count];
    byte depths[count];
    zox_tst_shade_picture(plain, depths);
    zox_tst_shade_picture(shaded, depths);
    draw_texture_shade(shaded, depths, size, 0, 0, 0);
    zox_tst_check(!memcmp(plain, shaded, sizeof(plain)), "shaded by nothing it changed");
    draw_texture_shade(shaded, depths, size, 0.4f, 0.5f, 0);
    zox_tst_shade_picture(rimmed, depths);
    draw_texture_shade(rimmed, depths, size, 0.4f, 0.5f, 0.4f);
    int clear = 0, alpha = 0, edges = 0, inside = 0;
    for (int i = 0; i < count; i++) {
        const int x = i % size.x, y = i / size.x;
        clear += !depths[i] && !color_equal(rimmed[i], color_clear);
        alpha += depths[i] && rimmed[i].a != 200;
        const byte edge = x == 2 || y == 2 || x == 9 || y == 9;
        edges += depths[i] && edge && rimmed[i].r <= shaded[i].r;
        inside += depths[i] && !edge && !color_equal(rimmed[i], shaded[i]);
    }
    zox_tst_check(!clear, "[%i] pixels of nothing were shaded", clear);
    zox_tst_check(!alpha, "[%i] pixels lost their alpha", alpha);
    zox_tst_check(!edges && !inside, "the rim left [%i] edge pixels as dark and changed [%i] inside", edges, inside);
    // rows go up: the top left is the last row's first
    const int lit = zox_tst_shade_at(shaded, 2, 9), away = zox_tst_shade_at(shaded, 9, 2);
    zox_tst_check(lit > 120 && away < 120, "the top left [%i] isn't lit, or the bottom right [%i] not dark", lit, away);
    zox_tst_check(zox_tst_shade_at(shaded, 3, 8) > zox_tst_shade_at(shaded, 3, 3), "a flat's top isn't lighter than its bottom");
    // creases alone
    zox_tst_shade_picture(shaded, depths);
    draw_texture_shade(shaded, depths, size, 0, 0.5f, 0);
    const int foot = zox_tst_shade_at(shaded, 6, 5), past = zox_tst_shade_at(shaded, 8, 5), over = zox_tst_shade_at(shaded, 5, 5);
    zox_tst_check(foot < past && past == 120 && over == 120, "the step's foot [%i] isn't darker than past it [%i] and over it [%i]",
        foot, past, over);
    // a glow, then a ring round the picture over it
    const color glow = { 40, 200, 80, 200 };
    color data[count];
    memset(data, 0, sizeof(data));
    draw_texture_glow(data, size, color_clear, 1);
    zox_tst_check(is_color_null(data[5 * size.x + 5]), "a glow of no alpha drew");
    draw_texture_glow(data, size, glow, 1);
    const byte middle = data[5 * size.x + 5].a, out = data[5 * size.x + 1].a;
    zox_tst_check(middle > 150 && out > 0 && out < middle && !data[0].a, "a glow is [%i] in the middle, [%i] by its side, [%i] in a corner",
        middle, out, data[0].a);
    draw_texture_outline_depth(data, depths, size, color_red, 1);
    int ring = 0, own = 0;
    for (int i = 0; i < count; i++) {
        ring += color_equal(data[i], color_red);
        own += depths[i] && color_equal(data[i], color_red);
    }
    zox_tst_check(ring == 36 && !own, "a ring of [%i] pixels, [%i] over the picture", ring, own);
    draw_texture_glow(plain, size, glow, 1);
    zox_tst_check(plain[5 * size.x + 5].a == 200 && plain[5 * size.x + 5].g > 120, "a glow over a picture didn't tint it");
}
