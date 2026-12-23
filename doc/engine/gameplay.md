# Gameplay modules

Who owns what between skills, stats, items, quests and equipment (audited 2026-12-22).

| Module | Owns | Used by |
|---|---|---|
| combat | `CombatState`, `AttackerLink`, `LastCombatTime`, `InBattle` (a foe is fighting this player's character) and `BattleOver`, `Coward`, showing a hit (`combat_present_hit`: sound, knockback, popup) | skills report their hits, stats regenerate slower in combat |
| skills | skills and their costs, damage rolls, which defence counts, debuffs | actions start them, projectiles carry the rolled damage |
| stats | a character's values and maxima, attributes, bonuses, `change_stat_state` (a change kept between 0 and its max) | skills take health and pay costs, equipment adds bonuses |
| items, slots | item instances, quantities, slots' `DataLink` | actions use and place, quests give and take |
| quests | progress, the starting quest, rewards | dialogue nodes give a quest or ask for its hand in |
| crafting | the craftspace and its grid, no recipes yet | the player's menu |
| equipment | which slot fits, worn gear's stats, gear put back on after a load | the realm's items |

## What a realm picks

Links on the realm, set by the game as it spawns the realm's data. No globals, so two realms can differ:

- `StartingSkillLink`: every character's first skill
- `VillagerSkillLink`, `MonsterSkillLink`: what those know besides
- `StartingQuestLink`: a player's first quest, none is fine

## Handing in a quest

`request_quest_handin` tags the character's quest `QuestHandinRequested`, and `quest_handin_system` hands it in once in the
writable phase: its reward and its coins each see the slot the one before took. The system is off until one is asked.

## Open

- a debuff is boosted by its attacker's third attribute, whichever that is: it should link the stat
- a quest is handed in even when both the action bar and the inventory are full: the reward is lost
- a new player's spare hat and shirt never arrive: the check on the empty slot is the wrong way round
  (`character_player_equips_system`), fixing it changes what a player starts with
- an npc's lower damage and its growth by level are the engine's numbers, not the realm's
