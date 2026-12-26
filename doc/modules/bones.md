# Bones and Animation

How a character's skeleton is built, how it moves (walk, crouch, swings, ik, XR), how to look at it, and what was
learned making it look right.

Code: [src/bones](../../src/bones) (the skeleton, its animation state and systems), [src/bones/ik](../../src/bones/ik)
(arms, legs, the spine, planted feet), [src/parts/sys/bones.c](../../src/parts/sys/bones.c) (bones from body parts),
[src/xr/fun/body.c](../../src/xr/fun/body.c) (a headset's body). Skinning and weights:
[skeletons.md](../features/skeletons.md). Characters as a whole: [character.md](characters.md).

## The skeleton

- A character links its skeleton (`get_skeleton(world, character)`), the skeleton holds the animation state and its
  bones are its children (`BoneLinks`, in the shader's order). Links: `HeadBoneLink`, `HandBoneLink`,
  `ShoulderBoneLink` (the right, it swings actions), `OffShoulderBoneLink` (the left, the off hand).
- `spawn_part_bones` walks the body's slots from the chest, a bone a part (clothes have none, they move with the part
  under them). Each bone has:
  - `BonePosition`: its **pivot, the joint** with its parent's part, in the skeleton's space at rest. The skinning turns
    vertices about it (`bone.vert`: `bone_matrix * (vertex - bone_position)`), so it must be the bone entity's rest place.
  - `BoneCentre`: its part's middle, the same space. `BoneSize`: its part's half size (plus half a voxel).
  - `LocalPosition3D`: pivot minus its parent's pivot. The chest, the root, turns about its middle.
- Where a joint is (`part_bone_pivot`): across the axis the part and its parent are furthest apart on (by their half
  sizes together) halfway between their facing sides (a gap or an overlap); on the other axes the middle of where they
  overlap, else the part's. So an arm hangs from the shoulder's bottom, a shoulder from the chest's side, a foot's ankle
  is under its shin (not mid foot), a thigh joins the hips on its own line. A part with many children has a joint each.
- Before 2026-11-19 bones sat at their parts' middles: limbs turned about mid limb, a bent elbow pulled the forearm a
  gap off the upper arm and the skin between stretched into strips. If something needs a part's middle (a camera in
  front of the face, a mugshot, a box), use `BoneCentre`, posed now: `bone_centre_now(world, bone)` (bones/ins/look.c).

## What moves it, in a frame

| When | System | Does |
|---|---|---|
| zoxp_update | `walk_state_system` (controllers3) | `WalkState` from the character's speed |
| zoxp_update | `player3d_move_system` (controllers3) | the player's `CrouchState` (left control held, L3 toggles) |
| zoxp_update | `arm_control_system` | `SwingPhase`, `SwingBlend`, `CrouchBlend`; poses every swinging limb (`walk_limb`); the body's bob (the root's `LocalPosition3D`); its lean as its velocity changes (`MotionLean`) |
| zoxp_update | `action_guard_system` (actions) | `RaiseShoulder`: the right arm at its guard, or the walk's |
| zoxp_update | `shoulder_raise_system` | a raised arm (`RaiseShoulder`), its `SwingState` 0 so the walk leaves it |
| zoxp_update | `head_look_system` | the head to its `LookTarget` |
| zoxp_follow | `swing_ik_system` | the arms' ik targets: a guard while raised, a swing's motion, the off hand in a punch; `SpineTwist` |
| zoxp_follow | `spine_lean_system`, `spine_twist_system`, `feet_plant_system` | XR's lean and crouch, a punch's twist, planted feet (`FootPlant`, `FootStep`; the hips lowered to reach them, `FeetDrop`) |
| zoxp_locals | `arm_ik_system`, `leg_ik_system` | two bone ik by `IKWeight` (0: the walk's), by skeleton: its worker does its bodies next, with no merge |
| zoxp_locals | `xr_head_bone_system` | a headset's head turn, the head on the view's neck, by the camera: a merge of its own after it |
| zoxp_bodies | `bone_bodies_system` | a near body's bones as bodies on their joints (`Jointed`), the pose their target |

- One system poses a skeleton's walking limbs, with the skeleton, on its thread. As systems of their own (they were
  `arm_swing_system`, `leg_swing_system`) the limbs were split across workers and some read the skeleton's phase
  before `arm_control_system` moved it: one leg a frame behind the other.
