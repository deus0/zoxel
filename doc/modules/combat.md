# Combat

Who fought whom, and how a fight starts and ends. Combat keeps a `CombatState` on each thing that fought, links it to
its attacker and times its battles; it moves nothing and deals no damage itself. Skills resolves a hit and calls in here,
AI and stats read the state.

| Where | What |
|---|---|
| `src/combat/_.c` | the components (the module has no com folder: they are declared in `_.c`) |
| `src/combat/sta/_.c` | the `CombatState` values, a byte ladder from peace to battle |
| `src/combat/sys/` | the state, the battle tag and the dead-body cleaner |
| `src/combat/eve/` | observers on a hit (`JustHit`) and a death (`Dead`) |
| `src/combat/fun/` | `combat_on_hit`, `combat_present_hit` |
| `src/combat/pre/` | every character3 prefab starts at peace, no combat time |

## Components

Declared in `src/combat/_.c`.

| Name | Kind | What it holds |
|---|---|---|
| `CombatState` | byte | where the entity is in the fight ladder: `zox_combat_` and leaving 0, peace 1, trigger_battle 2, enter_battle 3, battle 4, trigger_leaving 5 |
| `Damage` | float | damage |
| `LastCombatTime` | double | when it last fought, on its clock (`clock_time_of`) |
| `BattleTime` | double | on a player's character, when a foe was last fighting it, on its clock |
| `AttackerLink` | link | the entity that last hit it; exclusive, a new attacker replaces the old |
| `JustHit` | tag | event: added when hit, removed by the cleaner observer after the hit observers run |
| `InBattle` | tag | a player's character a foe is fighting (`in_battle_system`) |
| `BattleOver` | tag | event: its last foe is gone (`in_battle_system`), removed at the merge its observers run at |
| `Coward` | tag | runs from a battle, no foe to anyone |

## Systems and events

Registered in `src/combat/sys/_.c` and `src/combat/eve/_.c`.

| Name | File | What it does |
|---|---|---|
| `combat_state_system` | sys/combat_states.c | steps `CombatState` one state a frame up the ladder: battle starts on trigger, and a battle leaves `exit_combat_time` (15s) after its last exchange, on its clock |
| `in_battle_system` | sys/in_battle.c | a character with a foe fighting it (in battle by `CombatState`, alive, no `Coward`) gets `InBattle`; gone `battle_over_seconds` (3) after its last foe died or ran, with `BattleOver` |
| `battle_over_event` | sys/in_battle.c | removes `BattleOver` once, at the merge its observers run at |
| `death_clean_system` | sys/death_cleanup.c | a body lying `death_body_time` (2 minutes) after it died is deleted, its `CameraLink` child unparented and kept |
| `hit_camera_shake_event` | eve/hit.c | a player character hit shakes its camera (`hit_shake_strength`, `hit_shake_length`) |
| `hit_cleanup_event` | eve/hit.c | removes the `JustHit` tag after the other hit observers have run |
| `death_sound_event` | eve/death.c | a character that dies sounds its death (`sound_effect_death`) |

## Functions others use

| Function | Used by |
|---|---|
| `combat_on_hit` (fun/_.c) | `src/ai/sys/sight.c` (a sighted foe starts a fight), `src/skills/sys/dots.c` (a dot tick hits), `src/npcs/tst/monsters.c`, `src/npcs/tst/npc_attacks.c` |
| `combat_present_hit` (fun/_.c) | `src/skills/fun/damage.c` (a resolved hit: records the attacker, adds `JustHit`, hit sound, knockback, a damage popup) |

## Tests

In `src/combat/tst`:

- `combat_states`: a character's `CombatState` steps through trigger, enter, battle, trigger leaving, leaving and peace,
  one state a frame, and back to peace when its last fight moves past `exit_combat_time`.
- `death_cleanup`: the dead are deleted `death_body_time` after they died; an old corpse's camera is unparented and alive,
  a fresh corpse stays.
- `in_battle`: a character is `InBattle` while a foe fights it; a coward is no battle, a dead foe ends it
  `battle_over_seconds` later, and `BattleOver` fires once.- `death_sound`: a character that dies makes one sound, a dead thing that is no character none.
