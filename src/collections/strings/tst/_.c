// tst: strings, ASCII/zext round trips and owned conversion/string buffers
static byte zox_tst_strings_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_strings_check(ecs* world) {
    (void) world;
    int wrong = 0;
    for (char c = 32; c < 127; c++) {
        wrong += convert_to_ascii(convert_ascii(c)) != c;
    }
    zox_tst_check(!wrong, "[%i] printable ASCII characters did not round trip", wrong);

    const char* expected = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,!?-:\n";
    wrong = 0;
    for (int i = 0; expected[i]; i++) {
        wrong += convert_to_ascii(convert_ascii(expected[i])) != expected[i];
    }
    zox_tst_check(!wrong, "[%i] dialogue characters did not round trip", wrong);

    uint length = 0;
    byte* converted = convert_text_data(expected, &length);
    zox_tst_check(converted && length == strlen(expected), "text conversion lost its bytes or length");
    if (converted) {
        char* restored = convert_to_ascii_text_at(converted, length, 0);
        zox_tst_check(!strcmp(restored, expected), "the converted text did not restore to the input");
        free(restored);
        free(converted);
    }

    converted = convert_text_data("", &length);
    zox_tst_check(length == 0, "empty text has length [%u]", length);
    free(converted);
    converted = convert_text_data(NULL, &length);
    zox_tst_check(length == 0, "NULL text has length [%u]", length);
    free(converted);

    byte* prefixed = convert_from_ascii_text_at("abc", 4);
    zox_tst_check(prefixed && convert_to_ascii(prefixed[4]) == 'a' && convert_to_ascii(prefixed[6]) == 'c',
        "prefixed ASCII conversion wrote the wrong bytes");
    free(prefixed);

    string_data key = new_string_data("key");
    string_data cloned = new_string_data_clone(key.value);
    zox_tst_check(key.length == cloned.length && !strcmp(key.value, cloned.value), "cloned string data differs");
    free((char*) cloned.value);

    char* copy = zox_copy_string("owned");
    zox_tst_check(copy && !strcmp(copy, "owned") && !zox_copy_string(NULL), "string copying has the wrong ownership");
    free(copy);
}

void zox_tsts_strings(void) {
    zox_tst_add("strings", zox_tst_strings_ready, zox_tst_strings_check, 30);
}