- `SwingState` on a shoulder or thigh: 0 something else has it (a raise, the ik), else the walk does. The ik leaves an
  elbow, knee and foot to the walk while it swings their limb, and straightens them at weight 0 otherwise.

## The walk

`bones/sys/arm_control.c` (timing, the bob), `arm_swing.c` (`walk_limb`, `walk_leg_angles`).

- A step a half cycle: steps a second = the body's ground speed over the stride (`2 L sin A`, L hip to ankle, A the
  thigh's `SwingAngle`), clamped 1.2 to 4, a leg under 0.55m quicker (`walk_steps`). A fixed pace made the feet skate.
  Setting off it steps up to twice as quick: its feet begin under it, half a stride from where they'd be left behind.
- A walk begins with a step (`walk_start_phase`), by the leg already stepping, else the one furthest behind.
- Any number of legs to 8 (`walk_leg_sign`): one side against the other, each row front to back against the row before,
  so two legs walk, four trot.
- Speeding up, slowing and turning, the upper body leans against the change (`MotionLean`, from how far the trailing
  `MotionVelocity` is behind the body's), 9 degrees at most, and eases upright, never faster than
  `motion_lean_fastest`: a first person view is on the head.
- Legs ±25 degrees (`SwingAngle` on the thigh), the one swinging ahead lifts its knee (`walk_knee_lift`, by the cosine
  of the phase), straight as it lands. Arms ±28 against them, elbows soft, more as the arm comes ahead. Standing, the
  legs are still and the arms sway 5 degrees.
- Legs are put on their pose, not eased (the walk's blend already eases idle to walking): eased they lagged the phase,
  at 10 fps a whole step, and the bob drawn from the phase put the stance foot 8cm off the ground. Arms ease (it
  smooths a raise ending).
- The bob: the root goes down by what the longer leg lost of its height, from each leg's thigh and knee this frame
  and its bone heights (`walk_leg_heights`): `reach = upper cos(thigh) + lower cos(thigh + knee)`. The stance foot stays
  within 1cm of the ground, the head bobs 3.5cm in step. The head has no bob of its own (its random oscillation went).
- A first person camera takes 0.3 of it (`head_camera_bob`, controllers3/sys/head_camera.c): `WalkBob` on the skeleton is
  the walk's part of the drop, a crouch and a landing stay whole. The body keeps its bob, or its feet leave the ground.
- Written in place (`zox_getm`), not `zox_setv`: deferred, the root moved a frame after the legs.
- Not a body with `RestPosition3D` on its root: XR's, the spine places it.

## Planted feet

`bones/ik/sys/feet.c` (where each foot goes), `leg_ik.c` (the leg to it). A near body's (`PlantFeet`, added with its
bone bodies) and XR's; one further off has the walk's swing alone.

- A foot down stays where it is in the world (`FootPlant`), facing the way it was put down (`FootFacing`), as the body
  goes over it. Swung by the walk alone the foot on the ground slid as far as the body went.
- Walking, a leg steps by the walk's phase: it lifts, swings and lands half a stride ahead of its hip by the body's
  velocity. Standing or slow, it steps when it's too far from under its hip, or turned from it; one side at a time.
- Its joints hold it as they hold the rest of the body (`bone_joint_limit`), whatever poses it: the knee turns about its
  hinge alone, and a foot its ankle can't keep flat rolls over its toes or heel, its sole's lower end left on the ground
  (`ik_foot_roll_ankle`). Only a held head and an arm's reach (XR's hands) go past their limits. Tst `leg_joints`.
- Feet too far apart to stand up over lower the hips by what the legs lack (`FeetDrop`), in the same frame, so a planted
  foot isn't pulled off the ground; the more it's lowered the quicker the next step.
- In the air, limp, or past its speed in XR the feet are let go to the swing, blended with its whole pose. Back, they're
  held at once where they are, one still over the ground coming down as the end of a step.
- Tst `locomotion` (manual): five skeletons of plain bones (a person, short, long, crouched, four legs) through one
  course (walk, slow, run, stop, turns, sideways, back, turns on the spot) at 60, 30, 15 and 12 frames a second.
  `locomotion_shoved` (manual): shoved, thrown up, limp and up again, near to far and back, a foot on a step.
  `perf_locomotion`: what each system of it costs a body. `feet_planted` (manual): one standing, leant and shifted.
