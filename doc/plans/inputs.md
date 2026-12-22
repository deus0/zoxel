# Inputs: fewer actions, one reader each (2026-12-19)

The audit, its table of intents and readers and its problems: [engine/inputs.md](../engine/inputs.md). Today every
reader matches keys and buttons itself; this puts one layer between the devices and the game, then moves the readers
onto it one at a time, each step tested by the test that already covers that intent.

## The shape

How engines do it: Unreal's Enhanced Input has mapping contexts, each a set of bindings, added and removed at run time
with a priority; a key a higher context binds is consumed, lower ones don't see it. Unity's Input System has action
maps enabled and disabled by state; Godot passes an event down until one handler marks it handled. All three: actions
are named intents, bindings are data, and which bindings count is chosen by state, not checked by each reader.

In zoxel, all in `src/inputs`, general (a player owns one, nothing in it is player named). Everything is found by a
**tag**, never by a name or a prefab (decided 2026-12-22); a tag is declared by the module that owns the meaning, so a
module or a game adds its own without `src/inputs` knowing it:

- **Actions**: a player's `InputActions` has its actions as its children, zevices with their own tag (`ActionMove`,
  `ActionJump`, ...) beside a `ZeviceButton` or a `ZeviceStick`: the same flags and helpers as every button, no new
  value types. Every player's come from `prefab_input_actions`, which a module adds its own to as it's imported
  (`add_input_action`). It isn't a `Device`, so device modes and the readers not moved yet leave it alone.
- **Input maps**: a map is a tag too (`MapGameplay`, `MapMenus`, ...), with an `InputMapPriority` on the tag. Its
  bindings are the tag's children, entities a setting can change: an `InputBinding` names its source and its action by
  their tags, a device's (`DeviceLink`, `Keyboard`), the component read (`ZeviceLink`, `ZeviceButton`), its
  `DeviceButtonType` and an `InputActionLink` (`bind_input`, `bind_key`, `bind_button`). A key pushing an axis has its
  push in a `ZeviceStick`. The engine's defaults are rows (`spawn_input_defaults`), a module's and a game's their own.
- **Contexts**: the maps that are on are links of the `InputActions` (`InputMapLinks`, `set_input_map`). Chosen by
  state:
  - the base map by the player's state, one observer (`player_input_map_event`): playing is `MapGameplay`, paused
    `MapMenus`, any other neither. `MapGlobal` is always on, under them
  - overlays by their owners: a text field's focus (`MapText`) and the terminal (`MapTerminal`) take the whole
    keyboard. The orbit camera's (the wheel zooms), the free camera's, a dialogue's and the debug keys' come with
    their rows (steps 7, 10, 11)
- **One system fills them**: `input_actions_system` (`zoxp_inputs_extract`, after the devices and XR's controllers,
  before the readers) gives each source to the highest map that binds it, lower ones don't see it. It owns what every
  reader repeats today: `Disabled`, deadzones, fingers that began on ui (`TouchLookBlocked`). The terminal and text
  checks (`player_terminal_open` in 10 places, `keyboard_take_keys`, `TerminalJustClosed`) go with the last raw reader.
- **One press, one meaning**: escape and B are bound once a map: the text map's cancel, the terminal's close, the
  menus' back, dialogue's leave (`TriggerActionE` at last), gameplay's pause. Only the top map's fires, so six
  systems no longer race for it.
- **Readers read the action**, best by their own query (`[in] inputs.ZeviceButton, [none] inputs.ActionJump`, then its
  player, `get_input_action_player`), by `get_input_button(world, player, tag)` where one needs several; the camera
  mode, the ray on a 3D ui stay the reader's own rules. Scripts write actions (not `player_script_stick`), touch
  buttons press them.
- **Names** are labels for a settings screen, nothing is found by one.
- Not changed: pointers stay pointers (the ui casts, clicks and drags by its zevice), the XR runtime and simulator stay
  a device that looks like a gamepad.

Steps 7 and 10 agreed 2026-12-23. `TriggerActionA/B/E` are core components: the exact change is shown before it is made.

## Steps

1. [x] **Duplicates out, no behaviour change.** XR's own button step (`xr_button_next`) is `process_input_button`;
   the second `xr_hand_tracked` declaration gone. Test: `xr_menu` (rays, triggers and buttons through it).
2. [x] **Record the bindings first.** A test (`input_bindings`, in `src/controllers/tst`: the lowest module that sees
   every reader's result; a player in the void with the fake keyboard, mouse, touchscreen and a scripted gamepad, no
   game data): each gameplay binding in the audit's table held or pressed,
   the reader's result checked (the character's `MoveDirection`, `JumpState`, `TriggerActionA/B`, the action slot,
   the camera mode, the pause). Today's numbers are its checks; every later step keeps it green.
