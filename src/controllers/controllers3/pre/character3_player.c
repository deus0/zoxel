entity spawn_prefab_character3_player(
    ecs *world,
    entity prefab)
{
    zox_prefab_child(prefab);
    zox_prefab_name("character3_player");
    zox_set_persistent_name(world, e, "character3_player");   // its saved characters name it (saves: a prefab's path)
    zox_add(e, PlayerCharacter);
    zox_set(e, BattleTime, { 0 });
    zox_add(e, GizmoOwner); // raycast gizmos
    // disable until loaded terrain
    // zox_add(e, DisableMovement);
    zox_setv(e, FlyMode, 0);
    zox_add(e, BlockSoundTrigger);
    zox_add(e, Footsteps);
    zox_setv(e, FootstepDistance, 0);
    // Controller
    zox_setv(e, Movement3, float3_zero);
    // Input Triggers
    zox_setv(e, TriggerActionB, 0);
    zox_setv(e, TriggerActionE, 0);
    // Saves
    zox_add(e, Saver);
    zox_setv(e, SavedPlace, float4_zero);    // where its journal last heard it was (characters3/sys/saving.c)
    zox_add(e, SaveIdentify);    // instances get their persistent ID (saves/sys/identify.c)
    // Pickups
    zox_add(e, PickUpperer);
    zox_add(e, SphereCollider);
    zox_setv(e, SphereRadius, player_pickup_radius);
    zox_setv(e, CollisionDisabled, 0);
    // Debug
    if (auto_player) {
        zox_add(e, Npc);
        zox_add(e, Jumper);
        zox_set(e, Behaviour, { zox_behaviour_idle });
        zox_set(e, DefaultBehaviour, { zox_behaviour_wander });
        zox_set(e, MoveForwards, { 0 });
        zox_set(e, RotateTowards, { 0 });
        zox_set(e, MoveSpeed, { 4 });
        zox_set(e, TargetPosition, { float3_zero });
    }
    // Spawn Actionbar slots
    entity actionbar = spawn_slots(world, e, 10);
    slots_saved(world, actionbar, "actionbar");
    zox_add(actionbar, Actionbar);
    zox_add(actionbar, ClickOnTap);
    // Spawn inventory slots
    entity inventory = spawn_slots(world, e, 16);
    slots_saved(world, inventory, "inventory");
    zox_add(inventory, Inventory);
    // Spawn Skillbook slots
    entity skillbook = spawn_slots(world, e, 16);
    slots_saved(world, skillbook, "skillbook");
    zox_add(skillbook, Skillbook);
    // Spawn Crafting Slots
    entity craftspace = spawn_slots(world, e, 10);
    slots_saved(world, craftspace, "craftspace");
    zox_add(craftspace, Craftspace);
    return e;
}
