entity spawn_user_item_body(
    ecs *world,
    entity parent,
    entity base_item,
    byte slot)
{
    entity e = spawn_user_item(world, parent, base_item);
    zox_remove(e, SaveIdentify);    // body parts regenerate from the realm each load, unsaved
    zox_setv(e, SlotType, slot);
    zox_link(world, e, PartDefinitionLink, base_item);
    zox_setv(e, BlockPosition, int3_zero);
    return e;
}
