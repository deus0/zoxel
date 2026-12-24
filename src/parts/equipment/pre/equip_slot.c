entity spawn_equip_slot(
    ecs* world,
    entity parent,
    byte anchor,
    byte slot_type)
{
    entity e = spawn_attach_slot(
        world,
        parent,
        anchor);
    zox_set_unique_name(e, "equip_slot");
    zox_add(e, EquipSlot);
    zox_setv(e, SlotType, slot_type);
    set_TooltipText(world, e, slot_type_name(slot_type));
    return e;
}
