// tst: arg_numbers, parse_arg_number (src/_/args/_.c) takes plain, negative, float and exponent numbers and
//  rejects empty, text, mixed and non finite text, leaving a value set before it untouched when it rejects
//  - run: bash bsh/tst.sh arg_numbers
static void zox_tst_arg_numbers_check(ecs* world) {
    (void) world;
    double value = 0;
    zox_tst_check(parse_arg_number("12", &value) == 1 && value == 12, "'12' gave [%f], not 12", value);
    zox_tst_check(parse_arg_number("-3.5", &value) == 1 && value == -3.5, "'-3.5' gave [%f], not -3.5", value);
    zox_tst_check(parse_arg_number("1e3", &value) == 1 && value == 1000, "'1e3' gave [%f], not 1000", value);
    const char* bad[] = { "", "abc", "12abc", "nan", "inf" };
    for (int i = 0; i < 5; i++) {
        value = 99;
        const byte ok = parse_arg_number(bad[i], &value);
        zox_tst_check(ok == 0 && value == 99, "'%s' gave [%i] and left [%f], not 0 and 99", bad[i], ok, value);
    }
}

static byte zox_tst_arg_numbers_ready(ecs* world) {
    (void) world;
    return 1;
}
