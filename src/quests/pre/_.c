entity prefab_quest;
entity prefab_node_give_quest;
entity prefab_node_handin_quest;
entity prefab_node_reward_quest;
entity prefab_node_has_quest;
entity prefab_node_has_quest_done;
entity prefab_node_has_quest_handedin;

#include "quest.c"
#include "nodes.c"

void zox_prefabs_quests(ecs *world) {
    prefab_quest = spawn_prefab_quest(world);
    prefab_node_give_quest = spawn_prefab_node_quest(world, "prefab_node_give_quest",
        zox_id(NodeActionQuest), zox_id(NodeGiveQuest));
    prefab_node_handin_quest = spawn_prefab_node_quest(world, "prefab_node_handin_quest",
        zox_id(NodeActionQuest), zox_id(NodeHandinQuest));
    prefab_node_reward_quest = spawn_prefab_node_quest(world, "prefab_node_reward_quest",
        zox_id(NodeActionQuest), zox_id(NodeRewardQuest));
    prefab_node_has_quest = spawn_prefab_node_quest(world, "prefab_node_has_quest",
        zox_id(NodeHasQuest), zox_id(NodeHasQuestStarted));
    prefab_node_has_quest_done = spawn_prefab_node_quest(world, "prefab_node_has_quest_done",
        zox_id(NodeHasQuest), zox_id(NodeHasQuestDone));
    prefab_node_has_quest_handedin = spawn_prefab_node_quest(world, "prefab_node_has_quest_handedin",
        zox_id(NodeHasQuest), zox_id(NodeHasQuestHandedin));
}
