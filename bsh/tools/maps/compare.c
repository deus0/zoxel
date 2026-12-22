// Two dumps, before and after a change: what changed on each map over the old one dimmed, their numbers side by side
//  - changed_<map>.png: a map of values (heights) red where it rose and blue where it fell, brighter the more; any
//    other in its new colours, magenta where they're too dark to see

#define dimmed 0.3f
#define least_bright 80         // of what changed

static const color gone_dark = { 230, 40, 200, 255 };

static const Map* find_map(const Dump* d, const char* name) {
    for (int i = 0; i < d->maps_count; i++) if (!strcmp(d->maps[i].name, name)) return &d->maps[i];
    return NULL;
}

// a colour's value on a map of values, -1 if it's one of names
static int value_of(const Dump* d, const char* map, uint c) {
    int value = -1, names = 0, values = 0;
    for (int i = 0; i < d->keys_count; i++) {
        const Key* key = &d->keys[i];
        if (strcmp(key->map, map)) continue;
        values++;
        names += i == 0 || strcmp(key->map, key[-1].map) || strcmp(key->name, key[-1].name);
        if (key->c == c && value < 0) value = key->value;
    }
    return names < values ? value : -1;
}

static int most_value(const Dump* d, const char* map) {
    int most = 1;
    for (int i = 0; i < d->keys_count; i++) if (!strcmp(d->keys[i].map, map) && d->keys[i].value > most) most = d->keys[i].value;
    return most;
}

// the cells that differ, drawn
static long compare_map(const Dump* before, const Dump* after, const Map* a, const Map* b, const char* out) {
    const size_t count = (size_t) a->size.x * a->size.y;
    const int most = most_value(after, b->name);
    byte* image = malloc(count * 3);
    long changed = 0;
    uint last_a = 0, last_b = 0;    // the colours last looked up
    int value_a = value_of(before, a->name, 0), value_b = value_of(after, b->name, 0);
    for (size_t i = 0; i < count; i++) {
        const uint from = a->cells[i], to = b->cells[i];
        byte* p = &image[i * 3];
        if (from == to) {
            memset(p, brightness(from) * dimmed, 3);
            continue;
        }
        changed++;
        if (from != last_a) value_a = value_of(before, a->name, last_a = from);
        if (to != last_b) value_b = value_of(after, b->name, last_b = to);
        if (value_a < 0 || value_b < 0) {
            const color c = brightness(to) < least_bright ? gone_dark : (color) { to >> 16, to >> 8, to, 255 };
            p[0] = c.r, p[1] = c.g, p[2] = c.b;
            continue;
        }
        const int off = value_b - value_a;
        const int bright = least_bright + (255 - least_bright) * fminf(1, abs(off) * 8.0f / most);
        p[0] = off > 0 ? bright : 20, p[1] = 40, p[2] = off > 0 ? 20 : bright;
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/changed_%s.png", out, a->name);
    if (!zox_save_png(path, image, a->size.x, a->size.y)) fprintf(stderr, "!! couldn't write [%s]\n", path);
    free(image);
    return changed;
}

static void print_beside_row(const Stat* s, const Stat* a, const Stat* b) {
    char texts[3][64] = { "-", "-", "" };
    if (a) stat_text(texts[0], sizeof(texts[0]), a->value, a->unit);
    if (b) stat_text(texts[1], sizeof(texts[1]), b->value, b->unit);
    const double off = (b ? b->value : 0) - (a ? a->value : 0);
    if (fabs(off) >= 0.05) {
        stat_text(texts[2] + (off > 0), sizeof(texts[2]) - 1, off, s->unit);
        if (off > 0) texts[2][0] = '+';
    }
    printf("  %-32s %14s %14s %14s\n", s->name, texts[0], texts[1], texts[2]);
}

// a group at a time: the after's, then what only the before has
static void print_beside(const Stats* before, const Stats* after) {
    const Stats* sides[2] = { after, before };
    printf("%-34s %14s %14s %14s\n", "", "before", "after", "change");
    for (int side = 0; side < 2; side++) for (int i = 0; i < sides[side]->count; i++) {
        const char* group = sides[side]->list[i].group;
        int listed = side && find_group(after, group);
        for (int j = 0; j < i; j++) listed |= !strcmp(sides[side]->list[j].group, group);
        if (listed) continue;
        printf("%s\n", group);
        for (int k = side; k < 2; k++) for (int j = 0; j < sides[k]->count; j++) {
            const Stat* s = &sides[k]->list[j];
            const Stat* a = find_stat(before, group, s->name);
            const Stat* b = find_stat(after, group, s->name);
            if (!strcmp(s->group, group) && (!k || !b)) print_beside_row(s, a, b);
        }
    }
}

static int compare_main(const char* before_folder, const char* after_folder, const char* out) {
    const Dump before = load_dump(before_folder), after = load_dump(after_folder);
    const Stats before_stats = load_stats(before_folder), after_stats = load_stats(after_folder);
    Stats changes = { 0 };
    printf("before [%s]\nafter  [%s]\nchanged\n", before_folder, after_folder);
    for (int i = 0; i < before.maps_count; i++) {
        const Map* a = &before.maps[i];
        const Map* b = find_map(&after, a->name);
        if (!b || a->size.x != b->size.x || a->size.y != b->size.y) {
            printf("  %-20s %s\n", a->name, b ? "another size" : "only before");
            continue;
        }
        const double share = compare_map(&before, &after, a, b, out) * 100.0 / ((double) a->size.x * a->size.y);
        printf("  %-20s %6.2f%%\n", a->name, share);
        add_stat(&changes, "changed", a->name, share, "%");
    }
    for (int i = 0; i < after.maps_count; i++) if (!find_map(&before, after.maps[i].name)) printf("  %-20s only after\n", after.maps[i].name);
    print_beside(&before_stats, &after_stats);
    save_stats(out, &changes);
    return 0;
}
