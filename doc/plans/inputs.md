# Inputs: fewer actions, one reader each (2026-12-19)

The audit, its table of intents and readers and its problems: [engine/inputs.md](../engine/inputs.md). Today every
reader matches keys and buttons itself; this puts one layer between the devices and the game, then moves the readers
onto it one at a time, each step tested by the test that already covers that intent.

## The shape

How engines do it: Unreal's Enhanced Input has mapping contexts, each a set of bindings, added and removed at run time
with a priority; a key a higher context binds is consumed, lower ones don't see it. Unity's Input System has action
maps enabled and disabled by state; Godot passes an event down until one handler marks it handled. All three: actions
are named intents, bindings are data, and which bindings count is chosen by state, not checked by each reader.

In zoxel, all in `src/inputs`, general (a player owns one, nothing in it is player named):

- **Actions**: an `InputActions` device (`DeviceFeeder`: device modes never disable it). Its zevices are the actions,
  each an instance of an action prefab (the kind: `action_move`, `action_jump`, `action_back`, ...; a kind is an
  entity, not a number), a button's a `ZeviceButton`, an axis's a `ZeviceStick`: the same flags and helpers as
  every button, no new value types.
- **Input maps**: an `InputMap` entity a context (gameplay, main menu, menus, dialogue, text entry, terminal, free
  camera, debug), with an `InputMapPriority`. Its bindings are its children: an `InputBinding` with the source
  (`DeviceButtonType`, a device kind tag of its own: `BindKeyboard`, `BindGamepad`, `BindMouse`, `BindTouch`) and an
  `InputActionLink` to the action prefab. Maps and bindings are spawned from data: the engine's defaults, a game's
  own added (content is data); later a setting rebinds a binding entity.
- **Contexts**: the maps a player's `InputActions` has active are its children, an `InputContext` each with an
  `InputMapLink` (spawned to push, deleted to pop: no fixed array). Chosen by state:
  - the base map by the player's state, one observer (`PlayerState`: playing is gameplay, paused menus, dialogue
    dialogue, none the main menu)
  - overlays pushed and popped by their owners: a text field's focus (text entry: every key consumed but its own),
    the terminal, the free camera, the orbit camera (the wheel zooms), debug builds (debug keys)
- **One system fills them**: `input_actions_system` (end of `zoxp_inputs_extract`, after the devices and XR's
  controllers) walks the contexts highest priority first; a source a higher map binds is consumed, lower maps don't
  see it. It owns what every reader repeats today: `Disabled`, deadzones, fingers that began on ui
  (`TouchLookBlocked`). The terminal and text checks (`player_terminal_open` in 12 places, `keyboard_take_keys`,
  `TerminalJustClosed`) go: their maps consume the keys.
- **One press, one meaning**: escape and B are bound once a map: the text map's cancel, the terminal's close, the
  menus' back, dialogue's leave (`TriggerActionE` at last), gameplay's pause. Only the top map's fires, so six
  systems no longer race for it.
- **Readers read the action**: `input_action_down(world, actions, action_jump)`, `input_action_axis(...)`; the camera
  mode, the ray on a 3D ui stay the reader's own rules. Scripts write actions (not `player_script_stick`), touch
  buttons press them.
- Not changed: pointers stay pointers (the ui casts, clicks and drags by its zevice), the XR runtime and simulator stay
  a device that looks like a gamepad.

Needs a yes before it starts: `TriggerActionA/B/E` are core components (steps 7, 10).

## Steps

1. [x] **Duplicates out, no behaviour change.** XR's own button step (`xr_button_next`) is `process_input_button`;
   the second `xr_hand_tracked` declaration gone. Test: `xr_menu` (rays, triggers and buttons through it).
2. [ ] **Record the bindings first.** A module test in `src/inputs/tst` (`input_bindings`, a fixture: a player with
   the fake keyboard, mouse and a scripted gamepad, no game data): each binding in the audit's table held or pressed,
   the reader's result checked (the character's `MoveDirection`, `JumpState`, `TriggerActionA/B`, the action slot,
   the camera mode, the pause). Today's numbers are its checks; every later step keeps it green.
