entity prefab_node_speech;
entity prefab_process_dialogue;
entity prefab_dialogue_text;

#include "node.c"
#include "process.c"
#include "ui.c"

void zox_prefabs_dialogues(ecs* world) {
    prefab_node_speech = spawn_prefab_node_speech(
        world,
        prefab_node);
    prefab_process_dialogue = spawn_prefab_process_dialogue(
        world,
        prefab_process);
    prefab_dialogue_text = spawn_prefab_dialogue_text(
        world,
        prefab_text);
    // its 3D twin (a 3D hud's dialogue): it'd be prefab_text's, untyped (Quest: its Next never came)
    zox_setv(prefab_dialogue_text, Prefab3, spawn_prefab_dialogue_text(world, zox_getv(prefab_text, Prefab3)));
}
