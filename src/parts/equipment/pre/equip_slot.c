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
    if (slot_type < slot_names_length) {
        set_TooltipText(world, e, slot_names[slot_type]);
    }
    return e;
}
