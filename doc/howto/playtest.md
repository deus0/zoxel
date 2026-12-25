# Playtesting

Play the game, often. Every zoxer should playtest regularly: after a change, before calling a feature done, and now
and then just to play. A playtest finds bugs faster than tests do. Tests check what we thought to check; playing finds
what nobody thought of. One session with the nodegraph editor (2026-12-13) found, in an hour:

- Enter in any text field also paused the game (and Escape, digits, editor letters reached their shortcuts)
- the graph's right click menu shrank with the view's zoom, unreadable, and ran past the window's bottom
- a test's node kind ("tst source") in the game's create menu
- saved graphs naming prefabs by ids that change every build (a load lost their data)
- a window's title running under its header's buttons, a value field's text not zooming

Every one had passing tests around it. Write down what you find in [bugs.md](../todo/bugs.md), fix it with a test
that would have caught it.

## Playing by hand

`make rund` (a debug build with logs) and play. Useful keys: F1 the free camera (frees the mouse for the editor's
windows), Y the hierarchy, U the inspector, N files, Escape pauses.

## The face view: models' shapes

`/toggle face-view` in the terminal (backquote opens it; on a headset it opens as a window ahead of you) draws every 3D
mesh flat: each face its direction's colour (x red, y green, z blue, the negative side dark), no light, textures or
fog, a grid of squares on it, so a shape's profile reads at a glance (stairs that look like jagged peaks).
`/set face-grid <metres>` sets the grid's unit: 0.5 a block (the default), 0.03125 a 16 voxel block's voxel.
From the pipe: `/toggle face-view`. On a Quest: backquote on a paired keyboard opens the terminal window, type
`/toggle face-view` and Enter (backquote closes it), or without a keyboard
`adb shell "run-as org.zoxel.xr.debug sh -c 'echo \"/toggle face-view\" > files/control'"` (a `--tests` build, the pipe set up as below). It's view.glsl's zox_face_view (render_face_view, src/rendering/dat); tst
face_view checks it, the tool face_views (`bash bsh/tst.sh face_views`) shoots a stair block and a flight of stairs
from the side in it.

## A headset on adb

