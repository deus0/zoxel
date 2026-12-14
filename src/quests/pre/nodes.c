// quest nodes of a dialogue graph: a prefab a kind, children of the nodes' node prefab (as speech and model nodes),
//  their tags there; an instance links its quest and names itself (ins/nodes.c)
static entity spawn_prefab_node_quest(ecs* world, const char* prefab_name, entity kind, entity kind2) {
    zox_prefab_child(prefab_node);
    zox_set_name_spawned(world, e, prefab_name);
    zox_add_id(e, kind);
    zox_add_id(e, kind2);
    return e;
}
