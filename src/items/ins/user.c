entity spawn_user_item(
    ecs* world,
    entity parent,
    entity prefab)
{
    entity e = zox_ins_named(world, prefab);
    if (parent) {
        zox_set_parent_non_fragment(world, e, parent);  // per parent tables otherwise (tst tables_stream)
    }
    zox_setv(e, DataStack, stack_data_items);
    return e;
}
