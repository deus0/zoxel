zox_tag(Quest);
zox_tag(GenerateQuests);  // a realm's quests to make: its work
zox_tag(QuestDoing);
zox_tag(QuestGiving);
zox_tag(QuestGiver);
zox_tag(QuestDone);
zox_tag(QuestHandedin);
zox_tag(QuestHandinRequested); // a user quest to hand in (sys/handin.c)
zox_tag(QuestRewarded);         // a handed in user quest that gave its reward, once
zox_tag(QuestRewardRequested);  // a user quest to reward (sys/handin.c)
zox_tag(QuestGiven);
zox_tag(SlayQuest);
zox_tag(CollectQuest);       // hold QuestTarget of its realm quest's item (ItemLink), taken as it's handed in
zox_tag(FindQuest);          // done by talking to someone in a town (quests_found_town)
zox_tag(NodeActionQuest);
zox_tag(NodeGiveQuest);
zox_tag(NodeHandinQuest);     // takes its items
zox_tag(NodeRewardQuest);     // gives its reward, after (its items' slots are free)
zox_tag(NodeHasQuest);
zox_tag(NodeHasQuestStarted);
zox_tag(NodeHasQuestDone);
zox_tag(NodeHasQuestHandedin);
zoxc_byte(QuestValue);
zoxc_byte(QuestTarget);
zoxc_byte(QuestRewardCount);  // how many of its QuestRewardLink item it gives, handed in
zoxc_byte(QuestCoins);        // how many of its QuestCoinLink coin it pays, handed in (its xp: stats' ExperienceValue)
// Links
zox_tag(QuestLink);
zox_tag(StartingQuestLink);   // a realm -> the quest its players start with (not one quest givers offer)
zox_tag(QuestRewardLink);     // a realm quest -> the item it rewards (give_quest_reward)
zox_tag(QuestCoinLink);       // a realm quest -> the coin item it pays (its own: a quest's reward and its money)

void zox_components_quests(ecs* world) {
    zoxd_tag(Quest);
    zoxd_tag_event(GenerateQuests);
    zoxd_tag(QuestDoing);
    zoxd_tag(QuestGiving);
    zoxd_tag(QuestGiver);
    zoxd_tag(QuestGiven);
    zoxd_tag(SlayQuest);
    zoxd_tag(CollectQuest);
    zoxd_tag(FindQuest);
    zoxd_tag(NodeActionQuest);
    zoxd_tag(NodeGiveQuest);
    zoxd_tag(NodeHasQuest);
    zoxd_tag(NodeHandinQuest);
    zoxd_tag(NodeRewardQuest);
    zoxd_tag(NodeHasQuestStarted);
    zoxd_tag(NodeHasQuestDone);
    zoxd_tag(NodeHasQuestHandedin);
    zoxd_byte(QuestValue);
    zoxd_byte(QuestTarget);
    zoxd_byte(QuestRewardCount);
    zoxd_byte(QuestCoins);
    // Propreties
    zoxd_tag(QuestDone);
    zoxd_tag(QuestHandedin);
    zoxd_tag(QuestHandinRequested);
    zoxd_tag(QuestRewarded);
    zoxd_tag(QuestRewardRequested);
    // Links
    zoxd_nf_link(QuestLink);
    zoxd_nf_link(StartingQuestLink);
    zoxd_nf_link(QuestRewardLink);
    zoxd_nf_link(QuestCoinLink);
    // a character's progress, saved in its journal (saves)
    zox_add(zox_id(QuestValue), Saved);
    zox_add(zox_id(QuestDoing), Saved);
    zox_add(zox_id(QuestDone), Saved);
    zox_add(zox_id(QuestHandedin), Saved);
    zox_add(zox_id(QuestRewarded), Saved);
    zox_add(zox_id(QuestGiven), Saved);
}
