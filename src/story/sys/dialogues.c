// each of the realm's quests' dialogue
void spawn_quest_dialogues(ecs* world, entity realm) {
    for (int i = 0; i < (int) (sizeof(realm_quests) / sizeof(realm_quests[0])); i++) {
        const entity quest = child_named(world, realm, zox_id(Quest), realm_quests[i].name);
        if (!zox_valid(quest)) {
            zox_logw("no realm quest [%s] for its dialogue", realm_quests[i].name);
            continue;
        }
        spawn_quest_dialogue(world, realm, quest, realm_quests[i].lines);
    }
    const entity find = zox_get_link(world, realm, StartingQuestLink);
    if (zox_valid(find)) {
        spawn_quest_dialogue(world, realm, find, find_quest_lines);
    }
}

// its merchants': greeting, the offer of what's in hand (the ware and its price), paid, too few coins, said no to
static const char* const merchant_lines[5] = { "Come in, come in! See something you like, bring it over.", "A fine choice! That's %s.",
    "Pleasure doing business. It's yours!", "Your purse is a little light for that, my friend. Back it goes.", "No trouble. I'll put it back for you." };

void dialogue_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateDialogues), counter);
        spawn_quest_dialogues(world, e);
        spawn_ware_dialogue(world, e, merchant_lines);
        {
            byte texts_count = 2;
            char* texts[] = {
                "...",
                "... I was not programmed to be here",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 3;
            char* texts[] = {
                "Have you considered buying Zoxel?",
                "...",
                "...I am literally already here",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 3;
            char* texts[] = {
                "Welcome Traveler",
                "Cajeet Greets you.",
                "May the Sun God bless thee.",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 5;
            char* texts[] = {
                "Greetings traveler..",
                "...",
                "....",
                "...",
                "Well.. get going then."
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 4;
            char* texts[] = {
                "Well, well, well...",
                "Look what the cat dragged in, ay..",
                "Leave me be mortal.",
                "Come back with cookies.",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 2;
            char* texts[] = {
                "Hail Penguin",
                "Mr Penguin Watches you.",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 3;
            char* texts[] = {
                "I am weary of the black bird",
                "....",
                "We all should be",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        {
            byte texts_count = 7;
            char* texts[] = {
                "Helll",
                "oooo",
                "I...",
                "Go...",
                "...by...",
                "...by",
                "......bye",
            };
            entity dialogue = spawn_dialogue_tree_texts(
                world,
                e,
                texts,
                texts_count).x;
            zox_add(dialogue, Greetings);
        }
        zox_logv("Realm [dialogues] [X] spawned.");
    }
    zox_sys_on_end();
} zoxd_system(dialogue_realm_spawn_system);

// a realm starts generating (core Generating): its dialogues are work to do
void realm_dialogues_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateDialogues));
}
