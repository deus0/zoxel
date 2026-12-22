# UI audit
src/ui and how src/huds uses it, read 2026-12-23, paths as they are since the widgets refactor. The most worthwhile first
in each list. Each waits for a yes.

Settled by the refactor: two bars (now one, spawn_bar, tst ui_bars), a 3D label's and bar's own copies of following
their owner, the 2D canvas spread over ui's folders, the 3D widgets apart from the 2D ones.

## Bugs seen
- 512 elements a 3D canvas, more are left out without a word (canvas3/sys/render.c:13,56): gather into a growing array
- A 3D ui's children spawned in a frame are found in a ring of 1024, three arrays side by side, searched whole each
  spawn (fun/prefab3.c:6-28,46). Past 1024 in a frame a child turns 2D: pass the canvas kind down, or grow the ring
- The slider's stick repeat is in two static arrays of 8 navigators (navigation/sys/gamepad_ui.c:96): NavigatorTimer holds it
- spawn_frame's ElementFillColor is the outline's (widgets/ins/frame.c:26), so a deselected frame fills with it: may be
  meant, a look to decide

## Duplicates
- A third bar: HoldProgress sizes its own fill (widgets/sys/bar.c:69, interaction/sys/hold.c:19-33); make it an Elementbar
- Click systems three times: navigation/sys/click.c, interaction/sys/keyboard_click.c ("Basically a copy") and
  interaction/sys/click_zevice.c; one press and release function, each device reads its own button
- canvas_stack_system searches a free layer three times (windows/sys/stack.c:144,178,209): one function
- cancel_menu_system and keyboard_cancel_menu_system (windows/sys/cancel.c): one close_menu_of(target)
- prefab_button3 (widgets/pre/button3.c) and the 3D twin of prefab_button (windows/pre/twins.c) are both 3D buttons; only an
  xr test uses the first
- datagrid.c and datagrid3.c (huds/ins) set up a cell the same but for its link (data or slot): one cell function

## Polled every frame
- Every slot ui looks its links up three times a frame for a DataUpdate (containers/sys/icon.c:28, state.c:24,53): the slot
  or data tells its uis (ElementLinks) as it changes. The most work of these, a grid is 40 of them
- elementbar_system finds every bar's front each frame (widgets/sys/bar.c:1), statbar_system sets every level
  (stats/ui/sys/statbar.c:1): a dirty BarLevel
- canvas_resize_system compares the window's size (canvas2/sys/resize.c:27, its own TODO): the window's resize says so
- text_fit_system (texts/sys/fit.c:7), tooltip_deselect_system (tooltips/sys/deselect.c:8), device_mode_ui_system
  (huds/sys/device_mode_ui.c:41, a dirty byte checked by value), element_selected_* by state byte (interaction/sys/selected.c)
- slide_event_system fires each frame while held, moved or not (widgets/sys/slide_event.c:33)

## Colours and sizes for the style
- Bars: text and outline (widgets/set/statbars.c), a health bar's six (stats/ui/sys/healthbars.c:9), the load ui's
  (huds/ins/load.c:9,47), and the hold teal written four times (widgets/sys/bar.c:78, huds/pre/hold.c:23, sys/hold.c:21,
  ins/load.c:47): a Bar style
- 3D popups' outline (widgets/ins/popup3.c:15), icon labels (widgets/_.c), the screen overlay (widgets/ins/overlay.c:4),
  respawn and touch (huds/ins/respawn.c:8, touch.c:45), the resize handle (windows/ins/resize.c:35)
- A window's smallest size, 120 x 80 whatever the ui scale (widgets/sys/drag.c:35)

## In the wrong module
- Hold's start and end events in the bar's file (widgets/sys/bar.c:69): with interaction's hold, once it is an Elementbar
- A player's device modes in ui/pre/_.c:8 (its own note): the inputs module
- 28 empty files in ui and huds (`find src/ui src/huds -size -2c`)

## Untested
- spawn_popup3, and src/ui/touch has no tests: a joystick's spawn, drag and release
