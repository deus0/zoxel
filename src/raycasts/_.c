//zoxc_byte(RaycasterResult);
//zoxc_entity(Target);       //! A target entity for the Raycaster
zoxc_int2(Raycaster);               //! Contains the raycast mouse position
zoxc_float3(RaycastOrigin);
zoxc_float3(RaycastNormal);
zox_tag(RaycastHanded);    // its rays are XR hands' (xr): its own (its camera's) isn't cast, it's its right hand's, its
                           //  left hand's uses (TriggerActionB) are that hand's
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
    zoxd_tag(RaycastHanded);
    zox_systems_raycasts(world);
    prefab_set_game_prefabs(world);
#ifdef zox_tests
    zox_tsts_raycasts();
#endif
}
