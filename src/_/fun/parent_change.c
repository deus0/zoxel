// ChildOf emits pair events for both parents. EcsParent replacement needs
// an explicit event to carry the old parent across a deferred update.
static void zox_notify_parent_change(ecs* world, entity child, entity previous, entity parent) {
    if (!zox_has(child, ID)) return;
    const ParentChanged change = { { previous, parent } };
    ecs_enqueue(world, &(ecs_event_desc_t) {
        .event = zox_id(ParentChanged),
        .entity = child,
        .ids = &(ecs_type_t) { .array = (ecs_id_t[]) { zox_id(EcsParent) }, .count = 1 },
        .const_param = &change
    });
}
