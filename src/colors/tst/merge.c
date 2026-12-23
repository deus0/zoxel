// tst: color_rgbs_merge, pure logic for src/colors/fun/color_rgb.c (no world, no gpu)
//  - merging to fewer colours keeps the two closest as their halfway average, and map says where each ended up
//  - merging to the same count changes nothing
//  - a long list merged to 255 keeps every colour's red within 8 of its merged one's
//  - run: bash bsh/tst.sh color_rgbs_merge

byte zox_tst_colors_merge_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_colors_merge_check(ecs* world) {
    (void) world;
    // four colours, two of them alike reds, merged to three: the close pair becomes their average
    color_rgb four[] = { { 200, 0, 0 }, { 0, 0, 200 }, { 210, 0, 0 }, { 0, 200, 0 } };
    int map[4];
    const int left = color_rgbs_merge(four, 4, 3, map);
    zox_tst_check(left == 3, "four merged to three leaves [%i], wants 3", left);
    zox_tst_check(map[0] == map[2], "the close reds map to [%i] and [%i], wants the same", map[0], map[2]);
    const color_rgb merged = four[map[0]];
    zox_tst_check(merged.r == 205 && merged.g == 0 && merged.b == 0,
        "the close reds merged is [%i %i %i], wants [205 0 0]", merged.r, merged.g, merged.b);
    const color_rgb blue = four[map[1]];
    zox_tst_check(blue.r == 0 && blue.g == 0 && blue.b == 200,
        "blue still maps to [%i %i %i], wants [0 0 200]", blue.r, blue.g, blue.b);
    const color_rgb green = four[map[3]];
    zox_tst_check(green.r == 0 && green.g == 200 && green.b == 0,
        "green still maps to [%i %i %i], wants [0 200 0]", green.r, green.g, green.b);
    // the same four merged to four: nothing changes
    const color_rgb originals[] = { { 200, 0, 0 }, { 0, 0, 200 }, { 210, 0, 0 }, { 0, 200, 0 } };
    color_rgb same[] = { { 200, 0, 0 }, { 0, 0, 200 }, { 210, 0, 0 }, { 0, 200, 0 } };
    int ids[4];
    const int all = color_rgbs_merge(same, 4, 4, ids);
    zox_tst_check(all == 4, "four merged to four leaves [%i], wants 4", all);
    int kept = 1;
    for (int i = 0; i < 4; i++) {
        kept = kept && ids[i] == i;
        kept = kept && same[i].r == originals[i].r && same[i].g == originals[i].g && same[i].b == originals[i].b;
    }
    zox_tst_check(kept, "four merged to four is changed, map is not [0 1 2 3]");
    // 300 colours merged to 255: every map value is under 255, and every red stays within 8 of its merged one's
    color_rgb many[300], before[300];
    int big_map[300];
    for (int i = 0; i < 300; i++) {
        before[i] = many[i] = (color_rgb) { (byte) (i % 256), (byte) (i / 256 * 90), 0 };
    }
    const int less = color_rgbs_merge(many, 300, 255, big_map);
    zox_tst_check(less == 255, "300 merged to 255 leaves [%i], wants 255", less);
    int under = 1, alike = 1;
    for (int i = 0; i < 300; i++) {
        under = under && big_map[i] >= 0 && big_map[i] < 255;
        const int d = before[i].r - many[big_map[i]].r;
        alike = alike && (d < 0 ? -d : d) <= 8;
    }
    zox_tst_check(under, "a map value is past the list after merging 300 to 255");
    zox_tst_check(alike, "a colour's red is more than 8 from its merged one's after merging 300 to 255");
}

void zox_tsts_colors_merge(ecs* world) {
    (void) world;
    zox_tst_add("color_rgbs_merge", zox_tst_colors_merge_ready, zox_tst_colors_merge_check, 30);
}
