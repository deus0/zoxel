# Inputs: actions and their readers (audit, 2026-12-19)

How a player's devices reach the game today. The plan to make it fewer and cleaner: [plans/inputs.md](../plans/inputs.md).
The modules' rules (navigators, touch, the 3D pointer): [modules/inputs.md](../modules/inputs.md).

## The pipeline today

- **Devices** (`inputs`): a keyboard, a mouse, a touchscreen, a gamepad (SDL's, `apps/sdl/inputs`), an XR controller a
  hand (`xr/pre/controller.c`, tagged `Gamepad`). Each a child of its player, `Disabled` while another device mode is on
  (`device_switch_system`).
- **Zevices**, a device's children: a button (`ZeviceButton`, a byte of flags: held, pressed and released this frame),
  a stick (`ZeviceStick`), a pointer (`ZevicePointer`, `ZevicePointerRight`, `ZevicePointerDelta`, `ZeviceWheel`).
  Which one it is: `DeviceButtonType` (`zox_btn_*`, `zox_key_*`, `zox_device_stick_*`).
- XR is already a gamepad to the rest of the engine: its buttons are `zox_btn_*` zevices, written by
  `xr_controllers_system` from the runtime (a headset's or the simulator's). The simulator maps keys to those buttons.
- **There is no action layer.** Every reader walks its player's devices and their zevices and matches keys and buttons
  itself (about 25 systems, each with its own copy of the two loops). The closest to actions are the character's
  `TriggerActionA/B/E` (core) and `JumpState`, set by the readers.

## Actions and their readers

One row an intent. Bindings: keyboard and mouse | gamepad (XR's controllers the same) | touch. Readers: the systems that
match the raw zevices for it.

| Intent | Keyboard, mouse | Gamepad, XR | Touch | Readers |
|---|---|---|---|---|
| move | W A S D | left stick | left joystick | `player3d_move_system`, `controller2_move_system` (controllers2), `free_camera_move_system` (keys only), XR roam (`xr_render_system`, the runtime's stick) |
| look | mouse delta (locked) | right stick | right swipe or joystick | `player3_rotate_system`, `orbit_camera_system`, `free_camera_rotate_system` (no stick), XR roam |
| run | left shift | X held (2D: LB or RB) | none | `player3d_move_system`, `controller2_move_system`; shift speeds the free camera |
| crouch | left control held | L3 toggles | none | `player3d_move_system` |
| jump, swim | space | A held | jump button | `player3d_jump_system`; the button sets `JumpState` itself (`button_event_jump`) |
| fly up, down | E, Q (fly mode) | none | none | `player_fly_system`; Q E also move the free camera |
| primary (`TriggerActionA`) | left button held | RT held, XR's right trigger | attack button | `player3d_trigger_system` (first person only); `button_event_attack` |
| use, talk (`TriggerActionB`) | right button pressed | LT pressed, XR's left trigger (its own ray) | speak button | `player3d_trigger_system`, `xr_hand_left_uses`; `button_event_speak` |
| leave a dialogue (`TriggerActionE`) | none | none | none | `dialogue_exit_system` reads it, only a test sets it (`trigger.c` would, its key never read) |
| action step | wheel (locked) | LB, RB, dpad left and right | tap the icon | `actions_shortcut_system` |
| action pick | 1 to 0 | none | tap the icon | `actions_shortcut_system`, `touch_select_action` |
| camera mode | F2 | R3 | none | `player_toggle_camera_system` |
| camera zoom | wheel | none | none | `orbit_camera_system` (third person) |
| free camera | F1; right button roams | none | none | `free_roam_toggle_system`, `free_camera_toggle_system` |
| pause | escape, enter | start (XR: menu) | pause button | `player_pause_system`; `button_event_pause_game` |
| game menus | R | Y | menus button | `player_pause_system`; `button_event_game_menus` |
| ui navigate | arrows (off: `keyboard_navigation_mode`) | any stick, dpad | none | `element_navigation_system`, `navigation_slider_system` (stick x) |
| ui click | left button; enter (off) | A; XR trigger on its ray | tap | `zevice_click_system` (pointers, A), `device_click_system` (A, navigators), `keyboard_click_system` (enter) |
| ui right click | right button | none | none | `zevice_click_system` |
| ui back | escape | B (released), B (pressed) | none | `keyboard_cancel_menu_system`, `cancel_menu_system`, `navigator_shift_system` (`navigator_back`), `input_field_system`, `chest_player_escaped`, `player_terminal_system` |
| ui step uis, tabs | none | LT RT, LB RB | none | `navigator_shift_system`, `navigation_tabs_system` |
| ui pan, zoom, scroll | right drag, wheel | a stick, LT RT | drag | `pan_view_input_system`, `navigation_pan_view_system`, `scrollview_wheel_system`, `scrollview_stick_system` |
| join, leave (main menu) | none | A, B (another gamepad) | none | `player_join_system`; A kept from switching mode (`gamepad_a_joins`) |
| XR navigator | none | L3 and R3 together | none | `xr_controllers_system`, from the runtime, not the zevices |
| terminal | backquote, escape, up, down | none | none | `player_terminal_system` |
| window, fog | F11, F10, F8 (debug) | none | none | `qol_shortcuts_system` |
| debug, editor keys | F, Z, Y, U, N, X, C | none | none | `KeyDown` observers (`zoxel_key_down_event`, `editor_key_down_event`) |

Scripted input comes in at three levels: the fake keyboard and mouse (`zox_keyboard_fake`, `zox_mouse_fake`: devices,
the right level), `player_script_stick` and `player_script_turn` (added inside the move and rotate systems) and
`xr_script_*` (the XR runtime's buttons, sticks and poses).

## Problems, worst first

1. **No action layer: every reader matches devices itself.** About 25 systems each walk devices then zevices, each with
   its own keyboard branch, `Disabled` checks, `Finger` skips and terminal check (`player_terminal_open` in 10 places).
   A binding lives in the system that reads it, so rebinding, a new device or a fix is one edit per system.
2. **Readers disagree on the same intent.** Jump: `player3d_jump_system` checks water and `DisableMovement`, the touch
   button only `CanJump`. Pause: `player_pause_system` and `button_event_pause_game` each toggle `GameStateTarget`.
   Run: X in 3D, LB or RB in 2D (LB RB step actions in 3D). Gamepad B backs out on release in `cancel_menu_system`,
   on press in `navigator_back`, which then has to repeat `cancel_menu_system`'s lookup
   (`navigator_selection_closes`) to stay out of its way.
3. **One input, two meanings at once.** The wheel in third person (mouse locked) zooms the orbit camera and steps the
   action. Escape is read by six systems; their order decides what wins (`TerminalJustClosed`, player states and
   `keyboard_take_keys` each guard one case).
4. **Three UI click systems.** `zevice_click_system`, `device_click_system` ("todo: reuse zevice_click_system") and
   `keyboard_click_system` ("basically a copy of device_click_system") press, release and drag the same way.
   `keyboard_click_system` never runs: `keyboard_navigation_mode` is only turned on by
   `key_down_toggle_keyboard_navigation`, which nothing calls. Two cancel systems (`cancel_menu_system`,
   `keyboard_cancel_menu_system`) for one intent.
5. **Two free cameras.** The desktop's (`free_camera_move_system`, `free_camera_rotate_system`: keys and mouse only,
   no stick) and XR's roam (`free_roam_step`: sticks only), two toggles on desktop (F1, the right button).
6. **The backend's index read as the button.** `actions_shortcut_system` and `element_navigation_system` match the
   dpad by `RealButtonIndex` (SDL's button number), every other reader by `DeviceButtonType`; it works only because
   SDL's numbering is `zox_btn_*`'s. The XR navigator toggle reads the runtime, not its zevices (XR's controllers have
   no L3 R3 zevices).
7. **Duplicate helpers.** The button flag step: `process_input_button`, `get_button_click_state` (the mouse's, leaves
   the frame flags to `reset_button_state`), and XR's own copy (removed, step 1). `mouse_is_any_input` and
   `touchscreen_is_any_input` differ by one check; gamepads report `DeviceHasInput`, keyboards a list of 7 keys.
   `player_button_pressed` (ui navigation), `device_button_down` (inputs) and `keyboard_key_*` each find a button.
   Two gamepad spawners: `spawn_gamepad` (the old joystick layouts, its caller commented out) and `spawn_gamepad_new`.
8. **Orphaned debug keys.** `key_down_toggle_streaming` (F3), `test_fall_through_terrain` (P),
   `key_down_toggle_npc_movement` (F7), `key_down_toggle_keyboard_navigation` (TAB) and others take a keycode from a
   key-down hook list that's gone; nothing calls them. `TriggerActionE` (leave a dialogue) has no binding.
9. **Touch buttons skip the input.** The jump, attack and speak buttons set the character's state from a click event,
   not through the readers, so the rules (water, movement locks, the camera mode) differ by device.

## The proposal

Actions in `src/inputs`, general, a player owning one: an `InputActions` device whose zevices are the actions (each an
instance of an action prefab), filled once a frame by `input_actions_system` from **input maps**: an `InputMap` entity
a context (gameplay, main menu, menus, dialogue, text entry, terminal, free camera, debug), its bindings its children.
A player's active maps are `InputContext` children linking them, the base one picked by its state, overlays (a text
field, the terminal, the free camera) pushed and popped by their owners; a higher map's binding consumes its key, so
escape or B means one thing in each context and no reader checks the terminal. Steps: [plans/inputs.md](../plans/inputs.md).
