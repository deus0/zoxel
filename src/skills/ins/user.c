entity spawn_user_skill(ecs* world, entity parent, entity prefab) {
    entity e = zox_ins_named(world, prefab);
    if (parent) {
        zox_set_parent_non_fragment(world, e, parent);  // per parent tables otherwise (tst tables_stream)
        save_identify_child(world, e, parent);     // a saved character's skill is saved too
    }
    return e;
}