3. [ ] **Small duplicates, each alone.** Tested by the test named.
   - one "any input" (`DeviceHasInput` set by every device's extract, not a 7 key list and two pointer walks):
     `coop_gamepad_reconnect`, `gamepad_reconnect_keyboard`, `touch_play`
   - the dpad by `DeviceButtonType`, not `RealButtonIndex` (`actions_shortcut_system`, `element_navigation_system`):
     `action_shortcuts`, `navigator_inventory`
   - one pause toggle function for `player_pause_system` and `button_event_pause_game`: `player_states`
   - `spawn_gamepad` (the old joystick layouts) folded into `spawn_gamepad_new` if a layout is still wanted, else
     kept as is and noted: `coop_gamepad_reconnect`
4. [ ] **Actions, maps and bindings**, readers untouched. `InputActions`, the action prefabs, `InputMap` and
   `InputBinding` from the default data, one gameplay context; `input_actions_system` fills the actions. Tests: a
   module test on fixture maps (two actions, two bindings: no game data) checks each action's value; `input_bindings`
   checks the actions beside the readers' results. The code count only grows here.
5. [ ] **Contexts.** The context children, priority and consuming; the state observer picks the base map, the text
   field, terminal and free camera push and pop theirs. Test: a fixture with two maps binding one key, the higher one's
   action fires, the lower's doesn't, and does once the higher's popped.
6. [ ] **Move the readers over, one a commit**, the old device walk and its terminal check deleted with each. Order:
   the simplest and best tested first.
   1. jump (`player3d_jump_system`): `auto_jump`, `walk_bob`
   2. pause and game menus (`player_pause_system`): `player_states`, `xr_menu`
   3. action step and pick (`actions_shortcut_system`): `action_shortcuts`, `wheel`
   4. camera mode, free camera, fly (`player_toggle_camera_system`, `free_roam_toggle_system`, `player_fly_system`):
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
   - the wheel: the orbit camera's map zooms, gameplay's steps the action: `wheel`, `third_person_moves`
   - 2D's run on X as 3D's (LB RB step actions): the 2D game's own test
8. [ ] **One ui click, one cancel**, reading the menus map: `device_click_system` and `keyboard_click_system` become
   `zevice_click_system` on `action_submit`; `cancel_menu_system` and `keyboard_cancel_menu_system` one system on
   `action_back`, `navigator_back` without its copy (`navigator_selection_closes`). Keyboard navigation (TAB) works
   again. Tests: `navigator_inventory`, `touch_actions`, `xr_menu`, `xr_one_window`, `xr_pointer_triggers`.
9. [ ] **Scripts and touch through actions.** The pipe's `stick` and `turn` write `action_move` and `action_look`
   (`player_script_stick`, `player_script_turn` gone); the touch jump, attack and speak buttons press their actions.
   Tests: `touch_play`, `touch_actions`, a scripted goto (`control_goto.c`).
10. [ ] **One free camera**, its own map: the desktop's steps by `free_roam_step` (XR's roam's) from `action_move` and
   `action_look`, a gamepad flies it too; one toggle (F1, the right button's roam its second binding). Tests:
   `free_roam_pose`, `xr_stick`.
11. [ ] **Debug keys as a map**, pushed in debug builds: the orphaned key callbacks (F3 streaming, P fall, F7 npcs,
   TAB navigation, the others), the game's F (fly) and the editor's keys rebound there, not removed: they're tools.
   Test: a key pressed by the fake keyboard toggles one (`keyboard`).

## Done when

- one system reads devices for gameplay and ui intents; the readers read actions
- every intent in the audit's table is a binding in a map, and no input means two things in one context
- no reader checks the terminal or a text field; no reader has its own keyboard branch
- the code count is below today's (`bsh/stats/code.sh` before step 4 and after step 11)
