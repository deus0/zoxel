// colours merged till at most max are left: the two closest become the one halfway between them, over and over
//  - each counts as many as were merged into it, so a long ramp doesn't slide into one of its ends
//  - map (count long): where each colour ended up in the merged list; returns how many are left
int color_rgbs_merge(color_rgb* colors, int count, int max, int* map) {
    const int length = count;
    for (int i = 0; i < length; i++) {
        map[i] = i;
    }
    while (count > max && count > 1) {
        int a = 0, b = 1, closest = INT_MAX;
        for (int i = 0; i < count; i++) {
            for (int j = i + 1; j < count; j++) {
                const int r = colors[i].r - colors[j].r, g = colors[i].g - colors[j].g, l = colors[i].b - colors[j].b;
                const int distance = r * r + g * g + l * l;
                if (distance < closest) {
                    closest = distance;
                    a = i;
                    b = j;
                }
            }
        }
        int in_a = 0, in_b = 0;
        for (int i = 0; i < length; i++) {
            in_a += map[i] == a;
            in_b += map[i] == b;
        }
        const int all = in_a + in_b;
        colors[a] = (color_rgb) {
            (colors[a].r * in_a + colors[b].r * in_b + all / 2) / all,
            (colors[a].g * in_a + colors[b].g * in_b + all / 2) / all,
            (colors[a].b * in_a + colors[b].b * in_b + all / 2) / all
        };
        // the last one takes b's place
        count--;
        colors[b] = colors[count];
        for (int i = 0; i < length; i++) {
            map[i] = map[i] == b ? a : map[i] == count ? b : map[i];
        }
    }
    return count;
}
