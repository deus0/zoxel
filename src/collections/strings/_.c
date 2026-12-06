// Text byte conversions shared by UI, names, networking and file formats; no renderer dependencies
#include "dat/zascii.c"
#include "fun/convert_from_ascii.c"
#include "fun/convert_to_ascii.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_strings(ecs* world) {
    zox_module(strings);
#ifdef zox_tests
    zox_tsts_strings();
#endif
}
