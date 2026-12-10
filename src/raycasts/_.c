//zoxc_byte(RaycasterResult);
//zoxc_entity(Target);       //! A target entity for the Raycaster
zoxc_int2(Raycaster);               //! Contains the raycast mouse position
zoxc_float3(RaycastOrigin);
zoxc_float3(RaycastNormal);
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_raycasts(ecs* world) {
    zox_module(raycasts);
    zoxd_int2(Raycaster);
    //zoxd_byte(RaycasterResult);
    //zoxd_entity(Target);
    zoxd_float3(RaycastOrigin);
    zoxd_float3(RaycastNormal);
    zox_systems_raycasts(world);
    prefab_set_game_prefabs(world);
#ifdef zox_tests
    zox_tsts_raycasts();
#endif
}