`bash bsh/vr/quest.sh wake` keeps a Quest awake and muted, and dismisses its "Finding position in room" prompt if it
lost tracking (seen after a reboot, 2026-12-16: a key event presses "Continue without tracking"); `sleep` puts it
back to normal.
`multiview` compares the app per eye and in multiview at scripted head turns (screenshots in tst/vr/).
`orient` checks which way up the view is drawn: red and blue cubes (control's `cubes`) shot with post processing on
then off, red above blue in both eyes or it fails. Run it on a new headset, or after a change to the eyes' drawing.
`play <file>` runs a file of control commands with a shot after each. Every mode but `wake` launches the app silent
(`--mute`) and ends asleep.

## A headset's power

Scripted play on a Quest drains it: nobody is charging it, and a session kept awake (`prox_close`) runs flat in a few
hours, ending the test with the headset off adb. Watch its battery:
- before each launch: `adb shell dumpsys battery` (level, powered); under about 30% and not charging, don't launch
- while playing: the game logs `[XR] battery [n%] drain [n%/h]` every 2s with its fps (`adb logcat | grep battery`);
  stop before it runs out, and say it needs charging
- after: force stop the game and let it sleep (`adb shell input keyevent KEYCODE_SLEEP`), don't leave it awake

## Playing from a shell: the control pipe

`--control <fifo>` (src/debug/ins/control.c) plays the game from lines written to a pipe, a line a frame, as a
player's mouse and keyboard would: no window needed (offscreen, software rendering), nothing on your desktop moves.

```sh
bash bsh/tool.sh play start            # builds, starts zoxel offscreen (zedit: play start zedit)
bash bsh/tool.sh play menu "click 230 230" "wait 40"     # then tst/play/menu.png to look at
bash bsh/tool.sh play stop
```

| Line | Does |
|---|---|
| `mouse x y` | moves the mouse (the screenshot's pixels, top left origin) |
| `click x y [right]` | moves, presses, lets go 3 frames on |
| `down [right]` / `up [right]` | holds a button, lets it go (drags: down, mouse, mouse, up) |
| `wheel n` | the wheel, up or down |
| `key <name>` | a key press: a letter, a digit, f1 to f12, enter, escape, backspace, space, tab, up, ... |
| `type <text>` | typed into the focused field |
| `wait <frames>` | the next line after that many frames |
| `shot <file.bmp>` | a screenshot (the play tool asks for one after each batch) |
| `target` | replies with the element under the mouse, its layer and parent, the mouse's lock; in XR the right hand's ray's too, and each hand's voxel ray and trigger (held, its device, disabled), the character's triggers and reach; then each game ray (left, right, and the head's while no hands are tracked): the block's name, position and distance, the character's name and kind, or nothing |
| `near <word> [radius]` | the 5 closest blocks (door, bed) or characters (villager, slime, quest giver, a name or an entity number) within radius blocks (8): `yaw` from the body's facing (`aim` with the head at 0 0), `heading` in the head's room (`head <heading> <pitch>` looks at it), `pitch`, distance |
| `goto <word> [radius]` / `goto off` | the character walks itself to the nearest match (`near`'s), a moving one followed, a step hopped, till within a block and a half and facing it (in XR the body, the view following); replies `goto: reached ...`, or `goto: stuck at ...` (4s without half a block, 40s at most); no pathing yet |
| `setting <name> <value>` | an app setting by its name, as the options set it: `setting Camera Outlines 0`, `setting Tonemap 2` (a slider's step); replies `set` or `no such setting` |
| `pad <button> [frames]` | a gamepad button held (3 frames): a b x y select guide start ls rs lb rb up down left right lt rt; in XR the controllers' (A, B, Y, menu as start, grips lb rb, triggers lt rt) |
| `navigator on\|off` | XR: the right hand's stick selection (A clicks it), the rays' fallback, off by default; L3 and R3 together toggle it on a headset |
| `stick left\|right x y` | an XR controller's stick, held until set again |
| `aim left\|right yaw pitch` / `aim left\|right off` | an XR hand pointed (degrees, from the head's facing), at its side of the head: its ray (a drawn line) selects on the 3D ui, `pad rt` clicks what it points at (the navigator off) |
| `aim left\|right ui` | an XR hand pointed at the middle of the nearest shown 3D ui (the start label, a menu), wherever it opened: send it twice to land it; works with the controllers asleep on a desk |
| `hand left\|right x y z` | an XR hand placed, metres off the head in its frame (x right, y up, -z ahead), until `aim ... off` |
| `fingers left\|right t i m r p` / `fingers left\|right off` | an XR hand's fingers curled, 0 open to 1 closed (thumb, index, middle, ring, pinky), the body's hand too, until `off` |
| `hands` | each XR hand: its grip and aim (position, forward, up in the world), its body hand bone's forward and up, its fingers' way and palm's facing as built, its ghost's turn: a hand turned off its controller |
| `head yaw pitch [roll]` / `head off` | XR's head turned (degrees, pitch down is negative); a headset's in place of its tracking until `head off` |
| `views eyes` / `views both` | XR drawn an eye at a time, or both in one pass (multiview, when it's on) |
| `time off` / `time on` | the world held still (game time stopped), for shots to compare |
| `cubes` | a red cube above the view's middle, a blue one below: which way up the view is drawn (gone in 60s) |
| `options` | opens the options window, as the main menu's Options button does |
| `mode hands\|controllers` | XR virtual hands (hand tracking: the aim, a pinch `pad rt`/`pad lt`, a grasp `pad rb`/`pad lb`; sticks and face buttons dropped) or virtual controllers (the default) |
| `/<command>` | a terminal command ([terminal.md](terminal.md)), its reply too |

XR: `bash bsh/tool.sh play start --xr-sim` plays the simulator. On a headset (a `--tests` build), set
`adb shell setprop debug.zoxel.control /data/user/0/org.zoxel.xr.debug/files/control` (and `debug.zoxel.autostart continue`:
straight into the newest save, or a new game; `new`: always a new one), start the app, then
`adb shell "run-as org.zoxel.xr.debug sh -c 'echo \"pad a\" > files/control'"` and `adb exec-out screencap -p` to look
(both eyes; the replies are in `files/control.out`).

XR actions: `aim right ...` on an action bar slot then `pad rt` selects it (the trigger clicks the bar, it doesn't use the
action); `pad rb` / `pad lb` (the grips) step the selection; with the ray off the bar `pad rt` uses it. E.g.
`/give skill me play_dead`, select its slot, `pad rt`.

Replies go to `tst/play/ctl.out`, the game's log to `tst/play/game.log`. Look at every screenshot, crop and enlarge
small things: a passing click can still have opened the wrong window.

## Scripted playtests: tools, not tests

A playtest is played and looked at, it isn't a test: a scripted one (input from its ready function, screenshots
after each step) is a tool (`zox_tst_set_tool`), in no suite, run by name with `bash bsh/tst.sh <name>`. What it finds
becomes a small test of the logic under it. Its input:

- `zox_tst_mouse(at, left)`, `zox_tst_mouse_right(at, right)`, `zox_tst_mouse_wheel(y)`, `zox_tst_mouse_end()` (ui tst
  helpers): canvas pixels, held while set, so a click is a press then a release a few frames on
  (`zox_tst_ui_click_at`, `zox_tst_nodegraph_edit_click` on an element)
- `keyboard_set_key(world, keyboard_get_key(world, keyboard, zox_key_enter), pressed)`: the player's keyboard is
  `zox_get_child_by_id(world, dbg_player, zox_id(Keyboard))`
- `add_text_typed("12 12 12")`: typed into the focused field
- `zox_screenshot_request`: a screenshot to look at; wait for it to empty before the next

Two: `editor_playtest` (gam/zoxel/characters/tst/models) plays the nodegraph editor (F1, the inspector's open graph, a right
click's create menu, pins wired by clicks, a value typed and Enter, a node deleted, a screenshot after each in
tst/models/editor_playtest/), and `terrain_playtest` ([remote_playtest.md](remote_playtest.md)): the terrain, circled
and from below.
