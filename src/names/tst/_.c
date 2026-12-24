// names: the syllable name generator (generate_name) and its system, headless

// whether text is made wholly of syllables (several split, i.e. "monn" or "mo" then "nn": tries each)
static byte zox_tst_name_is_syllables(const char* text) {
    if (!*text) {
        return 1;
    }
    for (byte i = 0; i < syllabells_count; i++) {
        const size_t length = strlen(syllabells[i]);
        if (!strncmp(text, syllabells[i], length) && zox_tst_name_is_syllables(text + length)) {
            return 1;
        }
    }
    return 0;
}

static int zox_tst_name_compare(const void* a, const void* b) {
    return strcmp((const char*) a, (const char*) b);
}

static byte zox_tst_name_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_names_generate_check(ecs* world) {
    (void) world;
    #define zox_tst_name_seeds 1000
    const int seeds = zox_tst_name_seeds;
    static char names[zox_tst_name_seeds][24];
    byte bad_case = 0, bad_parts = 0, bad_length = 0, unstable = 0;
    for (int seed = 0; seed < seeds; seed++) {
        char name[64], again[64];
        generate_name(seed, name);
        generate_name(seed, again);
        const size_t length = strlen(name);
        unstable |= strcmp(name, again) != 0;
        bad_length |= length < 4 || length > 16;  // 2 to 4 syllables, each 2 to 4 letters
        bad_case |= !(name[0] >= 'A' && name[0] <= 'Z');
        char lowered[64];
        strcpy(lowered, name);
        lowered[0] = lowered[0] - 'A' + 'a';
        bad_parts |= !zox_tst_name_is_syllables(lowered);
        snprintf(names[seed], sizeof(names[seed]), "%s", name);
        if (seed < 3) {
            zox_log("[tst] names_generate: seed [%i] [%s]", seed, name);
        }
    }
    qsort(names, seeds, sizeof(names[0]), zox_tst_name_compare);
    int distinct = 1;
    for (int i = 1; i < seeds; i++) {
        distinct += strcmp(names[i], names[i - 1]) != 0;
    }
    zox_log("[tst] names_generate: [%i] distinct names of [%i] seeds", distinct, seeds);
    zox_tst_check(!unstable, "a seed gave two different names");
    zox_tst_check(!bad_length, "a name isn't 2 to 4 syllables long");
    zox_tst_check(!bad_case, "a name doesn't start with a capital");
    zox_tst_check(!bad_parts, "a name isn't made of the syllables");
    zox_tst_check(distinct > seeds / 2, "only [%i] distinct names of [%i] seeds", distinct, seeds);
    zox_tst_check(generate_name(1, NULL) == NULL, "a null buffer wasn't refused");
    char grim[64], grim_again[64];
    generate_grim_name(77, grim, sizeof(grim));
    generate_grim_name(77, grim_again, sizeof(grim_again));
    zox_log("[tst] names_generate: a dungeon [%s]", grim);
    zox_tst_check(strlen(grim) > 5 && !strcmp(grim, grim_again), "a seed gave two grim names, [%s] and [%s]", grim, grim_again);
}

static entity zox_tst_names_named = 0;

static byte zox_tst_names_system_ready(ecs* world) {
    if (!zox_tst_names_named) {
        zox_tst_names_named = zox_new();
        zox_set(zox_tst_names_named, Seed, { 4242 });
        zox_add(zox_tst_names_named, GenerateName);
        zox_set(zox_tst_names_named, ZoxName, { "" });
        return 0;
    }
    zox_tst_waiting = "generate_name_system to name the entity";
    return !zox_has(zox_tst_names_named, GenerateName);
}

static void zox_tst_names_system_check(ecs* world) {
    char expected[64];
    generate_name(4242, expected);
    const char* name = zox_get(zox_tst_names_named, ZoxName)->value;
    zox_tst_check(!strcmp(name, expected), "the system named it [%s], its seed gives [%s]", name, expected);
    zox_delete(zox_tst_names_named);
}

void zox_tsts_names() {
    zox_tst_add("names_generate", zox_tst_name_ready, zox_tst_names_generate_check, 10);
    zox_tst_set_setup("names_generate", NULL, 1);
    zox_tst_add("names_system", zox_tst_names_system_ready, zox_tst_names_system_check, 10);
    zox_tst_set_setup("names_system", NULL, 1);
}
