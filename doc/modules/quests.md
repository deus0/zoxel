# Quests

A realm's quests are prefabs the module gives to characters: quest giving villagers offer them through dialogue nodes
(give, has, handin, reward), and slay, collect and find events count the progress. Handing one in pays its reward (its
QuestRewardLink item, its xp, its QuestCoins); a character's progress is saved in its journal.

## Components
| name | what it holds |
|---|---|
| `Quest`, `QuestDoing`, `QuestGiven`, `QuestDone`, `QuestHandedin` | a quest and its state |
| `QuestGiver`, `QuestGiving`, `QuestHandinRequested`, `QuestRewardRequested`, `QuestRewarded` | a giver; a user quest to hand in, to reward, one that gave its reward once |
| `GenerateQuests` | a realm's quests to make: its work |
| `SlayQuest`, `CollectQuest`, `FindQuest` | kinds of quest: slay, collect (QuestTarget of its realm quest's item), find (done by talking to someone in a town) |
| `NodeActionQuest`, `NodeGiveQuest`, `NodeHandinQuest`, `NodeRewardQuest`, `NodeHasQuest`, `NodeHasQuestStarted`, `NodeHasQuestDone`, `NodeHasQuestHandedin` | nodegraph node kinds: handin takes its items, reward gives its reward |
| `QuestValue`, `QuestTarget` (byte) | the quest's count, its target |
| `QuestRewardCount`, `QuestCoins` (byte) | how many of its QuestRewardLink item it gives, how many of its QuestCoinLink coin it pays, handed in |
| `QuestLink`, `StartingQuestLink`, `QuestRewardLink`, `QuestCoinLink` | links: a realm's quests; the quest its players start with; the item a quest rewards; the coin it pays |

`QuestValue`, `QuestDoing`, `QuestDone`, `QuestHandedin`, `QuestRewarded`, `QuestGiven` get `Saved`: a character's progress is saved in its journal.

## Systems and events
| name | file | what it does |
|---|---|---|
| `quest_handin_system` | sys/handin.c | writable phase, off till one is asked: rewards the asked quests first, then hands them in |
| `character_player_quests_system` | sys/character.c | spawn: gives a new player character the realm's StartingQuestLink quest and tracks it |
| `character_dialogue_system` | sys/dialogue.c | spawn: links each new character to a dialogue; a third of villagers (by seed) get a realm QuestDialogue tree, are tagged QuestGiver and spawn their quest giving |
| `marker_spawn_system` | sys/marker.c | spawn: spawns the marker over a quest giver's head from the player's view of its quest (! or ?) |
| `map_quest_marker_system` | sys/map_marker.c | spawn: shows ! or ? on a quest giver's map marker (none once handed in) |
| `quest_handin_requested_event` | sys/handin.c | QuestHandinRequested, QuestRewardRequested: enables quest_handin_system |
| `quest_saved_event` | eve/_.c | QuestValue + slots.DataDirty: marks the quest's QuestValue modified so its journal hears of it |
| `zox_event_give_quest` | eve/action.c | nodes.NodeRun + core.Begin: a give/handin/reward node, gives the quest, requests handin or reward, spawns particles |
| `zox_event_has_quest` | eve/has.c | nodes.NodeRun + core.Begin: a has quest node sets its next node by NodeTrue/NodeFalse on the quest's state |
| `zox_event_quest_slay` | eve/slay.c | characters.Character + core.DeathDirty: a death counts toward the killer's slay quests, QuestDone at its target |
| `zox_event_quest_collect` | eve/collect.c | items.Item + items.QuantityDirty: an item quantity change recounts its holder's collect quests |
| `zox_event_quest_collect_given` | eve/collect.c | Quest + CollectQuest + QuestDoing: a collect quest given counts what its taker already holds |
| `zox_event_quest_marker` | eve/marker.c | Quest, !QuestHandedin, core.Dirty: a dirty quest updates its marker's text |

## Functions others use
| function | file | used by |
|---|---|---|
| `get_user_quest` | fun/_.c | gam/zoxel/tst/xr/talk.c, src/npcs/tst/npc_quests.c, src/npcs/tst/quest_dialogue.c |
| `get_quest_giver_quest` | fun/marker.c | src/npcs/tst/quest_marker.c |
| `set_quest_marker` | fun/marker.c | src/npcs/tst/quest_marker.c |
| `link_quest_marker` | fun/marker.c | src/npcs/tst/quest_marker.c |
| `quests_found_town` | fun/reward.c | src/controllers/controllers3/sys/dialogue_begin.c, src/npcs/tst/find_quest.c |

## Tests
| name | what it checks |
|---|---|
| `quest_tracking` | the newest quest a character gets is tracked: the tracker shows its text, the older quest is unlinked |
| `quest_collect` | a collect quest counts its item from the character's inventory as it changes |
| `quest_slay` | a slay quest counts its kills: only its target's, done at its target |
| `quest_choice` | a quest dialogue's Accept and Decline choices |
| `quest_reward_drop` | a quest's reward with no room for it drops at the character's feet |
| `quest_log_tracked` | opening the quest log, the tracked quest's icon shows it's tracked |
| `quest_log_new` | a quest given while the quest log's open shows in its ToDo |
| `quest_tracker_text` | the tracker's text never shows (null) |
| `quest_tooltip_long` | the tooltip text never writes past its buffer |
| `map_quest_marker` | a quest giver's marker on a map shows its quest's state |
