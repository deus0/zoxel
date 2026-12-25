# VR

Headsets (OpenXR, `src/xr`): what keeps a player comfortable, and how a headset player moves. Building and testing the
apks: [Android](../engine/android.md); the body and its stepping: [Bones](../modules/bones.md).

## Comfort rules

- **The camera is the real head, always.** Never smooth, lag, ease or push the view against where the player's head
  is: the eyes and the inner ear disagree, and that sickens.
- **No accelerating view.** Speeding up, slowing down and sliding to a stop are felt as sickness in a headset (the
  eyes see motion the inner ear doesn't). Moving the view by the stick: a steady speed, on at once, stopped at once.
- **Shake and bob make it worse**: keep what the view rides on steady.

## Post processing

The desktop draws its view into a render texture and one pass adds the effects (render_texture_rgb.frag). The eyes
draw straight into their swapchains, so `xr_eye_post` (src/xr/fun/eye_post.c) blends a triangle over each eye's world
instead, before the 3D uis. There's no extra target or copy, and it skips when nothing is on. The first draw multiplies
the world by the vignette, the water's soak and the fade's dark. A second draw adds the water's blue and the fade's
colour, and only runs when there's one. Each eye works out the vignette from its view angles, so both eyes match:
- kept: the vignette (CameraVignette: menus, a pause, talking), under water (CameraTint) and the canvas's fade
  (CanvasOverlay: a pause, game menus, dying, a game's end), each uniform or fixed to the view's angles
- left out for comfort: the blur. The whole view blurs with the head, the eyes try to focus it and strain. The noise is
  left out too: a grain stuck to the lenses at one depth in both eyes
- the Post Processing setting turns it on and off, the desktop's defaults; its Vignette toggle the vignette alone
- tst xr_post: each effect alone in the simulator's eyes

Camera Outlines, Bloom, Tonemap and HDR work in VR as on the desktop once Post Processing is on, by the same defaults
(HDR off), the player turns them off. While one is on each eye draws into a target of its own first (`src/xr/fun/eye_target.c`), then one
pass draws it into the eye's image: res/shaders/xr/eye_pass.vert (a triangle over the eye, flipped into a headset's top
down images) and the desktop's render_texture_rgb.frag, its outlines, bloom and tonemap, its grain off (`noiseless`):
- an eye's target: a colour (bytes; half floats while the tonemap, bloom or HDR is on, with mips for bloom), a depth
  and the outline mask (the rbo's, as a render camera's). Made while a setting needs them, made again for another
  size or format, freed when none is on (or Post Processing is off), and at a gpu dispose
- the whole eye is drawn into it (the world, the pass above, the lids, the 3D uis), y up; the outlines' near, far and
  width from the eye's own projection
- HDR: a headset's images are sdr, so in VR it keeps the eyes' colours past white in half floats (`zox_xr_hdr`); alone,
  clamped, it draws the same
- multiview: gl draws both eyes in one pass into an offscreen 2 layer target, each layer copied into its eye's target
  (its programs draw 2 views); vulkan draws each eye alone into its target (its pipelines draw one outside a views
  pass); then each layer of the image gets its eye's pass
- with none on, no targets: each eye draws straight into its image as before; y flipped there (a gl headset's images,
  and vulkan's), its triangles' fronts turned clockwise with it (`zox_gpu_front_clockwise`): without that vulkan culled
  every 3D ui and drew the world's backs (tst xr_ui_over_nopost, on vulkan's suite)
- a [portal](../modules/portals.md#in-a-headset)'s picture is drawn before the eyes, an eye at a time, its outlines on only with these
- tst xr_post_targets: each on alone in both eyes (outlines round a model, the filmic curve, bloom round a bright
  cube, HDR alone the same as none), the targets made and freed
- measured on a Quest 3 (2026-12-15, GLES per eye, a level's room, the display at 120 Hz, the `[XR] fps` log): none
  on 71 to 76 fps; HDR alone 67; Tonemap alone 68; Bloom alone 60; Camera Outlines alone 31; the defaults (outlines,
  the soft tonemap, bloom) 26. The outline pass' 64 taps a pixel are most of it

## Walls and ledges

How VR games handle them (Half-Life: Alyx and most others):
- **Moving by the stick (or teleporting)**: stopped by collisions, as any player.
- **Leaning the real head into a wall**: it can't be stopped (the head really moved), so the view fades to black
  while the head is inside geometry, till it's pulled back. Never push the view back out: moving the view against
  the head is one of the worst things for comfort.

## Moving by the stick (doc/plans/movement.md, step 4)

The body walks by the move like every character; the view doesn't (2026-11-27):
- **the view** moves at the stick's speed at once, steady, and stops at once (`xr_stick_velocity`, written by
  controllers3/sys/movement.c `player3_move_xr`)
- **its way** is the head's heading (`xr_stick_ahead`, flat), not the body's: the body eases after the head up to 20
  degrees off it, and walked a player looking out a doorway into its frame (tst xr_door)
- **the body** walks after it by the move (character3_move_system: physics, speeding up, sliding, collisions, the
  speed stat), pushed toward the view: its move is the stick's and `xr_stick_catch` (6) metres a second for each
  metre it's behind; a push past the walk's top speed is allowed to half again, so it catches up walking
- **the lead** (`xr_stick_lead`, xr/fun/body.c): how far the view is ahead of the body, the stick's move less the
  body's each frame, counted after physics where the eyes are drawn, at most 0.25m (a body a wall stops stops the
  view that far on, inside its own width). Room walking adds to it too: each room step (the hips past the real
  neck's reach, `xr_room_walk_system`) is lead, the move walks the body after it, no velocity set (doc/modules/physics.md)
- **the room walk runs after physics** (`zoxp_locals`, multi threaded on the xr camera): a frame late, the body
  catching up anyway; its lean (`SpineLean`, `HipsShift`) is read next frame by the head, spine, feet and hands alike
- **never into a block**: the lead is shortened till the eyes (the camera) led, and 6cm past them its way (the near
  plane), are in the air (`xr_stick_lead_clear`); an open door's blocks are air to it (`block_is_solid_at`), as to
  collisions: held out of them, the lead pulled the body back at the doorway's threshold (tst xr_door, xr_door_down). Without it a body stopped at a wall led the eyes 21cm into it
- **turning by the right stick turns the view about the head**: rotation.c turns the body about its middle, the eyes
  ~12cm ahead of it swung sideways (~0.3m/s turning on the spot); the lead takes the swing back (`xr_stick_turn`,
  only the stick's turn: the body following the real head turns the room back itself), the body walks back under
- numbers (tst xr_body, xr_stick): the view at speed in 3 frames, steady to 0.1% at 72 and 90 fps and turning,
  stopped in 3 frames; turning on the spot the eyes move under 0.005m/s; at a wall the eyes never in a block; the
  body leads by up to 6.5cm as it starts, under a mm walking, slides ~10cm past as it stops then steps back.
  `xr_stick`'s manual-floor fixture waits for its two-legged skeleton, eyes and view scale to settle before measuring;
  a fixed spawn delay let the first phase sample a body still being built on slow ci
- the body's own eyes can still reach into a wall: its collisions are shallower than its eyes' reach (~12cm ahead of
  its middle), that's the head into a wall fade (above), not done
- the balancer: the spine and feet (xr/fun/body.c, bones) already keep the body under the head for room walking;
  stick walking uses them as is. To try by play tests: the stop's overshoot, the hands lagging the real ones as the
  body starts (they're the body's, on the arms' IK)
- the real head leaning into a wall fading the view (above): not done yet

## Input

- controllers: a device a hand (`src/xr/pre/controller.c`), buttons named as a gamepad's (right A B, left X Y, grips
  LB RB, triggers LT RT, menu as start), sticks, an aim pose (its ray at 3D menus) and a grip pose (the body's hand)
- optional: hand tracking in the manifest (`bsh/devops/xr.sh`, not required), hands bound by `XR_EXT_hand_interaction`
  (a pinch the trigger and A, a grasp the grip) and the simple controller profile (`src/xr/openxr/input.c`)
- fingers: `XrFingers` on each controller, curls 0 to 1 (thumb, index, middle, ring, pinky) from touches and presses
- stat bars (`src/xr/fun/wrist.c`): the stats pane over the right wrist, at the view's top left without one; tst
  `xr_wrist_stats`
- the game menus' icons (the taskbar's, a window's) drawn in the eyes: tst `xr_icons` (each icon's pixels in an eye
  shot, against one with them hidden); with the pointers the 7th tab is the action bar's, lit while it's shown
  (doc/design/ui.md: pointer modes keep its tab), opening no window of its own
- hand joints (`src/xr/fun/joints.c`): a tracked hand's 26 in OpenXR's order, a runtime's `joints`: a headset's
  hand trackers (`XR_EXT_hand_tracking`, optional, `src/xr/openxr/input.c`), the simulator's and scripted hands'
  (mode hands) posed at the grip, curled by the fingers (`xr_hand_joints_curled`)
- debug hands (`src/xr/fun/gizmo.c`): with no body (the menus, the roam), line gizmos: a hand while its joints are
  tracked (a line a bone, the wrist to each tip, one across the knuckles), else a controller at its grip (handle,
  ring); tst `xr_gizmo_hands` (the lines on the simulator's joints open, pinched and moved; eye shots
  `tst/xr/xr_eyes/gizmo_*.bmp`)
- height: measured from the floor each session and after a view reset, automatic (no setting)
- scripted input (`src/xr/fun/script.c`): tests and the control pipe (`doc/howto/playtest.md`) set buttons, sticks,
  the head and the hands, read by both runtimes, so a script drives the simulator or a headset
- a headset: `setprop debug.zoxel.control /data/user/0/<package>/files/control` (a `--tests` build, release ones
  debuggable), lines through `run-as <package>`: `pad a`, `stick right 0 -1` (menus), `head 0 -30`, `aim right 10 -20`,
  `hand right 0.2 -0.3 -0.3`; `adb exec-out screencap -p` shows both eyes

## Code

- `src/xr/fun`: `body.c` (the body under the head), `hands.c` and `controller.c`, `roam.c`, `eye_render.c` (each eye's
  view), `scale.c`, `runtime.c`; `src/xr/openxr` (the runtime), `src/xr/sim` (a headset simulated for tests)
- tests: `src/xr/tst` (xr_body, xr_stick, xr_lean, xr_lean_step, xr_grip, xr_look_down)