- They share walk_body.c: only the systems that walk a body, run in order at a fixed step, thousands of frames in a second
  (a whole engine's frame is 13ms). Checked by breaking the walk nine ways (2026-12-25): `locomotion` alone caught feet
  sliding, hips held up and no lean, `feet_planted` both feet stepping at once, `locomotion_shoved` feet held in the air
  or limp. Change one of them, break it again.
- A walking person of bare bones costs about 1.1 microseconds a frame for its timing and swing, 1.0 for its planted feet and
  1.2 for its legs (release, 2026-12-25; before it 1.1, nothing and 0.1). Not in it: the ground looked up under each
  planted foot (`collision_feet`), done for every near body now, not XR's alone.
- Known: a body going from near to further off while it walks has its legs swapped to the swing in a frame (a foot moves
  a quarter of its leg); a planted foot whose ground is taken or raised under it goes there in a frame; under
  20 frames a second, setting off or turned back, a foot left behind is pulled up to 2.5cm off the ground for a frame.

## Balance

`bones/sys/balance.c` (`Balance` on a near body's skeleton), `ik/sys/head_steady.c` (its head). Steady, stumbling, falling,
down, getting up: one body goes through them by its own weight, nothing plays an animation.

- Its shove is what changed its velocity that it didn't mean: a hit's kick, another body, a held push. Its own move says what it
  adds (`balance_meant`: call it from anything new that moves a character on the ground, after `balance_system`), else a slow
  frame's start reads as a shove.
- Stopped by a wall or a step at a run or slower it stops on its feet, from there to 4 metres a second it feels more of it.
- It's an inverted pendulum: its centre of mass (its bones' `Mass`) tips off its feet. Where it would come to rest
  (`tip + tipping / sqrt(g / height)`, the capture point) has to be within what its feet stretch over, any number of them.
  Outside it, `reach` is where a step has to land and feet.c steps there in `feet_catch_time`, the foot on that side first.
- A step begun to catch it is gone through with. Taken back as soon as it nearly held, it wobbled for seconds and fell late.
- Past any step's reach it falls: `movement_lock_fallen`, tipped over by gravity, limp once it's down, up again after a
  moment. Pinned, it lies down and tries again.
- About how hard: a hit (3.5 metres a second at most, `combat_present_hit`) makes any body stumble and none fall. Two running
  can. The knobs are the defines at the top of balance.c.
- Never falls: one with no legs. Dead, asleep or talking, its balance lets go.
- Seen from, it falls as any other. A first person view goes over with its head, its eyes kept over the ground it lies on
  (`head_camera_lift`). A headset's view stays the player's, its height and facing held (`xr_body_now`): they see their body
  lying there, and no ghost for so short a fall.
- It gets up facing the way it did as it fell (`facing`). It rolls as it lies: a first person view came up 36 degrees off.
- Put somewhere else as it stumbles (a portal, a respawn) it goes on stumbling, turned as its body is; its feet still at the old
  place don't hold it. They did: it was metres off balance, and fell (tst portal_walk hung 3 runs in 14).
- A head not seen from is level by its body's heading (`head_level_share`) and holds its look (`LookTarget`) in the world while
  its body turns under it.
- Tst, all manual, on bare skeletons (balance_body.c): `balance_shoved` (every side, six kinds of body), `balance_steady`
  (moving as it means to, its head and look), `balance_held` (walls, pinned, killed or gone far as it lies, seen from).
  By the engine's own frames: `balance_fall` (a villager on real ground), `fall_view` (a first person view), `xr_fall` (a headset's).
- It costs a body 0.08 microseconds steady, 1.5 stumbling, its head 0.23 (release, 128 bodies, 2026-12-25, `perf_locomotion`).

## Handling