3. [x] **Small duplicates, each alone.** Tested by the test named.
   - one "any input" (`DeviceHasInput` set by every device's extract, not a 7 key list and two pointer walks):
     `coop_gamepad_reconnect`, `gamepad_reconnect_keyboard`, `touch_play`
   - the dpad by `DeviceButtonType`, not `RealButtonIndex` (`actions_shortcut_system`; `element_navigation_system` is
     with the dpad's own task, 2026-12-22):
     `action_shortcuts`, `navigator_inventory`
   - one pause toggle function for `player_pause_system` and `button_event_pause_game`: `player_states`
   - `spawn_gamepad` (the old joystick layouts) kept as is: unfinished, its caller commented out. Its dpad has the
     layout's number in `RealButtonIndex`, its `DeviceButtonType` still to be set as `spawn_gamepad_new`'s are
4. [x] **Actions, maps and bindings**, readers untouched. `InputActions`, the action tags, maps and bindings from the
   default data, gameplay's map on; `input_actions_system` fills the actions. Tests: `input_actions` (tags, a map and
   bindings of its own: no game data) checks each action's value; `input_bindings` checks the actions beside the
   readers' results. The code count only grows here.
   Measured (debug, 2026-12-23): a table an action (17, shared by every player, one joining adds none), the fill about
   140us a frame whether one plays or four. After 6.4 the five readers it feeds went from 350us to 22us with one
   player, 1000us to 50us with four
5. [x] **Contexts.** The maps that are on, priority and consuming; the state observer picks the base map, the text
   field and terminal put theirs on and off (the free camera's comes with its rows, step 10). Test: `input_actions`,
   two maps binding one key, the higher one's action fires, the lower's doesn't, and does once the higher's off.
6. [ ] **Move the readers over, one a commit**, the old device walk and its terminal check deleted with each. Order:
   the simplest and best tested first.
   1. [x] jump (`player3d_jump_system`): `auto_jump`, `walk_bob`
   2. [x] pause and game menus (`player_pause_system`): `player_states`, `xr_menu`
   3. [x] action step and pick (`actions_shortcut_system`): `action_shortcuts`, `action_wheel`
   4. [x] camera mode, free camera, fly (`player_toggle_camera_system`, `free_roam_toggle_system`, `player_fly_system`):
      `third_person_moves`, `free_roam_pose`
   5. primary and use (`player3d_trigger_system`): `punch`, `xr_door`
   6. move, run, crouch (`player3d_move_system`, `controller2_move_system`): `move_feel`, `crouch`, `xr_stick`,
      `xr_stick_speed`
   7. look and zoom (`player3_rotate_system`, `orbit_camera_system`, `free_camera_rotate_system`):
      `third_person_inputs`, `physics_turn`, `touch_play`
   Each: `input_bindings` and the named tests pass, the code count drops.
7. [ ] **One meaning per input, by context.** The conflicts become rows in their maps:
   - back: escape and B once a map (text cancel, terminal close, menus back, dialogue leave with `TriggerActionE`,
     gameplay pause): `navigator_inventory`, `journal_failed`, `xr_menu`
   - the wheel: the orbit camera's map zooms, gameplay's steps the action: `action_wheel`, `third_person_moves`
   - 2D's run on X as 3D's (LB RB step actions): the 2D game's own test
   - two maps on at the same priority wanting one source: a warning in the log, today the first silently wins (inputs/fun/actions.c).
     The settings screen warns too, when a source bound is taken in its map. In maps of other priorities it is fine
8. [ ] **One ui click, one cancel**, reading the menus map: `device_click_system` and `keyboard_click_system` become
   `zevice_click_system` on `ActionSubmit`; `cancel_menu_system` and `keyboard_cancel_menu_system` one system on
   `ActionBack`, `navigator_back` without its copy (`navigator_selection_closes`). Keyboard navigation (TAB) works
   again. Tests: `navigator_inventory`, `touch_actions`, `xr_menu`, `xr_one_window`, `xr_pointer_triggers`.
9. [ ] **Scripts and touch through actions.** The pipe's `stick` and `turn` write `ActionMove` and `ActionLook`
   (`player_script_stick`, `player_script_turn` gone); the touch jump, attack and speak buttons press their actions.
   Tests: `touch_play`, `touch_actions`, a scripted goto (`control_goto.c`).
10. [ ] **One free camera**, its own map: the desktop's steps by `free_roam_step` (XR's roam's) from `ActionMove` and
   `ActionLook`, a gamepad flies it too; one toggle (F1, the right button's roam its second binding). Tests:
   `free_roam_pose`, `xr_stick`.
11. [ ] **Debug keys as a map**, pushed in debug builds: the orphaned key callbacks (F3 streaming, P fall, F7 npcs,
   TAB navigation, the others), the game's F (fly) and the editor's keys rebound there, not removed: they're tools.
   Test: a key pressed by the fake keyboard toggles one (`keyboard`).

## Done when

- one system reads devices for gameplay and ui intents; the readers read actions
- every intent in the audit's table is a binding in a map, and no input means two things in one context
- no reader checks the terminal or a text field; no reader has its own keyboard branch
- the code count is below today's (`bsh/stats/code.sh` before step 4 and after step 11)
