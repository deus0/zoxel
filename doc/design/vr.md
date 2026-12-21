# VR

## Scale

- a block is a metre, fixed: the world its real size
- the player's character is the wearer's height, measured automatically (from the floor, each session and after a view
  reset); 1.7m (average human) only by default: play tests, non XR players
- the eyes, their distance apart, walking in the room and the hands are tracked in metres onto blocks
- the player's height is measured from the floor each session and after a view reset, automatic: no setting; it
  maps their arm onto the body's

## Heads in walls

- the head can go where the body can't (leaning, walking in the room): when the eyes are inside a block the view fades
  to black, back as they leave it; the body isn't pushed, the view isn't moved (agreed, 2026-12)

## Calibration (later)

- a calibrate scene (new game / new character): your height logged as you stand, a skeleton gizmo showing you
  (the body as tracked), it shows you stretching your arms out; hold both triggers to confirm once they're
  stretched out: height and arm span onto the character (research other VR games first, doc/todo/current.md)
- a body's arms are generated at the wearer's arm length, so its hands are where the controllers are (an average
  human's until calibrated); stretching arms is a special power's animation only
- when a body's arms can't reach your real hands (short arms, or none: a part removed or missing), a ghost hand shows
  at each real hand: the hand's voxels, very faint, so you still see where your hands are

## Inputs

- the 3D pointer (each hand's ray, the trigger or a pinch to click) is the default in VR, not the navigator
- the navigator (the stick's selection, A to click) is a fallback: L3 and R3 pressed together toggle it on and off
- LT and RT step the navigator only while it's on; in pointer mode (the default) they only click with their rays
- one game window open at a time in VR: opening one closes the one before (windows can't be moved in VR yet)
- the action bar stays shown with the game menus open (in VR only, for now; the 2D and VR views to be made one
  later)
- each hand's ray is its trigger's ray, in menus and in play: LT acts on what the left ray points at, RT on the right's
  (3D ui, blocks, doors, beds, characters); drawn always, ending where it hits
- a hand's ray is its controller's aim as tracked while held, the tracked hand's aim when they're put down
- the head's ray doesn't run while a hand is tracked; it's the fallback with none (a gamepad, controllers lost)
- the player's own uis (menus, their tooltips, the action bar) draw over the world, never hidden by a wall nearer
  than them (a small room); uis placed in the world (npc names, speech) hide behind walls
- a ray on both picks the player's own ui (it's drawn over), never an npc's name or marker nearer than it
- talking: the dialogue sits fixed over the npc's head, as small as a menu (35-40% of an eye's width at most), facing the player, not ahead of the view (following the head it
  orbited, its buttons hard to point at); the npc's name label and marker rise over it while it's open, back down
  after; the rays stay the input, the navigator stays as it was
- the action bar: small and close, 35-40 degrees under the view's middle (a third of a metre ahead; at 22 it sat too
  high: Quest play test 2026-12-21), following the head
- the stat bars (health, mana, energy, as the 2D ones): a small pane over the left wrist (the right hand points and
  uses), following its bone, facing the view; with no left wrist (the arm removed: parts) at the view's top left,
  following the head
- the FPS setting's display (debugging on the headset): small, at the view's top right half a metre ahead, following
  the head, toggled as on desktop (the setting, z)
- the selected action: a hand's ray on an action bar slot, its trigger selects it (the trigger on the bar clicks it,
  it doesn't use the action); the grips step it, RB on one, LB back (as a gamepad's bumpers)

- text fields pull up the system's keyboard (the OS keyboard on Android, Meta's virtual keyboard in VR) while edited,
  as well as any keyboard connected (bluetooth, usb)

- the view is the head's, always: never moved or turned by the body's physics; the body does its best to keep up
  (turned and stepped toward the head); knocked over it gets up, the player's movement waits for it, the view stays
- leaning in place leans the body: the spine first, then the hips, both feet planted, the body never drifting; only
  the head past a clear reach (most of the spine's length across the ground) steps the body under it, both feet
  stepping after, never one

## Controllers

- play tests use virtual controllers and virtual hands (the pipe's scripted aim, hand, buttons, pinch), the ray and the
  trigger as a player does; gamepad shortcuts (the stick's selection, A) only as a fallback
- optional: hand tracking binds a pinch as the trigger, a grasp as the grip
- hands and controllers are both devices, always separate (a hand device and a controller device each side, its own
  transform and xr source; a hand's fingers' joints), both tracked at once (a Quest tracks hands and controllers
  together): don't merge them into one pose a side
	- the controllers still work alone (no hand tracking: a controller is the hand, as now)
	- a controller is held or put down: checked by whether it's in its hand (its tracked hand round it); a body's arm
	  follows the hand holding it, or the bare hand once it's down
	- a controller put down shows as a ghost controller where it lies (faint, as a ghost hand), so you can find it
	  and pick it up again
- buttons named as a gamepad's (A B X Y, LB RB grips, LT RT triggers, menu as start)
- the left menu button pauses and resumes (the pause menu); Y opens and closes the game menus (inventory, stats...)
- debug hands with no body (the main menu, other menus, the roam): a gizmo at each tracked device, all the time there,
  hidden once there's a body; a controller drawn as a controller (its handle and ring), a hand as a hand (its joints'
  bones as lines, the wrist to each finger's tip and across the knuckles, posed as tracked); not the ghost avatar
- a controller untracked (asleep, put down, lost): its arm rests at the body's side until it's tracked again
