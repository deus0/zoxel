entity spawn_node_speech(
    ecs* world,
    const char* text)
{
    zox_instance(prefab_node_speech);
    zox_name("dialogue_node");
    set_DialogueText(world, e, text);
    set_ZoxName(world, e, text);    // its speech, as the editor's graph view shows it (cut at ZoxName's length)
    return e;
}

// a choice after a speech line (its NodeLinks, before the reply): a button named label picks it (dialogue_choose)
entity spawn_node_option(
    ecs* world,
    const char* label)
{
    zox_instance(prefab_node);
    zox_name("dialogue_option");
    zox_add(e, DialogueOptionNode);
    set_ZoxName(world, e, label);
    return e;
}