`src/bones/handling`: a near body reaches for, holds, pushes and drags real things (`Loose3D`,
[physics](physics.md#loose-bodies)), and braces against walls. Zeland's action button asks for it; no npc or key of zoxel's does yet: call it.

- `body_hold(world, body, thing)` picks it up, or drags it when it's too heavy to lift; `body_push` puts its hands on it to
  walk it along; `body_pick_or_put` does what one button needs: takes the nearest ahead (`body_ahead`) or lets go; `body_reach` and `body_reach_point` only touch; `body_let_go`; `body_holds` asks if it has it.
- Its hands go to places on the thing as it lies now (fun/places.c): either side of it, one hand round a narrow one, the
  side it comes at to push. They follow it as it moves and turns.
- Only the hands' pull moves the thing (`Grips3D`), and it pulls back: the body leans against the load, bends its knees
  and spine to reach low, slows, and is tipped by a sudden weight but not a steady one (`balance_meant`).
- An arm is as strong as `handling_strength` of the body's weight. Over `handling_lifts` of what its arms can, it's dragged.
- Let go, a thing keeps the speed it had, and the arms ease back.
- Off balance by something in reach, a free hand goes to it and pushes its body back up: a wall, steep land, a loose body (as
  hard as that stays put). The nearest answers its look out (`SurfaceProbe`): each terrain's `collisions/sys/probe.c`, loose
  ones' `loose_probe_system`. Tiles are 2D, no 3D body stands on them.
- A hand on something doesn't push its body out of blocks (`collision_part_held`).
- Its limbs are its skeleton's: any number of arms, of any length, its head with none. Legs aren't needed.
- Not done: a mouth reaches by its neck as it rests, the neck isn't bent;
  fingers close round what one hand holds, by one amount.
- Tst, manual, on bare skeletons: `handling_reach` (heights and sides), `handling_hold` (sizes, walking, turning, knocked, let go),
  `handling_push` (masses, pushed and dragged), `handling_brace`, `handling_limbs` (0, 1, 2 and 4 arms, six bodies).
  `handling_world` is a villager on real bricks by a real wall, `handling_views` a whole character to look at (`--record`).
- What they measure: palms within 6mm of the thing, a knocked one back within 1mm; 3, 27 and 54kg pushed 2.1, 1.7 and
  1.3 metres in the same time, 300kg not at all; shoved at a wall it sways half as much as without arms, a hand
  on the wall in 0.1 to 0.25 seconds.
- It costs a body holding nothing 0.13 microseconds, one holding 3.5, the thing's physics 3.3 (release, 2026-12-26,
  `perf_handling`).

## Capsule bodies

`spawn_capsule_body` (ins/capsule_body.c) puts a small chibi body of capsule meshes on a character, no parts or voxels: one table for its
bones, one for how it looks. It walks, balances and handles things as any skeleton. Zeland's placeholder. Tst: `capsule_carry`, it picks up and
puts down a pebble and a boulder on flat ground.

## Crouching

- `CrouchState` on the skeleton (bit 1 held, bit 2 toggled), eased into `CrouchBlend`. The player: left control held,
  a gamepad's L3 toggles; 0.45 of the walk's speed, no running, shorter strides (`character3_move_system`).
- Thighs 55 degrees ahead, knees twice it, the feet turned back level: the feet stay under the hips, the bob's height
  maths lowers the body by what the legs lost (17cm), the head camera with it. The step's knee lift is 0.4 of a
  standing one (bent already, a full lift folded the leg to 168 degrees).
- A headset crouches by the player's real body instead (xr/fun/body.c, `HipsShift`, planted feet).

## Swings: punch, place, eat

`bones/dat/swings.c` (the data), `bones/ik/sys/swing.c` (playing it), `bones/fun/swing.c` (`skeleton_swing_begin`).

- A swing (`SwingStart`, `SwingSpeed`, `SwingKind`) runs 0 to 1 over its action's `SwingTime`: from the guard back,
  out to its hit, held, recovered. Poses are the hand's place in the arm's reach: out along the look, in to the body's
  middle, up, and the body's twist. Marks (`SwingMark`) are its events, the first the hit.
- An arm hangs and swings with the walk, whatever's picked, and is raised to its guard as it's used
  (`actions/sys/guard.c`, tst arm_guard): a swing and 2 seconds after, a cast and its cooldown, a battle, and an item held
  in its own first person view (kept in sight). It eases down over 0.7 seconds. From outside a held item hangs with the
  arm, the palm in and the elbow a little bent so a blade points up ahead. Tracked hands (XR's) stay as they were.
- The guard (raised, `swing_guard`): out 0.7, the elbow bent, the fist turned a little in. At 0.95 the arm was held
  up straight, a salute from outside. It's still in the first person view (tst punch_motion).
- Holding an item (`HoldingItem` on the skeleton, set by actions/sys/hold.c) the guard is `swing_guard_held`: further
  out, to the side and lower, the view kept clear of the held block (tst held_view). A swing goes from and back to
  whichever guard it has.
- Looking up a pose is placed as looking level, then turned up about the eyes, all the way; past the arm's reach the
  hand is along its line from the shoulder (0.9 of the reach): the shoulder turns the arm up into the sky. Pulled in
  to the eyes it filled the view's middle; held back from the look it hung low (tst guard_pitch).
- A first person body leans back looking up (`look_lean_system`, `LookLean`: 0.4 of the look's pitch, at most 20
  degrees), its head turned back by it in head_look_system so the view holds: the shoulder comes under the view, the
  forearm in front of the camera, not beside it.
- The hand: a hand rests in the anatomical position, its palm ahead (+z, it's thinnest along z), its fingers down
  (-y), its thumb out from the body (the right hand's -x, the left's +x; a left hand is a right's mirror).
  `ik_hand_rest_to_target(right)` turns the fingers along a target's forward and the thumb up: the palm in, a
  handshake's grip (an XR controller's, a fist's). The swing sets the fist's turn (`IKTargetRotation`) along the arm,
  the thumb up the view, rolled by its pose's `roll` (the thumb toward the body, the palm down: a quarter turn at a
  punch's hit, tst punch_motion).
- The elbow points to `IKPole` when set (a swing's: down the view, a little out), else down, back and out from the
  chest: it bent out to the side reaching up.
- The right palm held out at a point (`skeleton_palm_out`, bones/ik/fun/palm.c; a ball beaming a pal in): the arm straight
  to it over its guard, the fingers up, the upper body turned half the way. Said again each frame it stays, else it sinks.
- A held item sits out of the palm (+z), upright along the thumb, its front along the fingers (actions/sys/hold.c).
- Free roam (F1) keeps the pose: the camera leaving the head, the skeleton holds its look and its place on the head
  (`LookHeld`, `LookHeldEye`), the swing and the lean read it through `first_person_look` (tst free_roam_pose).
- A first person head aims from its camera (the eyes), not its neck: a dialogue's view is at the speaker's head's
  middle, it was at its top (tst dialogue_aim).
- The shoulder's ik turn (`ik_turn_to`) maps the upper arm's line and its rest front (+z, where the forearm folds) to
  the hand's side: the shortest turn from hanging spun the arm about itself reaching up.
- The off hand (`has_off`, `off_back`, `off_out`): in a punch the left fist comes up, reaches ahead as the right winds
  up, pulls back to the chin as it lands (the recoil), and stays up `swing_off_linger` after, so it doesn't drop
  between punches. `swing_off` gives it the swing's timing with its own poses.
- A new skill's motion is a new entry in `swings`, its reactions observers on its marks.

## XR

- The eyes ride the body's neck (the head bone's pivot), swinging about it with the headset; the view stays where the
  player's eyes are (`xr_body_view_off` takes what the body can't reach).
- The head bone's turn is the headset's with its parent's (the chest's) lean taken off. It turned by both: looking down
  the chest pitched forward and the head past the eyes, they went through it.
- Looking down pitches the upper body only a little (`xr_look_bend_max` 0.3): the head turns at its neck, so the eyes
  swing out ahead of the chest themselves. Pitched far (0.95) the body's neck sank 9.5cm under the eyes.
- `src/xr/tst/eyes.c`: the eyes against every part's box (the head's and hat's too) each frame of `xr_look_down` and
  `xr_lean`, and screenshots of what they see (`tst/xr_eyes/`).

## Looking at it

| Command | Shows |
|---|---|
| `bash bsh/tools/punch.sh` | the punch from 4 angles: `tst/punch_views/punch.gif` (its speed), `punch_slow.gif` (2s), `tst/punch_views.png` |
| `bash bsh/tools/walk.sh` | the walk: `tst/walk_views/walk.gif`, `crouch.gif`, `course.gif` (stops, turns, a run), `tst/walk_views.png` |
| `bash bsh/tools/poses.sh` | `body_poses`: held poses from 4 views, holes painted magenta (`--weights`: painted by bone) |
| `bash bsh/tools/ik_poses.sh` | the ik rig's poses (reaching, leaning, crouching) |
| `bash bsh/tools/body.sh` | `body_views`: the whole character, still |
| `--bones` (any of them) | bone gizmos over the body see through and painted by bone: a line joint to joint, a box round each part turned with it, in its bone's paint. In game: the Gizmos debug ui (g), Bones |
| `--xr-sim` | `xr_look_down` and `xr_lean` save what the eyes see to `tst/xr_eyes/` |

- The gif recorder (`src/graphics/fun/gif.c`): `zox_gif_record(path, fps)` from the next frame, `zox_gif_stop()`.
  Each frame keeps its real time, so a slow frame rate plays at the game's speed. `zox_tst_gif_fps` for more frames.
- The scripts pass `--1080p` and your settings (`zox_tst_settings=` for the tests' defaults). At 1080p software gl runs
  ~10 fps: good for finding frame rate bugs, see below.
- Frames out of a gif, and a strip of one view (each view is a quarter of the frame):

```bash
magick tst/walk_views/walk.gif -coalesce /tmp/f_%02d.png
magick /tmp/f_0[0-9].png -crop 960x540+0+0 +repage -resize 50% +append /tmp/strip.png
```

## Workflow

1. Look first: record it (a gif, the 4 views), cut a strip of the view that shows the motion, say what's wrong.
2. Measure it in the test: the thing you see as a number (the hand's reach, the lower foot's height range, the head's
   bob, the eyes' distance into a part), logged each run, then a check on it. A gif alone can't fail.
3. Find the cause before tuning: log the per frame values (phase, each limb's angle, the root) for a few frames. Most
   of these bugs looked like tuning and were structure (pivots, a frame of lag, a race, a double turn).
4. Compare against the commit before: a worktree (`git worktree add --detach /tmp/c2wt <hash>`), the same test
   there. Copy a new test across, swapping what the old code lacks (`BoneCentre` → `BonePosition`).
5. Run it at both window sizes (the test's and `--1080p`): a fix that only holds at one frame rate isn't one.
6. Then the touched tests: `punch_views walk_views crouch punch_motion skeleton_guard_steady punch_wind_up swing_motion
   eat_swing arms_in_step body_poses body_weights ik_poses skeleton_render bone_rebuild feet_planted head_camera
   xr_body xr_lean xr_look_down`.

## Lessons

- **Pivots at joints.** Limbs turning about their middles looked like a skinning bug (strips at the elbow).
  `bash bsh/tools/punch.sh --bones` shows each box turning about its joint.
- **`zox_setv` is deferred** to the next merge: in a multi threaded system writing another entity, it lands after the
  hierarchy, a frame late. Write in place (`zox_getm`) when the entity is yours to write (a skeleton's own bones).
- **Systems read other entities racily.** In one pipeline step each worker runs every system on its slice: a bone's
  system reading its skeleton can see it before or after the skeleton's own system. Do the work in the skeleton's
  system.
- **Eased poses lag.** Easing a limb towards a moving target lags it by a phase that grows with the frame time; anything
  computed from the target (the bob) then disagrees with the pose.
- **Measure what the bones were placed from.** A test resetting a falling body's position each frame measured against
  the reset place while the bones were placed from the fallen one (5cm at 10 fps): measure against the skeleton.
- **Turns compound down the hierarchy.** A local turn set "in the body's space" is wrong once a parent turns (the chest's
  lean): take the parent's off.
- **A gamepad's first input only switches to it.** The first press after the keyboard is not seen; a test touches the
  stick first.
- **SDL rewrites the keyboard every frame**, a test can't hold a key: drive a gamepad (`zox_tst_spawn_pad`,
  `zox_tst_pad_held`, add buttons with `spawn_device_button`) or set the state the key sets.

## Still to do

- The upper body leaning a little crouched (the lean is the XR spine's now, it owns the root's place).
- A smaller collision body crouched; not walking off edges crouched.
- A setting for how much of the walk's bob the first person camera takes (`head_camera_bob`).
- A wider joint blend for sharp bends; animations to and from Blender (next.md, Bodies and Animations).
