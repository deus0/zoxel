zoxc_byte(CombatState);
zoxc_float(Damage);
zoxc_double(LastCombatTime);
zox_tag(AttackerLink);
zox_tag(JustHit);    // event tag, added when hit, removed by observer

void zox_components_combat(ecs* world) {
    zoxd_byte(CombatState);
    zoxd_float(Damage);
    zoxd_double(LastCombatTime);
    zoxd_nf_link(AttackerLink);
    zoxd_tag(JustHit);
}

#include "sta/_.c"
#include "pre/_.c"
#include "sys/_.c"
#include "fun/_.c"
#include "dbg/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_combat(ecs* world) {
    zox_module(combat);
    zox_components_combat(world);
    zox_systems_combat(world);
    spawn_prefabs_combat(world);
    zox_events_combat(world);
#ifdef zox_tests
    zox_tsts_combat();
#endif
}
