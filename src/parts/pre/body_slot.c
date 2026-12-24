entity spawn_body_slot(
    ecs* world,
    entity parent,
    byte anchor,
    byte slot_type)
{
    entity e = spawn_attach_slot(
        world,
        parent,
        anchor);
    zox_set_unique_name(e, "body_slot");
    zox_add(e, BodySlot);
    zox_setv(e, SlotType, slot_type);
    set_TooltipText(world, e, slot_type_name(slot_type));
    return e;
}
