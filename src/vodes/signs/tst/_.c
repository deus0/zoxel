#include "state.c"
#include "place.c"
#include "words.c"

void zox_tsts_signs(ecs* world) {
    zoxd(TstSign);
    zox_tst_add("sign_place", zox_tst_sign_place_ready, zox_tst_sign_place_check, 60);
    zox_tst_set_args("sign_place", "--window 128x128");
    zox_tst_set_setup("sign_place", NULL, 1);
    zox_tst_add("sign_words", zox_tst_sign_words_ready, zox_tst_sign_words_check, 60);
    zox_tst_set_args("sign_words", "--window 128x128");
    zox_tst_set_setup("sign_words", NULL, 1);
    static const char* app_tests[] = { "sign_place", "sign_words" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
}
