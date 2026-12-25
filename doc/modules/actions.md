# Actions

An action is a skill a character uses, picked from its action bar. The module keeps the character in step with its active
action: the bar's slot points at it, the hand draws the action's weapon, the character's reach follows it, a block item
gets its placement preview, and `/give` gives a realm's skill or item to a character.

## Components
| Component | What it holds |
|---|---|
| `Action` | a tag, marks an action |
| `ActiveAction` | an entity, the character's current action |
| `ActiveActionDirty` | a state, the active action changed: the hand and the reach update on it |
| `ActionIndex` | a byte, the action's slot in the action bar |
| `HeldAction` | a tag, marks the mesh of an item held in the hand |

## Systems and events
| System or event | File | What it does |
|---|---|---|
| `active_action_system` | `sys/select.c` | maps `ActionIndex` to the actionbar slot's `DataLink` and sets `ActiveAction`, clears it when it dies |
| `action_activate_system` | `sys/activate.c` | on the character's `TriggerActionA`, sets the active action's `ActivateBegin`, unless it is dead, the holder plays dead, a weapon it reaches for is not drawn, or it is already activating, warming up or cooling down |
| `active_action_hold_system` | `sys/hold.c` | on `ActiveActionDirty`, draws or puts back the action's weapon, raises the skeleton's shoulder, spawns the held item's mesh under the hand bone tagged `HeldAction` |
| `active_action_restore_system` | `sys/hold.c` | re-triggers `ActiveActionDirty` when a character has an active action but its hand holds no `HeldAction` child (the body was rebuilt) |
| `character_actions_spawn_system` | `sys/character.c` | gives a new character the realm's starting skill in an empty actionbar slot; villagers and monsters get their realm's skill too |
| `active_action_range_system` | `sys/raycaster.c` | on `ActiveActionDirty`, copies the action's `RaycastRange` and `RaycastType` to the character, an empty hand using a range of 1.5 and type 0 |
| `placement_gizmo_system` | `sys/placement_gizmo.c` | sizes the placement gizmo to the block's box a block item would place, over the cell it fits, hidden elsewhere |
| `actionbar_wield_event` | `eve/wield.c` | a weapon given to an actionbar slot: worn on an empty back slot it fits, its skill takes the slot's place |
| `wield_mark_event` | `eve/wield.c` | an observer on `SwingMark` (a draw's mark): the weapon's back slot gains or loses `SlotDrawn` to match what is picked, then `ActiveActionDirty` |
| `give_app_event`, `give_arg_event` | `eve/give.c` | the `/give skill` and `/give item` commands: finds the realm's skill or item by name and gives it to the player's character |

## Functions others use
| Function | Does | Used by |
|---|---|---|
| `wield_skill_of` (fun/wield.c) | a weapon's skill, its own or its kind's | gam/zoxel/tst/actions/move_views.c |
| `wield_weapon` (fun/wield.c) | a character's weapon worn on its back, its slot in slot | gam/zoxel/tst/actions/held_sword.c, move_views.c |
| `wield_picked` (fun/wield.c) | whether the weapon's skill is the action picked | gam/zoxel/tst/actions/held_sword.c |
| `wield_drawing` (fun/wield.c) | whether the hand is still on the way to the back's hilt | gam/zoxel/tst/actions/held_sword.c |

`wield_grip` and `wield_reach` (fun/wield.c) are used only inside src/actions.

## Tests
| Test | Checks |
|---|---|
| action_data_ui | action slots activate on touch and move arbitrary data without becoming item-only |
| gizmo_owner | a raycast gizmo is deleted with its owner, an unowned gizmo is not touched |
| placement_box | the placement gizmo's box for a sized block, matching multi_block_place's cells |
| placement_preview | a block item's preview shows only where placing would go in, hidden where it would not |
| give_command | `/give skill` or `/give item` on a hand built character: learnt, given, unknown names say so |
| action_realm_skills | a character instances its own realm's starting skill |
| castbar_fill | a castbar fills over its character's cast: empty before, full after the warmup |
