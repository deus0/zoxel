//#define max_settings 256
#include "dat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "eve/arg.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_settings(ecs* world) {
    zox_module(settings);
    zox_components_settings(world);
    zox_on_add(set_setting_arg_event, [none] args.ArgInvoke);
    spawn_prefabs_settings(world);
#ifdef zox_tests
    zox_tsts_settings_args();
#endif
}
