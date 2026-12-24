// a speech node saying line after node, returns it
static inline entity link_speech(ecs* world, entity node, const char* line) {
    const entity speech = spawn_node_speech(world, line);
    new_link_single_node(world, node, speech);
    return speech;
}

// a choice after node (spawn_node_option), returns it
static inline entity link_option(ecs* world, entity node, const char* label) {
    const entity option = spawn_node_option(world, label);
    new_link_single_node(world, node, option);
    return option;
}

// a quest's dialogue (its root a QuestDialogue linked to its quest, QuestLink) under parent: greets, then
//  - without the quest: leads on, asks, Accept gives it and says it's given, Decline says lines[8] (asked again later)
//  - doing it: says it's still to do
//  - done it: says so, hands it in, rewards, says bye; handed in already: says it's done
//  - lines: greet, lead on, ask, given, still doing, done (and after handed in), reward, bye, declined
entity spawn_quest_dialogue(ecs* world, entity parent, entity quest, const char* const* lines) {
    const entity root = spawn_node_speech(world, lines[0]);
    zox_add(root, QuestDialogue);
    zox_add(root, Dialogue);
    zox_set_parent(world, root, parent);
    zox_link(world, root, QuestLink, quest);
    const entity has_quest = spawn_node_has_quest(world, quest);
    new_link_single_node(world, root, has_quest);
    // no quest, offer it: Accept first, the default edge (next pressed)
    const entity leadon = spawn_node_speech(world, lines[1]);
    zox_add(leadon, NodeFalse);
    new_link_single_node(world, has_quest, leadon);
    const entity ask = link_speech(world, leadon, lines[2]);
    const entity give = spawn_node_give_quest(world, quest);
    new_link_single_node(world, link_option(world, ask, "Accept"), give);
    link_speech(world, give, lines[3]);
    link_speech(world, link_option(world, ask, "Decline"), lines[8]);
    // has it, done?
    const entity has_done = spawn_node_has_quest_done(world, quest);
    zox_add(has_done, NodeTrue);
    new_link_single_node(world, has_quest, has_done);
    const entity doing = spawn_node_speech(world, lines[4]);
    zox_add(doing, NodeFalse);
    new_link_single_node(world, has_done, doing);
    // done, handed in?
    const entity has_handedin = spawn_node_has_quest_handedin(world, quest);
    zox_add(has_handedin, NodeTrue);
    new_link_single_node(world, has_done, has_handedin);
    const entity done = spawn_node_speech(world, lines[5]);
    zox_add(done, NodeFalse);
    new_link_single_node(world, has_handedin, done);
    const entity reward = link_speech(world, done, lines[6]);
    const entity handin = spawn_node_handin_quest(world, quest);
    new_link_single_node(world, reward, handin);
    // its items taken first, then its reward has their slots
    const entity rewarded = spawn_node_reward_quest(world, quest);
    new_link_single_node(world, handin, rewarded);
    link_speech(world, rewarded, lines[7]);
    // a talk ended between the two: the next one rewards it (nothing if it has been)
    const entity owed = spawn_node_reward_quest(world, quest);
    zox_add(owed, NodeTrue);
    new_link_single_node(world, has_handedin, owed);
    link_speech(world, owed, lines[5]);
    return root;
}
