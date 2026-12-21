void set_children_render_disabled(
    ecs *world,
    entity e,
    byte disabled)
{
    zox_set_tag(e, Invisible, disabled);
    iter it2 = zox_children(world, e);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e2 = it2.entities[j];
            set_children_render_disabled(
                world,
                e2,
                disabled);
        }
    }
}
