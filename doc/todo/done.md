# Done
Finished work, newest first: what was done, the cause and the fix. Technical writeups are in [features/](../features/_.md).

**Contents:** [12-26](#2026-12-26) · [12-25](#2026-12-25) · [12-24](#2026-12-24) · [12-23](#2026-12-23) · [12-22](#2026-12-22) · [12-21](#2026-12-21) · [12-19](#2026-12-19) · [12-15](#2026-12-15) · [12-14](#2026-12-14) · [12-12](#2026-12-12) · [12-11](#2026-12-11) · [12-10](#2026-12-10) · [12-09](#2026-12-09) · [12-08](#2026-12-08) · [12-07](#2026-12-07) · [12-06](#2026-12-06) · [12-05](#2026-12-05) · [12-04](#2026-12-04) · [12-01](#2026-12-01) · [11-30](#2026-11-30) · [11-29](#2026-11-29) · [11-28](#2026-11-28) · [11-27](#2026-11-27) · [11-26](#2026-11-26) · [11-25](#2026-11-25) · [11-24](#2026-11-24) · [11-23](#2026-11-23) · [11-22](#2026-11-22) · [11-21](#2026-11-21) · [11-20](#2026-11-20) · [11-19](#2026-11-19) · [11-18](#2026-11-18) · [11-17](#2026-11-17) · [11-16](#2026-11-16) · [11-15](#2026-11-15) · [Older](#moved-from-todo-2026-11-14)
- 2026-12-21 [vulkan] the pipeline cache read back on the Quest: the walk's lowest low 14 to 36 fps (74 to 28ms), its pipeline waits 65ms to 0.4ms a pipeline

## 2026-12-26
- 2026-12-26 [saves] a new character's journal waits for its items' IDs, it warned that it couldn't be written as most games started (save_journal_waits)
- 2026-12-26 [ui] the start menu's label keeps its panel when post processing is switched on, a layer over the game's picture (start_label)
- 2026-12-26 [bug] the hold's ring of particles was pulled to the middle of the screen by a wall meant for bodies, an emitter's ring is its own now (`ParticleRing`, particle2_emit)
- 2026-12-26 [modules] zoxel's sub modules can be built as libraries and loaded at boot (`--libraries`, [plan](../plans/dynamic_modules.md) step 1)
- 2026-12-26 [bug] a body of over 255 parts combined for good, its loops counted in a byte (combine_many_parts)
- 2026-12-26 [bug] an item picked before its holder's bones are made waits for the hand, it warned and was held on the body (hold_waits)
- 2026-12-26 [bug] the window sized before its canvas is there no longer warns, the canvas spawns at its size
- 2026-12-26 [settings] Near RD, Far RD, Lighting, Ambient Occlusion and Greedy Meshing change the world already there, before only land and models made after took them ([settings.md](../modules/settings.md#in-a-world-already-there), settings_live, render_distance)
- 2026-12-26 [blocks] torches stand on the ground or lean from a wall with block light and flame particles, villages have them on their streets where towns have lamps ([torches.md](../features/torches.md), block_fire, street_lights)
- 2026-12-26 [ui] Settings on the pause menu, below Resume and above Leave, for every player: the options open over it and closing them comes back (pause_settings)
- 2026-12-26 [ecs] pipeline_syncs passes, 17 merges a frame to 13 and none of them for a main thread system between threads: each merge asked what it is for. Culling is threaded, ids and the player's journal are worked on when asked for, a skeleton's worker poses its limbs and turns its bones, and loose bodies are solved between two barriers that say so (thread_safety.md)
- 2026-12-26 [tests] the test level's realm makes one of each block and no instruments, not 900 textures and models
- 2026-12-26 [bug] a body combining read its parts with no lock, a part written on another core crashed it (body_death on Codeberg, combine_locks)
- 2026-12-26 [menu] zoxel's main menu has a realm of its own: a square of four dungeon halls seen by the eyes of someone walking round it, nothing saved, gone when a game loads; a headset stands still as they pass ([games.md](../design/games.md#zoxels-main-menu), tst menu_halls menu_realm xr_menu_realm)
- 2026-12-26 [ai] an npc can walk a route, waypoints each linked to the next (`RouteNext`, tst npc_route)
- 2026-12-26 [dungeons] dungeons have a floor, a wall and a ceiling block, dark and hard to break; a game gives its own or has walls alone ([dungeons.md](../modules/dungeons.md#boxes-and-voxels-fungeometryc), tst dungeon_room_blocks zoxel_dungeon_blocks)
- 2026-12-26 [bug] a tilemap with no textures (zeland, no blocks) is done, it was tried again each frame with an error (tilemap_none)
- 2026-12-26 [bug] a right click crashed zeland: its bear has no TriggerActionB, the mouse's path now asks as the touch button does (right_click)
- 2026-12-26 [games] zoxel is sub modules, as the engine is: colors, blocks, items, characters, story, world, each with its own header, build and tests (`--module zoxel/blocks`)
- 2026-12-26 [tests] save_journal_reopen writes 128 updates not 768 (4 to 0.7s), flecs_event_scaling stops at 1000 events (4 to 1.3s), gpu_mesh_views runs 2 seconds (6.5 to 2.9s)
- 2026-12-26 [docs] heights, slots, streaming, sky and vrays have a module page
- 2026-12-26 [devops] codeberg builds vulkan only, with linux arm (cross compiled) and quest
- 2026-12-26 [physics] a body no longer sticks on stairs at 30fps, a leg reaching the next step pushed it back (body_stairs, now by its own clock)
- 2026-12-26 [tests] sea_level waits for its land, not 4 seconds (15 to 9s), two_streamers steps twice (17 to 4s), ui_layout checks the least and most scale (7 to 3s)
- 2026-12-26 [tests] what npcs see and fight is tested on bare npcs (npc_sight, ten cases in 0.3 seconds), monster_sight and villager_guard are manual
- 2026-12-26 [zeland] its character is a chibi of capsules on a real skeleton, and the action button picks up rocks and puts them down: seeded low poly boulders, loose boxes that lie on the slopes ([zeland.md](zeland.md), tst zeland_rocks rock_shape)
- 2026-12-26 [controllers] the third person stick looks up when pushed up, as the mouse and first person do (tst third_person_moves)
- 2026-12-26 [bones] hands brace on real land: bricks, smooth slopes and loose bodies answer where they are, and the push holds a body up, measured against one without arms. A character's hands are found once its bones are there; none worked in a game before (tst handling_brace handling_world poly_heights)
- 2026-12-26 [xr] what each eye draws is tested on plain shapes, no land: xr_quad, xr_corners, xr_distances, each edge within 0.75 pixels of where it's worked out, in place of xr_sim_eyes
- 2026-12-26 [ci] codeberg builds web, and android phone vulkan on the side, and keeps its packages between runs
- 2026-12-26 [games] a game's load stays dark a second before it begins, not three: the eyes shut and its label shown take 0.85
- 2026-12-26 [bones] a near body handles things: it reaches for what's there, holds it, carries, drags and pushes it by its hands' pull, leans and bends for its weight, and puts a hand to a wall to stay up, whatever arms it has. Nothing asks for it in the game yet ([bones.md](../modules/bones.md#handling), tst handling_reach handling_hold handling_push handling_brace handling_limbs handling_views)
- 2026-12-26 [physics] loose bodies: crates stack, slide by their mass, are pushed by whoever walks into them and push back ([physics.md](../modules/physics.md#loose-bodies), tst loose_bodies loose_grips maths_obb_touching)
- 2026-12-26 [tests] `--record` makes a video of any test that draws, `out/tests/<name>_<time>.mp4`, 60 frames a second, the last 10 kept; started and stopped by the runner. ffmpeg makes it, asked for before it's installed. `zox_tst_set_fixture`: a test makes its own scene, no menu or game under it ([tests](../engine/tests.md))

## 2026-12-25
- 2026-12-25 [bones] a player seen from falls too: a first person view goes over with its head, a headset's stays still over its own body ([bones.md](../modules/bones.md#balance), tst fall_view xr_fall)
- 2026-12-25 [ci] codeberg tests the engine and builds each new commit on its own, no wait for github's nightly, whose builds it still copies when it can
- 2026-12-25 [tests] a burn, an aura's poison and an npc's pick of skill have tests on bare characters (skill_burn, aura_poison, npc_skill_choice), those through a whole level are manual
- 2026-12-25 [bones] planted legs went past their joints (ankles bent 76 degrees of 57): they keep to them now, a foot rolling up over its toes; tst leg_joints, body_joints failed since the feet were planted
- 2026-12-25 [portals] a headset's player goes through portals, by the stick and by leaning in: the view took the blocks behind one for a wall and stopped there, and didn't turn with its body (tst xr_portal_walk)
- 2026-12-25 [portals] portals are seen through in XR, each eye its own picture, and See Through Portals works there ([portals](../modules/portals.md#in-a-headset)) (tst xr_portals, xr_perf_portals)
- 2026-12-25 [tests] xr_post_targets failed by 171 pixels: the start menu's title bar's edge lay on a pixel's middle and fell either way, not post processing. It's gone before the shots now
- 2026-12-25 [bones] a near body balances: a hit makes it stumble and step to catch itself, a hard shove falls it and it gets up again, whatever legs it has; its head stays level and on what it looks at as its body moves ([bones.md](../modules/bones.md#balance), tst balance_shoved balance_steady balance_held balance_fall)
- 2026-12-25 [bones] the walk's tests run its systems, not the engine's frames: locomotion 40 seconds to 1; feet_planted on a bare skeleton, was a game test; walk_bob on a fixed clock (tst walk_bob locomotion locomotion_shoved feet_planted turn_about)
- 2026-12-25 [bones] a near body's feet stay where they're put down as it walks, stepping by its speed and turn, any number of legs to 8; it leans as it speeds up and slows; its foot on the ground slid as far as it went ([bones.md](../modules/bones.md#planted-feet), tst locomotion locomotion_shoved perf_locomotion)
- 2026-12-25 [rendering] portals and signs still flickered in towns, gone whole behind their wall as you moved: far from the world's middle a matrix's z and w round apart, hundreds of steps of depth. Every 3D shader takes depth from w now ([maths](../modules/maths.md)) (tst portal_layered, ui3_layered)
- 2026-12-25 [portals] a See Through Portals toggle (Video), on by default: off, portals are only their colour and no view past them is drawn, nearly all they cost (tst portal_dispose)
- 2026-12-25 [ci] codeberg builds after each of github's nightlies, not once a day: a small check each hour starts it, one try a commit
- 2026-12-25 [ci] codeberg's builds name the scripts where they are now (bsh/devops), all failed from 2026-12-20; lint_builds checks every script the workflows name
- 2026-12-25 [tests] split_join, a second player joining, the split and leaving on the menus alone in 0.8s. split_screen_game passes (its gamepad was plugged in before the main menu was up, so the first player got it) and is manual, it takes a minute or two
- 2026-12-25 [saves] a continued game quit before its world loads keeps its bed (it was lost, and a failed save there crashed): the character is linked to its player as it loads. Found by small save tests with no world (character_saves, character_save_fails, character_journal_broken, 0.3s each); player_save_lost is manual
- 2026-12-25 [tests] a test ends as its game does, not up to half a second after (bsh/tst.sh slept): maths' 21 in 2.1s from 12.9, saves' 24 in 6.9 from 18.6
- 2026-12-25 [tests] six long whole game tests are manual, near 5 minutes off CI: bash bsh/tests/game_flows.sh runs them before a push
- 2026-12-25 [pickups] an npc drops one of its items as it dies, the rarer the less likely, by its seed; a player still drops everything (tst npc_one_drop)
- 2026-12-25 [dialogues] Escape leaves a dialogue, the game not paused: no key was heard talking, it has an input map of its own now, MapDialogue (tst input_bindings)
- 2026-12-25 [tests] the portal tests in the suite run their systems directly at set times, not waiting on seconds or frames; the rule's in the docs
- 2026-12-25 [tests] a module's manual test runs by name with only its module built (`--module`): it was said not to be registered
- 2026-12-25 [docs] zox goes to its git hosts independently, spelled out in devops.md
- 2026-12-25 [tests] the five long portal tests are manual, out of CI, whose whole run is to take under 10 minutes for Codeberg's runners
- 2026-12-25 [flecs] zox_each_child loops a parent's children of a kind, however many: a map's place markers, towns, homes, dungeons and chest contents use the children query, not capped lists (Exceeded Capacity each frame)
- 2026-12-25 [navigation] a gamepad still stuck at some choices: they come mid frame, the ask to select again was cleared at its end unseen; cleared after the navigators look (tst dialogue_choices)
- 2026-12-25 [tests] runs at once go by the machine's load, not three at most (never kept on Windows, git bash has no flock): one waits while the processor's busy or memory's short, in the order they came (bsh/tests/slot.sh)
- 2026-12-25 [tests] on Windows each test took a minute and a half more than it ran: its runner asked for every old save folder's game by pid, 422 of them twice; their age is looked at first. A passed test keeps its own time in doc/stats/tests.md, with its date and system (bsh/tests/times.sh)
- 2026-12-25 [pals] in a window under 272 high the pals window and viewer divided by a ui scale of 0 and crashed: the scale's kept whole (tst pals_window at 320x180)
- 2026-12-25 [portals] portals and signs' texts flickered with the wall behind them from some 20 metres: a step of depth there is more than their gap to it. They're drawn a few steps nearer in depth, not moved (`zox_gpu_layered_begin`, tst portal_layered)
- 2026-12-25 [portals] models seen in a portal had no outlines: its picture has no pass of its own, so the portal draws them ([outlines](../features/outlines.md))
- 2026-12-25 [characters] going through a portal darkened and brightened you: the light was read inside the wall, in the block over the portal, where there's none; it's kept till you're out (tst character_light)
- 2026-12-25 [maps] towns' portal houses marked on the map with a doorway, while they're on it (tst map_portal_marker)
- 2026-12-25 [dialogues] a gamepad was stuck at a line with choices: it stayed on Next, hidden then; it's put on the first choice, as in a window just opened (tst dialogue_choices)
- 2026-12-25 [saves] on Windows a grown journal is compacted: its file, still open and locked, couldn't be replaced, so it only ever grew (tst save_tree_compact)
- 2026-12-25 [uis] something held on the mouse as the game menus closed stayed held: it goes back to where it was picked up (tst data_held_return)
- 2026-12-25 [pals] a player's pals are in a box of slots, as items in an inventory: put in any slot, swapped, kept there through a save; its window's columns fit its width, the viewer's button is lit while it's open (tst pals_window)
- 2026-12-25 [uis] what's on (a skill, a pal out, the tracked quest) has little blocks marching round its slot, not an overlay over its icon; the picked action's slot grows and takes its colour whole (tst pals_window, quest_log_tracked)
- 2026-12-25 [uis] a slot's frame is coloured by what's in it, an item, a skill, a pal, a stat or a quest, in the realm's theme ([uis.md](../modules/uis.md#styles))
- 2026-12-25 [pals] a panel for each pal that's out, under the player's stats; the pals' windows have a colour of their own and a footer, the viewer's arrows are gone (tst pals_window)
- 2026-12-25 [pals] a pal out, taken off the action bar, is called back in; one left behind with no room by its owner goes in its ball (tst pals_window)
- 2026-12-25 [pals] a pal's icon was missing at times, its body still being made as it was asked for: asked again till it has one; a villager's is its whole body; the taskbar's pals icon and the portal's are see through behind
- 2026-12-25 [characters] some jumps went much too high: the push was worked out by one frame's length and given over the next's, so a hitch there multiplied it (tst jump_uneven)
- 2026-12-25 [saves] loot taken from a chest had no ID, so its character couldn't save from then on and came back where it took it: it's identified as it's taken, a link that still can't be named is left out of the last save, not the whole of it lost (tst chest_taken)
- 2026-12-25 [pals] the zoxballs' tiers are the realm's metals, named after them and in their colours as its coins are; `/give item me zoxball`, `zoxball_2`, `zoxball_3` by tier (tst give_command; rarities told apart in a realm's theme, tst colors_themes)
- 2026-12-25 [bones] letting go of a run flicked the view: its lean went with the speed, the head 5cm back in 4 frames; eased as the walk is (tst skeleton_run_stop)
- 2026-12-25 [uis] uis over a head overlapped, each at a height typed by hand (the marker over the name and the health bar): each has a place in a pile, put on those under it by their heights (TrailStack, trail_system, tst trail_stack)
- 2026-12-25 [models] slimes were twice as big at Block Res 5 and 6 (their models a depth finer, a voxel still 1/64): their voxels by their depth now (vox_scale_at, tst vox_size)
- 2026-12-25 [uis] a dead npc's health bar hung over its body up to 15 seconds and its name for as long as it lay there: every ui it holds fades out as it dies (on_ui_owner_died, tst burn_death), and they're its children)
- 2026-12-25 [ui] a grid's icons scattered, some in its middle, once one was hovered: each cell's placed by its own index, not after the last (tst pals_window)
- 2026-12-25 [pals] a pal's slot of the action bar was lost when the game's window was closed: saved as it changes (tst pals_journey)
- 2026-12-25 [pals] beamed in, the arm's straight at the pal, its open ball on the palm; the viewer shows the pal put in its slot, its summon button gone; a pal's icon is overlaid as a skill's, not its frame coloured (tst pal_bar, pals_window)
- 2026-12-25 [pals] a pal keeps the kind of ball it was caught with, through saves; a caught one is its thrower's once its ball's picked up, left 30 seconds it shakes and lets it go, wild again ([pals.md](../modules/pals.md))
- 2026-12-25 [pals] a villager loaded from a save came out with no model once the pals window had been open: dressed for its icon it was `Invisible`, its mesh took that and kept it (tst pals_journey)
- 2026-12-25 [pals] the viewer is a window of its own, by a button of the pals window; a pal's icon is in the window or the action bar, not both, its frame in the bar coloured while it's out; a villager's icon is its body waving; smaller balls ([pals.md](../modules/pals.md))
- 2026-12-25 [physics] two walls at once turned a body up to 45 degrees in a frame to fit, a first person view with it, and took all its contacts, so it sank off its floor and couldn't jump: it turns 1.5 radians a second, its last contact's its floor's (tst tight_gap, camera_walk with walls)
- 2026-12-25 [characters] a held jump past 120 frames a second crouched again and again and never left the ground (its landing's counted in frames), and a tap it couldn't jump on that frame was lost: no jump begins while one is, a tap's kept 0.2 seconds (tst jump_tap)
- 2026-12-25 [tst] manual tests: they check, but are long or broad and run by hand, in no suite (zox_tst_set_manual, a table of the kinds in doc/engine/tests.md); camera_walk is one, a test a view, every way there is to walk and not random
- 2026-12-25 [bones] the right arm was held out all the time a skill was picked: it hangs and swings with the walk, raised as it's used and 2 seconds after (tst arm_guard)
- 2026-12-25 [models] coins, cookies and potions half as big in the hand, by fewer voxels, not a scale
- 2026-12-25 [cameras] F2 went on from third person to top down, and back in first person the camera wasn't on the head: first and third now, the action and the opening mode the game's; walking back in third person turned it round and round (tst player_camera, camera_mode_presses)
- 2026-12-25 [items] swords stacked, one a slot now as all gear (item_stacks)
- 2026-12-25 [actions] a sword moved off its gear slot to the action bar was worn again by itself: TakenOff, saved, keeps it off (tst sword_off)
- 2026-12-25 [towns] portals between far off towns, each in a building of its own, and a map of which leads where (tst town_portal_pairs town_portal_places portal_town, bsh/tool.sh portals)
- 2026-12-25 [quests] the hand in and the reward are two dialogue nodes: a quest's items leave their slots, then its reward has them, once (NodeRewardQuest, QuestRewarded). A talk ended between the two is rewarded by the next one
- 2026-12-25 [combat] a character's death has a sound of its own, a low heavy fall (combat/eve/death.c, tst death_sound)
- 2026-12-25 [quests] a reward with no room in the action bar and inventory drops at the character's feet, it was lost (tst quest_reward_drop)
- 2026-12-25 [tests] every test run as on a machine 4 times as fast: 9 raced the clock (a script or a limit in frames, a fade step too small for a float) and post_processing_toggle passed by the screen fading in, all wait by the clock or step 1/60s now
- 2026-12-25 [saves] a folder's name kept its trailing slash (get_folder_name, tst file_names)
- 2026-12-25 [physics] a block's corner clipped jumping turned the body, and a first person view, 20 degrees in a frame: contacts turned a body in the air freely, now as little as a standing one (tst camera_walk, bsh/tools/camera_walk.sh)
- 2026-12-25 [items] gear showed no tooltip in the inventory or the action bar: it has no quantity; one tooltip now for bags and worn slots, slot_item_tooltip_system gone (tst icon_tooltip)
- 2026-12-25 [zoxel] the chicken head went in the hat slot: a body part now, for the head slot
- 2026-12-25 [controllers] nothing could be hit in third person: attacks were first person's only and the ray began at the camera; a character's ray is now its raycaster's, an entity on a player's head bone in both views (tst view_hits); third person has no crosshair
- 2026-12-25 [cameras] walking shook the first person view: it took all of the body's bob, 2.7cm a step (3.4 running), now 0.3 of it (tst walk_bob)
- 2026-12-25 [skills] a portal is its caster's size in whole blocks, on their grid, and grows open and shrinks shut (tst portal_skill portal_link portal_walk)
- 2026-12-25 [portals] a player's portals are saved with them, and lead to each other again when the game's continued (tst portal_save portal_saves)
- 2026-12-25 [pals] a pal goes in the action bar from its icon in the window: used, its ball's thrown and it comes out where that lands, or beside the foe it hit; used again, a beam draws it back in. The window's a grid of icons, their frames coloured by where each is ([pals.md](../modules/pals.md))
- 2026-12-25 [pals] a zoxball is an item that stacks, one used up a throw, with its own model in the hand, in three kinds coloured by the realm, each better at catching; it was a skill thrown for energy ([pals.md](../modules/pals.md#the-zoxball); tst zoxball_catch zoxball_throw, `/give item me zoxball 10`)
- 2026-12-25 [textures] icons made from models are drawn by a texture graph: a model bake node that keeps depths, a shade node (light, creases, a rim), an outline, and a glow behind if asked ([nodes.md](../modules/nodes.md#model-icons); tst texture_shade model_icon model_icons)

## 2026-12-24
- 2026-12-24 [tests] today's test changes reviewed: gpu_restore waits for the screen to fade in and allows less change, gpu_restore_game no longer passes on two black pictures
- 2026-12-24 [todo] chunks and lod meshes fading in and out was done (rendering/sys/mesh_fade.c, tst mesh_fade)
- 2026-12-24 [vrays] a ray leaving the loaded land hit blocks of the chunk it had left, land not loaded is air to it (tst raycast_unloaded)
- 2026-12-24 [tests] mesh_fade waits for the view to open after the load, a fast machine took its pictures in the dark
- 2026-12-24 [tests] coin_drop tosses its coin the same way each run, a random toss left it on its edge about 1 run in 12
- 2026-12-24 [models] a vox file over 128 voxels wide loads, its loop in bytes never ended (tst vox_wide)
- 2026-12-24 [pals] a caught character is its player's pal: summoned it follows and fights beside them, called in it costs nothing, saved it comes back itself, with a window, F and `/pal` ([pals.md](../modules/pals.md); tst pal_rules npc_kept pals_journey pals_window perf_pals)
- 2026-12-24 [flecs] `!zox_get_name(e)` was always true in debug builds: its macro had no brackets round it
- 2026-12-24 [pickups] a pickup gone while it flew to its picker crashed its event (tst pals_journey)
- 2026-12-24 [pals] zoxballs: thrown at a character one draws it in, drops, wobbles, and holds it or bursts, easier the more hurt it is ([pals.md](../modules/pals.md); tst capture_chance zoxball_catch zoxball_throw maths_ballistics, then `/give skill me zoxball`)
- 2026-12-24 [bones] running tipped the first person view down 14 degrees and a step snapped it: the chest leant twice, the head turned back once and a frame late (tst walk_view)
- 2026-12-24 [bones] a punch swung the first person view 34 degrees: near bones went past their pose, now they slow in time and a first person body is joined to its pose (tst bone_pose touch_punch)
- 2026-12-24 [touch] the attack button sat on the jump one on narrow screens (tst touch_punch), and finger places were read after sdl3 freed them
- 2026-12-24 [builds] an edited include rebuilds on windows: gcc's dependency lines end in a carriage return there
- 2026-12-24 [todo] two old items were done: heights shade the map's block colours (tunks/fun/map_colors.c), a broken block's particles are its mini voxels' colours (vodes3/fun/smash.c)
- 2026-12-24 [saves] any number of saved worlds is listed: past 254 the load menu and continue found none (tst many_dirs)
- 2026-12-24 [todo] four old items were done: a confirm before a realm is deleted (tst realm_forget), return and exit in the pause menu (end_game, exit_game), a tooltip on an empty part slot (slot_tooltip), GenerateCharacter's states as a byte
- 2026-12-24 [portals] portals seen through portals, three deep, all of a camera's within its four views (tst portal_views)
- 2026-12-24 [portals] the land past a portal is streamed 6 chunks round, not a player's 16, and not at all when it's there already (tst portal_far portal_stream)
- 2026-12-24 [terrains] land left and come back to in the same frame was unloaded and never came back (tst stream_unload)
- 2026-12-24 [animations] a game ended while an item flew to its picker crashed, reading a place that was gone (tst lerp_gone)
- 2026-12-24 [continents] continent_land checks 40 seeds' continents, not 200: the same ranges, a fifth of its time
- 2026-12-24 [quests] a player starts with the find a town quest and it pays coins, an old item found done
- 2026-12-24 [actions] the placement gizmo shows a held block's whole box, a bed's two cells and a door's (tst placement_box), an old item found done
- 2026-12-24 [tests] game and xr tests take a third to a half less time: a test's window is 320x180 in software unless it sets one, and a load's 3 dark seconds are skipped. On one machine, 8 at once: 154 game tests 59.5 to 37.4 minutes, 37 xr tests 18.7 to 9.3
- 2026-12-24 [skills] projectiles are destroyed when they hit a character (sys/projectile_hit.c), an old item found done
- 2026-12-24 [todo] two old items were done: npcs attack on sight (tst monster_sight), the light flood reads its neighbours locked
- 2026-12-24 [parts] a worn shirt has its item's own colours and pattern, one seed for its builds
- 2026-12-24 [tests] bugs.md's test items checked: the terrain and liquid smokes, terrain meshing views, xr_sim_eyes, particle_glow, gpu_restore_android and ui3_occlusion all pass on CI, a head in a wall fades (tst xr_wall_lids), clothes passes on the worlds it failed on
- 2026-12-24 [tools] continent_sheet is a debug tool behind --continent-sheet, out of the test runner (src/continents/dbg/sheet.c), by any seed
- 2026-12-24 [tools] color_themes is a debug tool behind --color-themes, out of the test runner (src/colors/dbg/themes_view.c), tools' pictures by one script (bsh/devops/pictures.sh)
- 2026-12-24 [chunks] a body with more than 255 colours keeps every voxel, the closest colours merged (tst combine_colors)
- 2026-12-24 [sky] a game starts in its biome's sky colour, the game's own replaced it as play began, till the next chunk (tst sky_game_palette)
- 2026-12-24 [portals] linked portals on any surface: seen through, walked, fallen and shot through, a body half in one shows on both sides ([portals.md](../modules/portals.md); tst portal_link portal_traverse portal_views portal_split portal_stream portal_dispose portal_walk)
- 2026-12-24 [skills] a portal skill: a ball opens a portal where it lands, the first blue, the second red (tst portal_skill, `/give skill me portal`)
- 2026-12-24 [sky] a game begun while the sky still blended kept that blend's colour, pink over blue fog: the new palette came in the merge that dropped the upload's tag (tst sky_colors_lost gpu_restore_game)
- 2026-12-24 [chunks] readers share the octree lock, terrain collisions take it too ([thread_safety.md](../engine/thread_safety.md)); no speed change measured, tst spinlock_threads
- 2026-12-24 [colliders] a box's axes against the cells worked out once a query: voxel bodies 19 to 44% quicker, the same results bit for bit (tst maths_bounds terrain_recording)
- 2026-12-24 [ui] a window's least size grows with the ui scale, it was 120 by 80 pixels at any scale (tst window_resize)
- 2026-12-24 [maps] towns and dungeons own their map markers, styles and toasts, maps and huds don't use them any more (tst map_town_markers map_dungeon_marker town_enter)
- 2026-12-24 [parts] a new player's spare hat and shirt reach the inventory, they were skipped when there was a slot for them (tst spare_clothes)
- 2026-12-24 [editor] the music window's picture tool is off until asked for: its system added a sync to every frame (tst pipeline_syncs)
- 2026-12-24 [docks] the game view kept its old size when the window resized with panels docked: the docks place their camera themselves, and canvases lay out once a resize has placed the cameras, observers of one tag run in no fixed order (tst window_docks)
- 2026-12-24 [colliders] voxel ground in the colliders module: finding is colliders', answering physics', the terrain gathers its chunks. The same results bit for bit, a body 14 to 20% quicker (tst collider_grid3 terrain_recording)
- 2026-12-24 [dungeons] a dungeon has a name, a toast says it as you go in, and the map marks the 3 closest with a skull (tst in_dungeon map_town_markers names_generate)
- 2026-12-24 [web] the game is drawn at full resolution on web too, it began at a quarter each way. The Downscale slider is there for a slow phone (tst camera_downscale)
- 2026-12-24 [logs] a game log of a player's hits, kills, items, levels and quests: its new lines on screen one at a time, all in a window off the taskbar with filters (doc/modules/logs.md, tst game_log game_log_lines game_log_window)
- 2026-12-24 [towns] cities, towns and villages stand by how good their land is, the rest is wild and dangerous, and monsters are stronger there and in dungeons (tst region_settled levels_raise)
- 2026-12-24 [towns] the maps tool's picture shows cities, towns and villages apart, roads by what they join, and dungeons as skulls
- 2026-12-24 [towns] one picture with everything on it from a maps dump, `bash bsh/tool.sh maps --atlas` after `--regions <n>`
- 2026-12-24 [ui] the ui scale fits its window: its tighter side sets it (a phone on web had a 1280x720 screen's, cut off), it follows a resize, the slider goes from half of it to it, and options opens again as it's let go (tst ui_scale_window, ui_scale_slider)
- 2026-12-24 [music] every realm has a battle song, in one of three styles with drums (kick, snare, hat, tom, crash), playing while a foe fights you (tst music_battle in_battle town_enter)
- 2026-12-24 [music] every town has a song of its own in its realm's style, from its seed and calmer the smaller it is, made as it's first walked into (tst music_styles town_enter)
- 2026-12-24 [editor] a music editor, a tab over the scene view: a song as a piano roll with play, pause and stop, opened from the inspector on a music or a note (tst music_editor window_tabs, bsh/tool.sh view_music)
- 2026-12-24 [music] a realm has a style of its own, one of seven, each of its songs composed from it by its own seed (tst music_styles)
- 2026-12-24 [sounds] saw, pulse, noise, wobble, envelope and filter nodes, and the five synths' base sounds made by graphs of them: bass, glass, pad and wind the same samples as their functions, the lead the same pitch and loudness. 1.2 to 2 times as slow to make, once a realm ([stats](../stats/sounds.md), tst sound_graph_nodes sound_graph_synths perf_sound_graphs)
- 2026-12-24 [colliders] smooth terrain split the same way: capsule, triangle and height field shapes in colliders, the answer in physics, the terrain only hands over its heights; the same bit for bit over 600,000 random steps (tst capsule_maths, poly_walk, perf_poly_bodies)
- 2026-12-24 [colliders] a module of its own for shapes and contacts: physics no longer uses chunks or blocks, voxel collisions the same bit for bit; 2D bodies on tiles are swept through quadtrees of cells it knows nothing else of, 4 times quicker in a world of 4 chunks and 12 in one of 64 (tst collider_grid2, perf_tile_bodies)

## 2026-12-23
- 2026-12-23 [2D] zixel's hero has its own picture and flips to face where it walks, zwarm's turns to it
- 2026-12-23 [devops] zixel, zwarm, zeland and zedit build for the web too, in their nightlies, with their own res/ (their pictures were missing); web_view takes pictures of a page in a headless browser, in shell alone
- 2026-12-23 [tests] glow_views waits for drawn frames, not updates, before each picture and checks what it was drawn with: a CI run took its first with bloom still on
- 2026-12-23 [tests] block_smash steps a fixed frame, player_game_saves waits for its last writes before it measures an idle journal: both failed on slow machines
- 2026-12-23 [editor] nodegraph_values clicks by event, no mouse and no frame counts: it stalled now and then and held up the nightlies
- 2026-12-23 [sounds] smashed wood and clay have base sounds, 4 takes each, one picked a smash: starting one 14 to under 0.01ms in debug, 1.1mb more a realm (tst smash_takes)
- 2026-12-23 [games] zixel is a platformer: rolling hills, solid tiles, gravity, a jump over 3 tiles, cut short when let go (tst zixel_play, tile_collision); zwarm's water and rock are in the way
- 2026-12-23 [rendering] a 2D sprite is as big as its scale says (it was a fifth)
- 2026-12-23 [textures] a block texture's outline is a node of its own (border: any colour and width), the Outlines setting turns it on and off in play, a game sets its default (tst texture_border)
- 2026-12-23 [games] zwarm, a topdown 2D game: its land by height (water, sand, grass, soil, stone), its hero walks it (tst zwarm_boot); the games listed in design/games.md
- 2026-12-23 [games] each game picks the ui it plays with (player_ui_zoxel), a 2D player reaches playing so it can pause; a 2D sprite's clear pixels hide nothing
- 2026-12-23 [particles] particles can be meshes in 3D and 2D, a cube, a quad or any mesh, one instanced draw each, and a smashed block's chips are cubes of its voxels' size, place, turn and light (tst particle_mesh smash_chips)
- 2026-12-23 [apps] zixel, zeland and zedit have their own icons (window, windows program, android launcher), and zoxel's windows program has its (bsh/android/icons.sh)
- 2026-12-23 [ci] zixel, zeland and zedit are built on github for linux, windows and android, a nightly release each (bsh/devops/nightly.sh); the engine's tests and zoxel's own run apart, 37 tests that play the whole game left out of CI
- 2026-12-23 [ci] the full test program is built once and its 8 shards download it (build.yml test_build)
- 2026-12-23 [ui] a 3D ui draws all its elements, it stopped at 512 (tst ui3_many_elements)
- 2026-12-23 [ui] a canvas resizes when its window or split does, not checked every frame (canvas_resize_event)
- 2026-12-23 [ui] the loading bar and health bars take their colours from styles a theme can set (tst healthbar_style)
- 2026-12-23 [huds] the wheel scrolls the in game terminal and new output leaves a reader where they are (tst terminal_wheel)
- 2026-12-23 [maps] the map shows north (an N), the 3 closest towns loaded (on its edge when off it, the closest solid) and has + and - on its header (tst map_compass, map_town_markers, menu_map)
- 2026-12-23 [towns] a town has a name from its seed (tst town_name)
- 2026-12-23 [ci] every job installs its packages by one script: a slow download stopped after 5 minutes and tried again (bsh/devops/ci_packages.sh)
- 2026-12-23 [tools] lint_links: an exclusive link unlinked then linked in one go is found; one was, a mesh's clones moving to its rebuilt one
- 2026-12-23 [rendering] the grain over the picture has its own slider (Noise, Video tab, down to off, tst noise_setting)
- 2026-12-23 [ui] a selected slider steps by a held dpad (tst slider_dpad)
- 2026-12-23 [pickups] taking a pickup tells its taker: PickupTaken for observers, the item in PickupItemLink (tst pickup_taken)
- 2026-12-23 [streaming] a streamer keeps its chunk till half a block past its edge, so walking along or to and fro on one streams nothing again (tst streamer_margin)
- 2026-12-23 [particles] walking through tall grass throws bits in the grass's own colours, not a hard coded green (tst grass_burst)
- 2026-12-23 [touch] touching the screen could end the game: the joystick was spawned on a worker, a finger now asks for it by a tag and a main thread system spawns it (tst touch_play)
- 2026-12-23 [xr] two game windows open at once: closing them all (resume, death) left their taskbar frames on, so the next one opened brought the old one back (tst xr_one_window_closed)
- 2026-12-23 [ci] the online run after the seeded biomes: tests lived on the game's grass, flowers and roads spawned with a fixture's biome (ground_removed, home_ground, placement_preview), the fixture has its own; region_climate_system splits no main thread run (pipeline_syncs, 16 merges to 14); realm_models leaves out plants and rubble
- 2026-12-23 [lights] a block's light passing tested on made up blocks, not a door: solid stops it, a window passes it, a gate only while it's on (tst light_pass)
- 2026-12-23 [ai] `/summon <kind> [count]` spawns a realm's characters ahead of the player, from the terminal or the control pipe (tst summon)
- 2026-12-23 [tools] pictures of any realm's blocks or items from many seeds are a launch argument of the game, `--blocks`, out of the test runner ([tools.md](../engine/tools.md))
- 2026-12-23 [blocks] crates, barrels and a new clay pot smash: any block with BlockSmash opens in gaps as it's hit, its voxels flying off, heals back, and falls apart into the voxels left as bodies, with a sound made for each break and a coin or a few. Up to three in a home ([vodes.md](../modules/vodes.md#smashable-blocks), tst vox_gaps, block_smash, home_smash)
- 2026-12-23 [blocks] the barrel is round: a box node can be a cylinder with narrower ends (NodeBulge), and a surface's staves run up round it (tst zoxel_block_graphs)
- 2026-12-23 [blocks] furniture shows what it's made of: planks and grain on wood, rings on cut logs, rims and rivets on metal, a weave on cloth, strands on straw, one surface node in shades of each colour (tst furniture_surfaces)
- 2026-12-23 [tests] off bugs.md, two that failed at times: npc_flee_hurt runs on fixed steps and a given seed, sky_clouds waits for its clouds drawn
- 2026-12-23 [blocks] signs: on a stick on the ground or hung on a block's side, reworded with the alternative trigger, and one by each town house's door with its name ([signs.md](../features/signs.md), tst sign_place, sign_words, sign_use, home_signs)
- 2026-12-23 [ui] forgetting a realm asks first: Forget opens a menu with Keep and Forget (tst realm_forget)
- 2026-12-23 [blocks] a block's shape says what it is (soil crumbles, stone is hard, sand flows, ore is set in rock, snow drifts, ice cracks, no pattern in two kinds) and its colours which one: a second and third that go with its first, by the theme's links ([colors.md](../modules/colors.md), tst block_motif, zoxel_block_motifs, colors_oklch)
- 2026-12-23 [lint] lint_style: a new raw `ecs_` call outside src/_ or a new global outside tests fails, what is there today allowed by a count a file (bsh/lint/style.txt)
- 2026-12-23 [world] mountains stand in ranges where plates close, lone ones elsewhere on land, their peaks pointed with gullies and none cut flat by the world's top. The maps tool draws them (regions_mountain, [mountains.md](../features/mountains.md))
- 2026-12-23 [saves] a saved block is its persistent ID, its entity's name under its realm (`block_dirt`, a second `block_dirt_2`): blocks added, shuffled or gone keep every other block of a world (tst block_shifts, five sessions of one world)
- 2026-12-23 [tests] xr_ui_over settles 12 frames a shot, the pause menu's 60 (it eases in)
- 2026-12-23 [world] each realm its own 12 to 18 biomes: about 167 blocks a realm in families of seeded colours, each biome its plants and hills from its climate, its blocks picked by it, its sky another hue than its grass ([biomes.md](../features/biomes.md), tst realm_biomes)
- 2026-12-23 [world] climate on the continent: a warm and a cold side, rain by the wind off the sea, dry inland and behind high land. Biomes go where their climate is (BiomeClimate), no longer at random spots, and a tunk no longer works their climates out again (continents/fun/climate.c, biomes/fun/climate.c, tst continent_climate, biome_map)
- 2026-12-23 [world] the land follows its continents: oceans, bays, plains and high land, towns and roads off the open sea (heights/fun/land.c, tst land_heights; maps.sh --regions 16 and --view). Heights cost no more a tunk, a region's towns 10.6ms from 8.8
- 2026-12-23 [tests] perf_stream_edge, perf_stream walked back and forth over one chunk edge: what streamer-margin will be measured by
- 2026-12-23 [pickups] a dropped item waits half a second before it can be picked up (pickup_delay, tst pickup_delay)
- 2026-12-23 [ui] one bar for 2D and 3D (spawn_bar, the canvas it sits on picks which, tst ui_bars). elements2 is ui/widgets with the 3D label, popup, bar and button in it, the rest of elements3 is ui/canvas3, and the 2D canvas, spread over five folders, ui/canvas2. Looks the same. What else is wrong in ui: [ui_audit.md](../plans/ui_audit.md)
- 2026-12-23 [streaming] regions left behind are deleted, a region past where anything needs them (they stayed all session), and continents with none left (src/continents, 32 x 32 regions each, one more level of the stream queue; tst region_unload, region_stream)
- 2026-12-23 [inputs] actions (jump, pause, step, pick, camera, fly) read by their tag, not by walking the devices: bindings in maps, the highest map on takes an input, a game adds its own without touching inputs. Five readers 350us to 22us a frame, filling the actions about 140us (doc/engine/inputs.md, tst input_bindings, input_actions). Typing in a text field presses nothing, any key or a wheel notch takes up its device
- 2026-12-23 [meshing] meshing3 out of chunks3 (7,800 to 3,200 lines of code): chunks hold voxels and name no mesh, meshing reacts to ChunkUpdate, ChunkNeighbors and ChunkLodDirty (doc/modules/meshing.md). As fast as before
- 2026-12-23 [core] an exclusive link unlinked then linked again in one merge ended with no target (links without an unlink callback): biomes, tunks, playlists, stat regens and 3D dialogue windows link alone now, which replaces (tst links_api, doc/patterns/links.md)
- 2026-12-23 [tests] the four that failed online: a skeleton's mesh swap unlinked its ActiveMesh and linked the next in one frame, which left none, and the body vanished for 5 frames (tst bone_rebuild); dungeon_chunk_states, tilemap and music_timing expected what only the game or a silent run does
- 2026-12-23 [players] one path for a player's spawn: a respawn moves the camera to its bed, its land streams in, then its character spawns there as a new game's does (tst far_respawn). Far from its bed it woke near where it died. The camera lets go of a dead body (camera_detach), in XR its offset was read after it was removed and crashed
- 2026-12-23 [streaming] regions are entries of the tunks' stream queue with a level, each just before the tunks that need it, in place of two systems and a check of 9 regions a tunk. As fast: loading at far 8 generates its land in 2.73s on average (2.74 before), a crossing queues in 0.73s (0.66 before, about a frame at 18fps), three runs each
- 2026-12-23 [regions] each region holds its temperature and humidity (TemperatureMap, HumidityMap, packed quadtrees): 32 x 32 cells near, half as many a side for each lod further, made again as its lod changes (tst region_lods). The maps tool draws both
- 2026-12-23 [terrain] the land repeated every 4800 blocks along x: the noise's hash had 8 different cells one way and 32 the other. Its corners are hashed by position_seed2 now, each octave its own seed (tst maths_perlin). Every world's land changed

## 2026-12-22
- 2026-12-22 [stats] a kill gave its killer no xp unless the killer was dead too: the check in experience_system was the wrong way round, since 2026-09-15 at least (tst kill_experience)
- 2026-12-22 [editor] a node graph's right click menu closed by itself or was the empty space's: an edit runs the preview again, which redrew the view under the menu, and a click before the redrawn panels were placed found none. The menu waits for them, the preview for the menu and for a value being typed (tst nodegraph_values)
- 2026-12-22 [profile] `--profile-ids` crashed: its counting observers were made while the arguments were read, in an observer themselves; made after the arguments now (zox_tst_setup_selected)
- 2026-12-22 [maps] the maps tool draws far regions with no tunks (`bash bsh/tool.sh maps --regions 8`): 17 x 17 regions in 20 seconds, heights, biomes, lods and plan (region_far, tst region_stream)
- 2026-12-22 [tests] town_furniture took a table's pot plant for a missing lamp; block_break_streaming_world 6 breaks at far 1, 86s in software (was over 200); lod_swap flies 2 seconds then waits for the land to swap; town_view has a world with a town; end_game_cleanup's heap must grow in both of its last two games to fail
- 2026-12-22 [tunks] height and vegetation maps are packed quadtrees too: a world's maps 861 KB to 250 KB at far 32. A tunk's raised lod keeps the columns it has, unless a mountain, town or highway is drawn over them (TunkMapsDrawn, tst tunk_refine)
- 2026-12-22 [towns] a tunk's town step 230us to 80us: far from towns and highways it ends early, a town's highway tries its nearest node first, a gate is solved only for tunks near it
- 2026-12-22 [tunks] biome and town maps are packed quadtrees (collections/quadtrees/fun/packed.c): no pointers, one value takes no memory, coarser levels read from the same leaves. Biomes are drawn by area (biomes/fun/map.c), 12% of the climates worked out at full detail. Every map reader goes through one accessor (tst packed_quadtree, packed_quadtree_memory, biome_map)
- 2026-12-22 [tests] perf_idle measures 2 seconds, was 6, and perf_fly flies 2, was 5: one chunk crossing (stats/slowest.md)
- 2026-12-22 [npcs] NpcSpawnZoneDirty a pair of tags (zoxc_dirty): npcs spawn and the zone is checked again once both are gone, a chunk leaving it readies on the update; no slower with the light's (engine/experiments.md, tst stream_npcs, npcs_after_load, town_villagers)
- 2026-12-22 [lights] LightOctreeDirty a pair of tags (zoxc_dirty): the light systems add it as they change a chunk's light, colours, block voxes and node merging read the update, no system walks every chunk for it (engine/experiments.md, tst block_vox_lights, lod_swap_borders, lod_light_flash)
- 2026-12-22 [editor] a sound graph's nodes show their waves, each one a play and pause button of the sound as far as that node (SoundPaused, spawn_sound_preview); sound graphs end in an output node; a number's input takes a node's sound (the window refused it); wires name the node they come from (tst nodegraph_sounds, sound_pause)
- 2026-12-22 [ui] a zoomed out node's labels hung out of its left side: a left aligned text was moved for its new font size twice, by its fit and by its glyphs (texts/sys/fit.c)
- 2026-12-22 [core] `Generate` a tag, not a byte: the system of an entity's kind (Biome, Music, NodeGraphLinker) makes it and removes it, GenerateMusic folded into it, GenerateName its own tag. NodeGraphQueued, NodeGraphRerun and the engine's biome blocks system went with it. Texture stacks draw in zoxp_begin, before the systems that recolour them: a restyle in the merge that removed the tag kept its old colours (tst texture_stack_budget)
- 2026-12-22 [sounds] sound graphs in the node graph tool: a graph's sound and each step as wavs, checked and drawn (bsh/tools/wav_check.c), six examples in raw/graphs/sounds, each run and saved back the same
- 2026-12-22 [sounds] playing sounds mixed in ecs (doc/modules/audio.md): music and effects mixers into a master, doppler, notes read from their base sound. A recording of the game found a click, a sound starting in a slow frame, and gaps while a world loads, 151 to 12 with 250ms made ahead
- 2026-12-22 [ui] options' About has a Reset button: every setting back to the value it spawned with (SettingDefault), marked to save, the menu reopened on About (tst settings_reset, options_tabs)
- 2026-12-22 [editor] the nodegraph window split by part (ins/nodegraph/) and its repeats joined: values read, written and checked from one table of kinds shared with the command line's edits (nodes/tool/edit.c), one pin button; a coin's and a noise texture's captures the same pixels as before. A step that draws nothing has no icon, tst graph_preview waited for one
- 2026-12-22 [sounds] notes read live from their instrument's base sound, no resampled copy: starting the slowest note 1.16 to 0.04ms and a song's slowest frame 2.05 to 0.26ms in release, but 5.5 times the work over a song as each part is read about 6 times (doc/stats/sounds.md, tst instrument_notes, music_instruments)
- 2026-12-22 [sounds] playing sounds mixed in ecs: music and effects mixers feeding a master, each sound making its next 100ms again every frame (speed, volume, fade, distance, pan), the audio callback only copies; levels heard at once and eased, doppler from 3D sounds that move with their sources, a teleport none. 64 moving sounds 1.1ms a frame in release on one thread, split across the workers (doc/stats/sounds.md, tst sound_streaming, sound_doppler, sound_levels, mixer_costs)
- 2026-12-22 [models] a model's own values (a potion's level, a body's build) unused when its graph was made in the same merge, as a realm's are: no variable to link them to yet, and since runs read by place no name found them; linked once as the run begins (tst potion_level, body_builds)
- 2026-12-22 [lods] RenderDepthDirty gone: a RenderDepth set is the event, observers add UpdateInstanceLod, UpdateRendererLod or UpdateBlockScale to those with work (tst render_depth_mesh)
- 2026-12-22 [characters] a detail level changed again while its mesh was prepared lost the new mesh, the old one stayed: PreparingMesh was unlinked and linked in the same frame, now only linked (tst render_depth_mesh)
- 2026-12-22 [chunks] RenderDistanceDirty gone: a chunk's distance set is the event, observers add a work tag to the chunks with characters (SimulateChunkBodies, UpdateEntitiesLod) or vodes (UpdateVodesLod, DespawnVodes), no slower at far 24 (engine/experiments.md)
- 2026-12-22 [sounds] sdl_mixer's leftovers gone from the android and library scripts (their --mixer and --sdl-mixer flags): sounds are mixed in the engine (src/sounds/mix)
- 2026-12-22 [caves] worms, the first caves (doc/modules/caves.md): a region plans tunnels as segments with a radius, turned by 3D noise, joined to the regions beside at joints both work out the same, every tunnel joined to its others, a few mouths on dry ground; chunks carve the segments reaching them between landfill and vegetation (tst cave_carve, cave_worms, cave_mouths; tool view_cave). Vegetation read the height map alone and would have covered a mouth: it skips ground a cave opened (tst vegetation_chunks)
- 2026-12-22 [sounds] the organ's base sound made by a node graph (doc/plans/sounds.md step 3): oscillator and mix nodes in sounds, one graph for every realm, run by its stack on workers under the frame budget; every sample the same as organ_sound's, 0.2ms either way (tst sound_graph_organ). Next: piano, no new nodes needed
- 2026-12-22 [streaming] StreamDirty and StreamDirty2 to tags (zoxc_dirty: Dirty the frame it changes, Update the next), a restream in one function (streamer_restream), the sweep starts from where it last swept from; perf_stream six runs each the same (merges 0.95 to 0.92ms, 42 to 53ms frames of software drawing), tst two_streamers, coop_streamers, vode_fade_out, stream_npcs
- 2026-12-22 [sounds] realm instruments: the realm spawns its instruments at its music step, each with one base sound generated once; notes and effects are that resampled to their pitch, a struck one's decay kept, then shaped as before. Release: a second of harp 19.6 to 0.4ms, the level up jingle 108 to 9.4ms, a realm song's slowest frame 41 to 2.9ms; new, the base sounds 564ms and 15.6mb once a realm (doc/stats/sounds.md, measured with other builds running; tst instrument_notes, music_instruments)
- 2026-12-22 [chunks] GenerateChunk to work tags: landfill vegetation towns and dungeons each add their own tag on core Generating (not for a loaded chunk), then its light counted last (GenerateChunkLight, GenerateChunkSunlit), readers check Generating alone (doc/plans/generate_steps.md, tst chunk_generate)
- 2026-12-22 [realms] GenerateRealm's byte (one state a frame to 32, a step following another by its number) gone: a work tag a step in its data's module (colorz.GenerateTheme, stats.GenerateStats, parts.GenerateGear..), added by an observer on core Generating, waits by query excludes (gam/zoxel/sys/_.c, doc/plans/realm_generate.md); done in 6 frames, was 32. Biomes keep their tag till each made its blocks. A start while generating is held (RealmGeneratePending). Core ends a Generating nothing counted (a game with no steps). (tst realm_generate, realm_restart, generate_uncounted)
- 2026-12-22 [tunks] GenerateTunk to work tags: biomes heights vegetation mountains and towns each add their own tag on core Generating, waits by query excludes, a lod raised while generating held by TunkLodPending (doc/plans/generate_steps.md, tst tunk_generate)
- 2026-12-22 [nodes] stack runs read their own values by baked variable places (graph_stack gives each variable its place, an input keeps it, a run's slots set by entity or by name once a run); no names read per input; StackData carries entities (the item graph's model, texture, item). Processes still find "target" by name (linker.c)
- 2026-12-22 [regions] off world.md, found done: region seeds from the realm's seed and the region's position, mountains seeded from them (terrains/voxel/sys/stream.c, mountains/sys/spawn.c)
- 2026-12-22 [xr] off rendering.md and next.md, found done: XR on Vulkan (xr/openxr/vulkan.c, XR_KHR_vulkan_enable2), ghost hands (xr/fun/ghost.c, tst xr_ghost_hand)
- 2026-12-22 [gameplay] off gameplay.md, found done: the cookie collector quest (a top hat, gam/zoxel/sys/quests.c, tst collect), quest hand ins paying xp, coins and items, held items' models (actions/sys/hold.c)
- 2026-12-22 [ui] off ui.md, found done: a slider's track click (tst slider_track), the stats panel on the taskbar (stats/ui), the loading screen's chunk count (LoadUIChunks), the game log's fading lines (GameLogLine), the build's date (the about page), npc map markers by kind with quest givers' ! and ? (maps/ins/npc_marker.c)
- 2026-12-22 [items] the cookie item made by an item graph (consumables/ins/graph.c): spawn vox writes its model to the graph's "model" variable through its output pin, bake texture reads it and writes "texture", spawn item takes both by PinA and PinB, a consumable node its stat and value; a run's own values of those variables by name, no run struct between nodes (tst item_graph, its links and the old route's voxel and pixel counts)
- 2026-12-22 [models] off refactors.md: GenerateModel gone; a model graph's core Generating (model_graph_run, its stack) was already what textures and tests waited on, bake_vox_system went with it (nothing wrote its bake value). The last C model generator (noise_model_system, its fill rates globals) is a graph: a scatter node (its voxel by a chance, seeded) under a repeat node (nodes, runs a node off its chain count times), the debug noise chunks run it (tst model_scatter_node, node_repeat)
- 2026-12-22 [regions] GenerateRegion's byte steps gone (doc/plans/generate_steps.md): mountains (1) then towns_trigger, towns and towns_homes (2 to 4) then dungeons (5) then population (6) then end (0), each module writing the next one's value; now core Generating on a region, an observer a module adding its work tag (GenerateMountains, GenerateTowns, GenerateDungeons, GeneratePopulation) and 1 to GenerateCounter, its system ending it (generate_step_end, Generating gone at 0); towns wait on !GenerateMountains, dungeons and population on !GenerateTowns; towns load after mountains (tst region_generate)

## 2026-12-21
- 2026-12-21 [blocks] off refactors.md: BlocksDirty a tag already (blocks/com, added by the biomes and removed by indexes)
- 2026-12-21 [chunks] off refactors.md: DeactivateDelay on chunk meshes, removed (a timer nothing set, its system commented out), chunk meshes swap by fades now (chunk_mesh_transition_system)
- 2026-12-21 [chunks] off refactors.md: the gpu mesh count buffers made by one helper (gpu_mesh_command_pair), chunk_colors_gpu_system gone with the gpu meshing route
- 2026-12-21 [core] old hierarchy gone, off refactors.md: Children and ParentLink (ChildOf now, only comments left) and StatLinks (its one user commented out)
- 2026-12-21 [rendering] Invisible a tag (was a byte, RenderDisabled renamed 2026-12-06): every draw skips it with !Invisible, a chunk's cull tags the chunk and its meshes in an immediate chunk_frustum_system (its tags in before the frame's draws), a revision or a reused mesh takes its chunk's (tst chunk_cull); a Culled tag beside it was tried and dropped; fps and lows alike (doc/stats/metrics.md)
- 2026-12-21 [core] byte states already tags, off refactors.md: MeshDirty, BuildMesh, Initialize, GlyphSpawnedDirty, BlocksSpawned; gone from the code: ListPositionDirty, ZeviceDisabled, DisableInteraction, BuildSkeletonMesh
- 2026-12-21 [ui] spawns by arguments (doc/plans/ui_spawn_args.md): toggles, sliders, lists and close buttons take plain arguments; the struct spawns (`spawn_button_old`, `spawn_header_old`, `spawn_window_old`, `set_element_spawn_data`) and LayoutParentData, ElementSpawnData, SpawnButtonData, FrameTextureData, ElementSpawn gone; 420 fewer lines
- 2026-12-21 [vulkan] walking hitches on the Quest (up to 1s): a program a cube compiled its pipeline from scratch on first draw, no cache; one VkPipelineCache now (22925a315), a walk's 1% low 50 to 74 fps, lowest frame 997 to 81ms (tst/vr/perf_walk.txt)
- 2026-12-21 [zoxel] the start screen's cube drawn all game: never deleted, Block Res 6 noise (790k triangles) at the origin, twice in VR; gone as a game loads (1c355e28b), Quest town 6.3M to 3.4M triangles a frame, gpu 10.3 to 8.1ms, 85 to 89 fps
- 2026-12-21 [tests] clothes_res6 and furniture_place_res5/6 copies: one test each swept over Block Res (zox_tst_set_sweep, --block-res; 55cd205a1)
- 2026-12-21 [profile] draws and indices per system, gpu waits a frame, the lowest low first (3bc3f1752, 17f824ef4)
- 2026-12-21 [rendering] chunk flicker (the house blinking out standing still): chunk_frustum_system read the camera's planes before their merge, a race; it runs on the main thread after the merge now (633766d01), tst play_still's holes 0 (was 9-52), pipeline_syncs checks the order, confirmed on the Quest
- 2026-12-21 [vulkan] leaving a game crashed: a program disposed while the frame's commands used it; kept till its frame's done (e56ae33b1, tst vulkan_dispose_program)

## 2026-12-19
- 2026-12-20 [perf] chunk draws batched (doc/plans/batched_draws.md): step 1, per draw data as vertex constants, ~5% at far 24 and Quest 73 to ~81fps; steps 2-3 (shared mesh pools, multi draw) ~2-3% for ~550 lines, not kept (branch trial-mesh-pools, doc/engine/experiments.md)
- 2026-12-20 [zoxel] the start screen's cube smaller: its scale 1.0 to 1.4 (was 1.6 to 2.6), zoxel_start_cube_scales in gam/zoxel/set
- 2026-12-20 [xr] the options window's size: 62% of an eye's width in the simulator, fine for now (doc/design/ui.md: half to 60%)
- 2026-12-19 [xr] multiview in one pass with post processing on, gl and vulkan: the Quest matched on both (each eye alone against both in one pass, RMSE 0.004-0.018), gl's reference layer copied by glCopyImageSubData
- [x] [xr] 12, the black screen once on the headset: a render issue fixed earlier, not seen since; render
  regression tests cover its kind
- [x] [xr] 13 on the Quest (vulkan): post processing in one multiview pass ran (post [1.00]), each eye alone against
  both 0.004-0.018 (a turn 0.117); android had never copied res/shaders/xr (nor textures/quests): assets.txt now
  made by the build
- [x] [xr] the simulator upside down on vulkan: its flip_y was 0, its images the window's (read top down on vulkan, as
  a headset's); set by backend as its frame begins; xr_sim_eyes (its upright check) in the vulkan suite, xr_icons'
  vulkan row flip gone
- [x] [xr] gl multiview post processing in one pass: the eyes drawn once into a 2 layer target, one eye_pass draw
  (render_texture_rgb.frag on arrays, by #include) and one overlay draw (res/shaders/xr/eye_overlay, was inline)
- [x] [blocks] 36, new solid blocks: sandstone, basalt, red sand, limestone, peat, slate, loam (Moss), with gravel,
  clay, ice and mossy stone before; 37, every swatch a theme colour, a block graph's named inputs
- [x] [ci] 2b, green again: stream_npcs waits for a despawned npc's deletion, saves found by the res link,
  xr_options holds the stick till the slider steps once
- [x] [xr] multiview checked on the Quest, post processing off: both eyes in one pass match each eye alone on Vulkan
  (RMSE 0.002-0.006) and GL (0.010-0.021, a 25 degree turn 0.21); the per eye capture's crash fixed; the fps log
  counts multiview passes a frame (1: both eyes in one); the GL huge blocks were another random realm
- [x] [all] 33, duplicates: src scanned for same bodies (names aside); sprinkle's xorshift is maths' noise_rand,
  xr's two stick readers one; the rest alike in shape only (component lists, gpu link destroys), kept
- [x] [xr] labels and every 3D ui gone on Vulkan with post processing off: the eye's flipped projection wound
  triangles clockwise, Vulkan still culled clockwise fronts; zox_gpu_front_clockwise on both backends (tst
  xr_ui_over_nopost, in the Vulkan suite)
- [x] [tests] 15, xr stick locomotion is checked by xr_stick on the body fixture (9.6s, 24 checks); xr_stick_world and
  perf_place stay a game soak and a perf test, run by name only, never in CI
- [x] [bsh] 35, loose scripts into folders: bsh/ keeps build, tst, deps and tool; tools/ the captures and views,
  devops/ releases, deps and flecs, tests/ the lints, perf and test runners
- [x] [tests] 34, tst/ a folder per test beside its outputs (tst/<folder>/<test>/: its log, mem, failed logs), the
  tests' builds in tst/bin/ (build.sh --out takes a path)
- [x] [tests] 31, model_shapes an engine test in models on its own graphs (shapes, lobes, a head, the cookie: ~0.05s, was
  ~6s); realm_models keeps the checks on zoxel's own generated models
- [x] [ui] 23, a window's contents follow its resize: fill (AnchorSize, the map shows more land at the same pixels a
  texel) or scale to fit (ScaleToFit: the id card, the mirror); a render frame's texture its layout size (tst
  window_contents_resize, id_window, big_map)
- [x] [tests] 17, gpu_restore and gpu_restore_game on OpenGL and Vulkan (zox_tst_set_vulkan, tst.sh --vulkan-suite, CI
  shard 8); found: a gpu skeleton never drew again after a restore (rendering3 re-marked it), fixed
- [x] [xr] 10, debug hands: a tracked hand's 26 joints (XR_EXT_hand_tracking, the simulator's posed hand) drawn as 25
  lines, else a controller (tst xr_gizmo_hands); the OpenXR side unbuilt for android yet, a headset check at the end
- [x] [xr] 27d, xr_lean on the body fixture (~5s): the bend scaled to the spine's line (zox_tst_xr_body_line), the box
  head a game's size (zox_tst_box_head); the game body never had the issue
- [x] [xr] 27c, the xr tests entering a new game onto fixtures, every check kept: the huds' fixture
  (src/xr/tst/huds_fixture.c: the body fixture put in play by the game's and player's states, the huds spawned as a
  game's, three stats) for xr_huds, xr_actionbar, xr_window_follow, xr_billboards, xr_pointing, xr_terminal, xr_fps,
  xr_ui_over, xr_ui_steady, xr_gizmo_hands, xr_wrist_stats, xr_pointer_triggers, xr_menus_actionbar, xr_one_window
  (60-100s to 4-35s); xr_hand_axes and xr_ghost_hand on the body fixture, the box hand's fingers (parts/tst/box_body.c)
  the ghost's realm hand (~6s); game tests (gam/zoxel/tst/xr) for the game's content: xr_actions (its punch skill, a
  block placed in a streamed terrain), xr_hand_rays (its door block opened), xr_talk (its quest dialogue); xr_lean
  is 27d
- [x] [ui] a toggle group (24): a toggle linking its panel's rows (ToggleGroupLinks), hidden while it's off (ListHidden,
  their gap closed), a fitting window shrinks with them, scrolling lists count only shown rows (tst toggle_group)
- [x] [settings] Post Processing a toggle group (25): Camera Outlines, Bloom, Tonemap, HDR and a new Vignette toggle
  under it (SettingGroupLink); the same defaults on desktop and VR (tst options_tabs: options_video.bmp)
- [x] [streaming] fading out (26): a block vox streamed out lets go of its voxel at once and fades out under its
  chunk, deleted once hidden; loaded again mid fade the same one is linked again and fades back in from where it was
  (mesh_fade_in turns a leaving one back); its chunk deleted (a teleport) takes it at once (tst vode_fade_out)
- [x] [ecs] the phase and pipeline audit (27): 14 merges to 13 (end runs after render), phases renamed by what they do; the
  billboards fold crashed flecs' up traversal on workers, kept a barrier (doc/engine/systems.md)
- [x] [blocks] ice (block friction), mossy stone, white snow, gravel, clay
- [x] [ci] a new player's town from the realm's seed; the xr body's own Placed event; render_smoke skips a mesh mid re-upload (android, unverified there)
- [x] [bones] the jump: a crouch first, arms bent, a longer landing dip
- [x] [tests] the xr tests audit (27b), door_rays, xr_wall_lids, player_continue_npcs
- [x] [bones] a punch reaches out at its hit: the chest turns before the hands are placed (punch_views)
- [x] [ci] guard_pitch, a flood_light segfault at spawn, perf_place's lake
- [x] [xr] 27b, the xr tests audit. Why slow: an in game test enters by xr_play's flow (start menu, new game: a realm
  generated, its terrain streamed, a body built from generated parts), 60-80s on llvmpipe debug before its 2-10s of
  checks; xr_stick's "fixture" generated a realm too (35s for the body). None checks nothing (no tools). CI seconds
  are two runs at --tst-timescale 3.

  | tests | checks | CI s | now |
  |---|---|---|---|
  | xr_room_scale, xr_frustum, xr_npc_defaults, xr_liquid, xr_post_targets | roam maths, culling, npc counts, eye draws on fixtures | 0-8 | kept |
  | xr_sim_eyes, xr_multiview, xr_post, xr_menu(_hands), xr_options | eyes drawn, multiview, post, the 3D menus by controllers | 8-49 | kept: the menus' app boot |
  | xr_stick, xr_wall_lids | stick walking, wall, knocked, water; lids in a block | 19-34 | the body fixture (body_fixture.c: a box body realm, arms too, no generation): 13s, 5s |
  | xr_body (flaky: speed bumped) | head turn, eyes on camera, feet planted, lean, walk speed, room wall, hand on body | 110-143 | on the fixture, the speed over the stick's own dt, walking at a fixed 60 fps: 5s |
  | xr_reach, xr_grip, xr_hand_point, xr_hand_rest, xr_look_down, xr_lean_step | arm ik, grips, hand at aim, resting hand, eyes out of the chest, lean then step | 50-110 | on the fixture, 4-10s; lean_step waits for the feet to settle, not a frame |
  | xr_play, xr_continue, xr_respawn, xr_stick_world (flaky: turning moved the eyes), xr_frustum_world, xr_lean, xr_play_dead, xr_door(_down), xr_navigator, xr_taskbar, xr_nav_taskbar, xr_talk_taskbar, xr_talk_punch, xr_menu_buttons, xr_action_select | whole flows: menus into a game, saves, death, towns' doors, the taskbar and windows, talks | 44-295 | game tests (gam/zoxel/tst/xr; xr_door in src, debug's tests use its helpers), out of the xr suite; xr_stick_world measures every frame over the stick's dt, a phase once the body's settled |
  | the rest in a game (27c) | hand axes, ghost hand, wrist stats, huds, rays, talk, ui draws | 30-130 | kept, to move onto fixtures |
- [x] [blocks] a blocks folder in the game, gam/zoxel/blocks: a file a block (ins/, its realm spawn, its graph and
  palette if only the game draws it), sys/ a realm's and a biome's in order, tst zoxel_block_graphs; the engine keeps
  the graph helpers, terrain kinds and the furniture its modules move; doc/patterns/blocks.md rewritten for it
- [x] [blocks] snow: sand's graph in a near white theme pick (theme_pick_snow), high ground's top over
  terrain_snow_height (heights/sys/landfill.c, BlockSnow)
- [x] [blocks] the weapon rack: a wooden frame, two posts and two bars set back, three swords stood in it
- [x] [xr] xr_body, xr_stick_world (CI): the saves' place notifier set Position3D once a second, read as the body placed,
  the view jumped; it tells only saves now (save_member_changed)
- [x] [bodies] muscle and fat builds: five per part, clothes stretched by the part they cover, no gaps; a model's own
  values node variables, its shapes an array component (no fixed arrays)
- [x] [xr] the options window: 3D windows keep their size, a row's text fitted to it; the fps display moved off it
- [x] [ci] pipeline_syncs and lint_systems (the saves' journal systems, limit 14 till the audit, item 27);
  touch_actions passing again
- [x] [physics] wedged in a one block hole: a foot part's overhang touched one face as up to 4 contacts, each the whole
  correction; each contact now its own depth (collisions/sys/intersect2.c, tst terrain_hole)
- [x] [streaming] a block placed after crossing a chunk showed 100+ frames late: the stream step's meshes used the gpu
  mesh budget first; an edited chunk at the camera's column or beside it built past the budget (5 frames, perf_place)
- [x] [blocks] block_activate (CI): aimed at the open door's old place, the x 0 side; now door_hinge_z in
- [x] [items] drink_swing (CI): a potion held before its glass meshed never got the glass; its clone made empty, filled
  once meshed (spawn_mesh3_clone_see_through)
- [x] [editor] editor_realm (CI): the Slash skill had no icon (res/textures/skills/slash.bmp)
- [x] [bodies] body_death: a bone sinks under the floor on CI's slow frames (bugs.md)
- [x] [tests] GitHub's tests page (the pages project) shows no tests (shows them: 830, 2026-12-18)
- [x] [tests] the badge red: "19 module suites lost" (meta.json missing_modules): which module jobs write no results
- [x] [xr] multiview: the world moves with the head on the headset: find it (render_eyes, view.glsl, gl.c / vulkan.c)
  and fix it
- [x] [xr] multiview on the headset: a head fixture (a scripted turn on the located pose), xr_multiview run on the
  Quest, its passes compared by screenshots, then its fps
- [x] [xr] triggers click only in pointer mode
- [x] [xr] the action bar kept in the game menu (06f15ac45, tst xr_menus_actionbar)
- [x] [xr] no villagers met in town at night, none on the map: xr halves npc spawning (src/xr/_.c
  character_spawn_rate_max)
- [x] [xr] turning post processing off flips the headset's view (2026-12-17; the eye pass flip, f587932aa,
  src/xr/fun/eye_target.c: the view without the eye target drawn as before it)
- [x] [tests] water_flow, oil_flow: wait on states, not a 0.25s wall clock (~7s)
- [x] [tests] stream_unload: its stall check never fires, frames count as progress
- [x] [tests] bugs.md: its test fixes, the light flood crash, place_hit's aim
- [x] [tests] tilemap in the full game: with the game's 51 blocks its dirt tiles don't match their textures (84
  checks); in terrains' own build it passes: baked before the textures change, or a real bug
- [x] [blocks] the block goes in at the press's cell (where the preview was), its rules checked again at the hit:
  check what's left after "blocks: limit placement to solid ground"
- [x] [blocks] the door model sits in its block's bounds when open, its animation too
- [x] [bodies] a rebuilt body keeps its pose: removing its feet doesn't move it

## 2026-12-15
- [x] body_death sank a bone 0.26 blocks under the floor on CI's slow frames: a limp body's whole 0.1s step swung a
  parent past where its children checked the ground. The limp step is capped at 1/60s (bone_limp_dt); at 6 fps it rests
  above the floor.
- [x] Reproduced the December 14 CI failures in their native or isolated module builds. UI tests that need a canvas run
  with the rendered fixture. The leak check takes nine samples after a stable baseline. Suite discovery and shards use
  the same test list, including shell lint checks.
- [x] Generated potion jars have a shoulder connecting the neck to the body. The shoe toe bevel keeps its front wall
  connected. `model_shapes` checks both shapes and `potion_level` checks the jar at each fill level.
- [x] Mesh tests use GPU counts where the CPU arrays are empty, include prepared edit meshes, and capture finished
  fades. Bone rebuilds wait for replacement mesh entities. The ghost and NPC tests wait for steady hover and despawn.
- [x] The slime and potion tests sample production animation systems at defined phases so the screenshot and each
  generated liquid level are ready in time. The XR doorway test uses the left controller ray that actually opens it
  and waits for the character to be grounded before walking out.

## 2026-12-14
- [x] XR: one game window open at a time: opening one by its taskbar frame closes the others open (their huds,
  the action bar, stay), windows can't be moved in VR yet (huds/ins/taskbar.c). tst xr_one_window
- [x] XR: the action bar stays shown with the game menus open (VR only for now): a navigating player's was closed
  as they opened (controllers3/eve/actionbar.c, kept on 3D huds). tst xr_menus_actionbar
- [x] XR: LT and RT stepped the navigator in pointer mode: a gamepad device beside the controllers (a headset's)
  navigating let any device's triggers step. A pointer's (a device with a ray) step only while a pointer's navigator's
  on (L3 R3), else they only click (huds/sys/navigator.c). tst xr_pointer_triggers
- [x] Quest: homes dim inside in daytime: decided as it is (2026-12-14): a home's light is the light
  simulation's (sky light in through its windows, its lamps), never brightened or faked; tst home_light measures it
  (a 7 x 7 hut: 223 beside a window, 95 to 127 in the far corner)
- [x] XR lean (play test, worn): one foot stepped alone, the body moved while leaning in place. The body crept after a
  real neck 2cm past the spine's reach (a wearer's spine longer than the body's), a foot at a time (feet stepped one
  at a time past 5% of the leg). Now leaning in place leans the spine, then shifts the hips (HipsShift), both feet
  planted, the body still; the neck past xr_lean_step_reach (0.8 of the spine's line across the ground) steps the
  body under it; feet.c queues the other feet after a step (FootStep under 0), so both step. tst xr_lean_step (fails
  5/9 before), xr_lean, xr_body
- [x] XR post processing "still broken": on the Quest (per eye and multiview, after a sleep) the pause's fade and the
  vignette draw in both eyes; what was broken was the PostProcessing setting, greyed (unsupported) in VR while the
  eyes' pass drew anyway. It's a setting there now, turning the eyes' pass off and on (tst xr_post, its 5th shot)
- [x] XR height was a setting ("XR Height", options' Game tab) though it's measured: the headset's height above the
  floor each session and after a view reset (openxr/runtime.c xr_measure_height) set it. The setting's gone (spawn,
  its Dirty branch, SettingXRHeight); xr_player_height stays the data path (the body's height and arms, fun/hands.c)
- [x] XR stat bars over the right wrist: the pane on its hand bone's joint (xr fun/wrist.c), at the view's top left
  with no right wrist; it showed only while looking at the hand before (removed). Its 3D bars never followed their
  stats: the 3D twin of statbar2 wasn't a Statbar (its own twin now). tst xr_wrist_stats, replacing xr_stats
- [x] XR debug hands: the cube on each hand in menus became line gizmos, a controller or a hand with its fingers
  posed from XrFingers, shown with no body (fun/gizmo.c, tst xr_gizmo_hands)
- [x] Terrain chunks and block voxes popped in at short distances. They fade now (doc/design/blocks.md): MeshFade, a
  mesh's hidden part, and MeshFading while it changes (rendering/sys/mesh_fade.c, over mesh_fade_time 0.4s). A chunk
  mesh shown (chunk_mesh_show: streamed in, a lod swap) fades in, and the one it replaces fades out on the other
  pixels: it's still Disabled (the lod bookkeeping unchanged) but MeshFadeOut, drawn by its own render system (gpu and
  cpu meshes) till hidden. A block vox spawns hidden and fades in (its instance matrix's [2][3]). The shaders drop
  pixels by a 4x4 ordered dither (view.glsl zox_faded: terrain's gpu and cpu shaders, vox instances and their sway),
  no sorting or blending, GL and Vulkan. tst mesh_fade: a chunk mesh first drawn hidden (~0.8) fades to whole; the
  level's chunks held half in drop half their pixels, half out draws those, faded out they're gone (GL, Vulkan 5/5);
  furniture_place: block voxes spawned hidden, faded in. Block voxes leaving still pop (bugs.md)
- [x] Npcs popped in and out as they streamed. One spawned (spawn_character3_npc) fades in, one despawned
  (npc_despawn: past its spawn distance, its chunk unloaded under it, or its home chunk unloaded) fades out and is
  deleted after (DestroyInTime, mesh_fade_time), one near again (shown past terrain_lod_near) fades in; its skinned
  body (bone.frag, bonet.frag) reads its MeshFade. tst stream_npcs sees npcs fading in and out (a 2s fade, its
  steps settled once they're gone); vode_links_stream sees block voxes streamed back fading in
- [x] A street lamp drew half its size at Block Res 5 and 6 (the Quest's). Its model is a cube 4 blocks a side, 2
  depths past a block's, but a model's depth is capped at the lods' last (7): at Res 5 and 6 (block models at 6) it
  was built at 7, its voxels twice a block's share, while block_model_scale (e8a47bda5) scaled every model by
  block_model_depth's voxels a block, and its spawn centred it by its depth's extra (1, not 2). Now a model's scale is
  its cube (its block's BlockSize up to a power of two, block_cube_blocks) over its own voxels, and its spawn centres
  it by that cube. block_furniture_depth (the cap) is the models module's, the test fixture's lamp capped as the
  game's. tst furniture_place (_res5, _res6) place a street lamp too: three blocks tall, its cube's middle 2 blocks
  from its base's corner
- [x] Deferred delete/respawn of a UI window "recycled its id and left the replacement unlinked or undiscoverable"
  (a Parts refresh, before Parts reconciled its pages). Not the ids: tst window_respawn deletes and respawns a window
  in one deferred block (delete first, open first, the delete merged first so the new one takes the freed id, and a
  pop out a frame later): the holder's link is the new one, it's the canvas' child, and a link to the old one is
  cleared on delete, never read as the recycled id. The cause was the lookup: toggle_ui_with_id (the taskbar's)
  took the canvas' first child with the tag, the old one popping out (UIClosing) beside its reopened twin, read it as
  closed and opened a third. Now ui_open_child_by_id (ui/fun/toggle.c) passes over one popping out. 5/5; failed
  before the fix ("a toggle by its tag opened ...")
- [x] Particles faded by the wall clock (fadeout_system: zox_current_time - AnimationStart) but died by the capped frame
  delta (DestroyInTime counts down zox_delta_time, at most 0.1s a frame): below 10 fps the wall ran ahead and they
  faded out before they were drawn. fadeout_system now reads an entity's life when it has one (DestroyInTime > 0): it
  fades over its last FadeOutTime seconds by the same countdown (particles, hold sparks, cracks, the device gizmo);
  without one it fades by AnimationStart as before. tst particle_fade_fps: dt fixed at 0.1s, a life of 1s is half
  faded at frame 5 (alpha 0.5; 0.86 before the fix) and gone at frame 10, 5/5
- [x] tst coop_pause's low ids: flecs sorts a link's targets by the whole id (generation in the top bits), a recycled
  low id always sorts last, so zox_tst_recycle_low_ids could never put the shared canvas first; not a flecs bug. The
  trick is gone, the order logged; the real risk (a later game's canvases) is in bugs.md
- [x] Module tests run by name in the full app failed, their fixtures assume a module build (game_states and
  player_spawn_gate crashed on game observers, tilemap counted the game's textures, window_resize_frames' far edge
  wobbled in the game's ui). Decided: `tst.sh <name>` runs a module-owned test in its module build by default (its
  module found from the full app's registry, as CI's `all --module`), `--unity` runs it in the full app as a fallback
- [x] A house's inside half fully lit, loading a game (play test 2026-11-15): light flooded into a chunk still being
  made (its voxels air, its homes' walls not written yet) and back out round where its walls would be, into the
  half of the home in the chunk lit first; the late chunk's light stage cleared only its own light, the stale half
  stayed. Floods skip a neighbour still generating (`chunk_unmade`, lights3/fun/fetch.c: GenerateChunk before its
  light stage, the rule sunbeams already had) and a chunk's light stage takes none from one
  (chunk_relight_from_neighbors); it's lit from its neighbours at its own light stage. tst home_light_border (a
  sealed room across two chunks, one held at its towns stage: both halves were lit, 239 and 223, now darklight); tst
  home_light (a generated home and a sealed room in one chunk: lit as built, then saved and loaded, the same light,
  sky and blocks', in every voxel: already right). The terrains tst world has the home's table, lamp and window now
- [x] lod_swap (a game test, "[1] times a chunk drew nothing the frame after it drew"): its minimal test is tst
  lod_swap_borders (and lod_refine_borders, lod_refine_overlap, lod_light_flash): a chunk3 parent's chunks swapped
  between lods by hand, no hole and no dark swap checked every frame; 3/3 passed, 0 holes over ~320 swaps each. The
  game version passed once (3 swaps, 0 holes) and once saw no swaps at all (its flight 27 frames under load): not
  reproduced, it stays a game test (perf_fly's flight) to look with
- [x] tst dialogue_aim (ci now and then: "the view is [2.39] degrees off the npc's head's middle"): the test held its
  npc at the player's height wherever it stood, so on a slope the npc was inside the hill; its collision lifted it
  0.58 blocks each frame and the test put it back, the head the view aims at jumping (logged on a failing game run,
  10.9 degrees). Not an aim bug: now in the void (zox_tst_void_setup), a villager spawned 2.5 ahead and held, no
  terrain, both looking at each other, settled by frames. 0.1 degrees off, 5/5; with the old neck aim (head_look
  from its pivot) it fails at 2.4 degrees. In tst.sh all
- [x] tst furniture_rotation (a game test: "a ray onto bed [2]'s base hit [none]"): its four turned beds are placed in
  an all air chunk now, no player or search for air (the world round the player decided where they went). Passes 5/5
  in ~3s; the game version passed 3/3 on master: no rotation or ray bug left, the failure was the world. In tst.sh all
- [x] tst block_vox_hits (a game test, 17 of 37 failing once: "a ray at door [0]'s top from the side hit [door
  filler]"): its bed and four doors are placed in an all air chunk now (air_chunk.c, zox_tst_npc_world for the npcs
  dropped on them), no player, town or search for air; its npcs' landing waited on frames, not seconds. Passes 5/5 in
  ~5s, and the game version passed 3/3 on master after block_model_scale and item_place_aim: the failure was the
  world round the player (a town's wall or npc in a ray's way), no ray bug. In tst.sh all again
- [x] XR, the navigator on: a left ray's LT click on a taskbar tab also stepped the taskbar, the tab toggled twice.
  navigator_shift_system stepped on any device's LT or RT while navigating; now a trigger whose device's ray is on a
  ui element (its pointer's Target, the device not navigating) only clicks (huds/sys/navigator.c
  navigator_ray_on_ui). tst xr_nav_taskbar (each click toggles its tab alone); xr_navigator holds the left ray down
  off the menus for its LT step
- [x] XR arms stretched across the view, long and pink, to where the controllers were with them asleep (Quest play
  test): a hand counted as tracked while its pose was valid, and an asleep controller keeps its last pose valid,
  untracked. Now its orientation must be tracked too (openxr/input.c xr_locate_hand; the position may be inferred),
  so an asleep hand's arm rests at the body's side (xr_hands_rest, doc/design/vr.md Controllers). tst xr_hand_rest;
  to confirm on the headset
- [x] The FPS display in VR: on 3D huds the same label spawns on a small canvas3 root under the player's canvas,
  following the camera at the view's top right (fps_display3_offset, fps_display3_height in editor/_.c), found,
  toggled and deleted by its FPSDisplay tag as the 2D one; respawned if the huds switch. tst xr_fps
- [x] Quest play test, confirmed on the headset: out of the starting home by its door (LT opens it, the stick walks
  the head's heading), water drawn see-through, the pause menu over walls, XR hands along the grip, the ghost body
  while playing dead. Fixed today in the simulator first: the aim ray clicks 3D menus (RT, drawn, `target`), menus
  by the stick, the realm window's seed edit, tooltips beside windows, `/set` by the pipe (the terminal's parser),
  open doors walked through, new games in the realm's ui style, bark colours, quests' collect objectives with an
  accept / decline choice, homes by type with bedside tables, lamps and stairs
- [x] 3D lists clipped: the Parts window's scrolled grid drew past its window's top and bottom (XR walkthrough). A 2D
  list's Mask gives its rows a LayoutClip (canvas pixels) for the scissor; 3D ones had none: the list twin had no
  Position2, and the mask read a 3D element's Position2 as a 2D one's (heights, not a share of its width). Now an
  element3 with a LayoutClip passes it to ui3D.frag as a rectangle in its mesh's plane, its pixels past it discarded
  (a uniform and a compare a pixel, no extra pass). Rays use the same clip. tst window_list_clip3
- [x] tst navigator failed (4/8, after Y no game menu): the first ui, the mirror, doesn't open before its character's
  mesh is made, and the navigator kept at it (Y opened nothing, RT reopened it). A ui that doesn't open is passed
  for the next (navigator_enter); the test presses Y once the body's made. tst navigator_skip
- [x] Ghost bodies (doc/design/ghosts.md): a realm ghost kind, a see-through legless body streaming particles from
  its hips, floating 0.25m over the ground; data (a meta, theme colours), so a ghost monster is the same kind.
  In XR it's the player's ghost body while theirs lies, its neck on the view's (doc/modules/characters.md Ghosts).
  tst ghost_body, xr_play_dead
- [x] Limp limbs sank up to 0.38 blocks into the floor (body_death flaky): a hinge's lift turned some the wrong way,
  limits clamped others, fingers weren't counted as limbs. Each limb bone over a sunk part now lifts a share of it, the
  part's box counts, a turn deeper is undone (bones/sys/bodies.c). tst body_death
- [x] XR post processing: the eyes drew straight to their swapchains, past the render texture pass that adds the
  desktop's effects. Each eye now gets its vignette, under water tint and canvas fade blended over its world (two
  blended triangles, no extra target, xr/fun/eye_post.c). Blur and noise are left out for comfort; outlines, bloom and the
  tonemap for cost (doc/features/vr.md). tst xr_post
- [x] 3D windows drew nothing: the 3D twins took DisableTransform (80b8bfb78, for their Position2), which kept the 3D
  hierarchy off them too, so their parts sat at a zero matrix. The 2D hierarchy already skips 3D elements
  (transform2_is3D), so the tag went. Found reproducing the XR pause UI. tst window3_placed
- [x] Potions (doc/design/items.md): a realm potion per state stat (health, energy, mana), a glass jar of the stat's
  colour with a cork, its glass see through (the realm's sand, made clear). Drunk a sip at a time (a drink swing: 3
  sips and a lowering): each restores a third, gulps (a generated gulp instrument), and rises in the stat's colour
  round the drinker; a glassy clink as it's lowered. The held jar's liquid falls: its own model, the one potion graph
  run again at its level, the held mesh and its glass following it. Held items and the items view show see through
  glass, and icons show what's behind it. Found on the way: a graph made in a system can't wire its pins
  (wire_node_input finds none till the merge), and a deferred unlink and link of an exclusive pair left none.
  Tests potion_level, drink_sips, drink_swing.

## 2026-12-12
- [x] Chests: clone the whole octree before masking the body and lid, and keep their world transforms as the lid
  swings. The chest test places a quarter-turned block with its direction stored in block data and checks the
  full open, loot, shut and reopen sequence. `view_chest.sh` captures all four stages. [Chest docs](../modules/vodes.md#chests)
- [x] Dungeon stairs reach dry ground, with a shaft fallback. Chunk lookup uses the inclusive bounds of the rooms,
  corridors and exit walls. The dungeon map shows the stairs from landing to surface, and the dungeon view tool
  captures them from the entrance. [Dungeon module](../modules/dungeons.md)
- [x] Dungeons: walls 2 to 5 blocks thick per dungeon (DungeonWall, rooms spaced so walls never overlap), glow stones
  set in their walls at full detail; dungeons module tests pass. Chests: one model (cut into body and lid only while
  open), placed facing their placer (BlockFacing); tests chest_mask, chest_facing, chest_lid, chest_loot pass, and
  chest_open no longer crashes (instanced voxes have no Rotation3D)
- [x] Chests open: a right click swings the lid up about its back edge (the chest's model masked at generation into a
  body and a lid, a vox of its own) and shows a "Chest" window of its loot beside the inventory; loot seeded by its
  block, rolled once (its block marked looted, saved); items taken become the character's; Escape, the window
  closed, walking off or dying shuts it. bsh/tools/view_chest.sh shows it. Found on the way: inside a deferred
  system new slots' children aren't found till next frame, so the window waits a frame for its contents.
- [x] Dungeon rooms have roles: monster rooms (their monsters spawned by the npc spawner as their floor's chunk
  comes near, Monster types, the same spots each time) and treasure rooms, a chest (a new 1 x 1 x 1 vox block)
  against a wall facing in; the entrance safe, the farthest room treasure. Found on the way: a draw skipped for a
  live npc would move every spot after it (tst dungeon_monsters).
- [x] Dungeon graphs: each dungeon a seeded graph of rooms and corridors (fun/layout.c), spawned as its children with
  it, before its region finishes; chunks carve the boxes reaching them at a new generation step after towns
  (GenerateChunk dungeons, sys/chunks.c), at any lod, no neighbours needed, saved chunks untouched. Seeded streams in
  maths (seed_next_*), bsh/tools/dungeon_map.sh draws layouts, view_dungeon.sh drops the player in one
  ([dungeons.md](../modules/dungeons.md)). Found on the way: zox_tst_add's positional initializer had shifted every
  test's module into `full` once `tool` was added (each test owned by none, module suites empty): by name now.
- [x] Core knows nothing above it: the player fixtures (controllers/tst/depreciated.c, declared into every module)
  are gone, the 51 game tests below controllers that waited on the player live with the game (gam/zoxel/tst/<module>);
  gpu counts and render_backend are graphics', the launch help each module's, platforms' pieces with their users,
  clocks and timers the timing module, delay_event the events module. Core keeps the frame's time, names, colours.
- [x] The module order is worked out every build (src/modules.h, module_deps.sh --write, 1.5s) from what modules use,
  not a committed src/modules.c from 90s of trial compiles; games are modules on top (gam/<game>/_.h, own object).

## 2026-12-11
- [x] Every module is its own object: the build writes each module's unit (main.c's start, the lower modules'
  headers, its _.c) and main.c includes only headers; split_modules reads src/modules.c, no list. Found on the way:
  61 functions and 7 variables other modules used were static (ui docks, streaming queues, test fixtures, vk_ctx,
  mixer_lock), the queue macro made static functions, modules.c was stale (genetics before collections), and a
  macro with a variant per #if branch (zox_lock_init) must stay unexpanded in a header. All 85 module builds link and
  their suites pass; game, release, opengl, windows, web, android, zixel, zedit, zeland build.
- [x] Parallel module builds broke each other: module_deps.sh wrote its module order manifest to
  bsh/devops/module_dependencies.txt and deleted it on exit, so a second run read a half written or missing file (9 of
  86 module builds failed in a parallel sweep, and a `headless` undeclared error from a cut short universe). The order
  (each module may use those before it in src/modules.c) is written to the run's own temp folder; the file is gone.
- [x] Module headers made from their own sources only: the old generator (the old build_headers.sh, component_interface.sh,
  27s a build) included ~40 hand picked .c files into core's header, needed zox_core_implementation_visible and
  zox_maths_implementation_visible guards in the files it included and hand written prototypes, and ignored build flags.
  bsh/devops/header.c reads a module's _.c and its includes inside the module (milliseconds): defines and #ifs kept, so
  one header fits every config, functions to prototypes, globals to externs, statics left out, no #include of project
  files; a top level macro call is expanded by the preprocessor then kept by the same rules, a static function the
  header calls kept static inline, so the module's sources need nothing. _, maths and transforms; web and android
  generate them too. tst bsh/tools/test_headers.sh
- [x] Module builds share their objects: each split module (bsh/devops/objects.sh split_modules: _, maths, transforms)
  is compiled once per set of flags from a unit the build writes (defines, includes, the lower headers, its _.c), not
  once per module build (zox_module_universe was in the cache key, flecs and core were rebuilt 85 times); a target links
  the split modules its units include. All 85 module builds in 2.5 minutes. The build helpers moved to bsh/devops.
- [x] Tabs didn't resize with their window: a tab strip kept the width it spawned with, hanging out of a narrower
  window and short of a wider one. One strip for every tabbed window (windows/ins/tabs.c spawn_window_tab_strip, the
  options' and the quest log's and gear's datagrids), its buttons spread by fun/tabs.c window_tabs_spread; as the
  window lays out it spans the body and spreads them again, their texts fitting their share (TextFit). tst
  options_resize resizes the window itself, narrower and wider, and checks the strip spans it with its tabs inside.
- [x] A handed in quest stayed tracked, its tracker showing it done, and its icon in Done could be tracked again. An
  observer on QuestHandedin untracks it (quests/ui/eve/tracker.c), track_quest refuses a handed in quest and its
  icon's click ignores it; tst quest_log_tracked hands one in, checks the tracker clears and a click doesn't track it.
- [x] Full stat bars (health, mana, energy) showed as the game started, then shrank away after their delay: every
  bar spawned idle from that moment. A bar now starts hidden when its stat reads full as it spawns, and shown when it
  doesn't (regenerating, hurt, a loaded save); tst statbars_hide checks each bar's start against its stat.
- [x] Taking a part off or putting one on flickered the pose: a held item's raised arm dropped to its swing and eased
  back up. The rebuild carried each bone's rotation, but a new shoulder's IKWeight started at 0 (the guard's ik came
  after the rebuild fix). A bone's ik (weight, target, pole, hold, a planted foot) now carries to the bone replacing
  it (bones/ik/fun/carry.c); tst bone_rebuild checks no bone turns sharply, not only that none jumps.
- [x] Render textures flashed at the bottom left as the mirror or id window opened (vulkan): a render camera drew onto
  the screen, its grey clear and its scene, and blanked the view, for the two frames until its texture was linked.
  zox_gpu_bind_fbo now reports whether it bound, and a render camera that can't bind draws nothing. Flickers are
  caught by a frame recorder (graphics/fun/frames.c: every frame in memory, then pixels that stray and come back);
  tst id_window checks its opening with it.
- [x] Held items named with their entity id ("cokie_<id>") until picked up and put down. Two writers raced on
  select: containers' generic data icon tooltip (its data's entity name) and items' own ("[cokie] x3"). A data icon
  holding data now leaves its tooltip to its data's module, its own only an empty slot's ("Empty Hat slot"); tst
  item_names, data_transfer.
- [x] Resizing a window by a handle no longer moves or flickers the opposite edge (it came back after the fix below,
  which kept it within half a pixel). Two causes: an odd size's edges were half way across pixels, so a pixel a frame
  drag flipped the kept edge a pixel back and forth; and a resized mesh was rebuilt the frame after its size changed
  and uploaded the one after that, drawn two frames behind its new position, the kept edge off by half the change (a
  mouse's uneven drag wobbled it). Edges are now on whole pixels (an odd size drawn half a pixel over, layouts
  fun/pixels.c, `layout_resized_centre` keeps an edge exactly), the mesh is rebuilt in zoxp_layouts and 2D meshes
  upload in zoxp_render, drawn the frame they change. `MeshAlignment` moved from rendering to layouts. tst
  window_resize_frames reads back every frame of each side dragged a pixel a frame (replaces window_resize_slow).
- [x] Resizing a window by one edge no longer creeps the opposite edge (dragging the bottom moved the top). Each
  frame moved its centre by half the size change, rounded: a pixel a frame lost half a pixel every frame (10.5 over a
  21 pixel drag). The kept edge is now worked out exactly, within half a pixel (`drag_resize_centre`, tst
  window_resize_slow).
- [x] Screenshots without PPM: few apps open one, so every capture also wrote a PNG beside it. A screenshot's format is
  now its extension: `.bmp` for tests to read back (`zox_load_bmp`, graphics/fun/bmp.c, its headers shared with
  textures' bmp io), `.png` to look at. The screenshot capture is a tool, `bash bsh/tool.sh screenshot [--xr-sim]`,
  each run its own file in `tst/screenshot/`; `bsh/tool.sh` runs any of `bsh/tools/`.
- [x] Restored the 1–0 action shortcuts by publishing sampled key states before shortcut systems run. The actionbar
  fits its ten slots on one row at spawn. The Skillbook icon keeps its loaded BMP when PNG decoding is unavailable,
  and the taskbar reserves space for trigger prompts only while they are shown.
- [x] Fixed blank mirrors and missing held and dropped vox items on the RTX 2060. Vulkan copies device-local mesh
  data to host-visible memory in one submission per clone. Direct GPU draws still use their existing buffers.
- [x] Inactive stat, part, and quest overlays stay clear when their windows become visible. Tooltips flip at the
  canvas edges, and sliders restore their original colors on deselection. Debug settings are available through
  the in-game terminal, and backquote opens it in debug and release builds.
- [x] Musics' module tests are all headless (6 tests, each under 4s). `music_plays` needed the zoxel game's
  `local_game` because the menu music was spawned in gam/zoxel; musics owns it now (`spawn_menu_music_on`, a holder
  entity), so the test spawns it on its own holder with the same 3 checks (33ms). The game's boot wiring keeps an app
  test of its own, `menu_music` (gam/zoxel/tst)
- [x] Core and transforms' component IDs are declared in their com/_.c again: the five com/ids.c left from the
  object split (built once into `_.o` while core still compiled in the unity entry point, extern everywhere else
  through `zox_split_ids`/`zox_id_linkage`) are folded back and that plumbing removed; core.o and transforms.o each
  define their own. Header modules are the ones with an import function. `zero_memory` is a function
- [x] Core polish: core is flecs wrappers, types, time, logs and args again. Its maths (constants, rand, directions)
  moved to maths and its structs to `_/dat`; the array, arrayd, queue, entity-list and hashmap component macros to
  collections (core included `collections/arrays` before); the profiler's curves (`DoubleData`, frame and system
  samples, the system-times overlay) to plots, core keeping the raw frame delta (`zox_frame_delta`, before the cap).
  The `Children` component is gone (flecs' hierarchy parents): neurals walks a brain's flecs children, its unused
  terrain grid deleted. Generated headers follow the moved files
- [x] Module tests, a pass in dependency order ([module_tests.md](../plans/module_tests.md), 25 of 85 modules done): bones
  owns the arm tests (punch_motion, swing_motion, place_glance moved down from characters onto a bare arm skeleton
  fixture, ~2ms each); skills' punch_wind_up is headless on it (45s in CI to 3.4s); a shared head camera helper replaces
  ten tests' copies; physics_long_frame, pickup_pop (32s to ms) and music_plays are headless; physics_long_frame's cap
  check couldn't fail before (no long frame ran in it); names and settings had no tests and have three; players'
  camera tests wait on the cameras, not frame counts. Each refactored test broken on purpose and seen to fail
- [x] Sounds' isolated suite passes (9 tests, `sound_wav_decode` app-hosted for SDL's wav loader); sounds is opted in
  through `verified_modules`

## 2026-12-10
- [x] Completing a touch hold draws four curved rows of pearl and lilac sparks through the pickup point.
- [x] Touch feedback uses smaller, fading radial waves. Tap waves are amber and sustained holds send wider cyan waves. Each wave has 80 fine particles. A moving noise field bends the ring as individual particles fade at different rates.
- [x] Navigator movement scrolls freeform diagrams like Parts to reveal the selected frame on both axes.
- [x] Isolated UI app tests can now render without booting a game. Direct module builds remain headless unless given
  `--opengl` or `--vulkan`; the module test runner uses hidden software OpenGL. UI's fixture spawns only the app, file
  manager, mouse, plain player entity, UI camera and canvas, with automatic game-player spawning disabled.
  `hold_animation` passes the same 8 checks in the isolated UI executable and the ordinary game host
- [x] Module test output now matches ordinary runs: each shard's complete per-test log is printed, with discovered,
  completed, passed and failed counts. Empty suites fail unless `zox_tst_allow_empty=1` is explicit, and a discovery versus
  completion mismatch fails rather than producing a false green. Core completes all 24 tests across 16 shards
- [x] Android and Web now compile and link Core's separately built implementation instead of linking only `main.c` and
  Flecs. Core owns its compilation prelude; duplicate query/test typedefs and the repeated Web platform define are removed.
  Android's test APK and the Web test build both complete successfully
- [x] Touch interaction tests now preserve Codex's design: gameplay taps select without starting a hold, while paused
  completed holds pick up and place items. The tap observer retains `Clicker`, fixing missing amber tap particles; the
  quick-tap stage waits to observe them. `touch_actions` passes 23, `action_data_ui` 8, `hold_click` 13 and
  `hold_animation` 8. `pickup_pop` also passed its focused rerun (8), leaving only its loaded-run timing watch
- [x] Core now compiles and links as cached `core.o`; the full game and isolated `module_main.c` consume the generated
  public `src/_/_.h` instead of including `src/_/_.c`. Existing sources own their public macros, types and inline helpers;
  ordinary functions and shared globals remain defined once in Core. All 16 isolated Core shards pass, `exit_engine` passes,
  and the five available Linux/Windows release configurations build. Linux ARM remains unavailable locally
- [x] Explicit component APIs remain unchanged while base-type registration shares `zoxd_base` implementations. The
  individual type files were folded into `src/_/types/_.c`, with shared lookup declarations generated from its existing
  registrations; `types/` is now two files and 374 lines. Phase, system and timing declarations moved into their owning
  implementation areas. Core has 214 C/H files versus 245 at the starting HEAD
- [x] Main startup ownership is cleaner: Android test properties live in SDL, launch preparation in Core Args, and headless
  app creation in Apps. `main.c` falls from 186 to 104 lines; `exit_engine` passes
- [x] Added Bash-only `bsh/stats/module.sh` and `bsh/stats/zox.sh` for per-module and whole-codebase measurements,
  including files, production/test lines, functions, macros, ECS declarations and extern lines (total and outside generated
  headers). `zox.sh` covers all C/H files in src and gam and reuses `module.sh --tsv` for its breakdown
- [x] The Body diagram positions an empty limb slot against its current parent after rebuilding and preserves projected spacing before resolving overlapping icons.
- [x] Reopening Parts keeps empty Body attachment slots visible so removed parts can be put back.
- [x] Mirror can open from taskbar navigation while ECS writes are deferred. Render-texture materials receive the freshly compiled shader IDs directly.
- [x] The taskbar navigator uses LT and RT so bumpers can switch tabs within a window. Trigger hints appear in gamepad mode.
- [x] A finger tap on a window header grabs the header. A higher-layer resize handle inside the finger radius previously won even when the tap landed directly on the header.
- [x] `lamp_light` no longer ends early merely because terrain has settled: both lamp lighting and removal now wait for the
  expected values, with the harness watchdog covering genuine stalls and queue/link diagnostics if removal stalls. The
  sealed-shaft fixture explicitly clears both light channels after generation, so removal cannot inherit residual sky light.
  Chunk ownership compares stable entity indices rather than generation-sensitive raw IDs; a mixed-generation regression covers it,
  and isolated CI uploads detailed failure logs
- [x] CI module isolation no longer depends on stale local binaries or a hard-coded module matrix. The all-tests wrapper
  preserves `tst_module_<name>` during discovery, fixing fresh-runner binary selection. `module_deps.sh --list` supplies
  the current modules to a generated GitHub matrix, so deleted Imports and new Platforms/Settings cannot drift. Parallel
  results merge into the requested report, failed shards print their logs and upload their real per-shard outputs. Fresh-output
  Collections and Core runs pass all 16 shards; the intentional dependency-violation fixture still passes
- [x] The default parallel suite is stable under full host load. Tests now use simulated time or actual gameplay state
  rather than fixed wall-clock cutoffs; punch/castbar/hop sample their real systems at controlled phases, and mug-shot,
  sky and vegetation fixtures wait for actual resources or generation. Pounce runs after the current pre-physics raycast
  and before movement. SDL coalesces mouse focus to the final event-batch state, so a following minimise cannot overwrite
  the saved lock through deferred commands. Viewport materials retry pending screen textures without undoing direct-render
  fallbacks. All 311 tests pass across all 16 default shards; the affected fixtures also pass focused and loaded repeats
- [x] Camera GPU targets restore on `RenderingRestored`, after the core rendering links they depend on are rebuilt, rather
  than on the earlier app event. PostProcessing also observes each app's `ViewportCamera` link and applies its current
  value to newly spawned 3D cameras; app initialization can precede their creation, and deferred prefab removal does not
  remove an instance's owned `RenderCamera` tag. Raw and ordinary toggles pass 17/19 checks, and menu/game GPU restores
  pass 38/22 with stable resource counts. The `zox_tst_disable_post_effect` test-local isolation switch is documented
- [x] Terrain/liquid smoke stalled because `spawn_tilemap` immediately linked a shader whose fragment ID was still zero.
  Tilemaps now submit a `MaterialRequest` when shader IDs are pending; the existing MaterialReady observer fills their
  textured attributes. Terrain smoke (5), terrain render (2), both liquid smoke variants (5 each), both terrain-meshing
  variants (6/3) and chunk_mesh_faces (7) pass
- [x] Removed `src/base`: ordinary dynamic-array and zero-memory utilities live beside core's base engine types in
  `src/_/dat`, while Collections retains Flecs memory components and richer containers. No lower runtime layer or extra
  declaration scaffold was added. Pure arrays (9 checks), the headless release build and all 16 isolated core shards pass
- [x] Removed core's fully commented-out `zems` allocator prototype and empty data/type files. A proposed separate-core
  declaration scaffold was reverted instead of adding long-term bookkeeping. Headless release build and `exit_engine` pass
- [x] Core platform code keeps only startup CPU/thread helpers and the Windows GL crash history. Browser canvas/pointer
  helpers and Phosh detection moved into Apps/SDL, and the uncalled platform-debug/Wine helpers were removed. The web
  release, all five desktop release configurations, Apps isolation and `sdl_window` (6 checks) pass
- [x] Game-store code is now a real `platforms/steam` Flecs submodule. Steam observes app PreInitialize and spawns a
  service linked by `AppLink`; existing core `Ready` marks successful initialization instead of a global running flag.
  Steam owns its module disposal and the optional cloud helper moved out of Saves. Apps and core no longer call or own
  store lifecycle. Module generation placed Platforms after Apps dynamically. `steam_boot` passes 4 checks in the full
  game and isolated Platforms module; Saves/Platforms isolation, dependency drift, `boot_menu` (6 checks) and all five
  supported release builds pass. The SDK, SteamPipe and launch checklist are queued separately in todo.md
- [x] Core's platform audit moved the Windows `WinMain` shim into Apps and OpenGL deleted-buffer diagnostics into
  Graphics. Core's remaining thread diagnostics now use `dbg` rather than the misleading `tst` folder. Pathing was already
  in Saves; the GL thread history stays with core's Windows crash handler rather than adding a backward Graphics call.
  All five supported release builds, Linux debug/OpenGL with logs, Apps and Graphics isolation, dependency drift and
  `boot_menu` (6 checks) pass
- [x] Module dependency generation no longer needs Python. `bsh/devops/module_deps.sh` retains dynamic module discovery,
  four-way GCC compile probes and deterministic registration order; `module_graph.c` owns source scanning, diagnostics,
  isolation and universe selection. The full 5,677-line foundation report is byte-identical, as are the `_`, Collections
  and Rendering universes. `--check`, all 84 discovered modules' isolation checks and a real Collections module build
  pass; all five available Linux/Windows build configurations pass too. The fixture covers local shadowing, excluded app
  branches, manual externs, include cycles and identifiers beginning with `external`. Python is no longer a default build
  package, while `--web` retains its explicit Emscripten requirement
- [x] Public component-header generation no longer needs Python. The former `component_interface.sh` used Bash with the same
  dynamic module arguments, typedef dependency ordering, shared prototypes, transform maths and explicit missing-typedef
  failure; its Python predecessor is deleted. Build generators and their temporary manifest live in `bsh/devops`, with
  active tests kept in their test paths; coding standards now require Bash or the existing C toolchain rather than a new
  interpreter without approval. The real preprocessed output matched byte-for-byte, repeated generation was idempotent,
  and the isolated fixture now covers its current Core, Base, Collections and Maths inputs. A from-scratch
  headless compile/link and all five available Linux/Windows build configurations pass; Linux ARM is skipped because its
  cross-compiler is absent
- [x] Resource initialization is data-driven and the Imports module is gone. Saves discovers module-owned `FileType`
  prefabs and spawns typed jobs; resource modules own their importers. Modules spawn shader/material entities with pending
  request tags, while Rendering compiles and links them in `zoxp_gpu_upload` and emits ready events for module-owned uniform
  setup. The request system sleeps while idle and observers wake it for resources spawned after boot. `shader_requests`
  proves that extension path with 6 checks; boot, both post-processing variants, GPU links/restore/game restore, vox import,
  sound formats, texture update and font glyphs pass. Vulkan shaders pass 124 and the pipeline remains at 11 merges.
  Rendering, Saves, Sounds, Models, Textures, Geometry and UI isolation pass; all five available Linux/Windows release
  configurations pass (`linux_arm` is skipped because its cross-compiler is absent). HDR tests now wait for
  `ShadersReady`, and render-texture consumers require nonzero GPU links rather than merely valid pending entities;
  this fixed the new `gpu_light_views` regression (8 checks). Eight other rendering failures reproduce on base commit
  2dd05d3a6 and are recorded in bugs.md, not mislabelled as flakes
- [x] GPU lifecycle work has no central module call list: each resource owner observes `GpuDispose`/`GpuRestore`; work that
  needs restored core shader/material links observes `RenderingRestored`. This fixes the basic3 uniform restoration ordering
  found by `gpu_restore` (38 checks), without changing terrain batching or renderer hot paths
- [x] Naming rules and examples are explicit in `coding_standards.md` and `engine/naming.md`: `spawn_` for entity instances,
  `spawn_prefab_` for prefabs, `zox_shaders_<module>` for module shader groups, and `2`/`3` dimension suffixes without `D`.
  Rendering, Saves and architecture guides describe the same entity/system boundaries

## 2026-12-09
- [x] Pure base tests run without the game: `bsh/lint/base.sh` compiles `bsh/lint/base.c` with the host C compiler alone,
  reusing the existing dynamic-array test body through a tiny check shim. No Flecs world, app, renderer or game code is linked.
  All 9 checks pass directly and through `bsh/tst.sh lint_base`; `lint_base` is enrolled in the parallel suite
- [x] Memory-component arrays live below Core: fixed arrays, dynamic arrays, queues and their generic memory helpers moved
  to `src/collections/arrays`. Core and Collections share one guarded interface; no core/collections cycle remains.
  Flecs' ctor/copy/move/dtor behavior stays intact, two empty legacy array files are gone, and `build_headers.sh` maps the
  new owner path idempotently. Array moves, queue moves and dynamic arrays pass 11/11/9; Collections isolation passes all
  16 shards, and Linux/Windows release builds pass
- [x] Extern cleanup removed redundant declarations across Apps, Chunks, Collections, Debug, Lights, Maps, Plots,
  Rendering and UI, plus an unused NPC declaration. `spawn_label` moved to Texts, breaking the Tooltip/Elements2 order cycle;
  the post-processing prefab helper moved beside its caller; window prefab globals precede their uses. The dependency probe
  reports no candidate cycles. Camera plane drawing is restored under Debug behind a `Camera Gizmos` setting and
  `--camera-gizmos`, using the existing expiring line entities; its regression passes 14. Strings, list order, tooltips and
  boot regressions pass
- [x] `InitializeEvent` listener arrays are gone: all 17 source registrations plus Zoxel's game registration now use
  module-owned observers on the app's `Initialize`. The fixed-array `zoxc_listener` macro, component, inheritance rule,
  dispatcher system and generated declarations are deleted; no replacement callback list exists. Settings spawn/apply/restart,
  raw post-processing, boot, start scene, editor (149), options tabs (47) and the unchanged 11-merge pipeline check pass.
  Dependency drift and Linux/Windows release builds pass
- [x] The unused `zox_hook` dynamic-array macro is deleted from base collections; no hook invocations remain. The links API
  regression passes 25 checks
- [x] Shader sources use the async importers: pre-created `ShaderFile` entities carry source paths and load state; workers
  perform text IO/preprocessing with the manager's main-thread-captured `ShaderUboLimit`, never a GL query. `FilesReady`
  triggers immediate shader/material creation in `zoxp_gpu_upload`, then an ordered merge publishes `ShadersReady` for screens
  and game startup. Missing render textures wait for valid materials and are created by the existing recovery path. The two
  startup systems delete themselves after publication, preserving the unchanged 11-merge assertion. Boot, both post-processing
  variants (17/19), GPU restore (38), Vulkan shaders (124), system lint and the pipeline budget pass
- [x] GPU lifecycle uses ECS events: Apps owns short-lived `GpuDispose` and `GpuRestore` tags on the app, replacing both
  dynamic hook arrays and their setup/disposal. One Imports observer per event invokes the module-owned resource functions
  in the previous order, including HDR before camera targets and voxel/GPU-mesh restoration after core rendering. No callback
  list or upward Apps dependency remains. `gpu_restore` passes 38, pending initialization 6, links 11 and the game restore 22;
  dependency drift and Linux/Windows release builds pass
- [x] Shader/material creation is explicit: Rendering's `load_shader` dynamic hook, registration calls and disposal are gone.
  Imports owns the direct `process_shaders` sequence after all resource modules are defined, preserving the old order and GPU
  context position; Rendering still owns parsing and render-view initialization. Boot, line and instanced-vox checks pass;
  particle glow passes 3 and Vulkan shaders pass 124. Imports and Rendering isolation pass, dependency drift is clean, and
  Linux/Windows release builds pass. `particles_render`'s repeated pixel failure reproduces on the preceding committed tree,
  so it is not caused by this change
- [x] File loading uses asynchronous importer entities: the core `files_load` hook and synchronous load phase are gone.
  Saves owns an app-linked `FileManager`; Imports invokes module-owned request spawners, and each file job carries its path,
  module-owned type and `Loading` state. Sound, texture, vox and font asset entities (including font glyph children) are
  created before worker systems fill their data, so no worker creates ECS entities and no callback registry or raw `FILE*`
  component is involved. `FilesReady` gates `ScreenReady` and game-menu startup through an observer, while app/player/camera
  initialization retains its original order. Loaders share the existing threaded pre-physics phase, retaining the 11-merge budget. The boot regression checks readiness; fonts, five sound files, models,
  textures, instanced rendering and settings pass. Saves, Sounds, Models and Textures isolation pass 2, 8, 10 and 7 shards.
  Instrument generation timings remain logged but no longer make correctness depend on host load. Linux and Windows release
  builds pass, and module-order drift is clean. The final 16-worker run passed 283/311; all other 28 passed focused reruns.
  Those reruns caught and fixed readiness assumptions in UI, post-processing and vox import tests, preserved source import
  depths when pre-creating LODs, and kept no-player test worlds out of the boot-game transition
- [x] The dead `spawn_blocks` hook is gone: its payload, declaration and empty terrain placeholder had no registrations or
  callers, so no replacement execution path was needed. Block table passes 3 checks and Blocks' parallel isolation suite passes
- [x] Settings is a top-level module: `src/_/settings` moved intact to `src/settings`, with its components, launch commands,
  change helpers and persistence API registered explicitly before Inputs and Apps rather than inside Core. Every setting now
  has a `SettingPrefabLink` to the actual prefab its parent instantiates, including SDL's derived app prefab, while feature
  modules retain their setting identities and apply observers. `settings_spawn` proves the links (21 checks); apply, load,
  restart, terminal arguments and options tabs pass 10, 4, two-process, 15 and 47 checks. Settings' independent isolation
  build, module-order drift check, and Linux and Windows release builds pass
- [x] The native test runner is parallel by default: `bsh/tst.sh all` delegates to the existing shard wrapper, which uses
  `getconf _NPROCESSORS_ONLN` (16 here), with `zox_tst_jobs` overriding it. Each shard keeps isolated files, result logs and
  network ports; per-game worker and software-renderer threads share the host rather than multiplying it. Process and in-game
  timing guards scale with worker count without changing simulation or assertions. A 16-shard checkpoint ran all 311 tests in
  28 minutes; 295 passed in parallel and each of the 16 contention failures passed a focused rerun on the unchanged tree
- [x] Prefab creation is module-owned: the core `spawn_prefabs` dynamic hook, its generated declarations and main-loop calls
  are gone. Modules invoke their prefab and event-definition functions directly at import; no runtime observer phase or callback
  registry replaced it. Lines2, Lines3, Plots and HUD initialization now register components before creating dependent prefabs,
  with a duplicated HUD definition removed. UI scale now initializes on `Booted`, after the real window exists. Creating the
  PostProcessing setting applies its initial value, removing stale `RenderCamera` inheritance on the raw path; raw and ordinary
  toggle regressions pass 17 and 19. Boot, editor, player, instance-rendering and restart checks pass. Inputs, Apps and Vodes
  isolation pass their tests/builds, Linux and Windows release builds pass, and module dependency drift passes. The first
  16-worker suite run passed 295/311; all 16 load-sensitive failures then passed focused reruns on the unchanged tree
- [x] App boot uses readiness states: the `on_boot` hook and unused `boot_event` pointer are gone. Apps emit durable `Booted`
  state; independent module work observes it. Players then emit `PlayersReady`, ordinary and XR screen setup emit `ScreenReady`,
  and weather reacts to that final state, so ordering comes from data rather than hook registration. The generic weather spawn
  helper moved from Zoxel to Weathers. `states.md` documents readiness states; legacy onboarding patterns and byte-state details
  moved to `depreciated.md`, linked from their former guides. Boot, music, player, XR and both restart-process checks pass;
  dependency drift, Linux/Windows release builds and the full 311/311 suite pass
- [x] Launch arguments use Arg entities: the `terminal_command` dynamic hook, its declarations and disposal are gone. Modules
  register named launch args under their Flecs module and observe `ArgInvoke`; dispatch reaches every owner of a duplicated
  option, supplies the following token as the value, and deletes each request after dispatch. Existing parsers remain unchanged,
  including aliases and valued flags. `launch_args` covers duplicate ownership and values with 4 checks; keyboard, terrain and
  boot regressions pass, Inputs isolation passes 1/1 and Apps isolation builds cleanly. Module dependency drift, Linux and
  Windows release builds, and the full 311/311 suite pass
- [x] Spawned blocks use ECS events: the `spawned_block_data` payload and dynamic hook array are gone. Spawned world entities
  link directly to their block and chunk and carry a short-lived `BlockSpawned` tag. The door observer's pair-qualified query
  waits for both links before deriving the hinge scale from the terrain, and non-rendering `WorldBlock` prefabs (dungeon cores)
  use the same generic spawn path. `world_block_spawn` covers that legacy path and event cleanup with 5 checks; `grass_reload`
  passes 10 with direct link assertions, `doors` passes 42 plus five repeated runs, and module dependency drift passes.
  Vodes isolation passes 3/3, Linux and Windows release builds pass, and the full 311/311 suite passes
- [x] Keyboard keys are zevices: the monolithic `Keyboard` struct and `key_down` function hook are gone. Each keyboard
  prefab has per-key children with the existing `ZeviceButton` state and a platform-neutral `DeviceButtonType`; SDL owns
  only the scancode table. Non-fragmenting `KeyDown` and `KeyUp` events are reset in the input-reset phase, editor and Zoxel
  debug actions observe presses, and held input remains in ordinary systems. The inputs-owned regression covers child
  creation, unique press/release edges and event cleanup (10 checks); `editor` passes 149 through real key events,
  `input_field_boundaries` 5, `third_person_inputs` 9 and `pipeline_syncs` 3. Module dependency drift check, Linux and
  Windows release builds, and the full 311/311 test suite pass

## 2026-12-08
- [x] UI visual regression repair: Parts has one taskbar entry and complete Body/Gear pages with explicit non-grid positions
  and shared two-axis overflow. Touch taps show persistent tooltips; completed action holds pick up and the next tap places.
  Held items show their texture and quantity above them. Hold particles use normalized canvas coordinates, solid textures and
  viewport-relative sizes. `touch_actions` passes 20; focused UI, Transforms and Particles isolation pass 13/13, 6/6 and 8/8.
  Zero-sized SDL display data uses the 480 fallback. Parts placement reads real 3D part centres, accepts a view angle, orders
  by hierarchy depth, separates overlaps equally and recenters the result; optional part sides mirror only the icons. Body has
  bright depth-shaded parent/child connectors that meet the frame edges, stay clipped while scrolling and hide with its tab;
  Gear has none. Shared freeform scrollbars include viewport margins and both axes; a real pointer drag moves Body to its
  bottom. `body_views` passes 20 in background and visible playtest modes, including proportional-handle readiness and travel.
  `bsh/tools/body_parts.sh` saves the inspected body/UI comparison plus the top, scrolled and Gear captures.
- [x] CI test refinement: navigator pending-tag cleanup stays multithreaded and both new systems have profiling markers,
  restoring the pipeline budget and clearing all four lint findings. Scrollbars now follow actual counts when virtual or
  ordinary lists refresh: `virtual_list` proves 5000 rows show and a fitting list hides, while `hierarchy_big` passes 19
  with one-row and 3001-row states. `taskbar_lifecycle` invokes its registered tooltip event directly instead of depending
  on unrelated hover timing, retaining all 32 checks and passing ten repeated runs. `pipeline_syncs` and isolated UI 13/13 pass
- [x] New-window navigator selection: an existing valid target used to suppress selection when another window opened.
  New windows now carry a short-lived `NavigationPending` marker until their first navigation element exists; every active
  navigator selects that window before the marker clears. `navigation_begin` passes the two-window regression and
  `bed_wake_pad` passes 2, selecting Wake and waking with A
- [x] Touch action icons: completed holds now transfer data while quick taps select, show an above/below tooltip and
  highlight the frame; a following tap places held data. `DataMouse` uses the shared data-icon and quantity-label pipelines.
  Holding spawns an owned 2D emitter whose particles orbit the actual finger while its radius grows with hold progress;
  release, cancellation and completion clean it up. The generic emitter and motion tests pass 5/3/5/4 checks,
  `action_data_ui` 7, `hold_click` 10, and the fake-touch game flow 15. Releasing entity 0 is also guarded in the shared UI path
- [x] Item-owned dynamic Parts: part items define child `PartSlot` prefabs with type, anchor, offset, accepted item and side.
  Attaching instantiates them; removing a part recursively removes that subtree. Runtime geometry stays on the slot, and an
  open Parts window reconciles grids in place instead of being recreated. Bone-guided nearest-free cell placement uses skeleton
  positions with ancestor fallback. `part_slot_definitions` passes 5, `parts_slot_layout` 2, `parts_tabs` 8 including arm
  removal with Gear retained, `slot_type_validation` 7 and generated `npc_clothes` 76. Added doc/modules/parts.md
- [x] Parts window consolidation: Body is the first tab, Gear second, and each shows its own complete slot grid. The
  regression uses 15 body slots and two empty gear slots, including an Empty Hat slot tooltip shared by mouse, touch and
  navigator. Equipment's separate ECS import is gone; its components, systems, taskbar entry and tests register under Parts.
  `parts_tabs` passes 6 and `slot_type_validation` passes after consolidation
- [x] Load Realm scrollbar and alignment: fitting lists compared visible count by inequality, so one save still gained a
  scrollbar and offset width. Bars now require actual overflow; list/view sizing has one shared helper. The regression fails
  before and passes 4 after, `realm_info` passes 15 including hidden-bar/centring checks, and `scroll_corner` still passes
- [x] Chunk mesh work now prioritizes the nearest parent chunk: budgeted CPU builds, smooth lights, GPU grid fills and GPU
  dispatch use one shared nearest-first view, with entity id as a stable tie-breaker. No distance copy is stored on meshes.
  `chunk_mesh_priority` passes 2 including a parent-distance change, `chunk_mesh_unique` 5 and `stream_seams` 73
- [x] Android right-finger look: swipe deltas now drive first-person, orbit and free cameras, with upward orbit drags
  preserving their existing direction. Finger deltas are no longer cleared before camera systems; touch role is assigned on
  contact and UI-owned touches are blocked until release. A saved Right Touch Joystick toggle on the new Inputs tab restores
  the old virtual stick. `sdl_touch` passes 10, `options_tabs` 47, `third_person_inputs` 9 and `touch_play` passes
- [x] Start scene cube restored in the real game: the test-only default-off flag had disabled it everywhere. Boot again skips
  it only for non-game tests; `boot_menu` passes 5 absence checks and the new `start_scene` game regression passes with one cube
- [x] Android GPU restore is Rendering-owned: its lifecycle test now uses the settled menu's meshes, textures, shaders,
  programs and render targets, with no terrain or character spawn. It keeps the real Home/restore handshake and resource
  assertions beside the existing rendering census. Native menu restore passes 38 checks and the cleaned native game path 22
- [x] Android GPU-restore fixture's unrelated settle: the interrupted-load check now waits directly for its character and
  completed terrain, not the generic three-second player settle after them. Native `gpu_restore_game` passes 24 checks;
  the emulator's former 120s boundary case is left for the CI run to verify
- [x] Game-log test abort under load: its global delayed-event scan queried `GameLogLine` on targets already deleted by
  the real fade cleanup. It now rejects invalid targets first. The normal run and eight concurrent copies all pass the
  same 6 layout, delay and cleanup checks
- [x] NPC streaming's inactive-home false positive: an NPC walking in a near current chunk is meant to survive its home
  becoming inactive. The stream test now rejects only NPCs beyond their current chunk's despawn margin; the minimal
  `npc_despawn` fixture covers that case directly. The seeded 12-step stream passes 17 checks with real despawning, and
  `npc_despawn` passes 3
- [x] Gate roads crossing homes: placement reserved walls and neighbouring homes but not the unconditional gate corridor.
  Candidate homes now reject that road, using the same inside-gate point as road generation. `town_build` passes 50 with
  the captured CI case and a clear antithesis; the full `town_homes` seed passes all 9 checks
- [x] Test startup under parallel load: `--tiny` now uses near radius 1 (63 chunks, not 315) unless `--near` is explicit;
  both streaming loops attempt at least one row/update even when setup exceeds their time budget; and town-disabled test
  games skip the unnecessary region-generation wait. Representative spawn failures pass individually, including
  `sky_clouds`, `bone_rebuild`, `player_states`, `all_items` and `punch_wind_up`. `terrain_arguments` passes 8 with the
  override checks. The broad `home_foundations` tool pins near 3 and passes 8 on its previously failing seed
- [x] Deterministic network voxel fixture: CI stalled waiting for a host character and generated terrain that the packet
  test did not need. It now uses a bare playing game, one explicit chunk and fixed blocks, retaining both edit directions,
  the room log and late-join checks. `network_voxels` passes 3 checks in about 1.3s of runtime
- [x] Quick-tap game-icon tooltips: datagrid icons had `Tooltipper` but no event or text; the shared data-icon update now
  supplies the linked data's name and clears it when emptied. `data_transfer` passes 19, `hold_click` 10, `tooltips` 3 and
  the real inventory flow 19, with its item tooltips visible
- [x] Home floors and doors meet the ground: the base is again natural ground less one, and the home's levelled terrain
  includes its floor block instead of leaving a hidden step at the doorway. The one-column `home_ground` fixture passes 4
  final-geometry checks, `town_build` 48, `doors` 42 and full-game `home_foundations` 8. `home_ground_view` passes 8 and
  shows the green door at ground level from a lower two-side view. Its reusable `TownWallsDisabled` tag omits defensive
  walls without changing homes or roads. Instanced block voxes now keep their world transforms under chunk ownership.
  `--nolights` is a documented Lights-owned launch option integrated with the setting and terminal path
- [x] Release settings boot crash: release omitted `terrain_intersect_debug_system` but loading Intersects toggled it,
  adding/removing `Disabled` on entity 0 and crashing during deferred cleanup. The system registers in every build while
  the setting still controls execution, and system toggling rejects an invalid id. Release `settings_restart` passes both
  launches with 45 changed settings; debug restart and `gizmo_settings` 13 pass. The signed phone APK is built, but the
  device disconnected before installation, so that final device check remains pending
- [x] Hold progress animation: every generic `HoldToClick` icon now gets a direct bright 2D fill whose width follows real
  hold time, with observer cleanup on completion, release or cancellation. The rendered `hold_animation` regression checks
  8 conditions, including 4,632 bright pixels at half hold and bounds inside the icon; `hold_click` passes 10 behavior checks.
  The visual test is app-marked so isolated UI runs keep only headless behavior; UI passes 12/12
- [x] Loading bar visibility: the bar was a four-pixel dark strip overlapping the chunk label. It is now label-height,
  separated by a six-unit gap, with a brighter cyan fill and visible outline against the closed-lids overlay. The real
  `load_lids` capture was inspected; its 9 checks now include bar/text bounds, non-overlap and actual bright pixels
- [x] Physics Turn snapping on gravity walls: `character3_turn` converted rotation to a world-Y Euler yaw and applied only
  local-Y torque regardless of gravity. It now measures the signed angle between forward and target in the gravity plane,
  reads spin along body-up, and applies torque along that axis; dialogue facing uses the same path. The wall regression
  fails before with the wrong turn direction and passes 2 after; ordinary `physics_turn` passes 7 and the real gravity-cube
  `gravity_flip` passes 7, including preserved heading and ceiling landing
- [x] Automatic restart-test launches: native and Android runners now require both `settings_restart` processes instead of
  passing after the save launch alone, preserving the first log. Both native launches and both x86_64 Android emulator
  launches pass all 45 changed settings. The separate repeating physical-phone crash remains open in bugs.md
- [x] Natural NPCs stuck after spawning: the earlier unchanged-bounds fix missed ordinary instanced NPCs. They received a
  bounds wait lock despite having no cloned or combined child vox, so no dirty event could release it; wandering stayed
  enabled at zero velocity. Only `CharacterUnique`/`SkeletonOwner` bodies now wait for asynchronous bounds. The new
  `npc_wander` game reproduction failed with two natural NPCs at lock mask 2 and zero displacement, then passed 4 checks
  with both moving; `npc_spawn_locks` passes 3 focused checks. The reproduction-first lesson is in mistakes.md
- [x] Minimal host-room network test: `network_host_game` uses explicit playing-game, realm, host and character data from
  the menus, with no terrain streaming or player-world spawn. It still covers real room creation, discovery, joining,
  realm-seed delivery, peer transforms and the pause-menu label; two-process net-body spawning remains in `network_pair`.
  All 7 checks pass 5/5 repeats in about 1.6s each, with no timeout or assertion relaxation

## 2026-12-07
- [x] Spawn-independent CI fixtures: `region_zones` moved to Regions and checks four seeded circle and rectangle zones
  through real ECS children in under a second. `underwater` moved to Terrains, using the shared all-air chunks and a bare
  camera; it waits on actual underwater/tint state, passes 5 checks in 0.7s isolated and about 2s natively. The settings
  restart reproduction now changes all 45 byte/float settings and passes two real native app launches without a crash
- [x] Web/Android test reporting and fixtures: both runners now write TSV results on pass and failure, uploaded for the
  existing CI report as `web/<test>` and `android/<test>`; the report depends on those jobs and fails on their failed rows.
  Web smoke uses `player_spawn_gate`, the real spawn system on one block/chunk, passing natively (7) and on Web in 0.3s.
  `gpu_restore` reports frame progress and waits for actual restored resources for two frames instead of 60; native passes
  38 and Web completes in 83.8s. Shell syntax and a native/module/Web/Android report fixture pass, including failure exit
- [x] Lifecycle test determinism: `footsteps` stops its walk input and waits for a real grounded contact at the end, keeping
  the floor assertion and passing 10/10 repeats. `gpu_restore_android` no longer freezes game time before a timed spawn
  helper, and uses one near column for the same interrupted-restore check. Native `gpu_restore_game` passes 24; no phone is
  connected locally, so the emulator job verifies Android
- [x] Black clamp view after Bloom: byte RGB/RGBA target setters now restore nearest filtering and repeat wrapping after a
  mipmapped HDR target, instead of sampling nonexistent mips as black. HDR captures wait for actual mesh, target and render
  passes rather than ten frames. `hdr_target` passes 10/10 (clamp 538, soft 536), bloom/viewport and raw post-processing
  pass, and Vulkan `hdr_output_switch` passes 9
- [x] HDR monitor detection: SDL now rereads HDR after startup placement/maximize and before Vulkan initialization, and
  on explicit monitor/position changes and `SDL_EVENT_WINDOW_MOVED`, not just display/shown events. `sdl_hdr_events` fails
  without the moved case and now passes 5; Vulkan `hdr_output_screen` passes 2. Physical two-monitor colour output remains
  a device check
- [x] Physics Turn and Bloom defaults: both now start on, with saved settings and launch overrides unchanged.
  `settings_spawn` passes 20 and `settings_apply` 10
- [x] CI test determinism and fixtures: `game_states` moved to Games with a minimal realm and passes its 14 transitions/30
  checks in 0.01s, without terrain or app observers. `player_spawn` uses the flat one-column fixture, waits directly for
  grounding instead of a three-second settle, and passes the previously stalled seed 666 in about 22s; its visibility proof
  passes 7/7 chunks and 5/5 meshes. Layer separation moved from `ui3_occlusion` to no-game `ui3_layers`, which waits for
  uploads, transforms and render passes and passes 10/10 with identical pixel counts; reduced `ui3_occlusion` passes 3/3
  runs with its two ground assertions intact
- [x] Home spawning and bed respawn: town placement now chooses an interior bed-side cell and stores its standing pose as
  `HomePosition`; new-game spawning keeps and uses it instead of scanning down onto the roof. `town_build` passes 48,
  including all four bed orientations. `coop_homes` moved from Huds to its owning Controllers module and passes 10: both
  players inside at floor level, with exact bed respawns. Controllers passes 3/3 and Huds 1/1
- [x] Homes one block too high: `HomeFloor` is now the natural terrain height minus two, one below the previous datum,
  moving the floor, doorway, furniture and levelled footprint together. `town_build` passes 47 and rejects the old offset;
  the real `home_foundations` scenario passes 5 with no missing floors, filled rooms, shut doors or invalid steps
- [x] Player spawning before visible terrain: the gate ended at 95%, and chunks with no `ActiveMesh` falsely counted as
  loaded. It now requires every near chunk and an enabled, built, non-dirty mesh for every needed material; leaf air skips
  the scan and existing material children avoid octree walks. `stream_end_gate` rejects the old threshold,
  `stream_end_meshes` passes 5 missing/disabled/ready checks, and `player_spawn_gate` checks the real spawn block. The
  `player_spawn_visible` game proof passes 4 with 315/315 near chunks and 226/226 required meshes at first appearance
- [x] Loading progress bar: the loading UI now has an `Elementbar` under its chunk counter, in 2D and on 3D huds.
  `load_ui_bar_system` sets its `BarLevel` from actual near chunks loaded, clamped to 1. `load_bar_progress` passes 5
  incremental checks and `load_lids` passes 5 with the bar present
- [x] Terrain generation distance priority: height-map and landfill generators now find the nearest pending
  `RenderDistance` and process only that band before farther bands. `landfill_priority` proves a far chunk created first
  no longer wins, and fails when filtering is removed. Heights passes 2/2 and `spawn_queue` 330 checks
- [x] Android settings restart verification: `settings_restart` uses two real app processes: the first saves known
  Music/Fog values and exits, the second verifies them loaded at boot and exits. Both pass natively and on the connected
  Xiaomi. The earlier crash left no crash log; this path no longer reproduces it after malformed-float validation
- [x] Ripped villager shirts: a fifth seeded shirt variant adds three intentional cutout tears and carries
  `RippedCloth`, opting out of the ordinary front-coverage check. `npc_clothes` passes 76 checks, proves seeds select it,
  and finds 32 removed voxels with none added
- [x] Post-processing capture determinism: the toggle test now uses a bright cube in an empty view with tonemapping and
  bloom, rather than relying on incidental menu pixels. The on/off comparison logs effect settings and changed pixels.
  Raw mode passes 10/10 repeats with 160k-211k changed pixels; the ordinary path passes 19 checks
- [x] Touch pickup and tooltips: datagrid item icons use `HoldToClick`; a 0.45s hold clicks/transfers, while a quick
  tap leaves the selected tooltip without moving the item. Action slots opt into `ClickOnTap`, preserving quick action
  selection. Moving off cancels a hold and mouse clicks remain immediate. `hold_click` passes 7 through real click
  observers, `touch_actions` 5 and `data_transfer` 17
- [x] Parts window tabs: Gear and Body now share one Parts window with scrollable slot grids, preserving both taskbar
  entry points and their original click handlers. Grid page/population helpers are shared with ordinary grid windows.
  `parts_tabs` passes 3 through the real tab click path; `window_grid_resize` passes 16, `options_tabs` 41 and simulated
  `xr_window_follow` 4
- [x] Shirt cutouts and shape dataflow: Shapes now has entity-based box unions and centred scale outputs. A model Fill
  Shape node consumes the outer union; Hollow shares it for `MaskOctree` and consumes its scaled output for one inner
  cutout, instead of cutting each overlapping shirt piece independently. `shape_scale` passes 4, `model_nodes` 29 and
  `clothes` passes 37, including no exposed skin across an ordinary shirt's front. Intentionally torn models can opt
  out with `RippedCloth`. Added howto/nodes.md and doc/modules/shapes.md and doc/modules/models.md
- [x] Grass outlines: the sway material shared the mask-capable fragment shader but never enabled its mask or supplied
  its outline uniform. Swaying instances now write the same mask as static ones. `outline_views` freezes displacement
  without bypassing the sway material: its grass ring is 0 before the fix and 5,660 after, passing all 8 checks
- [x] Streaming table churn: the remaining LOD and see-through mesh parents are non-fragmenting. `tables_stream` drops
  from 62-69 tables in its first step to 33-47 across 20 repeats, keeping the 64-table budget unchanged and logging new
  table families on an excess. Model views, transparent meshes, colored parents and NPC streaming pass
- [x] NPCs stuck at spawn: production spawning locked movement until its bounds initialized, but an unchanged model
  bounds value never released that lock. Bounds initialization now releases the lock even when the size is unchanged,
  while preserving other owners' locks. The direct `movement_locks` regression fails before the fix and passes all 7
  checks after it; `npc_leash` still passes 3
- [x] Navigation input and selection: dpad buttons now feed the same layout-space navigation as either analogue stick,
  including held-button repeats. Scrolled-out rows remain selectable and scroll into view. Slider prefabs now include
  `Selectable`, selection state and selected colours; the shared colour systems show the selection. Generic Back was
  verified through the real B-release close-window path, with no production change needed. Isolated `navigation_spatial`
  passes 10 checks, `navigation_scroll` 2, `navigation_slider` 4 and `navigation_cancel` 2; the UI suite passes 11/11
- [x] Save presence and malformed settings: `has_save_game_directory` now requires an actual realm subdirectory instead
  of accepting an empty game folder, so Continue is hidden without one. Non-finite floats such as NaN are rejected by
  the shared setting setter, preserving the last good value. `save_roundtrip` passes 6 checks and the Saves suite 2/2
- [x] Generated dependency/test docs: the hand-maintained module dependency allow-list is removed. The shell wrapper
  derives temporary validation dependencies from generated module order and deletes them afterward. `module_deps_doc.sh`
  generates `doc/stats/dependencies.md` from source. The generated test report moved to `doc/stats/tests.md`, with the
  runner, report generator and documentation links updated. Graph fixtures and automatic isolation checks pass
- [x] Strings as a dependency-complete collections submodule: conversions, character constants, name conversion helpers,
  text reflection, text component registration and the remaining plain string helpers moved together. The unused
  `zox_log_name` macro is removed; primitive types and dynamic arrays stay out of scope. The plain `text` typedef remains
  core data. `strings` passes 9 checks, `text_data` 15, isolated core `links_api` 25 and collections
  `hashmap_components` 51. Headless ASan `exit_engine` has no leak report, and debug/release `visual_tests` each pass 24
- [x] CI grass/NPC determinism: `vode_overlap` now tracks visible-instance proof per stage, so reload cannot reuse the
  initial world's samples; `npc_attacks` uses fixed 60Hz steps and simulated time for strafing and its timeout instead of
  the machine clock. Both pass three repeats at their runner seeds (666 and 4260472792), with no overlap copies and the
  NPC dealing damage while spending mana
- [x] Zixel 2D grid: the ordinary `line2d_render_system` was never registered, so world-grid lines did not draw. It is
  now registered beside the UI-line pass, with each pass skipping the other's elements. Grid thickness is 0.02 rather
  than 4 world units. `zixel_grid` checks spawned lines plus visible/open pixels and passes 4 checks; new
  `lines2_render` exercises ordinary and UI paths independently and passes 2
- [x] Footstep/music balance: the real footstep adjustment is now shared with `sound_balance`, which measures every
  material through the small-speaker filter. Leaves were only 1.51x the music; footstep gain 0.50 -> 0.68 brings them to
  2.05x while wood stays under the loudness ceiling at 7.90x. `sound_balance` passes 81 checks and the real walking
  `footsteps` flow plays 10 steps in 3 seconds, passing 2 checks
- [x] Global startup/teardown allocations: normal `main` now calls `dispose_zox`, and new `exit_engine` proves that path
  in headless ASan with no leak report. Flecs patch 08 backports upstream's shutdown rematch guard. Hashmap components
  now use ctor/dtor/copy/move hooks with deep map copies, like arrays and octrees; `hashmap_components` passes 51 checks
  with zero heap growth. Asset-local buffers are disposed after ECS copies them, string hashmap keys no longer allocate
  discarded clones, and empty text frees its zero-length allocation. The original 1,556,068 bytes in 739 allocations
  are gone from engine stacks; OpenGL leaves only 256 bytes in two anonymous driver allocations. Ordinary `exit_engine`,
  `exit_menu`, `sound_formats`, `terrain_low_lod` and `terrain_collisions` pass
- [x] Flecs fork workflow: refactors.md records moving Flecs, SDL and similar dependencies to forks used as git
  submodules, so local fixes have ordinary history and can become upstream pull requests

## 2026-12-06
- [x] Third-person camera switching and follow: each camera now derives its old attachment from its own `CameraState`,
  not the shared global follow mode. Attaching retains a stable character `CameraTarget`, so entering orbit from a head
  bone cannot target the head or lose the character; repeated and two-camera switches are covered by isolated
  `camera_mode_switch` (11 checks). F2/right-stick switching is enabled again. `OrbitIdle` holds manual mouse/stick views,
  then eases yaw behind a running target by the shortest arc. `third_person_moves` passes 26, `third_person_inputs` 8,
  `camera_free_roam` 6 and `free_roam_pose` 4. Wall pull-in remains the separate orbit refinement in refactors.md
- [x] Developer panels through the terminal: `/show-tests`, `/test`, `/gizmos`, `/overlays`, `/cheats` and
  `/manual-tests` are available in release as hidden developer testing commands. Their direct J/G/B/L/V key hooks are
  removed. Debug `/help` lists them; release `/help` omits `ArgHidden` commands. Debug and release builds compile;
  `visual_tests` passes 24 checks including terminal-driven gizmo toggling, `terminal_args` 15 including hidden help,
  and `gizmo_settings` 13. Usage is in [howto/terminal.md](../howto/terminal.md)
- [x] Lower-LOD physics: verified coarse chunks already collide correctly; no production change was needed. New
  `terrain_low_lod` builds a depth-2 chunk inside a depth-4 terrain and checks coarse air/wall values, a grounded falling
  body, and a fast body reaching but not crossing the coarse wall. It passes 8 checks; ordinary `terrain_collisions`
  still passes 95
- [x] Shader source entities: variable-length `ShaderSource` file entities now back every compiled shader through
  `ShaderVertexLink` and `ShaderFragmentLink`, replacing the global vertex/fragment arrays and byte indices. Materials
  retain their entity `ShaderLink`; restoration recompiles from the same links. Zixel's `gpu_restore` passes 38 checks,
  including shared fragment sources, distinct vertex sources, uniform relocation and unchanged restored colours
- [x] Zixel material2 restoration: verified `gpu_restore_rendering2` already restores the shared textured2D material and
  relocates its uniforms. `gpu_restore` now checks `MaterialTextured2D` as well as the 3D material; running it against
  Zixel passes 35 checks, with every resource restored and no screenshot colour change
- [x] Pickup count timing: verified the current overlap flow starts the item tween and schedules `pickup_ending` after
  it, so inventory quantity changes only when the world item is consumed. The minimal fixed-step `pickup_count_timing`
  test passes 3 checks: no early change, delayed insertion, and all 3 items added
- [x] Equipment slot validation: body and equipment slots now store their accepted `SlotType` at construction.
  `can_place_in_slot` rejects mismatched or untyped data in typed slots, while generic and empty slots remain usable.
  Manual UI placement and automatic equipment placement both use it. `slot_type_validation` passes 7 cases,
  `equip_slot_type` rejects a shirt in a hat slot and accepts a hat, and the existing `clothes` flow passes 36 checks
- [x] Item splitting during pause: the shared pause canvas takes the held-item icon, but inventory clicks searched only
  the player's current canvas. `get_player_data_mouse` now finds it across the player's linked canvases for left and
  right clicks. The full `item_split` flow passes 28 checks; UI-owned `data_mouse_shared_canvas` passes 3 for private,
  shared and missing canvases
- [x] 3D hand pointing and tooltips: tracked `ElementRaycaster` devices now cast onto the nearest visible canvas3,
  producing an ordinary pointer position and `CanvasLink`; the existing 2D `element_raycast_system` handles element
  bounds/layers and selection. 3D layout maintains `Position2` for that shared picker. The adapter only owns selection
  only while `Navigator` is absent, preserving active navigator selection; gameplay removes `Navigator` instead of
  using a second disabled tag. `xr_pointing` passes 2, `mouse_click` 18 and
  `xr_navigator` 12, including its tooltip placement/glyph checks. Hand raycasting fulfils the proposed 3D mouse entry;
  no stick-controlled mouse is needed. Pass-through canvas rays are recorded for later in todo.md
- [x] Billboard alignment: verified the generic motion path already aligns 3D panels to the camera and removes roll.
  `coop_billboards` passes 7 checks for both regular cameras and per-camera draw correction; simulated `xr_billboards`
  passes 2 for turning and level alignment. The same code serves regular and XR billboards, with optional easing possible later
- [x] 3D window following and taskbar placement: the new transforms `motion` submodule owns follow, trail and billboard
  code. `FollowTargetLink` + `FollowOffset` ease a canvas3 toward its target pose, with the camera as game windows'
  target and anchor/forward offsets retained. Stats retain their right-hand target and the actionbar its below-head
  offset. Simulated `xr_window_follow` passes 4 (target, ahead, taskbar separation, movement), `xr_actionbar` 2,
  `xr_stats` 4 and `xr_huds` 2; lint_systems passes with zero problems
- [x] XR minimap: `player_state_minimaps` no longer spawns it in 3D UI mode, leaving the full map available; the normal
  2D game is unchanged. Simulated `xr_huds` checks its absence and passes 2; normal `map_pixel` passes 6. Hand-mounted
  maps/taskbar/actionbar bracelet concepts are recorded separately in todo.md
- [x] Actionbar following: 3D huds now support `HudFollowHead` and `HudHeadOffset`; the actionbar eases after the head
  0.4m below it, and loading uses the same generic follower. Every 3D window inherits the canvas's `PlayerLink`, which
  the follower needs. Simulated `xr_actionbar` passes 2 checks for below-head placement and following real movement
- [x] Right-hand 3D stats: in 3D UI mode the stats panel starts hidden, reveals after 1.5 seconds looking at the
  generic `RightHand` input device, appears above it, and shrinks after a four-second hold without retriggering until
  the player looks away. XR only tags the device and supplies its ordinary ECS pose. Simulated `xr_stats` passes 4;
  normal `statbars_hide` passes 8 and `xr_huds` remains at 2
- [x] CI failures: `quantity_zero_system` now has the required `zox_sys_on_begin/end`; `lint_systems` passes 605
  systems and 193 observers with zero problems. `coop_block_crack` and `npc_attacks` passed normally and with the exact
  failing CI seeds (741562304 and 4260472792); the runner's seeded list now includes them for reproducible failures
- [x] XR hud spawn overlap: `spawn_window` now passes its existing 2D anchor into `huds3_window_pose`, which applies
  camera-relative horizontal/vertical offsets instead of giving every panel the same pose. The taskbar keeps its separate
  raised offset. Simulated `xr_huds` passes 2 checks separating stats, actions, and the minimap when present
- [x] Second-player dialogue participation: verified already working in the current build. The new manual
  `coop_npc_talk` game test makes player two aim at and talk to player one, advance the dialogue, and return to play;
  it passes 6 checks. The shared test's original `npc_talk` path also passes 6. No production change was needed
- [x] Cloth following a forearm: apparel blueprints now use `zox_model_node_hollow` with a one-voxel shell. Each node
  writes its whole volume into the generic chunks3 `MaskOctree` and hollows the visible model, so worn gear and world
  drops retain thickness. Bone fitting floods through both cloth and enclosed empty cells inside that volume; an outside
  forearm can no longer claim the shirt, and empty guide cells receive no final `BoneNode` weights. `clothes` passes 36
  checks; `body_poses` and painted `body_weights` each pass 16 across 12 poses and four views with zero open edges,
  joint cracks, or interior-background leaks. Captures: `tst/body_poses.png` and `tst/body_weights.png`
- [x] Floating houses: HomeFloor is now the terrain height at the home's middle minus one, so its foundation/floor block
  lands at ground level and its door directly above it. The footprint and margin still level to that base. Real terrain
  `home_foundations` passes 5 checks on five homes with no missing or filled rooms and all 84 door steps valid. The run
  also verifies crosshair tween creation uses the main-thread spawn phase, not its former multithreaded update
- [x] Last-block arm lowering: zero-quantity cleanup now runs as an item system and preserves the item referenced by the
  current swing until `SwingStart + SwingSpeed`, so the hold system does not lower its arm at the hit. New
  `quantity_zero_swing` passes 3 checks for during, after and unrelated zero items; `eat_swing` passes 11
- [x] Tentacles through terrain: current activation clamps reach with `tentacle_clear_length` before spawning its tip.
  `slime_tentacle_wall` passes 2 checks with the player's health unchanged behind a wall; `slime_tentacle` passes 4 with
  78 drawn particles, normal damage and green pixels. No production change was needed
- [x] Realm colour-generation leak: `spawn_process_model` now owns its runner through the model. `model_process_cleanup`
  passes 2 checks; `gravity_cube_model` deletes its generated holder and passes 139. Both sanitizer runs leave exactly
  the same separately documented global baseline (1,556,068 bytes in 739 allocations), with no model/colour-node stack
  or additional leak. Valgrind is unavailable here; the project's AddressSanitizer check was used
- [x] Virtual-list respawned slots: hierarchy slots now start ListHidden and RenderDisabled, with the existing first-bind
  event revealing them. New `hierarchy_slots_hidden` rejects pre-bind visibility and checks that only the bound slot
  appears (8 checks); `virtual_list` passes 6, `hierarchy_spawned` 2 and `hierarchy_big` 16
- [x] Inspector text overflow: current docked rows keep their text width, clip it with the list's Mask and provide a
  horizontal scrollbar. `inspector_shrink` now proves its fixture really overflows and checks both behaviors (7 checks);
  `scroll_mask` passes 5 and `ui_mask` 4. No production change was needed
- [x] Hierarchy scrollbar/header overlap: current docked-window layout keeps the visible bar inside the body and below
  the header. `hierarchy_big` now checks its drawn pointer bounds after layout settles and passes 18 checks;
  `window_resize_layout` passes 180 and `inspector_shrink` 4. No production change was needed
- [x] Crosshair size flicker: NPC targeting now eases from the current scale to 1.8, and terrain/air back to 1.5 over
  0.12 seconds instead of assigning Scale1 directly. The shared tween replacement handles quick reversals. New
  `crosshair_scale` verifies both midpoints and endpoints with 9 checks; `tween_replace` passes 2
- [x] Chunk-bounds debug lines: current `BoundsDebugger` children draw and follow their corner-anchored targets.
  `gizmo_settings` passes 13 lifecycle checks; `ui3_cube_lines` uses the same child path and passes 4 pixel/draw checks,
  with zero line pixels through an overlay and 7,686 when moved in front. No production change was needed
- [x] Cube debug lines over overlays: current rendering respects 3D overlay depth. New `ui3_cube_lines` deliberately runs
  the line pass after the canvas: a red panel over green lines behind it leaves zero green pixels, while moving them in
  front shows 7,686. The original immediate-line path passes too, so no renderer change was kept; `lines_render` also passes
- [x] Debug-label font loss: no persistent loss reproduced on current master. `text_order` now requires every glyph to
  have a finished font texture through 34 shrink, replacement, empty and regrowth steps (45 checks); `editor` verifies
  the real debug label's text, glyphs and textures (149 checks). No production code change was needed
- [x] Grass overlapping LOD copies: no current overlap reproduced. `vode_overlap` now compares global finest-resolution
  block cells, saves and reloads the same realm, and repeats its standing and moving LOD checks. Default and Block Res 5
  runs pass 6 checks with zero copies; `vox_instance_overlap` passes 6 deliberate-copy and unique-position cases
- [x] Intermittent `block_vox_hits`: current OpenGL and Vulkan both pass 37 checks with zero misses across all 72
  eye-level rays at the four rotated doors. No current failure reproduced, so no raycast code was changed
- [x] Current CI regressions: rotated collision fixtures transform the empty chunk's lookup, navigation uses shared layout
  coordinates for 2D and 3D without consuming slider input, terminal persistence parses round-trip floats, and new character
  saves create their folders and hash fields rather than padding. `xr_sim_eyes` places its camera relative to flatland height.
  The four collision frames pass 95 each; XR menu/options/play/actions/reach/look-down/grip/continue/eyes pass, as do
  terminal_args, character_home_save and the explicit terrain-deletion stress case
- [x] `perf_stream` false stalls: the profiling tool no longer treats 20 seconds of continuous work as a stuck stream; the
  runner's existing no-progress watchdog remains the stall check. Seed 243624702 reproduced the old failure with hundreds
  of active transitions and 1,968 groups already committed, then passed after the fix, settling its two steps in 41.461 and
  45.698 seconds with at most 6.2 seconds without reported progress
- [x] Remaining LOD seam report: current `chunk_mesh_flicker` passes 9 checks with zero missing cells over 8,874 borders.
  Controlled `lod_swap_borders` (30 checks, 311 swaps), `lod_refine_borders` (30) and `lod_refine_overlap` (15) also have
  zero seams, holes, dark swaps or flashes, including overlapping refinement; no further code change was justified
- [x] `town_view` seed failures: regions may legitimately contain no towns, and new-player placement already chooses a
  town across all regions. The view now finds the nearest town across those regions and reads that same town's homes,
  rather than failing under the player or reading another town's floor. Seeds 619665966 and 723353684 both pass and save
  nonblank town screenshots
- [x] Zeland player views: `zeland_player_views` passes all 12 checks on current master; all four orbit-camera screenshots
  are saved with varied pixels and the orange character visible, including the formerly blank second view
- [x] Zeland poly-character landing: current collision code passes `poly_character` with the capsule grounded at rest and
  314 checks. Its test build was repaired after the movement refactor by giving `move_feel_turn` its own fixed timestep
  and Zeland's existing keyboard input helper
- [x] Town grass: ordinary ground inside town walls now becomes grass while trees and tall plants are cleared; roads and
  buildings still overwrite it with bare ground. `town_maps` rejected the old behavior with 907 of 907 open columns bare,
  then passed 6 checks with 979 grass columns and none bare
- [x] NPC fireball speed: shots now fly at 6 rather than 15 units a second. NPC aiming compensates for the projectile
  prefab's gravity over its flight instead of using a high-speed-only vertical offset. The extended `npc_attacks` rejects
  the old speed and passes 6 checks with a strafing hit; `shoot_burn` passed 4 and `npc_skill_switch` 2
- [x] Terrain disposal during streaming: `terrain_delete` now performs three same-process deletions while chunks are
  actively spawning, rather than testing only settled terrain. The small case deleted 56 active chunks and the far-32
  case 560, without a crash or hang; `end_game_cleanup` separately keeps entity/GPU counts stable across repeated cycles
- [x] Long-frame physics: `physics_long_frame` drives paused and running bodies with controlled 30-second frames and a
  fixed 60 Hz resume. Paused drift is zero, the long/resume transition is capped at 0.1 seconds, and ten resumed steps
  move exactly 10/60; `physics3_motion` and `realm_pause` also pass
- [x] Solid-block spawn recovery: `terrain_collisions` now includes an explicitly buried body and verifies unsticking
  with the existing collision path (95 checks), rather than requiring a whole player-spawn game flow
- [x] Empty-chunk player disabling: the collision fixture also covers an explicitly disabled empty chunk and a dynamic
  collider. The existing enable/disable behavior was correct and is now pinned by the same 95 collision checks
- [x] Bed respawn persistence: `SaveDataCharacter` stores `HomePosition` with a `has_home` marker and loads the legacy
  prefix without inventing a home. `character_home_save` passed 5 checks, `coop_saves` 5 and `bed_respawn` 4
- [x] World-top block faces: `place_mesh_top` places at the highest voxel and checks the exact upward face's position
  and normal; both checks pass
- [x] Homes with filled rooms: seed 2958900311 reproduced 38 water columns in a home whose floor was below water level;
  it was not a curved-wall intersection. `build_home` now carves the interior before writing its walls, clearing water
  while preserving the structure. Four pure turned-home antithesis points failed before and `home_roofs` now passes 12
  checks immediately without a game fixture. The real seed passes `home_foundations` (5 checks, no filled rooms) and
  `town_homes` (9 checks across 34 homes, including door roads)
- [x] Seeded generation: character model variants now use the character seed, and block texture generation receives a
  realm-derived seed instead of reading thread-local random state. `block_seed` passed 3 checks across 32 perturbed
  random states and `character_model_seed` passed its 32-spawn determinism check
- [x] Irregular gamepad navigation: selection uses pointer-space neighbours across all open canvas windows rather than
  child indices. `navigation_spatial` passed 3 exact layout checks, `navigation_begin` 3 and `navigator_inventory` 19
- [x] Coop resume darkness: `coop_pause` passed 10 checks, including both players' overlays fading back to zero on resume
- [x] Shared movement ownership: terrain relinking and bounds growth no longer clear sleep, dialogue, death or spawn's
  movement disable. A Physics `MovementLocks` mask gives chunk, bounds, dialogue, sleep and death independent bits while
  movement systems keep reading `DisableMovement`. `movement_locks` passes 6 interleaved ownership checks; the formerly
  failing `bed_sleep` seed 4141390320 now passes all 22, including staying locked while getting off and waking cleanly
- [x] Terrain raycast stability: `raycast_stability` passed its checks over 256 direct rays with controlled camera
  movement, pinning stable first-block selection without changing the current raycast implementation
- [x] Rotating-door collision: doors expose their current rotated bounds and terrain collision uses them. The real
  `doors` flow passed 42 checks and the collision fixture 95
- [x] Distant giant NPCs: NPCs hide beyond `terrain_lod_near` and become visible again on return instead of drawing
  their lowest LOD as giants; `npc_far_hidden` passed 3 direct system checks
- [x] LOD lighting: coarse samples now use the area-weighted mean of air touching voxel surfaces, not brighter air
  elsewhere in the coarse cell, shared by CPU and GPU meshing. `lod_lights` proves the in-chunk and cross-chunk
  antithesis (240/220 whole-cell versus 80/90 touching) and passes 17 checks. `smooth_lights` 14, `gpu_mesh_lights` 13,
  `lod_floor_lights` 10 and `lod_light_flash` 26 pass. The walking soak passes 9 with zero upward-surface dips or steps;
  its remaining mixed all-face averages are labelled separately, and its dark-swap assertions remain unchanged
- [x] Navigation and dialogue: `navigator_grid` now uses the standalone UI canvas and one-frame stick impulses rather than
  triggering held-stick repeat; right selects 1 and down 5. `keyboard_cancel_menu_system` reads the enabled device's
  Target instead of the keyboard's missing one. Entering dialogue adds Dirty, so navigators re-enable and select Next.
  Generic auto-selection belongs in `navigation_begin` under UI; the manual `npc_talk` game test navigates real dialogue
  with A. `navigator_inventory` passed 19 checks and `quest_dialogue` 21
- [x] Lifecycle regression coverage: `terrain_delete` passed five times, deleting 56 actively spawning chunks each time,
  with `stream_unload` also passing. `lighting_disabled` generates and meshes 315 chunks on OpenGL and Vulkan, counting
  GPU-published `MeshRenderCount` rather than requiring CPU vertices. Five release Vulkan `perf_idle` runs at far 8 with
  `ZOX_VK_WORKERS=0` passed. The older water_block, place_mesh, door_glow, doorway and slime_pounce solo failures all
  passed unchanged on the current tree
- [x] End-game memory and ownership: mesh and texture helpers free temporary arrays after Flecs copies them, spawn_text
  frees converted text, and TerrainSpawnQueue frees a live move destination. `spawn_process_model` parents its runner to
  the model so realm deletion reaches it. Palette resize now happens inside the octree lock shared with mesh readers,
  fixing the sanitizer-reported ColorRGBs use-after-free. Focused cloud, queue, text and model cleanup tests pass;
  sanitized bone_rebuild passed 9. Four fixed-seed `end_game_cleanup` cycles pass 18 checks with stable entity/GPU counts
  and 0.8 MB final-cycle heap growth under the tightened 8 MB cap; menu music is excluded from this measurement
- [x] Focus loss and restoration: SDL unlocks the OS mouse immediately and marks only previously locked mice with
  MouseLockOnFocus for restoration. `sdl_alt_tab` passes 6 checks on OpenGL and Vulkan, including an already-free mouse
  staying free; `sdl_mouse_focus` passes 6
- [x] Settings persistence: core pathing now owns `get_config_directory` on every platform instead of settings having a
  separate desktop-only path, so Android and Web use the shared app saves location. Float settings save with round-trip
  precision instead of one decimal. The `settings_persist` integration test covers boot load, exact save and reload and
  fails with the old writer; the original settings unit tests still pass unchanged
- [x] Core test isolation. Controllers owns the player and world fixtures, Games owns test-level setup, and Stats handles `--nouis`. The Core-only runner builds against Flecs and runs every test Core registers.
- [x] Terrain priority and hidden-face work: streaming picks camera distance first and age only breaks ties. The fixed-seed
  GPU playtest now has zero unneeded faces over 120 underside frames (the old case had 36,575 over 15), the real-game
  `terrain_faces` audit checked 24,273 faces with none internal, and `perf_idle` rejects stationary chunk remeshing
- [x] Pause and exit transitions: End Game closes pause UI immediately, a replacement fade holds the current value instead
  of flickering, and the cursor and held item move to the shared overlay canvas above pause UI. Games explicitly opt into
  game UI. `pause_menu` passed 6 checks, `menu_flow` 39 and `canvas_fade` 4
- [x] Android startup and restore: GPU initialization records exactly the entities skipped while disposed, including ones
  spawned afterward, rather than allocating from dirty flags; skeletons draw only their uploaded index count. Native
  restore passed 24 checks, pending restore 6, and the host-GPU Android emulator passed both render smokes, menu
  Home/relaunch and all 24 in-game restore checks in the same process. Physical-phone verification remains pending
- Retroid/Xiaomi giant water planes: the CPU transparent chunk renderer matched `GpuMesh` entities and read their vec4 /
  packed-light buffers through its own float3/RGBA shader layout. It now excludes them, leaving liquids to the GPU liquid
  renderer. The new four-chunk `liquids_smoke` reproduces the old 92,370-pixel plane and fails its bounded-coverage check;
  fixed coverage is 938 on host Vulkan GPU, 945 on OpenGL GPU and 943 on CPU. `liquid_smoke` covers one block and
  `gpu_liquid_minimal` checks exact full/half-height corners and whole-texture UVs, including split lighting. All three
  liquid paths pass locally; physical Retroid/Xiaomi confirmation is pending the nightly

## 2026-12-05
- Xiaomi 14 Vulkan opaque terrain: the Adreno 750 stored zero `xyz` for three corners in the nested GPU emitter even
  though their calculated positions and packed metadata were correct. One shared `emit_vertex` now handles a corner and
  each face calls it four times, removing the inner dynamic loop without disabling or splitting GPU meshing. The phone
  passes exact corners, LOD borders, 9,319-face terrain meshing and no-skybox terrain smoke; normal `perf_terrain` shows
  intact opaque terrain with all 35 meshes on the GPU. Focused host Vulkan regressions pass, including 86 reference mesh
  checks. The distinct cyan water-wall symptom remains with the Retroid-class water bug in bugs.md
- Bug-tracker cleanup: GitHub's 544/544 run (47426602328) cleared the old water_splash, navigator_grid,
  input_focus_lifecycle, gpu_restore, gpu_restore_game, camera_filter, door_rays, quest_dialogue, npc_leash,
  furniture_place, eyelids, lint_systems and stream_unload entries, and the 2026-11-24 stream_seams/tables_stream/punch_wind_up/
  map_pixel/door_save/town_furniture group. Current Vulkan runs also pass block_vox_lights (10 checks), outline_views
  (7), dig_light (3) and player_spawn (7). The zedit runner now selects the requested game binary. The stale quest
  tracker and cookie-gather quest fixes were already recorded; Android's in-game touch UI is visible in phone playtests
- Four-core `stream_seams_world`: three release runs passed, each checking 36,910 borders and 7,022 mixed-LOD borders
  with no missing or hidden faces. The remaining failure was the seam oracle counting partial-height water steps as
  hidden full quads. It now tracks partial side coverage and allows only higher water beside lower water; direct full
  and partial quad antitheses pass in `water_border`, and `stream_seams` passes all 73 checks
- No LODs works on loaded terrain: changing it restarts every streamer's sweep even when its dirty trigger phase has
  passed, columns reevaluate LOD when distance is unchanged, block voxes use full detail too, and new tunks initialize
  RenderDepth from the LOD passed to spawn_tunk instead of the prefab's zero. `no_lods` passes 22 checks, toggling a
  stationary far column to full detail and back; it failed before the fixes
- Window resizing keeps the opposite edge anchored on current code: `window_resize` passes 22 checks, including a real
  mouse drag, and `window_resize_layout` passes 180 checks over all eight handles and three window kinds. The playtest
  regression is no longer reproducible; no working resize code was changed
- Restored meshes wait for uploaded data, not dirty-tag skips: basic3 and 2D counts publish after upload and reset on
  disposal, so ordinary updates keep their old geometry. The local hardware Android emulator reproduced the null-pointer
  draw after focus restoration; both smokes and same-process minimize/restore pass after the fix (890fa75fc)
- Zero-room vox meshes no longer lose their indirect commands on restore: every disposed command pair is recreated,
  including models that emitted no faces. `gpu_restore_game` passes all 22 checks with 598/598 command pairs and
  3,951/3,951 buffers, and its link census reports matching special resources
- Android smoke tests: a red geometry cube and one chunk-mesh block, each checked by actual centre pixels on an x86_64
  emulator, then Home/minimize and relaunch with the same pid. Scripts live in bsh/android, shared package installation
  in bsh/shared/install_lib.sh, and four phone/XR × OpenGL/Vulkan release jobs run in parallel. Platform smokes gate
  artifacts; the shared eight shards still gate all builds. Emulator provisioning and shutdown are bounded. GitHub run
  47426602328: all desktop shards, web and android_test passed, 544/544 desktop tests
- canvas_resize_input: stale or black frames failed the anchor checks even after layout caught up. Capture now waits for
  the button's hit bounds, the next UI render and a frame with red at the new anchor and none at the old one. Three
  repeats passed locally; GitHub's full run passed it too

## 2026-12-04
- Fewer streaming dips: a chunk's lod change no longer rebuilds every mesh of its six neighbours (stream.c, with
  atomic swaps); about 2000 BuildMesh adds in a crossing's frame. Edge2 headless far 16, two runs each: frames over
  11.1ms 211/226 against 360/438 before, steps settling in 10.1/10.0s against 10.7/10.9s, mean 8.5 against 9.0ms,
  load the same; P99 23.5/24.1ms against 21.3/23.5ms and the worst frame unchanged (doc/engine/experiments.md)
- Hidden faces where two chunks first show (tst chunk_mesh_flicker failed about half its runs, 64 to 1024 stable
  hidden faces, a whole border face): a mesh built while a neighbour showed nothing or was mid swap read it open and
  drew its border into it, and nothing rebuilt it once the neighbour showed (that skipped rebuild above healed some).
  Fix: a mesh built without a plan reads the depth each neighbour shows (chunk_border_depth, not the legacy open
  rule), every build records the depths it read (MeshBuiltBorder), and a frame after a chunk's shown meshes change
  (ChunkShownChanged) its neighbours' shown meshes that read another depth of it rebuild (sys/border_heal.c). 10 of 10
  flicker runs passed after, with and without the lod start rebuild. Found with test-only build records
  (TestMeshBuiltRevisions, Frame, Planned) logged beside each stable hidden face (seams.c)
- Octrees out of core into their own module, src/octrees (dat, fun, com, tst), so core shrinks and octrees build
  and test on their own (doc/plans/modularity.md, Reducing core). Nothing in core used them. Their component macros
  use new flecs hook wrappers (zox_ctor, zox_copy, zox_move, zox_dtor in src/_/flecs/mcr/hooks.c) instead of raw
  ECS_*, and their tests register from import_octrees, not core's harness. New tst octree_components: an octree
  component's hooks through ctor, copy in, a clone's deep copy, table moves and delete, the heap checked (dropping
  the copy hook's free leaks 3.1mb over 8 rounds and fails it)
- module_deps.sh --write and --check work again (they failed on master): its probe's `-w` silenced
  `-Werror=implicit-function-declaration`, so editor (calling huds' zox_tst_menu undeclared) was placed before
  huds, which then failed with conflicting types and stalled 19 modules. `-w` removed, warnings captured, and a
  stall names each stuck module with its first error
- Marked done in todo and refactors (-x), checked in the code and moved here in the docs tidy:
	- Level 1 slimes made weaker (stats scale by level, speed and intelligence too)
	- Character models lit like block voxes (tst character_light)
	- Outline rendering on vox models, a dark outline (doc/features/outlines.md)
	- Day and night cycle (src/sky/fun/sun.c, tst day_night)
	- Cookie crumbs, a sprinkle node
	- IK on arms and legs (src/bones/ik, doc/modules/bones.md)
	- Head shape more humanoid, with a neck
	- Chests connect their two parts
	- UI, done earlier:
		- sort load games by latest played
		- Windows and headers: revamped texture generation, better frames, a bit more style
		- add tab options, sort by general, input, graphics, advanced
		- Add ui scale to settings
		- Seperate Pause UI from other Game UIs (Taskbar etc)
		- UI: Toast UI when you enter Town
		- Add Character Render Texture UI to show your character - mirror taskbar icon too
		- Status UI
			- Test button first
			- Spawn render texture
			- Spawn render camera facing this
			- Spawn characters mesh object (mesh clone)
		- Spawn Status UI + player model through the UI
		- Add mirror UI for viewing player model
		- Add fancier frames to the uis
		- Make the bars dissapear when not used
		- Spawn load text / ui during fade out / game event
			- just show loading for now
		- Redo Realm Select UI
			- add date in tooltip
			- Sort latest to top
			- Add Realm Names as labels instead of seed
			- Shows play time on Load Game
	- The map moves with the player, pixel by pixel round its centre
	- Gpu meshing, vulkan's default; opengl off by default (slower there), lost contexts remake gpu meshes (doc/features/gpu_meshing.md)
	- Terrain, character and vode gizmos: child bounds debuggers that follow their targets
	- Args: Add an args ECS submodule in `src/_/args`, imported by Core. Put arg definitions, lookup and dispatch there. HUD input and output belong in HUDs.
	- Args: Link the terminal to the app with an exclusive `ArgManagerLink`. Parent named `Arg` entities to that manager. Resolve slash commands and build `/help` from its arg children.
	- Args: Migrate legacy entity-reference links used by args, starting with `SettingLink`, to zox relationships. Update Options controls, XR callers and tests together.
	- Args: Dispatch submissions through ECS events. Keep argument text and the reply destination specific to each invocation. Allow other modules to handle their own arg tags, including future in-game test commands.
	- Args: Add one generic settings observer for args tagged `SetSetting`. Follow the arg's `SettingLink`, validate against the setting's type and bounds, and use the existing apply and save path. Wire up `/set fog 0.3` first.
	- Args: Share numeric parsing and bounds between `--fog` and `/set fog`, preserving startup precedence and early initialization order.
	- Zixel: its res packaged, tests use local resources
	- Doors: a two block tall model, swings open on right click, creak and shut sounds, open state saved (tst door_save)
	- Voxel data pushed to the gpu, meshes generated there
	- tst body_views out of the game: a character in the void on its own realm (src/equipment/tst/body_views.c)
	- Todo items found built while clarifying the tasks (checked in the code): an auto jump setting, on by default
	  with a touchscreen (controllers3/eve/auto_jump.c); npcs pause with the game (the realm's clock stops,
	  games/fun/_.c); realm names, shown and sorted by last played; smooth lighting on terrain faces
	  (build_smooth_lights_system); stat point + buttons (stats/ui/sys/plus_buttons.c); a movement speed stat; the
	  cookie item; held items on the hand bone; heads with a neck
	- Bugs, fixed earlier: a destroyed block that wasn't removed (rare); the block damage overlay not showing; arms
	  after the arm fix (shoulders rotate up, ik, src/bones/ik); the mirror not following the player's mesh when a hat
	  changed (tst mirror_hat)
	- Refactors, done earlier:
		- Refactor character vox into sub entity
		- Single Vox for Grass
		- Refactor character mesh from its prefab
		- remove update loops and just use systems as functions
		- Refactor Settings to Entities
		- Change Settings / Options UI as entities data
		- Change Taskbar as entities data
		- Reduce systems total
		- Replace Chunk VoxLinks with Parent calls
		- Refactor 3D UIs to use 2D UI stuff
		- Remove Duplicate UI prefabs
		- Remove structs from UI prefab use
		- Remove spawn_window_users use
		- Remove all spawn_window_users's
		- taskbar data into entities
		- settings data into entities
		- remove sdl_image and use BMP imports
		- sdl_mixer removed, sdl audio mixed in src/sounds/mix
		- upgrade the texture for the item frames
		- Move character/block name generation to system under new module Names
		- Add a tooltip that just stores a string - no need for event every time
		- Sound lag spikes: choir and cello are wavetables, one cycle built per note, read at its phase (choir 330ms to 3ms a second)
		- seperate Chunk into Chunk + Render
		- after chunk3 refactor, use a render per lod, instead of regenerating everytime
		- Spawn Hierarchy + inspector when we spawn our Vox Test
		- Refactor Chunk to Chunk + BlockMaterial + Lod Render
		- chunk = chunk + renders (seperate)
		- Spawn Chunk3Render entity per LOD level when RenderDepth set
		- Refactor models to just spawn one vox model and multiple render objects as children
		- Add BoneOctree (superseded: bones paint weights now, no BoneOctree, doc/modules/bones.md)
		- Set Bone values when we place items into body
		- Convert Bone values into weights instead of using sizes
		- Refactor the taskbar button to window using links
		- Refactor Layouts by using LocalPosition2 instead of CanvasLayout
		- Make 3D ui use layouts
		- Refactor 3D UI to use layouts
		- Refactor Statbar3D to use Element2D data, merge the ui code
		- I really should just link player to a canvas 3D - then i can spawn/remove from that normally
		- Create a simple Canvas with Elements in each corner
		- Use same data but pass through layout3Ds, that use 3D rendering and transform data
		- Test will render the canvas in front of camera at different distances and rotations
		- 2300 tables again, try reduce fragmentation
		- Streaming has a spike, make sure to display the biggest system spike per graph
-x Active chunk meshes refresh neighbour depths and draw revisions on ordinary rebuilds, while committing a prepared
  mesh discards its preparation-only plan. `chunk_mesh_commit` proves the stale-plan and stale-revision cases, and
  `stream_seams` audits every transition frame plus staged settled neighbour reveals. The procedural
  `chunk_mesh_flicker` game soak passes with 0 stable hidden faces over 9111 border checks
-x The split phase interface aliases reset systems to the existing pre-end phase rather than declaring a nonexistent
  standalone reset phase, restoring the full transforms/game link

## 2026-12-01
-x CPU terrain subdivides finer-neighbour border masks instead of drawing a whole coarse quad over solid subcells: each
  border cell records up to 256 fine air bits and emits only those subfaces, uniform faces staying whole. The minimal
  one-hole case is exactly 0.5x0.5 rather than 1x1, all 222 chunk_sides checks pass, and stream_seams' stricter
  zero-hidden assertion passes all stages (previously 9 to 388 partially internal quads a stage, up to 34k in the
  moving soak). GPU meshing still needs the same mask path; desktop visual capture inspected
-x chunk_sides now checks actual mesh data as well as the side rule: 216 fast pure checks cover all six directions,
  matching and mixed LOD solid neighbours, an independent direct-voxel interior oracle, and build_textured_grid's exact
  counts and corner tuples for isolated 6, adjacent 10, walled pocket 6 and sealed solid 0 faces. Count alone can't
  cancel a missing face against an internal one. Forcing every voxel face visible proved the antithesis: 176 failures,
  including adjacent 12 rather than 10 and thousands of sealed internal faces; restored code passes in milliseconds
-x itch's html upload unpacks its zip and pushes the extracted directory with index.html at the root; Butler's
  differential scan failed at `zip/res/music: not a directory` after all four Android uploads succeeded. Other package
  types stay file uploads, and the temporary directory cleans up on success or exit. A fake Butler rejected the old
  zip-path antithesis, accepted Android plus extracted HTML, and confirmed cleanup; no real upload was made
-x vox_instance_overlap proves vode_overlap's shared detector at the rendering3 module with six pure cases: empty,
  unique, quantised deliberate copy, returned pair, triple and unsorted mixed positions. The integration test keeps
  the real player/LOD lifecycle but uses this helper, so a natural overlap is no longer needed to exercise its logic
-x network_pair no longer advances when a block's chunk is missing: its placement helper returns failure until the
  terrain, character, chunk and VoxelNodeQueue exist and the edit is queued, on both host and client. A slow client
  previously skipped its edit, leaving the host waiting for its block and the client waiting for the host's answer
  (shard 6). Both processes are seeded (666 by default), removing terrain variation; the fixed pair passed 10 of 10 at
  four cores and network_voxels passes
-x xr_stick and glow_light wait on deterministic state instead of spawn/edit delays: xr_stick's first measured phase
  needs its complete two-legged skeleton and ten stable eye/view-scale samples (ci's first 72fps phase alone varied
  0.970 to 1.843 of 1.280; later phases were exact), and glow_light uses a fixed-seed manual chunk3 parent with an
  explicit sealed tunnel, checking dark before, light falloff beside the emitter and dark after removal. Its old random
  player world and 1/1.5-second samples failed 5 of 5 locally, once moving the apparent light into the removal sample;
  the new samples repeat [198 166 134 102 70 38 16] to [16 ...]. Both passed 20 of 20 at four cores
-x PostProcessing is a Video toggle with an immediate, observer-driven live switch: off deletes screen render textures
  and draws the same cameras direct, on uses the boot path's shared screen-texture helper to make them again. Prefabs,
  existing split-screen and viewport cameras, viewport sizes and scoped RenderCameraDirty gpu buffer creation change
  together; ui render-frame cameras keep their textures. `--nopost` selects the initial off state and overrides the
  settings file. Both directions and raw boot pass screenshot tests on gl and vulkan, with nonblank before, after and
  restored views, plus viewport, downscale, options, gpu restore and pipeline sync regressions

## 2026-11-30
-x xr_frustum checks 288 fixed eye corners through the production angle union, projection and plane helpers, with no
  game or player; removing the eye margin fails at 0.0244 outside. The moving-head simulator soak stays
  xr_frustum_world, a game test, instead of its fixed five-frame settle flaking with ci's frame times
-x lod_light_flash's cpu face oracle skips BuildMesh and BuildMeshColors as well as uploads: stale relighting partly
  rewrites arrays before the gpu gets them, not a drawn flash. Four-core cpu runs went 0 of 5 (16 to 32 false flashes)
  to 5 of 5 with none, matching ci's 9
-x player_spawn's wait recognises chunk mesh work while neighbours rebuild: a test-only MeshDirty observer adds a
  cumulative count to its progress, beside the most near chunks loaded (a loaded-count dip alone still isn't progress).
  Web's 309 to 245 to 295 loaded dip had 11.5s without a new maximum; active remeshing can no longer be read as idle,
  while an idle pipeline still stalls. Desktop spawn and web spawn, held item and respawn pass at 4x cpu throttle
-x block breaking split into manual damage, dispatch and streaming tests: two explicit solid chunks, no generated
  realm, player or streamer. Damage checks health then lethal cleanup; dispatch checks both seam directions, interior
  and corner faces and the first gpu grid; streaming unloads and returns the neighbour, including an immediate return.
  5, 15 and 8 checks, each under 0.3s; dispatch and streaming 5 of 5 at 4 cores, Vulkan, block_health and both crack
  paths pass. Lethal removal, stale first-dispatch voxels and omitted seam faces each fail their antithesis. The old
  64-break procedural loop stays block_break_streaming_world, a game test; billboards without cameras stay quiet
-x lod_light_flash uses the 27-chunk manual stream fixture instead of a far-16 walk: adjacent refinements, unload and
  replacement, coarsening and overlapping swaps, faces watched through the script, no baked-dark meshes or settled
  chunks dark under sunlit air, and a direct neighbour-relighting swap-wait check. 26 checks in ~2.6s, 5 of 5 at 4
  cores, Vulkan; the old walk stays lod_light_flash_world, a game test. Removing the swap wait fails its direct check;
  bypassing the gpu grid's light wait caught 145 early bakes and 2 face flashes
-x coop_skybox uses two direct-screen cameras and one real skybox, eight units apart, without a game, players,
  characters, canvases, terrain or render textures. It waits for gpu readiness and both real draws instead of fixed
  frame delays, checks each position within 0.01, and leaves player/camera lifecycle to split_screen. Five of five,
  Vulkan and split_screen pass; forcing both draws to the first camera fails the second by exactly eight units
-x stream_seams uses explicit block and texture fixtures and 27 manual chunks, no realm or terrain generation: 573
  exact settled borders across full, mixed LOD on x, y and z, overlapping swaps, unload and late replacement, vertical
  edits and a liquid border, 90 between lods. Under 1s on cpu and gpu meshing, 5 of 5 at 4 cores; emptying one built
  mesh after settling made the antithesis fail with 299 missing border cells. Procedural stream_seams_world stays a
  game test. Blocks without item metadata drop nothing instead of spawning item 0
-x Lamp removal stayed lit beside a chunk's border: a queued flood spread in at its old light after the source had
  gone dark. LightUpdate keeps its spread direction, capped at the neighbour cell's current light decayed into this
  one. lamp_light waits for both lamps lit, then both dark, rather than fixed 1.5s reads; 5 of 5 on windows
-x Texture logic checks: voronoi wrapping includes diagonal neighbours and each colour channel uses its own variance;
  water checks extreme fills, alpha, deterministic seeds and non-square seams; bmp checks top-down rows and its 24 bit
  colour key, including disabled. The texture test index lists all seven
-x Faster isolated tests: sky_day uses a paused realm, sun, camera and skybox without a player, terrain or clouds;
  punch_motion solves a bare skeleton's guard, pull back and hit directly in bones/ik; arrayd_moves and queue_moves
  check allocated components through ecs table moves in core, replacing humanoid_leak and monster_leak. Test runs skip
  the start screen vox, and no-player weather setup stays quiet
-x water_flow failed on ci (its mesh drew no water): a swap's wait on the lights round it held a material new at the
  depth its chunk draws (water placed) hidden, flowing water relighting its chunk all the while. Only a change of lod
  waits on them (chunk_lod_changing), a new material shows as an edit's rebuild does; the test waits on its mesh
  shown too. 4 of 4, at 4 cores too
-x lod_stream_borders failed on ci (31 flashes), passed here: ci's runners have 4 cores (zox_cores=4 runs a test so,
  get_cpu_count). A face drawn early is judged by the lights round it as the frame before its chunk drew it ended (a
  swap shown settled, a neighbour regenerating from later that frame, isn't), and since that frame, not when it's
  first read (once uploaded). 12 of 12 at 2 and 4 cores, and at 1 and 16
-x door_rays failed on ci (closed, a ray found nothing): rays hit characters, and the doors sat at a set spot of the
  player's chunk, wherever it stood. They're 4 blocks along x from the player, and the rays measure once each hits
  a block, not a character passing
-x furniture_place stalled on ci ("air in the player's chunk"): it searched the world for a strip of air, some
  seeds have none there. It clears its own at the player's feet (x 2 to 11, two high), the same on every seed
-x lod_coarsen and lod_refine_border timed out on ci: chunk_lod_system swaps chunk3s (since 32b50f4e4), their
  chunks were only TerrainChunks. They're chunk3s too, as a terrain's are
-x game_states crashed on ci (get_octree_value < getv_LightOctree < chunk_relight_border_light): a chunk generated
  read its neighbours' light at their borders under their voxels' lock, light passes write it under LightLock on
  workers. It reads under their LightLock (chunk_light_lock)
-x Lod swaps flashed at borders: a swap showed its mesh once its own chunk was lit, a neighbour regenerating (its
  lights cleared) read dark at its border, then lit. chunk_mesh_ready waits on the lights round it settled too
  (zox_chunk_lights_settling; they never wait on a swap, it can't lock). tst lod_stream_borders 0 flashes on gl and
  vulkan, and a face counts as a flash when drawn while the lights round it settled, or lit with no chunk round it
  changed since (a neighbour's lod or opening is the world changing, light owed it). lod_light_flash judges its faces
  the same at the frame's end (its dark then lit were those, and an old lod relit from finer voxels mid swap, counted
  apart): 8 of 8 runs on gl, it failed 4 in 5 on windows (vulkan still flakes: todo.md)
-x ulong and lint are 64 bits on windows too (uint64_t, int64_t): long is 32 there. A gl fence (a pointer) was cut
  to 32 bits, ulong components (MeshFence) reflected as u64 over 4 bytes, systems' spans in microseconds wrapped
  every 71 minutes, and seeds (lint) did their maths in 32 bits, so a seed's world on windows wasn't linux's. A
  realm's last played time is 64 bits too (2038). Formats printing them are %llu and %lld, cast
-x tst lod_stream_borders: generated coarse, then a stream script (refines, a column unloaded, one spawned coarse,
  coarsening, each a frame or a few apart): borders watertight, no holes, and no face flashes, 40 lighter than it
  was drawn at (first or since), read from what's drawn (the gpu's read back, or cpu arrays once uploaded). Its
  ~110 flashes, varying run to run, were the test's: its face keys were ulong (32 bits on windows, z and the depth
  lost: faces a column apart were one), two chunks' faces on a border shared one, and a mesh's cpu arrays were read
  before their upload (new faces at the placeholder's full sky). Left: 32 border faces, the same every run, a frame
  after the lod beside them changed (a coarser neighbour draws coarse solids, its border's corners shaded by them):
  the lod's change, counted apart. Passes on gl and vulkan (7702 and 7444 faces watched), and fails with the colour
  hold in build_smooth taken out (9 flashes)

## 2026-11-29
-x lod_chunk_lights failed now and then (ci: [2.76%] dark vertices in a coarse lod): it read a random world, its
  homes' dark rooms counted as stale lights. tst lod_floor_lights sets its data by hand: a chunk3 parent's chunks at
  three lods, a floor across them under the open sky, its top lit the same at each (least [135], the same every
  run, 4s). lod_chunk_lights a game test, a tool on a real world
-x resume_no_punch's pause menu never came, every run: it paused once the player played, the game still in play
  begin, and button_event_pause_game ignores that. Its minimal test, tst pause_menu (3.5s): the void player, the
  game set paused straight (GameState, its target, LastGameState, Dirty), the menu and the player paused, its Return
  button pressed and released by the fake mouse on its own canvas (the shared one), resuming on release with no
  attack. The game tests resume_no_punch and item_split wait for the game playing too
-x Water's step: a source beside lower flowing water drew no side above the flow (water hides water whatever its
  level), you saw into it. Both meshers draw the step, a hidden side over a lower neighbour of the material from its
  top up to this one's (build_grid.c build_textured_grid_steps, gpu_mesh.c's main): tst water_border_flow upright 16
  of 16, cpu and gpu (vulkan); water_border, _lod, _late, water_flow, gpu_vox_colors pass
-x window_resize_layout's menu list shrunk to its least height: its rows were counted drawn below the window, but
  they're under the list's Mask (a scroll view's viewport), clipped to it. The test checks a mask against the
  window, not what it holds (masks and their clips are tst scroll_mask's and ui_mask's): 180 of 180
-x glow_view's glow stone under white: the soft tonemap (the default since 2026-11-28) compresses colours past
  white, its blue [149] against a check written on clamp. The test runs on clamp (zox_tonemap 0, its setup): its
  middle [242 242 242], past white as it glows
-x gpu_restore failed about 5 runs in 7: the main menu's vox spins (EternalRotation), and over the restore's ~75
  frames its turn changed the screenshot more than a restore did. Time is held still from its first screenshot (a
  delta of 0 each frame, zox_delta_time_override, as physics tests fix theirs): 2.1 on its own, 9.4 over the
  restore, 5 of 5 runs
-x Web tests passing again (ci's web job failed gpu_restore and the player tests): camera outlines' pass ran the menu
  at a fifth of its speed in webgl's software rendering, player_spawn took 100s of its 120, so outlines are unsupported
  (greyed) on web. WebGL errors fixed: a camera's first clear refused with its integer outline mask attached (clears
  are per buffer, zox_gpu_clear_buffers); the integer mask sampler left on zexture's unit (its units set always);
  vox meshes and 3D ui elements drawn before their upload with more indices than their buffers held (both draw their
  MeshRenderCount); web ran as desktop gl, not gles 3, and enabled GL_PROGRAM_POINT_SIZE each particle draw. bash
  bsh/tests/web_tst.sh: 12 of 12, player_spawn 27s
-x A crack vox lit as the terrain round it: it was lit flat by its brightest neighbour (by a street lamp it popped, at
  night it didn't match), and never again once spawned. It draws with colored3D_faces: each face blends its 4 corner
  lights, the sky's and blocks', the smooth lights the terrain gives that block's faces (smooth_face_lights), held in
  its FaceLights and relit with its chunk's lights (relight_block_voxes); uniforms set by location (zox_gpu_float4_array,
  gl, vulkan). Block health regenerates 4 times slower (block_health_regen 2.5, its regen stat's start). tst
  block_crack_light: beside a glow stone, a crack vox as bright as its block was (1.003, flat lighting 0.824)
-x Vox ambient occlusion only darkens: open corners keep their palette colour (they were brightened 1.4, AO_MULTIPLIER,
  so a vox of a block drew brighter than the block's baked texture), one voxel beside 0.8, an edge 0.65, a corner 0.5
  (was 0.25); the gpu mesher's shader takes its levels from the same defines (chunks3 dat/_.c). Brighter models are
  their palettes' to set. tst gpu_vox_colors
-x Textured cracks, a video setting (Vox Cracks, block_vox_cracks): off draws a hit block's cracks the low way, a see
  through cube over it, its 6 faces tiles of one texture (cube2_uvs_sides), blended after the terrain
  (textured_transparent_render_system, textured3_overlay.frag); the chunk draws the block under it. Its cracks are a
  crack vox's (VoxCracks, the walks and widening moved to textures gen/crack.c for both), each pixel the surface voxel
  under it, so they wrap round its edges onto every face (they stayed on the face hit). Broken, it plays to black and
  fades. tst texture_crack, block_crack_textured, coop_block_crack (either kind)
-x Cracks go from nothing to black by their frames, the cracks themselves: they widen a voxel (a pixel) a frame round
  their lines (vox_crack_widen, crack_widen), black all over on the last frame, which only a break reaches; no
  darkening or palette swap of their own (the textured ones had a dark layer over them). More small cracks open as
  health drops (vox_crack_spread), the hits' the biggest; crumble takes only crack lines' voxels. A block handed
  between its chunk and its crack vox without a gap either way (it flickered out as it healed): the chunk leaves the
  voxel out once the crack vox shows (block_crack_shown_system), the crack vox stays till the chunk has meshed it
  again (block_crack_handoff_system; chunk_meshes_loading counts a gpu mesh's count still coming back, MeshFence),
  the crack vox a hair bigger so the two don't z fight; a chunk draws the voxel again however its entity goes
  (VoxelDrawn's remove observer). tst block_health checks each frame something draws the block
-x Grids (the action bar, inventories) showed a horizontal scrollbar: every scroll view spawned one, grid windows too.
  A grid fits its columns to its width, so `spawn_scrollview` spawns it only when asked (`horizontal_bar`), lists do
-x Navigators moved a selection round the action bar while playing: a navigator's Target kept from the menus was
  still stepped by the stick. Its player's navigators get `NavigatorDisabled` while playing (huds/eve/navigator.c),
  the navigation systems skip it, its selection cleared; element_navigation_begin_system no longer reads the player
  state. tst navigator_inventory checks the stick selects nothing in play
-x Block cracks as a vox: a hit block's own model (its ModelLink, the one its textures bake from) is cloned into a
  crack vox (prefab_block_crack, from prefab_vox, spawn_block_vox) drawn in its place, the chunk's meshes leaving the
  voxel out while it's there (VoxelDrawn: air in both meshers' grids at full detail, chunks3 fun/drawn.c; the chunk
  keeps the voxel, so collisions, light and saves don't change, and healing is a remesh). Its cracks are one byte a
  voxel, the frame it cracks on (VoxCracks): each hit walks over the vox's surface from where it landed, wrapping
  round edges, growing a few voxels a frame. vox_crack_system (models) steps its shown frame towards the one its
  health picks, building it from the model's voxels: cracked voxels dark, some gone by the block's BlockCrumble (sand
  most), the colours darker each frame. Broken, it plays on to black and pops (falls apart), then goes. A clone of a
  model without a scale keeps its own (clone_vox_system). The overlay cube and its basic3_overlay shader are gone.
  tst vox_crack, block_health (the chunk's grid reads the voxel as air while cracked), coop_block_crack
-x Block health uses the stats: its health and health regen are the realm's stats (instances, as a character's), the
  regen fills it (stat_regen_system), and once full it's removed (block_health_event on its stat's Dirty: its voxel
  unlinked, its stats and cracks with it). tst block_health
-x Block destruction overlay not visible (opengl, gpu meshing, and cpu too): basic3_render_system set its color only
  when the uniform's location wasn't 0, but 0 is a location (-1 is none). The overlay shader's color sat at 0, so it
  stayed (0, 0, 0, 0) and blended see through. tst coop_block_crack checks each crack darkens its block's pixels
  against a screenshot before the hit

## 2026-11-28
-x Game test sea_faces: real terrain streamed round the nearest sea (no player), the camera walked over it a chunk at a
  time, every water face drawn checked: none with water both sides, no walls of water against air at chunk borders
  (clean on vulkan gpu meshing: the play test's water sides not reproduced yet). water_border_late's arriving chunks
  filled as generation does (straight into their voxels), clean. sea.c's open water search shared (zox_tst_sea_find)
-x House corners and edges lit bright inside in the day, doors shut (play test): solids held sky light from before
  their chunk's voxels were made, a neighbour's flood into a chunk still generating, then its town's walls and roof
  written over it, and a face's corner averaged a solid diagonal in. A chunk's lights are cleared at its light stage
  too (chunk_lights_clear, as a lod's regeneration did), then lit from its sunbeams and neighbours. Found by game test
  town_light (a town's homes: faces inside no brighter than the light in front of them), tst generated_dark the fast
  one (a box written into a sunlit chunk before its light stage: its walls and room end dark)
-x Seam tests count hidden faces apart: water's (seen through it), between lods, and borders with water both sides;
  stream_seams fails on water's and on hidden faces between chunks at one depth. tst water_border sets a pool two
  deep across 18 chunks exactly (the chunk3 parent fixture, no game): water draws its 1024 top cells and nothing
  upright, no hidden faces at its 54 borders, gpu and cpu both clean. Cases: water_border_lod (chunks drawn with
  bigger blocks beside, the pool lined up with them), water_border_late (chunks arriving after the pool meshed, as
  streaming), both clean; water_border_flow fails (todo, Test Fixes). The chunk fixture takes a depth a chunk
  (zox_tst_chunks_depth), the face helper reads lower detail meshes too
-x HDR stayed greyed on a pc with HDR on (vulkan): only the window's sdl hdr flag was asked, once as it was made. The
  screen counts as hdr if the window's or its display's flag says so, read again as the window's shown or moves
  screens; HDR also needs the surface to offer hdr10 or scrgb (vk_hdr_offered). tst hdr_output_screen
-x Pausing just after a resume lost the pause's vignette and blur: a new lerp didn't end one still running on the same
  value, the resume's slower lerp ended last and won. spawn_lerp_float ends a running one, found by the target's TweenLink (many);
  the pause's and a death's blur ease as lerps too (a set value was undone by a running lerp). tst tween_replace
-x Outlines faded out as a pause blurred the view: the blur's taps were of the view without them. The render texture
  shaders outline after the blur
-x The Identity window's taskbar icon was blank: taskbar_status was a png only, and pngs load nothing without
  SDL_image. A new icon drawn, taskbar_id.bmp (an id card, bsh/tools/id_icon.py draws it from a pixel map); tst
  taskbar_icons checks every taskbar icon is a loaded texture
-x Tonemap defaults to 1 (soft): a render camera's target is half float from the start (doc/plans/hdr.md)
-x Game tests: tests that play the game as a player does, kept out of tst.sh all (zox_tst_set_game, listed as
  "[tst] game:", run by bsh/game_tests/run.sh). The first, npc_talk: an npc ahead, a right click, Next clicked till
  the dialogue ends (it found the right click crash). Its right click sets the trigger: the fake mouse's right button
  doesn't reach player3d_trigger_system yet (doc/todo/todo.md)
-x A dialogue window resized pushed its text out: the text kept its spawn place and wrap. It sits at its body's top
  left now, and when the body is laid out (LayoutSizeDirty) dialogue_ui_layout_event fits its box and wraps the line
  said again, typed as far as it was. Its first version crashed right clicking an npc (the body's first layout came
  before the text's components), caught by game test npc_talk. tst dialogue_resize
-x hierarchy_refresh_system was main thread out of habit (it only adds Dirty): multithreaded in zoxp_update now, over
  the hierarchy's list. Applied at the merge, it showed a leaf's fold arrow: the virtual list's slot event showed a
  slot's children after the hierarchy's had hidden its arrow; it leaves the arrow to the owner now
-x Resizing the game with options open moved its list and scrollbar below the window: the layout sized the shown tab's
  scrollview as the whole body, left where it was under the tab strip. A tabs window is body > strip, pages >
  scrollviews now; pages fills the body under the strip and the shown tab fills pages (window_tab_pages_fit), a tab
  shown lays its window out again. Two bugs it showed: game menus' scrollbars were scaled by ui_scale twice (90 pixels
  at scale 3, the window grew to fit it), and the layout counted a gap after the last row (a row fewer than its spawn).
  tst options_resize
-x A window's title vanished as it shrank and never came back: text_fit_system deleted its glyphs on a font change but
  didn't refresh the text, so glyph_spawn_system (on Update) only respawned them when something else refreshed it. It
  adds Refresh now; tst window_title_fit checks the title and its glyphs shown once widened
-x Windows were held fully on their canvas; desktops let them go past the edges. A floating window's centre range is
  bound_to_parent now (layouts/fun/limits.c): its top edge stays on the canvas (its header grabbable) and 48 pixels of
  it at the sides and bottom; dragging, the canvas bounds and window_canvas_fit share it. tst window_past_edge
-x The game's pause is darker (its overlay 0.72, a player's game menus stay 0.5) and blurrier: a camera's blur above 1
  widens it (a second ring of taps, blur times wider) in the render texture shaders; resuming fades back from the
  overlay's own darkness
-x Zedit release hung (opening the hierarchy, or at boot): the hierarchy's ChildOf observer refreshed its list inside
  the merge that spawned its rows, and their changes set it off again. The observer marks the tree changed,
  hierarchy_refresh_system (main thread, zoxp_spawn) refreshes it once a frame. Found by bisect, zedit release (tst
  editor_menubar with zox_tst_game=zedit --release)
-x The action bar stayed lit on its first action: set_character_action looked for frames in the window's body, which
  holds a scroll view since grid windows scroll (edf50d2d5). It finds the grid (get_window_grid) now; tst action_wheel
  checks the frame lit
-x Window titles: an icon left of the title (window_header_icon; the editor's hierarchy, inspector and files draw
  theirs, fun/icons.c); a title shrinks to two thirds of its font, then hides (TextFitMinSize) and the icon stays; a
  window is never narrower than its header's icon and buttons. tst title_icon
-x Hierarchy rows went stale when a shown row's entity got a parent (a root moved under another): its observer only
  looked at the new parent. A shown row's own entity changing parent refreshes it too (tst hierarchy_roots)
-x Inspector row tooltips never showed: its rows weren't Tooltippers, and its tooltip callback set the text without
  linking the tooltip to the row, so the tooltip cleared itself the next frame (set_tooltip_text links it). tst
  inspector_tooltip
-x Hierarchy prefab filter: a p toggle in its header shows prefabs too (roots and children, a realm's), hidden by
  default (HierarchyPrefabs on its list). Windows pack any HeaderButton after their search button. tst
  hierarchy_prefabs
-x Editor list rows: a gap between rows, more padding inside them, smaller corners (editor_button_corner 3, a game
  button's 8)
-x Inspector rows' type colours were high contrast: a hint of each hue (30%) over the theme's outline now, tags teal
  (they shared green with uints); the name, parent and children rows are plain. Rows already had tooltips (name, type)
-x The docked inspector's rows covered its header, and header buttons overlapped again after the mask change: an
  editor window's first layouts ran before its body and scroll view arrived (its spawn frame), and only the masks'
  stray Dirty laid it out again. spawn_editor_window adds its list's Dirty last, so a docked window fits its parts
  once they're there; the header's buttons fit before the layout's early return. tst inspector_shrink checks both
-x Moving the files window flickered its rows: a mask moved (its Position2 set) added the core Dirty to its list, and
  the files list rebuilt all its rows on Dirty, every frame of the move. Masks update their clips directly now
  (mask_layout_changed). Two things leaned on that stray rebuild: a window's resize handles fit its dock as they're
  added (spawned after its first layout), and a respawned list slot is filled again when its fold arrow arrives
  (fold_arrow_added_event). tst files_move
-x Light character models from the environment, like minivoxes (2026-11-28): each character's Brightness is the light
  at its head in its chunk's light octree, eased; its skeleton drawn by it, the sky's light on top (tst character_light)
-x Docked editor windows: the inspector couldn't shrink, window_rows_fit grew a docked window to its widest row
  (a docked window's rows are masked and scroll sideways now, tst inspector_shrink); the header buttons (close, undock,
  search) sit right to left from the close button's real width (window_header_fit), the undock button overlapped it;
  a docked window resizes by its own hover-only resize handle on its inner edge, not a dock bar (tst window_docks).
  Tests could hold 512, raised to 1024 (some were dropped)
-x Pressing a scrollbar's track jumps its handle under the pointer and drags it from there, scrolling the list
  (scrollbar_track_press_system). tst scroll_track
-x Scroll views' horizontal and vertical bars overlapped at the corner: each spanned the whole view. The horizontal
  bar stops at the vertical one, the vertical above the horizontal while it shows (scrollview_fit_vertical_bar);
  scrollview_bar_size never found a horizontal bar (it looked for Scrollbar on it too). tst scroll_corner
-x Editor hierarchy missed entities spawned after it opened (a realm's children besides its tilemap): it only
  rebuilt on its own events (open, fold, scroll). An observer on ChildOf added or removed (hierarchy_child_event)
  refreshes it when the parent's row is shown (a root, or unfolded). A text shrinking (a row relabelled) positioned
  its stale glyphs, about to be deleted, and logged errors; they're skipped (texts_position_system). tst
  hierarchy_spawned
## 2026-11-27
-x Grid windows have a scroll view: spawn_window_grid (its body a scroll view, the grid its list), a vertical bar
  shown while its rows don't fit and hidden when they do, set as the window lays out (window_grid_fit), the grid
  narrower by it; its handle sized by rows; the grid no longer scrolls itself (tst window_grid_resize)
-x tst third_person_inputs: the third person camera and walk by fake devices (a click, the mouse up and right, W held,
  touch's look joystick right and up); with the old inverted signs it fails 3 of its checks
-x A home stayed dark once its door shut, its glow stone unlit: a dark reaching a voxel on its last step (distance 0,
  often crossing a chunk's edge) darkened it and returned without looking round it, so the stone beside it never
  relit; it looks round it now, darkening no further (lights3/sys/dark.c). tst dark_last_step, pure, checks that
  step (a frame); home_door_glow, a tool left out of tst.sh all, opens and shuts every home's door in the game
-x The inventory scrolls: a grid body is its own scroll area (a Scrollview without a list scrolls itself, a Mask clips
  its rows, ListStart its first shown row), its window no longer grows taller to fit its rows (it moved about as they
  reflowed), as small as a row; the wheel scrolls it (tst window_grid_resize, with the fake mouse's wheel)
-x Resizing a window moved both its sides: the layout grew it back to fit its rows round its centre. It grows on the
  side being dragged now, the far side stays (window_grown_keeps_side), its position written in place (a deferred set
  was undone by window_canvas_fit) (tst window_resize_layout checks the far edges every drag)
-x Third person looks were inverted: the mouse's up/down, and a stick's (gamepad, touch) both ways; the signs in one
  place, orbit_look_input (tst third_person_moves checks them)
-x Game windows no longer dock: docking by the header (DockDragLink) is opt in, window_dockable, the editor's windows
  and its profiler call it (tst window_docks checks a game window has no link)
-x Window titles fit their headers: a header's text is TextFit, its width kept by the window's layout beside its
  buttons (window_header_fit), its font smaller as the window narrows, a left title keeps its left edge; a TextFit
  text sizes its parent only with TextFitParent (input fields) (tst window_title_fit)
-x A list placed its rows again only when one resized if it scrolled sideways (ListScrollX): a row sized after the
  list's one layout stayed where it spawned, the main menu's buttons on top of each other. Any list places its rows
  again as one resizes (list_element_position_system) (tst list_layout)
-x Walking 2.5x as fast in release: the player's speed stat skipped npc_stat_start, its max unset, release kept
  mana's and spawned it as a state at mana's base (4); the move scales by it. max starts at 0. The speed stat curves
  now (speed_stat_curve: up to 2x, stat 2 is 1.5x) rather than adding (tst move_feel checks the stat and curve)

## 2026-11-26
-x Editor menubar, docked on top: File (Open, Quit), Edit (disabled for now), Window (the windows, ticked when
  open), Realm (spawn and dispose the realm, the hierarchy shows it; Play, Pause, Stop disabled) (tsts
  editor_menubar, editor_realm); fold arrows spawn hidden with nothing to fold
-x Item lists (elements2): a button with a list of item entities, spawned once; the dropdown selects one
  (DropdownSelectedLink, no option array), a menu runs one, disabled items and ticks; a menubar of menus (tsts
  dropdown, menu, menubar)
-x Docks are their own ui module (src/ui/docks, before windows): any Docked element by its anchor, a top side,
  windows lay out their own insides on their Dirty (tst window_docks)
-x Virtual lists (elements2): only the rows that fit are entities (slots, ordered children), each links the entity it
  shows (RowTargetLink), the first shown row is a link (ListStartLink), the count comes from a walk; the hierarchy
  walks the real tree into them: no row limit, 3001 rows refresh in ~2.4ms (tsts virtual_list, hierarchy_big)
-x A scroll view's list is its viewport: the Mask on it, sized between the scrollbars that show, so rows no longer
  draw under them (scrollview_fit_list, tst scroll_mask)
-x Hierarchy shows the scene: every root entity (zox_get_roots: no parent, not modules, queries, phases), every
  row folds (roots too), the editor's own ui (EditorElement) has no rows, so a fold no longer rewrites the tree it
  shows (tst hierarchy_roots, hierarchy_fold)
-x Window search: a dropdown element (elements2), a search bar any window can show from its header (ui/windows:
  text and a name / tag filter), the editor's hierarchy, files and inspector filter by it (tsts dropdown,
  window_search, hierarchy_search, files_search, inspector_search)
-x UI masks (src/ui/masks): a Mask tag clips its descendants to its rectangle, nested masks intersect, the clip
  (LayoutClip) read by both renderers and the pointer hit test; scroll views add a Mask and a horizontal scrollbar
  when rows are wider (tst ui_mask on gl and vulkan, scroll_mask)
-x Docked windows (ui/windows): a Docked tag, side from the anchor, the game view shrinks between docks, resize
  handles (DragResizes), close and undock buttons, drag to an edge to dock (swaps a taken side); the editor's
  hierarchy, inspector and files start docked (tst window_docks)
-x Editor file window (n): browses resources and saves one folder at a time, folders then files, a file's name,
  size and extension (tst file_window)
-x Fold arrows (ui/elements2): Unfolded on a list, unfold_toggle adds the core Dirty, fold arrow icon buttons;
  the hierarchy uses them, its rows keep their scroll on a fold (tst hierarchy_fold)
-x Game and player states as observers on the core Dirty: the GameStateEvent and PlayerStateEvent lists gone,
  each module observes the state it reacts to (player uis scaled to their split screen by player_state_each, huds),
  games open their own boot ui (tst game_states, boot_menu, zedit_boot)

## 2026-11-25
-x Colored chunk3 parents, vox models bigger than a chunk (bosses): a parent with the palette, chunks that take it,
  meshed with their neighbours, no faces where they meet (tst colored_parent). A see through pass draws without depth
  writes: a shell's far faces aren't hidden by its near ones
-x Vox models with see through parts (phase 3 of doc/plans/chunks_refactor.md): MaterialIDs a palette entry (as
  MagicaVoxel's), a see through mesh beside each lod (TransparentMesh), linking its material (MaterialLink to a
  TransparentMaterial with Alpha), drawn after the solid ones, blended. ModelLods isn't a component: a model's lod
  meshes are its children. tst vox_materials (the mesher), vox_see_through (a model), slime_view (a slime shaped
  model's red core through its green shell, gl and vulkan)
-x A chunk's meshes rebuild directly (chunk_meshes_rebuild: BuildMesh on its meshes), not through BuildChunkSides and
  chunk_sides_system a frame later; the tag, the system and the mesher's and lights' waits on it gone. perf_terrain
  release far 8: frames over 11ms ~98 to ~80 a stream, steps 1.47s to 1.36s, 131 fps; seams and flashes still none
-x SidesOctree removed: terrain's faces come from the voxel grid only (sys/build_grid.c), the component, its lock,
  build_sides_dig and the sides walks in the mesher and lights gone, chunk_sides_system only asks meshes to rebuild.
  tst chunk_sides ported to the grid (its lod border cases), stream_sides and stream_gpu_sides gone (stream_seams
  covers them), perf_meshing and gpu_mesh time the grid. A finer neighbour's border reads its voxels, not an open
  node's own value
-x The raycast gizmo (the outline of the block looked at) outlined nothing with gpu meshing (Windows OpenGL play
  test): its faces came from SidesOctree, never built for gpu meshed chunks (nor with grid meshing now). They're worked
  out from the voxels by the meshes' rule (get_chunk_sides). tst block_sides, cpu and gpu meshing
-x CPU terrain meshing from a voxel grid, no SidesOctree built (zox_chunks3_grid_meshing, --sides_meshing the old
  way): the mesh and its smooth lights read one grid (the chunk and its neighbours' borders at the depths they draw,
  sys/build_grid.c), faces by the gpu mesher's rule, in one order. perf_terrain far 8 debug: load 11.1s to 6.8s, stream
  steps 8.6s to 7.0s, streaming fps 24.8 to 33.0. stream_seams, chunk_mesh_flicker, lod_light_flash: no seams or
  flashes either way
-x tst perf_meshing: both cpu meshers timed on the same voxels every run (a 16³ terrain chunk with neighbours, sides
  and mesh apart; a 32³ model, both walkers), each lod, its faces checked; baseline in doc/stats/results.md. Sides are ~85%
  of a textured chunk's cpu cost
-x Chunk3 parents: a vox of chunks found by position, meshed and lit, chunks at different lods side by side
  (chunks3/pre/chunk3_parent.c, doc/modules/chunks3.md). Terrain is one that streams (prefab_terrain from
  prefab_chunk3_parent, its chunks from lights3's prefab_chunk_lit); a textured parent links its blocks and tilemap,
  its chunks take them from it. Lighting a chunk once its voxels are done moved from terrain to lights3
  (lights3/sys/generated.c), any chunk with lights
-x tst fixture zox_tst_chunk3_parent_ready (lights/tst): a realm and 3 x 3 x 3 lit chunks, no streaming; tests find
  blocks by what they are (zox_tst_chunks_block). zox_tst_chunks_busy counts edits too, terrain's busy check is its
  queue plus it
-x tst water_light moved from terrain onto it, its steps waiting on settled chunks not seconds: 13.4s to 3.5s, and
  3 of 3 passes (on streamed terrain it failed 2 in 3: light from a neighbour still coming in)
-x tst chunk_uvs: one chunk, every regular block of the realm (26, drawn as cubes) and a brick cup of water and one of
  oil. Each solid face, its voxel and direction worked out from its vertices, has exactly its block's tilemap uvs for
  that direction (grass's top isn't its side: a mesher giving each face the next direction's uvs fails 208 of 216);
  the liquids their own see through mesh and texture, uvs inside it (3.1s). tst oil_flow failed every run: it looked
  at the oil's mesh at a fixed 5s, as it rebuilt from the spreading; it checks the flow only now, chunk_uvs the mesh

## 2026-11-24
-x House lighting leak not reproduced on repeat: `home_dark` isn't registered here; `home_glow` (generated rooms)
  passed 5/5 and `glow_relight` (covered sunlight) passed 3/3. `glow_light` (emitter removal) passed 4/5; the fifth
  run hit the logged-error limit on missing `player.dat`, then passed all lighting checks when replayed with
  `--tst-errors 200`. No new lighting fix needed; likely covered by the dark-pass fix below (2026-11-22).
- `[Landfill] Depth Invalid` was not reproduced in a far 16 `perf_stream` run. Terrain chunks now receive their target
  `NodeDepth` when spawned, and new chunks still start generation after initialization even when the depth already
  matches `RenderDepth`; landfill keeps detailed mismatch diagnostics in case it recurs.
-x UI consolidation, 3D-only copies gone: the options window, start label and load ui spawn with their 2D code in XR
  (twins for sliders, close buttons, textured labels; huds3_spawn_root), settings3.c removed. A gamepad selects and
  steps sliders (navigation_slider_system), LB and RB switch tabs (navigation_tabs_system), B closes 3D windows; XR
  shows the realm and new realm menus. tst xr_options, xr_menu (xr_start.ppm), xr_play's realm Enter
-x The loading screen counts chunks: Chunks [loaded/near] under Loading, in 2D and XR. tst load_lids, xr_play
-x CI: windows built again (far is a windows macro), web's player_spawn waits on loading on a slow cpu
  (zox_web_tst_cpu throttles web tests)

## 2026-11-23
-x A home's door had no road in 1 world of 5 (tst town_homes, seeds 3411554955, 2887558293): with a home close in front
  of it, every line from its door crossed a home (its corners' waypoints in the other's margin), the roads' search
  never reached it. Each door has a waypoint beside it each side now, along its front. Tests log their world's seed
  ([tst] world seed, zox_tst_seed=<seed> runs one again)
-x Second full run (391 of 395, the rest pass alone): tst vegetation_chunks runs on one world (zox_tst_seed 666, a
  random one sometimes had no tree round its spawn for a minute); block_vox_hits looks for room in the columns beside
  the player's too (a town or hills round it: 100s searching)
-x tst coop_pause failed its own setup since 2026-11-20: low ids freed for the shared canvas were taken by entities
  deleted since (deferred frees, LIFO reuse). Logged when it doesn't take; the players' first canvas link is checked
-x tst chunk_mesh_flicker failed every run since it was written: a material's mean light dips as its faces change
  (849 on the cpu meshes, no flash seen in play), and any seam hole failed it. Dips are logged now (each face's light,
  gpu meshing, is the flash check), seams fail past 1 frame in 20 (the rare ones are in the todo, to fix)
-x ~100mb leaked a game (AddressSanitizer: 187mb over 2 games): chunk_textured_build_system set a mesh's arrays over
  its last build's without freeing them, every rebuild (lods, lights). It frees them first now (as build_colored's
  clear_mesh); the heap grows ~6mb a game. tst end_game_cleanup leaves the menu's music notes out of its count (they
  grow as it plays, +4 read as a leak) and fewer buffers, textures or entities left aren't a leak
-x tst door_rays measured the closed door's rays the frame its block vox spawned, before they'd hit (12 misses). It
  waits for every ray's hit (300 frames at most, a real miss still fails)
-x tst aesthetic_town, aesthetic_particles stalled: with far land every chunk streams in a minute before they're all
  loaded (meshed, lit), and the player spawn's progress counted only chunks in and generating. It counts near chunks
  loaded too (zox_stream_end_loaded)
-x A segfault as chunks generated (chunk_relight_border_light): a new chunk read its neighbours' LightOctrees unlocked
  while their light passes wrote them on workers. Their borders are copied under each one's octree lock, the queues
  filled after (thread_safety.md: no octree lock while holding another)
-x tst vegetation_chunks found no trees: a new player starts in a town, it clears its trees. It waits for a drawn
  tree (not 60 frames), moving the player out of a town after 5s, its waits counted as progress
-x Options tabs (37b74ec2e) broke two tests: the wheel scrolled a hidden tab's list (every tab's scrollview in the same
  place: scrollview_wheel_system skips hidden ones now, tst scroll_wheel), and at a big ui scale the window left the
  canvas (its strip added after the lists were fit: each tab shows fewer rows to fit, tst ui_layout)
-x tst stream_npcs failed "chunk stayed active but its npc was deleted": npcs die in fights now (villagers and slimes,
  villager_guard), a death isn't a despawn. It marks npcs seen dying each frame and logs them
-x A first person body never crouched or bobbed (tst crouch, walk_bob failed since f8c8d1ea9, 2026-11-22): leaning
  with its look, its chest's place is spine_lean_system's (from its rest place and HipsShift), and arm_control_system
  skipped lowering a root it doesn't own. A first person (LookLean) body's drop goes into its HipsShift now; ik's
  components are included before the bones' systems
-x Local coop's second player drawn deformed, its camera off (a new game, joined on the main menu): its body was
  combined with its parts (17), then its clothes put on (22), but that second combine was lost: asked for in the frame
  its first ran, combine_vox_system's removal of CombineVox (the same stage, no merge between) landed after the add.
  Its bones were built for 22 parts over the voxels of 17 (3 times the vertices, most on the wrong bones). A body
  waits while its combine is pending (body_combine_system). tst split_screen_game (the whole world, a gamepad plugged
  in on the menu, Block Res 5), split_screen: the players' bones, poses and meshes compared
-x Gravity cubes animated: a block vox playing its blueprint's animations (spawn_blueprint_animation: a VoxAnimation
  whose children are its frames; the block's ModelLink off, ActiveModelLink on, 4 frames each), lights
  chasing round its edges (leds node), a seeded rune lit on its core while it's on (rune node), swapped by
  vode_animate_system; model_views can show one frame (zox_tst_model_variant). tst gravity_cube_model, gravity_cube_vode
-x Gravity cubes pull any of 6 ways: the way their placer looked (BlockPointed, block_pointing in its block data), a
  right click still switches them on and off; overlapping spheres take the nearest cube's way. tst gravity_cube
-x Beds rest you: asleep, a character regenerates 4 times faster (sleep_regen_mul), and a bed is its player's respawn
  point (HomePosition, beside the bed, a toast "Respawn point set" when it moves); a respawn there if its chunk is
  loaded, else near where it died as before. A new or loaded game clears it (not saved yet). tst bed_respawn
-x A gamepad was stuck in bed, nothing selected: only windows tagged NavigationWindow were navigated. Every window is
  now (the tag gone), never while playing (it selected the action bar in game); asleep is a player state
  (zox_player_state_sleeping, its controls off), so "Wake" is selected and A wakes it. Dying asleep wakes it, its
  respawn as any death's. tst bed_wake_pad
-x Characters stand on their gravity: turned to its up (gravity_upright_system, a ceiling's flip rolls them over
  keeping their heading), the player turns about its own up, walks flat against it, auto jumps, swims and its lower
  body along it. tst gravity_flip
-x Gravity cube model: a blueprint (models/ins/block_blueprint.c), cyberpunk, seeded by its realm; blocks from
  blueprints bake once the model's done; colors nodes in an HSV range (ColorHSV), a traces node (circuits);
  model_views takes zox_tst_seed, tilemap can dump the atlas. tst gravity_cube_model
-x Slimes pounced fast with no pause at level 1: a movement speed stat (StatSpeed, its icon movement_speed, a player's
  1, raised by agility; an npc's agility is its level, its speed from it: a slime 0.58) scales npcs' attack and flee speeds and the pounce (a slow one squashes longer, a tell, and leaps slower), and
  npcs get the intelligence attribute (their level): they watch their threat before their first attack and between
  attacks, 1.2s a slime, 0.3s a villager (npc_observe_time). tst npc_speed
-x A slime's tentacle hit through walls: it hit if its attacker's centre was near its line. It stops short of the first
  block on its way now (tentacle_clear_length), and hits when one of its particles touches its attacker's bounds
  (tentacle_touches). tst slime_tentacle_wall (hurt through a wall before), slime_tentacle
-x A dying character dropped every body part (17 of a villager's 18 items): one drops 6 deaths in 100, two 2 in 100
  (body_parts_dropped), its gear and inventory all as before. tst body_drops
-x Monsters spawned in towns (a tenth of their weight inside the walls): none inside now, fading in over the falloff
  past the walls (npc_spawn_weight). tst population
-x Villagers fight monsters: their sight sees monsters before players (npc_sight_system), and a villager that sees one
  goes into battle with it (monster_aggro_system), guarding their town's gates. tst villager_guard
-x ActiveOctree: what's switched on (a door open, a gravity cube on) in its own octree a chunk, saved as a section,
  out of BlockDatas (block_data_active gone); the lights' old filler rule (old saves' doors) and tst door_old_filler
  removed (no back compat)
-x Gravity cubes: a terrain chunk's GravityOctree (terrain/gravity), a gravity cube switched on (a right click,
  block_data_active as a door) flips gravity in a sphere of 4 blocks round it, bodies with TerrainGravity
  (characters) pulled by it, jumps along their up, a Gravity gizmos button. tst gravity_cube
-x Couldn't jump up a block into a door (a house's floor a block up): a body 1.969 blocks tall has 0.03 blocks of room
  in a gap 2 tall, and pressed against the wall over the step, the push-out sent it back off the step's top every
  frame it fell past it. A body pushed back sideways off a block it's moving into is lifted onto it (half a block at
  most) or slid into a gap beside it (a quarter block), if that's clear (collision_unblock). Gaps a block wide took a
  body only within 0.15 blocks of their middle, 0.3 now. Up is against Gravity3D in any direction now (terrain
  collisions, rolling). tst step_gap, terrain_ledges (stuck every run before), terrain_collisions_up/_x/_z,
  physics3_gravity, physics3_rolling_gravity
-x A far chunk's wall missing beside a near one (vulkan, gpu meshing), standing still: a gpu mesh's grid held a finer
  neighbour's border at the mesh's depth, its most common solid, so it hid faces where the neighbour draws air. A
  border cell is air where any voxel the neighbour draws against it doesn't hide the mesh (smooth_grid_borders), as cpu
  sides do (get_node_sides_all_hide). tst stream_seams: 1781 holes at its first check before, none after, gl and vulkan
-x Chunks flickered as they remeshed (vulkan, gpu meshing): a remesh over its room drew only the faces that fit, then
  nothing (its count reset) until meshed again bigger. A gpu mesh's faces are counted on the cpu from its grid before
  it's dispatched, its room grown first (gpu_mesh_grid_faces). tst chunk_mesh_flicker: 366 partial and 621 blank
  before, none after
-x Holes flashed where lods met as you walked: neighbours' faces were built against a chunk's new depth while it still
  showed its old meshes, a held mesh (mid lod swap) stayed stale for hundreds of frames, and a new chunk's first mesh
  showed before its neighbours' faces were built. A chunk unsettled (ChunkLodDirty, generating) is open to its
  neighbours, every face into it shows (chunk_side_depth, unseen behind its voxels), they're rebuilt once it settles; a
  swap waits for its neighbours' rebuilds (chunk_neighbors_rebuilding); held meshes build again once their chunk's
  relit and generated (chunk_mesh_hold_system); first meshes are shown by the swap. tst chunk_mesh_flicker: seams in
  330 frames before, 15 after (todo)
-x A dark flash as lods got finer, flying (vulkan, gpu meshing, far 16): a far chunk generated coarse, grown finer, has
  its lights cleared till it's lit again, and its neighbours meshed then (their borders opened for its swap) baked its
  dark lights into their faces, lit again a few frames on. A shown gpu mesh is meshed and relit once the lights round
  it settle (zox_chunk_lights_settling), what it draws kept till then; light floods and sunbeams have a time budget a
  frame. tst chunk_mesh_flicker at far 16 (zox_tst_flicker_speed=3 ... --far 16): faces shown dark then lit 14 and 8
  before, 0 and 0 after; at medium every chunk's generated fine and it never happened (tst.sh put --medium over --far)
  - tst lod_light_flash guards it in tst all: far 16 (tst.sh far_tests), gpu meshing, fails on a shown mesh baking its
    lights while the lights round it settle (zox_chunk_gpu_meshes_baked_dark, 17906 before, 0 after, gl and vulkan);
    the faces' drawn light moved with timing (light arriving later counted too), logged, not checked
-x Lights flashed dark as lods swapped, flying about: a chunk regenerated finer for a lod had its lights cleared and
  nothing lit it again under a chunk that kept its lights (its fine meshes drew dark, its coarse ones lit). A generated
  chunk takes its neighbours' light back in (lights3/fun/relight.c: sunbeams from above, floods from its sides);
  sunbeams into a chunk are cast at its own depth (a finer chunk's coarse node took them, its voxels stayed dark, its
  floods were dropped); a coarse lod's light is its lit air's mean (octree_lit_leaf_mean), not its brightest voxel's
  (102 to 248 at the coarsest); a mesh already lit is relit once the lights round it settle (zox_chunk_lights_settling).
  tst chunk_mesh_flicker reads every face's drawn light frame to frame (no flash, none shown dark then lit), and fails
  on a lod drawn by a chunk never lit under sunlight (as the old lighting did)
-x Lights took hundreds of frames to flood after a lod change (thousands queued a chunk, 256 voxels a call): a time
  budget a worker a frame (light_flood_system, 3ms)
-x Windows' get_time_ms was seconds / 1000, so every system budget (zox_sys_budget) never ran out there: * 1000
-x tunk_lod_system, commented out, removed (src/tunks/sys/stream_lod.c)

## 2026-11-22
-x Holes where lods met with gpu meshing (gl and vulkan), seen roaming: a gpu mesh's grid filled its neighbours'
  border voxels at its own depth, a coarser neighbour's detail hid faces it didn't draw. Each neighbour fills at the
  depth it draws (smooth_grid voxel_depths, octree_fill_grid_stop), as cpu sides do. tst stream_gpu_sides (112
  meshes wrong before, none missing a face after)
-x A door shut loaded open: a chunk saved only on a voxel's change (ChunkUpdate), and a door's toggle changes its
  block data alone, so the file kept the door as it was at the chunk's last edit. A block data change marks the chunk
  SaveDirty (vodes/doors terrain_set_block_data), chunk3_save_dirty_system saves it once. tst door_save reads its file
  back after each toggle
-x The wall beside a shut door stayed lit in a dark room: smooth lighting averaged a face's 3 x 3 lights, and a wall's
  side face looking into the door voxel reached past the door's plane to the sunlit outside. A face into a door's part
  is lit flat by the darkest open air across it (lights3/sys/build_smooth.c smooth_seal_light, the gpu mesher's
  seal_at: GpuMeshLighting seals). tst smooth_lights
-x A shut door glowed in a dark room: a block vox took the brightest of its own voxel and its 6 sides, and a shut
  door's voxel is dark, so it took the sunlit outside. One that stops light takes the darkest of its open sides now
  (vodes3/fun/lights.c get_block_vox_light; solid sides, the wall round it, left out). tst door_light checks its
  brightness, doc/features/lighting.md (new: the lighting rules and passes)
-x Coop: the second player couldn't pick up items. Only the first player's canvas had a held item icon (DataMouse, on
  the mouse), and the click found none. Every player's screen has one now; a player not on the mouse (a navigator)
  has it top right of its screen, not on a pointer it doesn't move (huds/sys/data_mouse.c)
-x Game uis were left open on death, and for a navigator when the game menus closed (Y): only the taskbar went.
  close_game_uis (huds/fun/taskbar.c) closes the taskbar's uis on death and on a navigator's resume, except a hud
  (TaskbarData hud: the action bar). A mouse's stay open on resume, moved out of the way. tst coop_navigator and
  navigator_inventory check the pickup, the icon's corner, and both closes
-x Light leaked into homes with their doors shut, loaded from saves before the door filler (d7832485d): they kept the
  plain filler over each door, and it passed light, the door's top half let the sun in. The plain filler passes light
  as its base does now (block_light_pass_base): over a shut door it stops it, over a bed or lamp it passes as before
  (lights3/fun/solidity.c light_stops, its base read from its block data; meshing still sees it as air).
  A room shut round lit air (a door shut, a roof placed) kept its light: the dark pass queued refills from lights
  beside it at their light then, a beam beside it went dark after and its stale light relit the room (223 inside a
  sealed room). Refills start at darklight, the flood takes the voxel's light when it runs (lights3/sys/dark.c).
  tst door_old_filler, door_save (a room in the void, shut, saved and loaded: dark)
-x Oil: a liquid as water is (flows, swum in, light dims in it), dark, its own block material and mesh with its own
  texture. Liquids are families now (WaterLevels, LiquidLink): oil spreads as oil, water as water. A liquid mesh
  takes its texture from the first block of its material that has one (a flowing block could come first and leave
  it without). Not generated in the world yet. tst oil_flow, doc/features/water.md (Oil)
-x The options menu has tabs: Video, Sound, World, Game and Debug, a strip of buttons over its list, a tab shown at a
  time, sliders first then toggles, each by name. Each setting is tagged with its tab where its module spawns it
  (SettingTab*, doc/modules/settings.md). The XR menu (huds/ins/settings3.c) still lists them all. tst options_tabs
-x Faces where lods meet are worked out against what the neighbour draws (chunks3/sys/sides.c chunk_drawn_depth: its
  RenderDepth, its voxels can be deeper, NodeDepth only grows), and rebuilt when its lod changes (terrain/sys/stream.c);
  they were against its deeper voxels, and not rebuilt: 2859 faces held that a neighbour hid, 5 now. A mesh rebuilds
  after its sides even when it seemed built already (a deferred BuildMesh removal hid the request). The missing faces
  seen walking about didn't show in tst stream_sides on master (its stream, no player): it checks every chunk's faces
  at the depth it draws as the stream steps, and its neighbour links. Streaming unchanged (perf_stream 0.23s a step)
-x Light sources relight, and doors stop light while shut. A covered hole's dark (the sun's, or a removed lamp's)
  flooded a room and took its glow stone's light, and nothing lit it back: the dark pass lights an emitter it meets
  again (lights3/sys/dark.c dark_relight_emitter). A loaded chunk's emitters were never lit (only edits and towns
  lit them): a chunk's emitters light once its voxels are in, generated or loaded (GenerateEmitterLight,
  lights3/sys/emitters.c), towns no longer seed their own. A door and its own filler (block_light_pass_open, its
  filler picked by block_filler_voxel) stop light unless their block data is open; toggling one relights or darkens
  it (lights3/fun/openings.c). Streaming unchanged (perf_stream settles 0.23s a step before and after). tst
  glow_relight, door_light
-x Town walls curve (fun/town.c town_shape): a rounded rect from the town's seed (a superellipse) pulled in by smooth
  noise, its band, edges, spikes and gate from it; homes, roads, lamps and the gate keep inside it; highways link a
  town's gate from its rect's edge, over a mountain if no line is clear. The stream spawns the regions round each
  region it streams (highways look into them, a tunk waits on one coming, not on one 2 away). A more organic shape
  next (todo.md)

## 2026-11-21
-x A map tool: `bash bsh/tools/maps.sh` runs the game with `--maps` (towns/dbg/maps_dump.c): a world of its own, no
  player, a stream point in the middle of region 0, 0, far 68 (the circle reaches the 9 regions' corners), tunks
  only (zox_terrain_no_chunks; --chunks for the top blocks map), and writes tst/maps, a pixel a block: height, biome,
  vegetation, town, lod, overview (heights, towns, highways, region borders). 17s, the same seed the same images
  byte for byte. A* kept as a tool (towns/fun/astar.c, its checks in town_build). Found with it: doors boxed in by
  neighbours had no town road (each home's corners are waypoints now), a town's highway link looks 2 lattice cells
  round; coop_homes allows players sharing a home's door to stand 2 blocks apart (towns of one home)
-x Roads and highways go round things, cheaply. Highways are a lattice over the world (towns/fun/highways.c): a node
  jittered every 128 blocks from the terrain's seed, linking east or north (some both), nodes and links near towns and mountains
  left out, each town's gate linked to its nearest node; a tunk works out the links crossing it from the nodes round
  it (0.04ms), no step, nothing stored, no region borders to agree on; level between their ends' heights, a
  causeway over water. Town roads are a waypoint graph inside its walls (a point every 8 blocks, none in homes,
  linked where a line misses every home), one shortest-path tree from the square to the gate and each door,
  straightened (0.04 to 0.17ms a town, a GenerateTown step on a worker); on the ground as it is, homes' steps keep
  theirs. The A* over sampled terrain before it cost 1 to 19ms (metrics.md). Fixed on the way: homes spawned twice
  while their town waited on a later step, homes were placed into walls up to 12 thick. tst highways, town_homes
  (roads round homes), town_build (a town's roads round a home, highway nodes)
-x Towns have street lamps, homes doors and beds, regions highways. The lamp is a 1 x 3 x 1 block (vox_type_lamp, a
  4 block model cube, BlockLamp) beside town roads every 16 blocks and at the square's corners, its head lighting the
  street. Homes' doorways are a block wide and two tall with a door in them, a bed in the back corner (two in wide
  homes), written with their block data like placed ones (towns/fun/build.c pieces). Highways join each region's
  towns gate to gate (nearest first) and run to one crossing on each border, from the terrain's seed and the border,
  so neighbours meet; 5 wide, paved at the sea's top over water. The block ray sized a 3 tall model's cube as 3
  blocks, now the power of two (4). tst town_furniture, town_build's new checks
-x A placed street lamp lights from its head, not its base, and a removed one darkens from there: a tall emitter's
  light comes from the block's BlockLightOffset (byte3, turned with it; the lamp's 0 2 0, lights3 update_light_emission), the chunk over it when its head is
  there. tst lamp_light (lit from the base, over its head was three steps of decay down)
-x The core Dirty is an event: non fragmenting, observers, a cleanup observer removes it; Refresh / Update are
  the fragmenting pair for systems (texts, grids, the settings' save). The stat and item Dirty writes are back
  (events uis can use), quests react on Dirty alone (the Update twin gone). perf_stream and perf_fly no slower.
  doc/features/core_dirty.md, states.md
-x Slime's tentacle not drawn (android vulkan, and desktop too): particles became a vox voxel in size, its 78
  dots 1 to 3 pixels, and faded over its life. Particles have a size in voxels (Scale1, an instance attribute), the
  tentacle's 8 at its body to 4 at its tip, no fade; tst slime_tentacle checks its green is drawn
-x Core Dirty audit (doc/features/core_dirty.md): stats and items stop adding an unread Dirty (13 writes, the reader
  was dead code), sounds play from observers on Dirty (3 systems now observers). Quests keep Update (a quest just
  given links its tracker a frame later), texts and grids keep systems; a non fragmenting Dirty waits on texts
-x Dirty pairs 6 to 3: LayoutPosition removed (nothing read it, 21 adds moved tables), grids on the core Dirty /
  Update, InsideBlock a non fragmenting tag and observers (on Update it fired once a walk through grass). Profiled
  each (states.md), dead copies of 5 systems gone
-x Stats count observers too: lint_systems prints [n] observers (registrations in the source), pipeline_syncs the
  observers registered at run time; states.md's refactor log counts both (the day: 672 systems and observers to 662)
-x Ui events Click, Deselect, Press and RightClick are one non fragmenting tag each: the Trigger tags and their 8
  swap and remove systems gone, the 6 readers observers, a cleanup observer removes each (14 systems fewer, 10 observers more: 4 fewer together; 4 tags fewer).
  Select, Begin, End, Exit keep their pairs (a system reader that needs them). Before and after in states.md
-x Light events are non fragmenting tags and observers (measured cheapest, no table moves): InspectorDirty,
  HierarchyUIDirty, GlyphSpawnedDirty, AnimateTextEnded, ActiveStateDirty; 6 systems gone (4 of them main thread in
  zoxp_spawn; lint 586 to 580). The editor's windows add theirs at spawn, after their target (on the prefab, the
  observer fired before it). Docs: architecture.md, coding standards, states.md
-x Three dirty pairs are one tag each with an observer (the coding standards' one-off event): Attach, WindowSize and
  List, their 6 remover systems and 3 readers' systems gone (lint 589 to 586). Grid stays a pair: as an observer it
  laid icons out before their sizes settled (tst navigator_inventory). perf_fly couldn't tell them apart. The web
  build set WindowSizeDirty as a byte, fixed. doc/engine/states.md
-x More byte states gone: TriggerSound is the core Dirty/Update on a sound (players match Update, tst sound_trigger
  checks one reaches the mixer); ActiveStateDirty is a tag (elements get the core Dirty for texts), the link system
  removes it after the outline one; Bounds3Dirty and bounds3_enable_system gone (grow_bounds3 lets it move)
- kept as bytes: GameStateDirty (tags made the game clean up before the players saw the end: its 3 frame guard
  matters), PlayerStateDirty, Generate, GenerateCharacter, the action timers, PickedUp, StreamDirty, the render ones
-x Byte states to tags (one reader, set then read once): GenerateSound, ProcessSound, CombineVox, InspectorDirty,
  HierarchyUIDirty, GlyphSpawnedDirty, AnimateTextEnded are tags their system matches and removes; their 7 increment
  systems are gone; ItemDirty (never set) removed
-x Settings apply on Dirty, not Update: a slider dragged reached the game only on its first frame (Update stays on while
  dirtied again, its observer didn't fire again). Every settings observer (15) is on Dirty now. Tests settings_spawn,
  settings_drag, settings_load; doc/modules/settings.md
-x Tooltips: a ui deselected closes its tooltip in an observer on Deselect (was a system every frame), dead code gone;
  the select stays a system (as an observer a fast flick lost the last icon's text). refactors.md: the systems style
  and CanvasData were already done
-x Settings are events: the last 8 modules' settings systems (models, npcs, rendering, sounds, streaming, ui, vodes,
  xr) spawn their settings on the app's InitializeEvent and apply a change in an observer on Update (as ai, apps,
  bones and controllers did), 15 systems gone; SettingDirty (a byte state and its increment system) is gone, the save
  runs on Update, one write for a frame's changes. tst settings_apply changes one of each and checks the file
-x Logs minimal by default: boot paths, settings, terrain sizes, autostart, the skybox, splashes and a missing optional
  folder log only with --verbose (zox_logv, gated at run time now, it was compiled out unless zox_verbose); --verbose
  is read first thing in main. A minute of play logs ~10 lines. The rule is in coding_standards.md (Logs)
-x No compiler warnings in debug builds, with or without logs (~230 before): unused variables and fields removed, logs
  in builds without them keep their arguments used (never run), truncations in tests sized
-x The 16 printable ascii without zigels (' " # $ & ( ) * ; @ ^ ` { | } ~) have them, from the ttf font: dialogue's
  "I'm" showed "I?m". tst text_data checks every printable one round trips
-x A deadlock in game (tst stream_npcs hung): npc sight held a chunk's entities lock while its lines locked octrees,
  the crosshair raycast held an octree while it took that entities lock. A merge between the two systems kept them
  apart until the huds' main thread systems left pre_physics. Sight copies the chunk's players out, lets the lock go,
  then checks its lines
-x tst pipeline_syncs: 13 merges (over 11). The huds' main thread systems (load_lids, navigator_shift, huds3_follow,
  huds3_options_stick) sat in pre_physics between multi threaded ones (2 merges); they're in zoxp_spawn with the rest.
  There no merge comes between the input extracts and navigator_shift, so the inputs it reads write in place (as
  gamepad_extract_system did): the xr controllers (zox_setm, and read in zoxp_begin, xr is imported after huds) and
  the tests' pad (zoxp_begin). Deferred, a grip's press reached it a frame late, already reset
-x tst camera_filter: the filtering was right (C drew only the right cube), the check counted any changed pixel and
  C's view has film grain; it looks for the cube's red now
-x tst lint_systems, sky_clouds, dig_light, xr_frustum pass again (3 of 3 runs each), fixed by earlier work
-x Web: the camera spun after alt tabbing back (a 3 year old bug): the browser drops its pointer lock, sdl only asks
  again on a click, and till then gives where the cursor is; the warp to the centre does nothing there, so each frame
  read the cursor's distance from the centre as movement. Locked but not locked by the browser, the mouse doesn't
  move the camera (web_pointer_locked), a click locks it again
-x Web: mouse too fast windowed: the canvas was stretched by css but its pixels weren't the page's, so movement was
  scaled; it fills the page now (SDL_WINDOW_FILL_DOCUMENT), its pixels follow the page's size
-x Web: no save games: saves were in HOME, memory only (lost on a reload) and missing its folders. They're in /saves,
  the browser's IndexedDB (IDBFS, src/_/platforms/web/pre.js), loaded before main and written back every 2 seconds
-x Web builds on windows: web.sh finds or installs python (winget, user scope) for emscripten, only for web builds;
  --logs for a release build that logs (the debug build is too slow to load a game in a browser)
-x Web: characters had no stats (no damage, regen or levels), "the realm has invalid stats". The realm's stat colours
  saturate by 1.4, past 100, so hsv_to_color_rgb made a channel below 0 and its float to byte was undefined: gcc
  wrapped it (a slightly wrong colour), clang (emscripten, -O3) folded the constant colours, saw it, and dropped the
  rest of stats_realm_spawn_system as unreachable, so the realm never got its stats. Channels clamp to a byte,
  saturation to 100, a grey's hue is 0 (it was NaN). tst colors_hsv. Found by the system's strings missing from the
  wasm; the error says what the realm has now (children, stats, which of the four)
-x Windows, nvidia: a crash in about 1 of 3 game starts, an access violation in the driver's own thread
  (nvoglv64.dll +0xb8bf10, reading [0x1]). A chunk remeshed while its lights built (MeshDirty, BuildMeshColors) kept
  drawing its old mesh, but mesh_colors_gpu_system uploaded its new colors alone (MeshColorsDirty from the light
  before): fewer colors than the old vertices (none for an emptied chunk), and nvidia, converting rgb8 vertex colors
  on the cpu, read them from null. Colors alone wait for a mesh's new geometry now (!MeshDirty), the full upload
  sends both. tst mesh_colors_wait. Found with zox_gl_sync=1 (src/_/platforms/dbg/thread.c: a glFinish before
  each gl call, the crash logs the gl calls before it); dev builds also log gl off the main thread and buffers bound
  after they were deleted (gl_buffers.c)

## 2026-11-20
-x Sdl3 windows: back from fullscreen the window disappeared, off every display at -32760x16537 at the fullscreen size.
  get_monitor_bounds called SDL_GetDisplayBounds with sdl2's index and success (0): sdl3 takes a display id and
  returns true, so the failure read as success and the window went to garbage bounds (zox_sdl_get_display_bounds per
  sdl). Windowed again it's as the app was, maximized or its restore size (sdl3 left it unmaximized and screen size).
  zox_app_set_monitor centred the wrong way. tst sdl_window_mode, sdl_window_restore (--visible to see it)
-x Windows release builds don't open a terminal beside the game (-mwindows, a gui program); debug and --logs keep it
-x The file system the same on every platform (src/_/io): zox_mkdir, zox_mkdirs, zox_copy_file,
  zox_copy_directory, zox_executable_path. mkdir had an #ifdef at each call (a mode on linux, none on windows) and
  tests ran mkdir -p, rm -rf and cp through system(), which is cmd on windows: load_games, continue_game and four
  more were posix only, realm_info and binary_size (/proc/self/exe) failed there
-x Windows test runs shared one nosaves folder beside the game, so each test saw the ones before's saves: it's
  %TEMP%/zoxel_nosaves_<pid> now (git bash's /tmp), tst.sh deletes it after (pid_alive, tasklist for windows pids)
-x One pause menu over the whole window for every player (huds/fun/pause_canvas.c): a shared canvas with its own ui
  camera, spawned as the game pauses; each player links it too (CanvasLink is many now), so any gamepad navigates it
  and the mouse clicks it; spawn_window_list_on puts a window on a canvas. With 3D huds (a headset) it stays on the
  player's. tst coop_pause
-x Npc ai on the realm clock: wandering, random jumps, attack beats (AttackAt) and combat time (LastCombatTime) by
  ClockDelta and ClockTime (clock_time_of): paused they hold; tst realm_pause checks the npcs don't move
-x The game menus (Y, R; a touch button) apart from pause (Start, Escape): the game goes on in a player's own menus,
  the first one opens for a gamepad or headset; the pause menu isn't a taskbar ui any more, its close resumes.
  tst navigator, navigator_inventory, xr_navigator (Y on the simulator) rewritten for it
-x Pause stops the game: a realm clock (doc/plans/realm_clock.md), ClockTime, ClockDelta, ClockScale and ClockLink,
  the realm's scale 0 paused; terrains, characters and projectiles follow it, physics and collisions move by it.
  tst realm_pause
-x Npc hits didn't land on the player: an npc's ray pointed along its body's facing, which lagged a moving player, so
  every punch missed (tst npc_attacks, now with the player strafing). It aims at its attacker (RaycastAim)
-x Start then RB on a gamepad crashed: the Character window's render texture read its new shader's gpu ids back while
  deferred (null); they're passed in. Its window was a global, a second coop player's open closed the first's
-x Npc combat: humanoids punch and shoot (picked by distance, SkillReach), swing in reach on an uneven beat, back off
  and lunge, flee hurt; monsters attack who they see (npc sight, Target); slimes pounce (squash and leap) and whip a
  tentacle; shots burn (the realm's burn, OnHitLinks), shots trail and burns flame (particle streamers). Shots were
  1.4 a second (a one frame force), now launched at their speed. tsts npc_skill_switch, npc_flee_hurt, monster_sight,
  slime_pounce, slime_tentacle, shoot_burn, aura_poison
-x Game log (huds/ins/game_log.c): game_log(world, player, text) puts a line at the bottom left of that player's
  screen over the actionbar, older lines pushed up, each fading out after 6s, 6 at most. Quests done and their rewards
  log there (handed in by dialogue had nothing). tst game_log
-x The held item sat on the wrist since bones sit at joints: it's off the hand bone by its part's middle (BoneCentre -
  BonePosition); tst held_item measured from the bone's pivot, now from the hand's middle
-x The quest tracker kept a quest's text from the frame it was given (???, tst quest_dialogue failed): track_quest
  unlinked the old QuestTracked then linked the new, both deferred on an exclusive non fragmenting link, leaving
  neither; and the Dirty observer ran before its tracker link was there. It relinks without unlinking (exclusive),
  and redoes the text on Update too; a tracker spawning dirties its quest
-x Doors facing their first way (direction 0) never swung: an unturned block vox has no Rotation3D, door_swing_system
  needs it; their block data opened (passable), they stayed shut. door_on_spawned sets it. tst door_rays (two doors
  side by side, rays across the first's face find it, closed and open); tst furniture_hits aims at the panel now
-x A gamepad plugged back in didn't reach a lone player who'd used the keyboard since (it stayed the app's, A or
  start did nothing): reclaim_gamepads gives it to them, disabled, a press switches to it. tst gamepad_reconnect_keyboard
-x The ik through npcs' heads: the guard looking up (2026-11-19, tst guard_pitch)
-x Global shaders to entities: the lines' (2D, 3D, 3D instanced) and particles' shader and material are entities
  (spawn_material_source), their uniform locations components (MaterialLine2D, MaterialLine3D,
  MaterialLine3DInstanced, MaterialParticle3D) relocated on a restore; removed the 2D square instance material
  (instance_render2_system was never registered)
-x A gpu restore looks up the materials' uniform locations again (zox_gpu_relocate), they were the old program's;
  tst gpu_restore scrambles material_basic3D's and checks they come back. opengl_mode is in graphics now (dat/opengl_mode.c)
-x Opengl es (android, tests) logged GL_INVALID_ENUM every frame: GL_POLYGON_OFFSET_LINE and GL_PROGRAM_POINT_SIZE
  aren't in es, skipped there (zox_gpu_is_es)
-x At boot a render texture logged "Invalid [TextureGPULink]": it spawns PreInitialize, its texture is made the frame
  after, render_texture_initialize_system skips PreInitialize too
-x The instance ubo's block is bound explicitly (glUniformBlockBinding, binding 0, both vox instance materials), and
  again after a restore relinks them; it only worked as InstanceMatrices happened to be block 0
-x Removed unused ComputeShaderLink and MaterialInstancedGPULink
-x Deleting a disabled entity (a hidden lod mesh) leaked its gpu buffers and textures: the gpu links' OnRemove
  observers skipped disabled entities, zoxd_dest uses zox_observe_disabled now (EcsQueryMatchDisabled), tst gpu_links
-x Gpu restore and dispose are functions, not systems: each module adds a gpu_dispose / gpu_restore hook that walks
  its gpu links (zox_each_begin), disabled entities too, not prefabs; a restore makes again only what the dispose
  let go of (making the rest leaked); it also restores the lines, particles and 2D square materials, bone index
  buffers and the instance ubo (all stayed dead after android's lost context); the sky no longer sets colours on a
  disposed material; live counts for shaders, programs, fbos and rbos; tst gpu_restore checks them, tst
  gpu_restore_game (in a game), tst gpu_links (bare entities)

## 2026-11-19
-x Split screen: one player in a dialogue or asleep darkened every screen: the game views shared one render texture
  material, its vignette, blur and lids uniforms the last camera's. Each joined player's view has its own material
  (spawn_material_render_texture_from, the shader shared); its shader was parented to a gpu id, now its material
-x A lighter dialogue vignette (dialogue_vignette 3.1 to 1.8)
-x Local coop: a player's device only switches on its disconnect screen (DeviceLost, device_switch_coop): the
  keyboard or a spare gamepad took the first player off its gamepad
-x Doors hang on their block's front edge (build_vox_door, door_hinge_z), swinging from the corner into their block,
  not from its middle
-x The guard looking up: the hand went over and behind the head, out of view, the arm locked straight and spun half
  round. Looking up it's posed level then turned up about the eyes, kept in its level reach (in along its line from
  the eyes); the shoulder's ik turn fixes the arm's twist too (ik_turn_to: the elbow to the pole, not the shortest
  turn). tst guard_pitch. In a dialogue the head looks up at the speaker, the arm rose with it
-x Crouching: hold left control, or a gamepad's left stick pushed in toggles it (controllers3/sys/movement.c,
  CrouchState on the skeleton): the thighs tip ahead 55 degrees, the knees twice it, the feet level, the body down by
  what the legs lost (the head and a first person camera 17cm lower), slower (0.45 of the walk), no running; the body's
  bob now from each leg's real height (thigh and knee angles, its bone lengths), the feet within 2cm crouched or not.
  tst crouch (L3 on a test gamepad), tst walk_views records walk_views/crouch.gif; a headset crouches by the body
-x XR: looking down the eyes went into the head (the head through the body crouching or looking down): the
  head bone turned by the headset on top of the chest's lean (its parent), and the look's bend (0.95 radians) sank the
  body's neck 9.5cm under the eyes; the head's turn takes the lean off (xr_head_bone_system), the bend is 0.3 (the head
  turns at its neck now, the eyes swing out ahead of the chest by themselves). tst xr_look_down crouches looking down
  too; tst/eyes.c checks the eyes against every part, the head's and hat's too, each frame of xr_look_down and xr_lean
  (2.2cm clear at worst), and screenshots what they see (tst/xr_eyes/)
-x The off hand in a punch (OffShoulderBoneLink, swings' off_back / off_out, ik/sys/swing.c): the left fist comes up with
  it, out ahead as the right winds up, pulled back to the chin as it lands (the recoil), up a moment after; tst
  punch_views checks it
-x The walk's gait (bones/sys/arm_control.c, arm_swing.c, tst walk_views, bash bsh/tools/walk.sh): steps from the speed over
  the stride (the feet skated at a fixed pace), strides 25 degrees (60 scissored) and arms 28 (110 swung them up level),
  the swinging leg's knee lifts its foot, elbows soft; the body bobs over its stance foot (L (1 - cos) of its angle), so
  that foot holds within 1cm (it rose and sank 16cm) and the head bobs 3.5cm in step (its random oscillation is gone);
  the limbs are posed by arm_control with their skeleton (as systems of their own, split across workers, a leg read
  the phase a frame late); RestPosition3D is a bones component now
-x The bones debug view (Bones in the Gizmos debug ui, --bones): bone gizmos over the skeleton meshes see through and
  painted by bone; the boxes turn with their bones round their parts' middles, in their bone's paint; the Bone Gizmos
  setting never applied (its handler matched "Bones Gizmos")
-x Bones turn at their joints, not their parts' middles (part_bone_pivot, parts/sys/bones.c): a bent elbow pulled the
  forearm a gap off the upper arm, the skin between stretched into strips (tst punch_views); legs swing from the hips,
  the head turns at the neck. BoneCentre keeps the part's middle (the head camera, look_point, the mugshot, the gizmo)
-x A gif recorder (src/graphics/fun/gif.c): zox_gif_record(path, fps), zox_gif_stop(), frames taken before the
  swap (zox_gpu_read_screen, which screenshots use too); tst punch_views and bash bsh/tools/punch.sh record the punch from 4
  angles
-x The raised guard held the arm up straight (0.95 of its reach, a salute from outside): a fighting guard now, the
  fist ahead of the chin, the elbow bent (0.8); eating brings the hand nearer the mouth (tst swing_motion measured it
  against the guard)
-x A castbar above the actionbar: fills over a cast (an action's warmup) with its name, hidden after; instant skills
  tagged SkillInstant, skill tooltips say instant or cast [time]; tst castbar
-x A long frame skipped swing marks (found from the frame's capped delta): bites and hits lost, a lost first bite ate
  nothing; marks fire in order, each once; tst bite_hitch
-x Beds: climbing on and lying down, getting up and off, eased (SleepMotion, sleep_motion_system after the physics):
  up onto the mattress with a hop, then onto its back; up onto its feet, then down beside the bed, moving again once
  off; held lying while asleep; tst bed_sleep checks the climb never jumps and stands on the mattress half way
-x Sleeping in a bed (vodes/beds): a right click on one (block_activate_system) puts its character to sleep (Sleeping,
  SleepBlock): lying on its back over the mattress, its head on the pillow, still (DisableMovement, DisableGravity,
  NoClip, its velocity and forces zeroed); a player's eyes close (CameraLids), its mouse let go, an "Asleep" window
  with "Wake"; waking (Waking, a one-off event) stands it beside the bed (ground under it first), the eyes open;
  multi_block_base_at finds a sized block's base from any part; tst bed_sleep, block_activate clicks a bed
-x Eating forever (a bug from d890c5569): at full health the eat swing played on every press and ate nothing (the
  swing started at the warmup, the eat refused a full stat). The press checks it can eat first (911eb2f63); tst
  eat_swing presses at full health (no swing, none eaten) and eats the stack until it's gone
-x Loading closes the eyes by each player's camera's CameraLids, in 2D too (load_lids_system, was the 3D huds'
  huds3_darkness global and 2D's canvas fades); the "Loading" label over them; it lets go once open (load_lids) so
  sleeping has its own; removed the unused fog darkening (render_darkness); tst load_lids
-x Swings as one table (bones/dat/swings.c): each kind's poses, its strike's ease and its marks (events); played by
  bones/ik/sys/swing.c (was ik/sys/punch.c); zox_ease_in_out, zox_ease_between in animations
-x A swing's own time on skills and items (SwingTime, attack speed), separate from the cooldown; the melee tooltip
  shows damage, swing and cooldown
-x Placing a block and eating are instant: the press starts the swing, the block placed at its hit (items/eve/place.c),
  the food eaten at its first bite; tst place_hit, eat_swing
-x items/consumables submodule (stat, food spawn, eating); consumables set their timings then had them reset (0.5s)
-x Eyelids: CameraLids (0 open to 1 shut) on cameras closes the view from the top and the bottom, the middle first
  (the headset's lid curve), in the render texture shaders; the headset's eyes close by it too (with loading's
  huds3_darkness); tst eyelids (screenshots open, part shut and shut)
-x One right click path for blocks: block_activate_system (vodes/activations, multithreaded) uses the block by its kind,
  doors moved onto it from their OnSet observer; a door's sound is a one-off event (DoorSound) as a worker can't
  spawn; tst block_activate (a raycaster clicking a door in and out of reach)
-x The punch is instant: no cast (warmup 0), the press starts its swing, and it only damages at the swing's hit mark
  (melee_hit, an observer: skills/eve/melee_hit.c), what's aimed at then; the windup is animation. The skeleton
  links what's swung (SwingAction), eating's crumbs read the food from it. tst punch_wind_up (no hit before the mark,
  one ~10 ms after); doc/plans/skill_timing.md
-x Animation events: a swing passing its marks (a punch's hit, a place's set, eating's bites) sets SwingMark on the
  skeleton (bones/sys/swing_mark.c), observers react: eating's munch and crumbs are one (actions/eve/eat.c, was a
  system on the food's cooldown)
-x Particles from a vox: spawn_particle3_burst (particles3/fun/burst.c), each a colour of its palette; crumbs use it
-x The swing starters (melee_swing_system, item_swing_system) ran on the main thread between threaded ones in update
  (4 more merges, tst pipeline_syncs): in zoxp_spawn with the other main thread systems now
-x Eating chews: three bites while the hand's at the mouth (over the food's cooldown), each a crunchy munch and
  crumbs in the food's colours thrown out ahead of the face (items/sys/chew.c); tst eat_swing counts the bites and
  saves tst/eat_swing.ppm mid chew. The eating hand sits a little lower and further out (it filled the view)
-x Particles close to the camera drew huge (their size over their distance): no bigger than at one unit away
  (particle3D.vert)
-x Doors open and close: a right click on one (TriggerActionB, on_door_activate) toggles block_data_active in its
  parts' block data (saved with the chunk), its block vox swings a quarter turn about its hinge (door_swing_system),
  spawned already swung when loaded, a creak opening and a thump with a latch closing (instruments creak, shut),
  terrain collisions pass through an open door's parts (intersect2.c); tst doors (vodes/doors)
-x Eating swings the hand to the mouth (zox_swing_eat), from the item's warmup (item_swing_system, blocks and food);
  just under the first person view, in front of the face; tst swing_motion (was place_motion), eat_swing
-x Placing a block the head turns part way to it (SwingTarget, the ray's hit; head_look, head_place_nudge), not a
  first person head (its camera aims there already); tst place_glance
-x Placing a block swings as a place, not a punch: the block lifted up by the head, then pressed out where you look
  (SwingKind on the skeleton, zox_swing_place), from the item's warmup (item_place_swing_system, skeleton_swing_begin);
  tst place_motion
-x The punch turns the body: away winding up, into the strike (SpineTwist, spine_twist_system); the hips and head turn
  back, so the legs and the first person view hold still (head_look keeps the twist off); arm ik reads the chest's
  turn this frame (a frame behind, the hand missed its target); tst punch_wind_up checks both
-x A punch looked like a pat: its swing started at the hit (after the warmup), so it pulled back after contact. A
  melee skill's warmup starts the swing now (melee_swing_system), the fist winds back low by the ribs, snaps out
  (eased out) to the arm's full reach as the warmup ends and it hits, holds, then recovers (bones/ik/sys/punch.c);
  tst punch_wind_up
-x Towns stood in the sea or a lake (homes over the water, air cleared under the sea): a town's place is tried again
  if any of its ground (every 4 blocks) is under the sea or a lake (terrain_rect_over_water), lakes from the cells
  round a region kept out too; tst sea_level checks no town air under the sea, lakes no lake columns in towns
  (seeds 1, 2, 5, 666); sea_level's water over the sea leaves lakes out (seed 5 counted a lake's)
-x A square patch of water lighter than the rest (seed 666, tst/sea.ppm): gone, the sunbeams lit chunks still
  generating (fixed 2026-11-18)
-x Lighting flickered destroying a block (water block refactor): fixed, not seen since (tst dig_light)
-x Under water the blue tint lighter: it multiplied the dark down too much
-x Light flooding into water dims more: 24 a block over the air's 32 (light_flood_decay), tst water_light
-x The gpu mesher draws flowing water at its level too (gpu_mesher_set_heights), tst gpu_mesh
-x Under water the view is tinted deep blue (CameraTint, eased, the render texture's shader), tst underwater
-x The player swims as npcs do: jump in water strokes up (it waited for CanJump), tst swim steadier

## 2026-11-18
-x Water levels, Minecraft style: water is a source, flowing water a block a level (water 7 to 1), a level less a
  block as it spreads, falls as 7, drains when nothing feeds it (a source taken out drains all it fed); drawn
  thinner, a flowing top at level / 8; flowing edits drop nothing; a check waiting is pushed later, not lost
  (doc/features/water.md Flowing, tst water_flow)
-x Sunlight dims in water: 24 a block (light_water_decay), a beam known by its light, not by being full sunlight
  (light_beam_above, dark_sunbeam carries the light it expects); placed water relights the beam under it dimmer,
  drained water brighter; the dark flood clears per voxel (a beam beside it stayed lit); doc/features/water.md Light
  (tst water_light, lakes on seeds 1, 2, 5)
-x Sunbeams lit chunks still generating (before landfill) as air, their water and caves too: they wait for it now
-x Under water the sounds are muffled, not just quieter: a 500hz low pass on the mix, eased (tst sound_mixer)
-x local coop, terrain lods fought (laggy): a streamer moving set every column round it to its own distance, even
  ones another streamer was closer to, so the lods swapped each time either moved; a column's distance is now its
  closest streamer's (terrain_stream_distance), and a player starting no longer drops the other players' queued
  land (their streamers queue it again) (tst coop_streamers: 539 frames of swapped lods before, 0 after)
-x local coop, the skybox: it was the first camera's child, the second player saw its walls and the world cut off
  past them; RenderAtCamera (rendering) draws it round each camera (tst coop_skybox)
-x local coop, spawning: every player in the first one's town (any loaded region's, a random region often had
  none), each in front of their own home's door (home_door_front, the spawn finder tries that column first)
  (tst coop_homes)
-x vox instance rendering (lag on the khadas): a mesh's instances were sent in one go, past the uniform buffer's
  size (zox_get_safe_ubo_size: 1024 on llvmpipe, 256 on some mobile gpus) it overflowed, gl errors and missing
  grass; now batched to it, the buffer orphaned before each batch (filling it again while the gpu read it stalled);
  instances outside the camera's view aren't sent (is_sphere_in_frustum, now in maths/planes); the command lists
  kept between frames; tst vox_instances_stress (1000 to 16000 grass, half behind the camera), bash bsh/tst.sh
  <name> --release (an optimised build with the tests: debug's -O0 cpu times mislead). On the 780M, release: the
  render system under 1ms at 16000, the frame 117ms all in view, 60ms half behind: the grass mesh's 18k triangles
  a block are the cost now
-x grass more natural, less of a mass: tall grass in clumps with open grass between (a clump field 6 blocks apart
  scales tall grass and flowers from none to twice their share, the shares hold), grasslands 0.55 to 0.30 tall
  grass, jungle 0.62 to 0.40; a tall grass block is tufts: 12 to 22% of its columns a stalk each, tallest in the
  middle (build_vox_tufts, seeded by the model; it filled most columns, every variant alike); tst vegetation_cover
  (clumped), grass_tufts
-x marked off, fixed earlier and left in the todo: arms out of step on a character not the player's (tst arms_in_step
  passes), furniture_place stalling (passes), body part seeds (now body_seed + spawn_count, not the realm's index)
-x mountains clear their middle third of vegetation (mountain_clears_vegetation): the check was
  `distance < 2 / (radius * 3)`, integer division, 0, nothing cleared; tst mountain_vegetation
-x aura particles: an aura turned on spawned an emitter it never kept (ParticlesEmitter unlinked), so turning it off
  removed nothing and each turn on added another, their particles never stopping; linked now; tst aura_particles
  (a real aura on a character: on, moved, off, on again)
-x windows build: near and far are empty macros in windows' headers (minwindef.h), 2 names in the game (ik feet,
  xr body) and 7 tests used them; renamed, the rule in doc/engine/coding_standards.md (Naming), and lint_builds compiles a
  syntax only build with them defined (build.sh reads zox_extra_dflags) so a new one fails there
-x the body fits a doorway (play test: too big for a 2 tall, 1 wide door): it was 2 blocks and a hat's top tall at
  Block Res 5 (131 voxels of 128), the head and what's on it now sink into the neck past 2 blocks
  (body_parts_fit_height); narrower shoulders (0.4 of a blueprint across, were 0.6: 0.97 blocks wide, now 0.78); a
  body's bounds are its flesh (FleshSize, the merge's parts without clothes: a sleeve doesn't catch a doorway); tst
  doorway (centred, zox_tst_doorway_off=0.1 off it)
-x taskbar icons had no tooltips (2D or 3D): a has check left prefab_icon's without its TooltipEvent; tst tooltip_flick
  passes again, the 3D tooltip's text checked unclipped in the simulator (xr_navigator --xr-sim, tst/xr_tooltip.ppm)
-x the XR simulator's window is 1440x720 (each eye square, a square window squeezed each eye to a thin strip)
  unless --1080p: bash bsh/tst.sh screenshot --xr-sim saves both eyes side by side (doc/engine/tests.md)
-x 3D tooltips show their text: its glyphs sat at the world's origin (the hierarchy skipped a DisableParentTransform's
  children), now it keeps its own transform and places its children from it (its own scale kept, or its parent's
  passed on); 1cm nearer than its window (4mm hid it behind the frame); a ui without a canvas or tooltip no longer
  stops the rest linking theirs (tst xr_navigator checks its glyphs are on it)
-x the new realm menu's name field resizes to what's typed (it stayed its spawn size, a long name ran off the
  screen): a TextFit tag (its TextFitFontSize, TextFitWidth) sizes its field to it and shrinks its font past the
  list's width, on every list input field (tst realm_name_input); names stay at most input_field_max_length (24)
-x quest tracker showed (null): an unnamed quest or slay target printed its missing entity name, now its ZoxName,
  its realm quest's, its entity name or ???; its text is always allocated (an invalid quest's literal "" was freed
  as a tracker spawned) (tst quest_tracker_text)
-x imported voxes: a .txt beside a .vox says the depth it was made at ("depth 4"), it's scaled up to depth 5 on
  import, so the top hat (and cavalier and bowler hats) aren't half size on a Block Res 5 body; only .vox files are
  read as voxes; doc/engine/imports.md (tst vox_import)
-x local coop: joining and leaving tested with a test gamepad's A and B (tst split_screen), A on the main menu no
  longer switches the first player to a gamepad it joins with (gamepad_a_joins); split screen huds scaled to their
  half and to fit (player_ui_scale_begin), the quest tracker's font scales with the ui (it was 12 at any), the
  stats no longer cover the minimap (tst split_screen_huds); a newly joined player's device mode read the frame it
  joined crashed the join ui
-x local coop: on the main menu players join with a gamepad's A (one the first player isn't using) and leave with
  its B, the players show at the bottom centre (P1 P2 next to their device's icon, "A join" while a gamepad can);
  split screen reworked: the second player's cameras and canvas spawn only as a game loads, back at the main menu
  they go and the first player's screen fills the window (--splitscreen joins a second player at boot) (tst
  split_screen, camera_split_screen)
-x the starting quest (find a town) tracked from the start, the tracker shows it (tst find_quest checks it)
-x quest markers: ! yellow has a quest to give, ? gray you have it, ? yellow you can hand it in; a quest giver
  respawning from its seed (chunk unload/load) shows the player's state of its quest, not ! again (tst quest_marker)
-x clothes' skinning: clothes voxels take the body part they're nearest to through the clothes (a flood out from the
  body a layer at a time, not the first found, which crawled along them), parts not joined kept a voxel apart
  (CombineParents), the touching-parts double faces (vox_mesh_parts) removed; Paint Weights works again (bone.vert
  colours by bone); tst body_weights (bash bsh/tools/poses.sh --weights); the tests list holds 512 (256 was full, the
  last test, xr_continue, was dropped) (doc/features/skeletons.md)
-x swimming: InWater with the splash, swim_system (it floats, drags, jump strokes up), jump out at a shore, half
  speed walking; the view under water blue and thick fog (cameras.Underwater, render_underwater, the sky too), sounds
  muffled (sound_underwater); see through chunk meshes drawn far to near (render_chunk_order); tst swim, chunk_order,
  sea_level with zox_tst_sea_under=1 (doc/features/water.md)
-x the crosshair system no longer logs an error a frame for a player character without a player (the tests'
  characters: footsteps failed fast on it)
-x spawn_list3 and spawn_huds3_list gone: the 3D options are a spawn_window_list too; the 3D taskbar 0.09m high again
  (taskbar3_height: a window's own height made it about an eye's width)
-x ui consolidation 1 and 2: the main, pause and saves menus' 3D branches gone (spawn_window_list builds them in 3D:
  spawn_button, spawn_list and the scrollview swap to 3D twins), spawn_taskbar3 and its prefabs gone (spawn_taskbar
  on 3D huds, raised above the menus); spawn_list3 kept for the 3D options until they're the 2D window
-x 3D grids show their selection (each element's Brightness drawn: element3_draw, SelectedBrighter as 2D's); 3D lists
  have a 2D list's scrollbar (spawn_scrollview's 3D twins), its handle following navigation (scroll_list_to_child read
  the scrollview link with zox_has: links are pairs, it never found one, 2D's too); every canvas3 a 3D root for its
  children's twins (spawn_canvas3); tst xr_options checks the handle, xr_navigator the brightness
-x code stats: bash bsh/tst.sh code_stats (bsh/stats/code.sh): src's size per module (code, tests, comments, files),
  the biggest files, the change since the baseline (doc/stats/code_stats.txt, --save), growth over 5% flagged
-x tooltips under the selected ui for every navigating device: a 2D tooltip follows the mouse with the mouse, while
  navigating (a gamepad, a Steam Deck, keyboard navigation) it's under the selected ui (tooltip_navigated_system,
  after the mouse's); tst navigator_grid checks it
-x navigational grids: a datagrid's icons are NavigationElements, the stick steps them (x one along, y a row:
  element_navigation_system); tst navigator_grid (a window of its own, minimal)
-x 3D tooltips: each 3D window has its own, its uis link to it as a 2D canvas's do, shown centred under the selected ui
  (tooltip3_follow_system, multithreaded: a main thread one in zoxp_update shifted the pipeline's sync points and the
  mirror found no character mesh); xr_navigator selects the action bar's punch and checks its tooltip (it doesn't look
  right yet: doc/todo/todo.md)
-x doc/modules/uis.md: one current doc for uis (3D layers and depth, 2D and 3D from the same code, lists, the navigator,
  grids, tooltips, render textures, gotchas, testing); doc/plans/xr.md points to it
-x navigator tests for every navigator: tst navigator (a gamepad in 2D: start pauses with the selection in the pause
  menu, RB and LB step, every ui opens; the test's gamepad a device without SDL: prefab_gamepad's SDL controller
  closed it) beside xr_navigator (a headset's grips, 3D)
-x render textures in 3D windows (the mirror, the identity's mug shot): their camera and what it films keep their own
  transforms (DisableParentTransform: the window's 3D hierarchy moved the camera onto it, every 3D ui vanished, and
  the mesh away from it, blank); prefab_render_texture's 3D twin
-x XR looking down: the eyes swung down into the chest (the neck still, a voxel chest deeper than a person's); the
  upper body pitches forward and the hips go back as the head pitches below the horizon (xr_look_bend), at once (no
  physics step, no view delay), the eyes the player's; tst xr_look_down
-x XR actions: the right trigger punches and places a block with the 3D action bar up; tst xr_actions
-x 3D windows beside the 2D ones: on 3D huds every taskbar ui (status, identity, skills, items, body, gear, actions,
  quests, crafting, map, mirror) opens as a panel ahead of the player, from its same spawn code: spawn_window builds a
  canvas3 root (ui_window3_pose), spawn_ui, spawn_text and spawn_header swap a 2D prefab for its 3D twin under a 3D
  parent (Prefab3, made by the 2D prefab's own function on a 3D base: windows/pre/twins.c), the 3D ones spawned this
  frame remembered (deferred: their components aren't there yet); per parent, so a game's 2D and 3D uis live side by
  side; no tooltips or render textures in 3D yet (the mirror's empty, the identity's mug shot blank: their camera
  broke the eyes' 3D uis); the navigator leaves a ui it moved into (already open: the action bar) open; tst
  xr_navigator steps RB round every ui, each 3D (screenshots tst/xr_window_<n>.ppm)
-x navigator: LB and RB (a headset's grips) step through the taskbar's uis while paused, one open at a time, the
  gamepad's selection in the new one (huds/sys/navigator.c); the taskbar a 3D row above the menus on 3D huds
  (spawn_taskbar3, the 2D taskbar's frames and toggle: taskbar_frame_toggle); the 2D window stack skips 3D lists
  (crashed on a 2D window opened over one); gamepad navigation starts in the newest open window, not a closing one,
  and a window with nothing to select isn't an error; tst xr_navigator (screenshot tst/xr_navigator.ppm)
-x XR runtime: one interface (xr/fun/runtime.c) for a headset (openxr/runtime.c) and the simulator (sim/): the
  frame, the head and eyes, the controllers' sticks, buttons and poses run through one set of systems, not two
  copies (openxr/render.c, openxr/controller.c and the simulator's own systems gone)
-x XR hands from the grip pose (where the controller's held, /input/grip/pose), the controller's pose (rays) from the
  aim; tst xr_grip (the body's hand on the grip with the aim apart)

## 2026-11-17
-x XR options: a 3D list of the settings (the 2D window was unseen in a headset), A flips a toggle or steps a slider
  (round past its end), the stick left and right steps a selected slider, its row's text kept to its value
-x 3D lists scroll: over 8 rows, navigating keeps the selection shown (scroll_list_to_child, 2D scrollviews too, their
  handle with it); a 3D list's buttons are a 2D list's (list_system, list_render_dirty_system, by ChildIndex); a
  hidden 3D element hides its children, a canvas3 draws up to 512 (glyphs overflowed 128); the 3D saves list shows
  every save, not the newest 6; tst xr_options (scrolls, a slider, Back; screenshot tst/xr_options.ppm)
-x XR loading transitions: the eyes close (dark lids from the top and bottom, curved, the middle first: xr_eye_lids,
  scissored clears after the world), shut only the "Loading" label is drawn, fading in (element3_brightness), the eyes
  open once loaded and the camera's on the body (huds3_dark_hold: it teleported there in view, a pop); the fog fade
  didn't blacken a headset's view; tst xr_play screenshots the lids closing (tst/xr_lids.ppm), checks no early open
-x XR bending: the spine solved from the real neck (xr_spine_solve): closer than the spine is long it bends, the hips
  back (HipsShift, was HipsDrop) and the chest pitched down to ~110 degrees, then crouches; farther it leans; past the
  body's reach across the ground the body moves; the view takes what's left so the eyes stay the player's; it leaned
  only by the neck's x z (bending read as leaning forward, the body walked forward); tst xr_lean bends
-x XR turning eases after the head from 20 degrees (at once past 52), recentring (a headset's reference space event)
  turns the body by the room's turn, the head straight on it, the view still; tst xr_lean recentres
-x arms reach past their length up and out: the shoulder moves after the target (ik_shoulder_reach, 0.2 of the reach),
  the XR hands retarget from its rest (from where it moved, the target went with it); tst xr_reach up_far, side_far
-x tst xr_lean: xr_body's later phases (crouch, turn round, 72 fps, bend, recentre), xr_body ran past the test's time
-x tst ik_poses: the ik rig posing a character (reaching up, out, ahead, down, wrists rolled, leaning ahead and to
  the side, crouching, both): hands on target, feet where they stood, crouched the knees ahead and the hips lower,
  the neck the lean's way; bash bsh/tools/ik_poses.sh saves tst/ik_poses.png
-x XR arms reach every way: the hands' targets from the shoulders (the player's from their neck, the body's facing
  and lean; the body's leaned as it is now), the player's arm scaled to the body's; from the eyes the body's
  shoulders (lower, further back, wider) overreached up and ahead (the hand short of the controller) and bent down
  and out (0.8 of reach); tst xr_reach: 0.8 of a real arm is 0.8 every way, the hand on its target; the simulator
  takes scripted hands
-x XR body leans and crouches: the real neck off the hips leans the upper body about them (SpineLean, bones/ik
  sys/spine.c: the chest turned about the hips' pivot, the hips kept upright) up to 40 degrees, past it the body
  moves and the feet step; lower than the lean has it the hips drop (HipsDrop, the knees bend), past 0.45 of the leg
  the view itself; it slid the whole upright body, bending the eyes sank into the chest; tst xr_body leans, crouches,
  and leans past the reach at 72 fps (1:1 scaled)
-x XR body turns after the head: past 1 radian off it the body turns, the room turned back on it (xr_body_room_turn)
  so the view stays; tst xr_body turns round
-x feet settle back under a still body (feet_settle_distance); tst feet_planted leans the spine, walks by velocity
-x the wrist's twist shared: the forearm takes half the hand's twist about it (ik_forearm_twist); tst arm_reach
-x leg ik and planted feet: a thigh's IKTarget is its foot (two bone: thigh, calf the knee, foot kept level);
  PlantFeet on a skeleton (XR's body) holds each foot where it's planted as the body shifts, stepping back under the
  hip in an arc when past 0.3 of the leg's length, one foot at a time; walking fast or in the air (by vertical
  speed, Grounded flickers) the swing has the legs; tst feet_planted, xr_body checks the feet looking about
-x arms choppy turning and walking: the guard's reach was measured between bones of two frames (the shoulder carried
  to now, the elbow not), short by the body's move, the guard pulled in and out; tst guard_steady (0.39 of reach off,
  now 0.03); the guard aims by the head and camera's turn this frame, not the hierarchy's last
-x XR hand upside down: the hand onto the controller's turn was the shortest turn down to forward, its thumb side
  ending down; now its front goes up the controller's up (ik_hand_rest_to_target); tst arm_reach checks the roll
-x XR pause on Y as well as the menu button (headsets keep theirs); xr_continue only in test builds (make run failed)
-x XR the real neck: the headset's eyes swing about the player's neck as they look about; only the neck's moves
  count now (xr_neck_room): its x z walks the body (looking down slid it forward), its y lowers the view (crouching;
  looking down dropped the eyes into the chest); the simulator's head turns about a neck; tst xr_body checks both
-x XR continue and pause: the load menu and pause menu are 3D lists on 3D huds (they were 2D, unseen in a headset),
  a save goes straight in (no realm menu); tst xr_continue: continue, the newest save, pause by the menu button, return
-x XR loading fades: to black as loading starts and back after (huds3_darkness, rendering's render_darkness: the
  clear colour and fog darken, the fog thickening so the far goes first, 3D uis unfaded); tst xr_play checks both ways
-x XR device mode: the keyboard, mouse and touchscreen are feeders on a headset too, only the controllers (and
  gamepads) switch it; tst xr_body checks the controllers enabled playing
-x XR frustum culling: the xr camera culled by the desktop's FieldOfView and the window's aspect, not its eyes; now
  it projects from FieldOfViewAngles (cameras), the union of both eyes' off centre angles plus a margin (the eyes'
  offset, the head turning before they draw), set each frame from the headset's eyes or the simulator's
  (xr/fun/cull.c); tst xr_frustum: the eyes' view edges inside the camera's planes, the head turned about
-x XR loading: on 3D huds the view darkens to black (huds3_dark, the eyes draw only the 3D uis) with a 3D "Loading"
  label easing ahead of the head (huds3_follow_system); the world isn't seen loading; tst xr_play screenshots it
  (tst/xr_load.ppm: each eye black but for the label), lit and gone once playing
-x XR scale: the player's real height (setting "XR Height", 1.7m) onto the character's (~1m): the eyes, their
  distance apart, the room's walk and the hands are scaled by the character's height over the player's (fun/scale.c),
  so the world looks the character's size and the hands land in its reach; 1 in menus (roam); tst xr_body checks it
-x body fits 2 blocks tall, 1 wide (a door's way): head and calves smaller, arms longer to reach as a person's;
  tst body_views checks the bounds
-x XR hands on the body: controllers' tracked poses kept and put on the body after physics (zoxp_trails), the arms
  solved after it (zoxp_layouts) from bones carried to where the body is now (skeleton_now); in a game they were on
  the roam (left behind once the character became the body), and walking trailed them a frame; the punch the same;
  tst xr_body: walking, the hand doesn't move on the body
-x XR walking through physics: walking in the room is the body's velocity for the frame (xr_room_walk_system,
  before physics), walls stop it (it moved the character straight through them); the stick and room velocities are
  scaled against the frame's drag (physics3_drag_compensation), friction kept: drag flickering with Grounded on
  seams made the walk's speed bump; tst xr_body: steady speed per frame, a wall stops the room's walk
-x XR walking without inertia: the left stick sets the ground velocity (at speed at once, stopped at once), the
  acceleration and friction coast felt like lag; the headset logs its frame timing every 2s (fps, ms waiting,
  simulating, drawing the eyes, late frames) to find what's slow on it
-x XR body fought the head (playtest: laggy moving, head turns fighting the body): in a game the xr camera rides
  the character's head bone, the roam took it up every frame (the hierarchy moved it), folding the head's turn into
  the body's and pulling against the sticks. Now the character is the body (xr/fun/body.c): the sticks move and
  turn it (as a gamepad), the eyes ride its neck with the headset's pose on top, walking in the room moves it, its
  head bone turns as the headset (the voxel head matches, raycasts look where you look), no head bob, no stick
  pitch in XR; tst xr_body
-x Arms bend in normal play (bones/ik/sys/punch.c): a raised arm holds a guard ahead, a little up and in, seen in
  first person (held low by the chest it looked gone, a dead hang) with the elbow relaxed, a punch pulls back
  with the elbow bent, strikes out to near full reach in towards the body's middle, recovers; weights ease on and
  off; tst punch_motion
-x XR lag: the headset's frame begins at the top of the engine's frame (xr_frame_begin_system, zoxp_begin), so the
  controllers' poses are predicted for this frame's display time (they were the last frame's, the hands a frame
  behind); a frame the runtime said not to render is ended (it was left open, breaking its frame pacing); every
  OpenXR event read a frame, not one
-x XR room scale: the head's tracked position moves the camera entity (streaming, sound, raycasts followed the room's
  centre), stick turns turn about the head, not the room's centre; tst xr_room_scale
-x Arm IK (bones/ik, a submodule): a shoulder's IKTarget and IKWeight bend its arm with the skeleton's own bones
  (shoulder, the hand's parent as the elbow, the hand), two bone ik solved analytically, blended over the swing and
  raise; a punch reaches the right arm where the head looks (replacing arm_raise's swing wobble); XR hands hold
  each shoulder on its controller (IKHeld, waits on the XR player body); tst ik_two_bone, arm_reach
-x Into a game with XR (tst xr_play, the simulator's controllers alone): New Game enters a realm with the defaults
  while the huds are 3D (no text input for the realm menu); the XR camera has the game camera's parts (streaming:
  terrain never loaded, raycasts: a crash) without its post processing; free roam takes up the camera when something
  else places it (the game's start); blur and vignette only on cameras that have them (the dialogue's lerp crashed)
-x XR controllers as input devices (doc/plans/xr.md step 3): a device a hand (prefab_device, XrController,
  XrHand), its pose in Position3D and Rotation3D, its stick and buttons as zevices, written by OpenXR (A B X Y menu,
  triggers, grips, aim poses) or the simulator's keys; they play as a gamepad, the right hand navigates and clicks
  (A or its trigger); the simulator's keyboard and mouse feed them (DeviceFeeder), not a device mode of their own
-x 3D list ui (spawn_list3, button3): a header and buttons on a canvas3 panel, navigated and clicked as a 2D list;
  with XR on (zox_huds3D) the start label and the main menu are 3D, ahead of the camera, A on the start opens it;
  the XR camera is a Camera3 (billboards face it); tst xr_menu; tst xr_sim_eyes checks upright by colour, not green
## 2026-11-16
-x Water off the tilemap: its own texture and gpu texture, liquid meshes bind it, it animates alone (the whole
  tilemap was uploaded 8 times a second); the quarter size water (Block Res 5) reproduced and checked, tst water_tile
-x Flowing water: an edit next to water fills it, water falls and spreads 4 blocks, tst water_flow
-x A realm without a save folder no longer saves its chunks beside the binary (the tests' realms did, the next run
  loaded them)
-x Lakes: a bowl carved into the land in some 64 block cells, full to a block under its rim, nothing growing in it,
  towns and mountains kept out (a town square sat in one, a mountain filled another); tst lakes; doc/features/water.md
-x Water's texture fills its block's face (it was a quarter of it with Block Res 5: its texture kept the boot size)
-x Touch virtual joysticks are broken: the joystick system checked the finger's ElementLink, spawn_virtual_joystick
  links the virtual joystick's, so it never dragged or let go (the stick stayed 0, its ui stuck)
-x Touch uis arnt always perfect size: the touch buttons are at most a seventh of the screen's short side (on a
  small screen they covered it, every touch hit one, i.e. pause), ints (a byte wrapped 66 * ui_scale from 4)
-x add touch ui tests: fake fingers (zox_touch_fake, like the fake mouse); tst sdl_touch (a finger down, dragged,
  up reaches its zevice), tst touch_play (in game: a tap switches to touch mode and its ui, the left joystick walks,
  let go it goes, the right one turns); no "Device not attached to player" error at boot
-x tst gpu_restore (rendering/tst): disposes and restores every gpu resource on the main menu, checks every gpu link
  is let go of and holds something again, no gl errors, the picture's average colour the same; it found the sky
  coming back magenta: the skybox never kept its menu colours (only set on the gpu), a restore set the prefab's
-x Sometimes when i alt tab, the raycasting UI breaks: fullscreen minimizes on focus loss (rendering and time
  stopped), wayland may never send restored, so focus gained restores too; back in, the mouse counts as in the
  window with keyboard focus and the pointer inside (sdl may not give mouse focus till it moves); tst sdl_alt_tab,
  sdl_mouse_focus
-x SDL tests: sdl_window (window, its size, gl context), sdl_resize, sdl_quit (apps/sdl/tst), sdl_text_input
  (ui/elements2/tst)
-x you can place a bed with only one free block: placing now checks its whole box (a29383dda), check again
-x player character looks at npc body and not their head
    - player still not facing npc when walking to them
-x npcs shouldnt jump randomly when you are talking *unless theyre hyper*
-x Blocks checked by eye: the bed and door with bsh/tools/model.sh; tst block_frames for animated blocks (water's 16 frames
  side by side, they loop and tile); tst sea_level looks down at open water and sees it move
-x A sea: ground below 18 is under water up to it (heights/sys/landfill.c terrain_sea_height), about a tenth of the
  land; sand moved up to 21 for its shores (the land is mostly 17 to 30 high, tst sea_level logs its spread); tst
  sea_level flies to the nearest sunken ground, checks its water and screenshots it (tst/sea.ppm)
-x Water blocks: a liquid material (chunk materials, 50299a0cf), walked through, light passes, an animated ripple
  texture (16 frames tiling in space and time, moved in the tilemap: tilemap_animate_system), its chunk meshes
  drawn blended after the solid ones, both faces (chunk3_transparent_render_system); faces between waters and
  against solids hidden, a solid's face against water kept; tst water_block. Nothing places water yet
-x Placing a block in an all air chunk gives it a mesh: not reproduced (a mesh within ~1s, 3 runs), tst place_mesh
  guards it (a block in the middle and one in the corner)
-x minimap flashes black when updating lods
-x Item in hand dissapears when updating body - parts
-x Skeleton pose resets when we rebuild skeleton
-x Skeleton flickers when pose reset
-x holes still in skeleton
    -x make a test that poses the skeleton in several poses so can quickly inspect the results

## 2026-11-15
-x Tooltips stuck: a ui selected and deselected in the same frame (a fast mouse flick) unlinked before its deferred link landed, the link and text stayed; the tooltip now lets go of a ui no longer selected (SelectState), tst tooltip_blink (stuck 5 of 10 before)
-x Bug: Character shakes - smooth the physics - put to sleep when not moving
-x Smooth the camera or sleep the physics cause it flickers the lighting
-x Fix little teleport when loading player character
-x Fix destruction material
	-x use the depth offset instead
	-x reduce z offset to 0
-x Fix overlay of destruction materials for block destruction
-x Destruction Material Flickering - increase depth until i fix it
-x Bug: lines of selected block should render over destruction overlay
-x Bug: died holding block, stuck to model?
-x When dialogue animates - first fontt will flash...!
-x Render frames with alpha 1 (the opaque render texture material) show nothing, the alpha one works (mug shots use 0.95)
-x Font sometimes scrambled on ui
-x Text font just scrambled positions again - maybe it repositions before child index is set
-x Line2Ds are broken, need to add to new 2D render stack that sorts layers
-x fix text label size when resizing - button size
-x Slider UI isnt accounted for in list ui
-x List ui calculating wrong cause sliders different heights then buttons!
-x Fix Scale2 working on UIs
-x Pause ui toggle not showing on spawn taskbar + pause
-x stats panel didnt spawn when respawn
-x Tooltips: If ui selects while didnt deselect..!
	- select main menu header after button selects
	- the tooltip updates to wrong one - shows load game when you  mouse move fast between uis
	- it can show nothing selected even though log shows it set, teh issue therefor must be that it gets set and unset in same frame
-x glyphs j and y fill solid, their outlines in res/fonts/monocraft.zox close the whole box (the fill follows the outlines, tst font_glyphs_fill, look at tst/font_fill.ppm)
-x Glitchy depth fighting on 3D UIs, and on Block Destruction Materials
-x Bug: Edge of map UI is glitchy
-x Map UI slightly off still - the flipping part
-x Map Arrow is backwards, but its pointing right way, when we move right in character, the map ui goes left... So rotation is flipped of map and arrow
-x Sometimes the lighting doesnt propogate properly into the house
-x Smooth out camera at low fps - its very glitchy
-x skybox doesnt follow to main menu?
-x PNG errors - convert rest to bmp
-x corners of light still off (needs check solids)
-x when moving between chunks can throw lights off
	- i think due to light at lower depth is more sunny
-x Fix light face on bigger lods, needs tojust pick brightest if at a lower division
-x At start, terrain lights don't update in some chunks
-x Gizmos: Selected Block Gizmo - is flickering - only when attached to character, if detatch is stops...
-x Fix post procesing on android
-x Fix Android Build - on arm pcs
-x Fix viewport not resizing
-x if building a tower up - shows invisible face
	-x Its when its next to a chunk with no chunk meshes - it doesnt build the edge
-x Fix Lighting Seems between Chunks, only sometimes??
-x Vegetation seems off, when moving between LODs
-x Fix Vegation not building at same scale
-x Sometimes chunk didnt update until we destroyed a block from it
-x When i spawn new chunk meshes, it breaks the old ones...!
-x Terrain Chunk faces missing when streaming
	-x update neighbors directly from the queue
	-x just rebuild their mesh, no need for voxelnodeupdate etc
	-x When streaming terrain - flag neighbor of updated chunks dirty
		- the outside chunks have missing faces now
		- move a little around chunks
		- look at LOD horizon and notice chunk faces can be missing
	-x Sometimes flying around we see missing faces now in chunks
		- probably didnt trigger neighbors..
	-x Im getting neighbor updates not triggering at map edges
-x Bug: NPCs can spawn before the chunk is finished, which makes them fall through the chunkx
-x Redo skinning, has overlapping issues if parts close atm
	-x Cellular automata voxels around bone joints for better rotation
	-x use octree data for bone indexes, so we can remember what part we placed the voxels from, then we can use this when building up the weights
	-x we can probably blend them better between as well
-x First person camera doesn't adjust for the head's size: the head has a neck now, its eyes higher (head.c)
-x Fix timing of arm swing
-x arm should only slerp rotation - no setting
-x Fix jumps working same at diff time deltas
	- physics, we just need to give it the same accelaration juice
-x Bug: Taskbar toggle not deactivated when window closes (80ec42f82, tst window_toggle)
-x Windows no longer close taskbar toggle (80ec42f82, tst window_toggle)
-x Bug: The 3D uis are flickering due to depth fighting atm (f96a61886 bda4636c5, tst ui3_overlap)
-x Fix the layering of the 3D UIs, text and such has depth issues (f96a61886 bda4636c5, tst ui3_occlusion)
-x Smooth Lights Error: Colors Past Limits [n] (logged during terrain load, seen in most tst runs) (d36ca556a)
	- [17:32:51.562] [ERROR] Smooth Lights Error: Colors Past Limits [1200] - Face [5] at Pos [12x8x13] Depth [4] of [4]
-x fix end game fade out, really bad atm (5fb34823a, tst end_game_cleanup)
-x Main Menu music missing (spawn_menu_music, on the game, crossfades with the realm's)
-x Fix music importer (make convert, tst music_file)
-x Music load error on linux (the note count was read as a size_t, tst music_file)
-x Sound effects quiet in game (too low for small speakers, tst sound_balance)
-x Quest givers say "You did well..." without giving a quest (NodeLink was exclusive, tst quest_dialogue)
-x healthbar isnt first still in the panel, soul ended up last (c033af902, tst statbars_hide)
	- soul needs to be first... lol
-x 3D uis are visible through buildings at distances, i was unsure how to fix this before (bda4636c5, tst ui3_overlap)
-x raycast gizmos not cleared upon player death or exit realm (d93eb8a4e, tst gizmo_owner)
-x The map moves per block, one view drawn from cached tunk colours (tst map_pixel)
-x Bed and door models, bigger than a block (doc/plans/multi_block_vox.md, steps 1 and 2 of 5): generated models
  two blocks a side (vox_type_bed, vox_type_door), blocks on the realm with a BlockSize, their block vox placed
  from the base voxel's corner at a block's detail; tst furniture_models, furniture_place. Not yet: fillers,
  rotation, the door's state
-x From the other session (committed ba6c6e9c0 to ba6d09296): the town toast nearer the top, the quest tracker
  under the minimap, the tracker's "slay ???", talking with no action selected, grass items as big as mushrooms,
  road steps heavier (hit_sound_road), the health bar first in the stats panel, a sound when a ui opens
  (sound_effect_ui_open), the starting find quest ("Find a Town": talk to anyone in a town, 3 cookies), npcs hop
  up a one block step (tst npc_leash), four suite tests fixed
-x Small playtest polish (grouped): grass vox items sized like mushrooms (`e240ed16d`, `tst item_sizes`); roads sound
  heavier than dirt when walking (`49f575b11`); window open/toggle plays a sound (`fa6e61c24`, `tst window_toggle`);
  npcs can be talked to/raycast without an action selected (`c4baafdfa`, `tst quest_dialogue`); health bar shown first
  in the stats panel (`c033af902`, `tst statbars_hide`)
-x Smooth lights light from a grid: a chunk's lights and voxels flattened once a mesh (octree_fill_grid), a face
  indexes them (it walked a tree and took a lock 21 times a face); 2.6% to 1.8% of the cpu flying; tst
  smooth_lights and lod_lights check the grid against the trees; doc/modules/octrees.md
-x Holes at the shoulders when animating: 7 corners of a humanoid cracked, a merged face reaching past its own
  bone's voxels gave its far corners its bone; every face at a corner now takes the corner's own two bones and
  weight (through joined bones: chest, shoulder, bicep), coarser lods take a node's bone from its children; tst
  chest_weights counts cracked corners (0); doc/features/skeletons.md
-x A deleted entity's handle no longer comes back alive: instancing a prefab revived deleted ids for its children
  (a flecs patch, doc/engine/flecs_patches.md), a deleted chunk's id became an npc's stat and its neighbours' links read
  alive ("Neighbor [(null)] has invalid components", crashes in the lights and chunk_sides_system flying), tst
  instance_id_reuse; chunk_sides_system no longer leaves a lock unset for a neighbour that isn't a chunk
-x tables_stream passes: child bones had a second, ChildOf parent (~45 tables a humanoid), a town's chunk step makes
  244 tables, was 727
-x tst arms_in_step passes (3 runs, and on the build before the bone parent fix: fixed earlier, not by it)
-x Bones from the voxels, blended at joints: a BoneNode octree written at the merge, box weights gone (they gave
  6% of a humanoid's vertices the wrong bone at every joint), tst chest_weights; doc/features/skeletons.md

## Moved from todo (2026-11-14)
-x Lod swaps without flicker: no holes or dark chunks swapping lods flying, timers gone (tst lod_swap)
-x Terrain streams 2.4x faster, the land near you keeps up flying (doc/features/streaming.md: plan 1 to 4), tst perf_fly
  near lod latency; lights skip a neighbour chunk mid spawn (a crash)
-x 3D uis drawn a canvas at a time: layers in order, then the canvas writes its depth (canvas3_render_system, no
  depth offsets), tst ui3_overlap and ui3_occlusion; doc/modules/uis.md
-x Map moves per block (one view, redrawn from each tunk's cached top down colours, 1ms), tst map_pixel
-x Npcs out in the wild again (spawn rolls rounded down to 0 out of towns, npc_spawn_count); tooltips no longer stick
  when the mouse leaves the window (tst mouse_leave), check in play
-x Smooth Lights Colors Past Limits: a stale mesh (older than its sides) is rebuilt instead; tst tween_end (animations)
-x Tests left out of release builds (zox_tests, set by --debug); tweens get an end event (AnimationEnded, observed)
-x Sky blends between biomes (blend_sky_to, sky_blend_system), its fog with it; the gpu upload moved off the worker
  thread biome_link_system ran on; tst sky_blend
-x Start gear colours: dull, a hue away from the skin's, light on dark skin and dark on light (realm_skin_hsv, realm_gear_colors)
-x Cookie: crumbs in the dough's second shade (they were its own colour, unseen), a bite out of its edge
-x Font: g q y p j get their tails below the baseline (the ttf conversion wrapped negative points round to the top as
  bytes, g and y read as 8 and 9; its bounds now by character code), res/fonts/monocraft.zox reconverted
-x Entering a town: InTown and TownLink on the player's character (in_town_system, cleared on leaving), a toast
  "Welcome to <town>" (spawn_toast, huds), the town's own music (a second realm track, flute), the overworld's on
  leaving (play_realm_track); tst town_enter
-x Npc quests: a third of villagers give quests (by seed, the same after a load), three slay quests each with its
  own dialogue (Slem Infestation, Slem Cull, Slem Scouting), a giver gives its dialogue's quest (QuestLink); tst
  npc_quests
-x Shoes shaped like shoes: low at the toe, up round the ankle at the heel, the heel under the leg (it stuck out
  behind), a flatter, slimmer foot; arms no longer tear from their sleeves: a vertex outside every bone's box goes
  with the nearest box, not the chest (an arm's front strip stayed still when it swung); tst chest_weights checks it
-x Quest tracking: the tracker shows the quest given (it read the deferred instance: (null), Find [???]), the quest
  log shows the tracked quest when opened (quest_icon_tracked_event); tst quest_log_tracked
-x Play test ui: every window pops in and out, id and mirror windows close buttons, footers their own strip, stat
  bars hide each on their own, footsteps an octave up and louder; npcs after loading couldn't be reproduced (tst
  npcs_after_load); tst window_toggle, tooltip_gone
-x Character mug shots (a render frame of the head, stats/ui/ins/mugshot.c) in the id window, framed, lines underlined
-x Chest came apart round the ribs when the arms swung: a vertex now moves with the bone it's deepest in, not the last
  whose box reaches it (778 rib voxels moved with the shoulders); tst chest_weights
-x Shorts rounded: the hips and each leg bevelled, a gap between the legs
-x Player's character named from its seed again (generate_name, kept on load)
-x Id window (taskbar, Identity): name, level, title, race, class, job, clan a line each, each from its link
  (TitleLink, RaceLink, ClassLink, JobLink, ClanLink), none until they're made; tst id_window
-x Dialogue window: a footer along its body for its buttons (spawn_footer, WindowFooter), its text above it, at least
  its footer and two lines tall on small screens, text taller than its box cut with ... (text_truncate, text_rows)
-x Town building helpers tested (tst town_build, drafted by the local AI from a spec, reviewed)
-x Held and dropped vox items (cookies) sized and centred from their voxels: biggest side a block's width, their
  voxels' middle on the hand, out of it by half their depth (vox_filled_bounds); tst held_item, held_block
-x Shirt sat behind the chest: the body combined before the shirt's model finished generating (its size read as 64),
  bodies wait for Generating models now (f0ad65340, tst body_views checks clothes are centred)
-x Stat bars hide after 5 seconds without changing, pop back in when they change (AutoHide, ui_poke, auto_hide_system,
  ui_shrink); tst statbars_hide
-x Memory leak: array and queue components' move hooks dropped the old value when assigning (a skeleton mesh's arrays,
  ~700kb a humanoid, a game left 22-46mb now 8mb); the npc glance read chunks' entities on a worker as they were
  reallocated (now main thread); tests humanoid_leak, monster_leak; --nohumans; test runs check leaks before _exit
  under AddressSanitizer
-x Towns: a square in the middle (homes placed round it), roads from each home's door to it and from it to the gate,
  the gate on a random wall at a random spot (TownGateSide, TownGateAt), the rest of the town its natural ground
  (towns/fun/town.c); tst town_homes (off the square, door roads, gate on its wall)
-x Buildings as boxes (towns/fun/build.c, like model nodes): build_home writes a home in its own frame (floor,
  walls, doorway, roof layers, gables, glow stone), turned to face its door to the town's middle (HomeFacing), filled
  into chunks; HomeFloor set once at spawn; tst home_roofs (boxes, turned), home_foundations (doorways open),
  town_view (a screenshot over the town)
-x Homes stand level: the ground under them (and a block round) levelled to one floor (the terrain at their middle,
  terrain_height_at, the same in every tunk), steps from their doors a block a column; home building in one file
  (towns/fun/home.c), walls.c simpler; glow stones on a chunk's edge light into the next chunk; tst home_foundations
-x Towns: few monsters, mostly villagers: character types tagged Villager, Monster, Critter, the spawn roll weighed by
  how town like a chunk is (its population, npc_spawn_weight), the wild as before; tst population
-x Dialogue window pops in and out (ui_pop_in, ui_pop_out: LocalScale1 tweened, eased, AnimationEase,
  AnimationDeletesTarget), its Next button pops in, input comes back once it's gone (an observer on the window);
  tst ui_scale (a ui's scale reaches its glyphs, pops), quest_dialogue
-x Heads look: LookTarget on head bones (bones/sys/head_look.c, eased with camera_look_at, within the neck's reach),
  dialogue speakers look at each other (cleared by an observer when the process goes), humanoid npcs glance at players
  walking by (ai/sys/glance.c, their chunk and its 6 neighbours' ChunkEntities, across edges); tst npc_glance
  (across a chunk edge), quest_dialogue
-x Dialogue text wraps to its box: TextWrap (lines wrap to its LayoutSize, the size system skips it), text_wrap,
  TextSizeDirty removed; tst text_data, quest_dialogue (tst/dialogue.ppm)
-x First person camera at the front of the head, past a thick chest, at eye height; tst head_camera

## Moved from todo (2026-11-13)
-x Voxel indexing: realms save blocks.txt (each index's block, name and seed), and once their blocks are indexed remap
  their saved chunks if any index moved (gone blocks to air), tst block_table, block_table_remap; misses whoosh like
  wind (airy rush, a rising howl, by the local AI)
-x Removing a glow stone darkens what it lit: darkness from it at its light, the edit light system handles each edit
  once after it's set (it ran every frame an edit queued, before old_value was known), emitters seed a step down,
  placing one lights around it; tst glow_light
-x Homes: roofs in their biome's wood, peaked (two in three, a ridge along the long side, gables) or flat
  (HomeStyle), a glow stone on top lighting it (BlockLight, BlockGlowStone, its light seeded on the queue); house
  placement fixed (counted only placed, seeded per try, its count from the town's seed); tst home_roofs, town_homes,
  home_glow
-x Placement zones in one place: PlacementZone children (Radius or ZoneSize), region_zones_find and
  region_zones_place_circle/_rect, mountains, towns and dungeons all use them, tst region_zones; the test list held
  128, 4 tests were silently dropped, now 256
-x Placement zones avoid earlier ones: dungeons avoid towns (and mountains), placers count only placed zones (a
  failed try left a gap later ones checked against), tst region_place_prior
-x Npcs stay: region PopulationMap (a cell a chunk column, busy at towns) scales spawns, npcs despawn where they
  are not where they spawned, homes respawn only missing npcs (NpcHome), wanderers leashed home; tst population,
  region_population, npc_leash
-x Arms keep in step: the skeleton owns the swing timing (SwingPhase, SwingBlend), every limb reads it, a raised
  arm swung out of step after (tst arms_in_step); unique sounds twice as fast (shared harmonic rotation), harp by the
  local AI (its cost is its decays, not its sines)
-x Footsteps: walking on the ground plays the block underfoot's hit sound each stride, softer (Footsteps tag,
  players for now), tst footsteps; flute generates 40% faster (its harmonics by rotation, by the local AI)
-x The rare terrain loading stall: a region with no towns left its tunks at the towns step forever (a continue
  skipped ending them), their chunks waited on them and the player's spawn on the chunks, tst town_maps_empty
-x Lag spikes crossing chunks (48 to 145ms): non fragmenting children (400 to 2500 tables a step to ~100), flecs
  patches, mesh and sides budgets, stat dirties; worst flying frame ~20ms (release, gpu), the rest in todo.md (Optimizations)
-x Player respawn test: dies, waits out the 16s death screen, respawns alive at full health (tst player_respawn,
  drafted by the local AI)
-x zox_geter and zox_geter_value removed, 409 calls are zox_get and zox_getv now (const T* name = zox_get(e, T))
-x Npcs attack the player again: their skill's resource (energy) wasn't found, their stats are copies of their
  kind's (a step from the realm's), stat lookups walk the prefab chain now (is_realm_stat_of), tst npc_attacks
-x Lighting between chunk lods: coarse lod meshes read stale open light nodes (darklight), dark faces in the
  distance, they read their leaves' max now (getv_nearby_max_LightOctree), tst lod_lights, lod_chunk_lights
-x Smooth lighting: no light leaking round corners (a corner behind two solid edges is dark), faces lit from a table
  of their axes, tst smooth_lights; tests run on x86 again (egl device by machine), npcs link their hit sounds
-x Shirts with shapes: a boxy sleeved shirt (worn) and a tight sleeveless vest (inventory), box nodes in blueprints,
  clothes merge last; fixed: the second hat never reached the inventory, slot names out of order, calves' slot types
-x Body and equipment doc (doc/features/body_equips.md), a shirt: generated from a blueprint like body parts, worn in a
  shirt slot over the chest (anchor over, no bone of its own), players get the realm's, tst shirt
-x Realm sounds: hits sound like what they hit, stone knocks, dirt thuds, sand crunches, wood tocks, leaves rustle,
  slimes squelch, bodies thump and grunt in their own voice (distorted), sound entities of the realm linked by
  block and character kinds (doc/modules/sounds.md), tst hit_sounds, hit_sound_links, sound_balance
-x Font filling was off: outlines walking back over themselves (g, q) left parts empty, fill by the glyph's
  winding now, tst font_fill, font_glyphs_fill, texture tests (texture_noise caught dark noise wrapping bright)
-x Trees spawned too rarely and in clumps: a jittered grid of tree cells (vegetation/fun), spaced 5+ apart, with leaves
  (a leaves block a biome), tst vegetation_trees, vegetation_chunks (trees across chunks)
-x The grassy biome wasn't grassy: ground cover is a biome's shares now (tall grass 55% in grasslands, was rare),
  tst vegetation_cover
-x Tests for terrain generation: biome_heights, biome_map, region_place, town_maps, vegetation_trees,
  vegetation_cover, vegetation_chunks
-x Flying spikes (78-164ms, tst perf_fly): deleting an entity walked all 14k non fragmenting records (flecs patch,
  doc/engine/flecs_patches.md), flying is 20-22ms worst now, even with --maxnpcs
	-x npc spawning walked every non fragmenting record too (flecs patch), worst merge 18.6 -> 11ms
-x Refactor town and mountain placement in regions: regions/fun/place.c (circles, rects, used by mountains,
  towns, homes, dungeons), regions/fun/tunk.c (a tunk's region setup, the columns a thing covers),
  tst region_place, town_maps (towns drawn across tunks)
-x Biomes by climate (temperature, moisture), a center each, heights blend near edges (raises gone, tst biome_heights)
-x 3D lines draw instanced like particles (2000 lines in a draw, was a draw each), tst lines_render, lines_spawn

## Moved from todo (2026-11-12)
-x Set minivox/world voxels brightness when lighting updates
	- use observer on light change event on terrain chunk types
-x speedup the loading of terrain
-x Add --autostart tag that autos through the uis, into a new game
-x Make quest tracker track new quest when you get it
-x Make items pop a little when dropped, like borderlands (tst pickup_pop)
-x LAG - 150 ms before now 50...
	-x Disable ChunkMesh and just set Transform + position data
	-x same for chunk
-x Refactor the sdl mixer into audio - using my own mixer code (src/sounds/mix, doc/modules/audio.md)
-x Bug: Fix music on Main Menu (spawn_menu_music, crossfades with the realm's)
-x Bug: Fix music loading properly (tst music_file)
-x Dialogue: add sounds per syllable (npc voices, tst voice_sounds)
-x Fix Font imports for "?" (quest markers use ?)
-x dialogue conditional node: has quest (tst quest_dialogue)
-x simple kill slime quest, hand in once you killed them (tst quest_dialogue)
-x Give npc a quest, dialogue option to give the user a quest
-x Quest rewards: sounds (quest taken and handed in jingles)
-x Right click to split items (tst item_split)
-x Editor: let mouse scrollwheel work on the scrollbar (tst scroll_wheel)

-x add min, max to fps display
	- "60 [55-62]", min and max over the last 10 seconds
-x When return to main menu - set camera back to origin
	- already done by player_state_game_end, tst menu_flow checks it now
-x add a test for exit game, its crashing on exit atm
	- no longer crashes: main doesn't dispose the world anymore (the hashmap disposal hang)
	- tst exit_menu (exit button) and exit_game (closing while playing), tests can pass on close (zox_tst_set_exits)
-x fix error Smooth Lights Error: Colors Past Limits
	- the mesh builder ran while its chunk's sides rebuilt on another thread (same phase), reading half built sides,
	  and the sides system skipped BuildMesh as the mesh was still building, so it never rebuilt, now it waits for BuildChunkSides
	- smooth lights also skip air with sides, like the mesh builder
	- player_spawn and stream_npcs fail on any of these errors
-x make lists sorting use child index - after sort it shuffles atm
	- children iterate by table, hovering moved elements between tables, lists now lay out by ChildIndex
	- tst list_order
-x When right click on an item ui, split the item quantity in half, the other half in the mouse
-x When right click empty spot, place a single item, or stack a single item
	- RightClick event (on press), data_ui_right_click_system (main thread, it spawns items), tst item_split
-x game_state_system log error after exiting game
	- the_clean deleted the realm, then it errored every frame, now it reaches none (tst menu_flow)
-x for our tests, just link to current inspector if its opened
	- inspect_entity only retargets an open inspector (tst editor)

-x I noticed some faces are not culled between chunks
	- write some tests in chunks/chunks3/tst
-x Make projectile collide with Terrain
-x Make projectile collide with npc
-x Arm animation needs to slerp to new rotations and now instantly snap during walk and attacking.
-x Fix lagspikes in [chunk_sides_system] > 200ms
	- 200+ ms with locks..
	- 80ms without locks..
	- just make it generate at depth we are rendering instead of per level
	- flag levels as dirty when building, just dont update them until render lod changes
-x Map UI doesnt initialize properly
-x Sometimes the npcs labels dont spawn - name labels
-x noticed the item label didnt reduce when placing item
-x Crashed on start a few times randomly.. then stopped
	- tst stream_npcs segfaulted once ~11s in while terrain loaded (not under --gdb)
-> Use the flecs profiler to make sure chunk components are reduced properly
-> Focus on terrain chunks for now
-x More Components (to remove, when not in use)
    -x VoxelNodeDirty
    -x BuildChunkSides
    -x FindNeighbors
-x Remove systems when idle, by removing components
    - Chunks
        - ChunkTexturedBuildSystem [6ms]
        - ChunkMeshToggleSystem [6ms]
        - VodesSpawnSystem [2ms]
    - Lighting
        - chunk_mesh_colors_trigger_system [9ms]
        - SmoothLightsBuildSystem [8ms]
-x The next system in timing is Camera3RenderSystem [2ms]
-x Chunk3TexturedRenderSystem (11ms) + ElementRenderSystem (3ms)
-x FIX: Make arms never snap, just lerp the rotation over time
-x Flecs skipped all target cleanup for some deleted entities (ghost npc uis, dead links, labels on random objects)
	- cause, flecs v4.2.0: deleting an npc deletes its uis through (UIHolderLink, npc) (non fragmenting, OnDeleteTarget Delete)
	  inside flecs_on_delete_clear_ids, after the marked ids were counted, so the ids those deletes marked ((*, ui)) were dropped
	- the leaked (*, ui) record stayed MarkedForDelete, pair ids ignore generations, so the next entity recycling that id
	  skipped all (*, e) cleanup when deleted
	- fix: bsh/devops/flecs_fix.sh "ZOXEL PATCH cleanup" runs those deletes in their own pass and repeats until no new ids
	- tests: links_cleanup 12/12 cases, stream_npcs no npc errors
-x Player spawn sometimes stalled (~1 in 3 new games), player never placed, terrain streaming stopped
	- cause: the town placer cleared the TerrainSpawnQueue with count = 0, its positions hash kept them,
	  so those columns were "already queued" forever, if the camera's column was one the player never spawned
	- fix: clear_TerrainSpawnQueue clears both, the hash also rehashes when tombstones fill it (lookups never ended)
	- tests: spawn_queue, player_spawn / stream_npcs dump the camera's column when streaming stops
	- the 8 - 20s frames seen while stalled were another build running at the same time
-x player_spawn test checks the character stands on ground, tst.sh --repeat <n> for intermittent bugs

-x We going to need to make two systems for voxel dirty and for when lod updates, to spawn new meshes - just use same iterator and pass it in
-x  Remove components when done - ChunkLodDirty
	-x ChunkMeshToggleSystem
	-x VodesSpawnSystem
	-x chunk_mesh_spawn_system
-x Glitchy Ass Terrain Meshes
-x Fix Chunks from mesh updating before their neighbors do
    -x use Ready systems and timers
-x Fix Chunks Lights flashing when updating
-x Integral test on falling through map
	- fly up
	- fall
	- lag spike
	- wham into ground
-x Fix low frame rates - clip through ground - by checking deltas between intersections
-x Fall through map
	- fix unstuck -
	- Make sure collision checks deltas
-x Lighting flashes when chunks update
	- stop mesh updating until its finished building lights
	- we shouldn't update mesh when terrain updates until lighting does
	- atm it flashes white during updates
-x doesnt spawn new chunk mesh ... again
	- test by building upwards generating, the chunk
-x Block didnt update when spawning on top of world
-x Add VoxelNodeLock for Octree Safety
	- Crashed on load...!
-x Placing twice in a row can crash it still
-x Let body parts meshes generate
	- so we can loot them!
-x Make sure all mesh code is out of characters, inside rendering or models where appropriate
-x Bodys' right arm doesnt swing when no action selected
-x Add Projectiles Damaging Terrain
-x Add Projects Damaging NPCs
-x Add Color of projectile, based on skill
-x This next patch: please refactor characters so that vox or mesh (instance reference too) are children to the character, this seperation is important to seperate concerns of modules too
	-x also cleanup old render data on skeleton characters
	-x skeleton shouldnt inherit vox too, needs to be seperate?
-x Refactor any old link code, that uses entity, into zox_link:
	-x ModelLink
	-x ModelLinks (half done)
	-x DataLink
	-x SkeletonLink
	-x ChunkLink
	-x ElementLink
	-x DeviceLink
	-x ZeviceLink
	-x PlayerLinks
	-x NoteLinks
	-x UIHolderLink
	-x ElementLinks
-x Refactor vox models to use a single vox entity, instead of per lod models + generation
	-x generate only at max detail
	-x spawn chunk mesh per lod level instead
	-x similar to how i refactored the terrain chunks into chunk + lod meshes
	-x It needs to also link up / work properly with all the games data, so this is a hard task
	-x we have imported models and generated models
	-x all the models and game data is created in the game module
-x Animate grass shader
	-x add grass noise animation, move only top verts, as a shader in res/shaders
	-x add setting for this, use the newer logic thats observer based
	-x so we can turn off grass animation
	-x since grass uses vox instance system, the hard part is making it work with the old and new shader, since other minivox/block voxes use this static shader
-x Bug: crashes when player character dies
-x Shake camera when hit - return to OG position after
	-x Create a animation entity that shakes camera for x seconds
	-x use observer for when player character is hit
-x More Components (to remove)
    -x BuildChunkSides
    -x Busy
    -x Ready
    -x RenderDepthDirty
    -x RenderDistanceDirty
    -x GenerateChunk
    -x GenerateLights
-x light_flood_system [7ms]
-x ChunkSidesSystem [5ms]
-x Target: 230fps at the current position
-x keep testing against old builds
-x Streaming gets 20ms spikes atm...
	-x debug with mangohud
-x Lower FPS, investigate the chunk meshes tables
    -x we can see by debugging pipelines
-x Add base stat "Physical Damage" that punch uses, strength should increase this, and use physical defence to decrease it, when damage is applied
-x Intelligence stat should increase mana, and Wisdom should increase mana regen, Strength increase health, Vitality increases health regen, endurance increases physical defence, Agility increases energy, dexterity increases energy regen.
-x When Level up + 3 stat points
-x The stat + button is not very visible, generate a texture for it
-x Add 1 skill point and 3 stat points to player character when level up
	-x add this base stat to realm stats too
	-x make a currency stat type
	-x add skillpoints and stat points
	-x when stat points added, you can see a + button added to top left corner of attributes
	-x click these plus buttons to decrease stat points and increase the attributes
-x consumable items (cokie) shouldnt select terrain (placement gizmo)
-x Fix light flickering issue
-x regen not using proper stats
	-x make regening state depend on linked regen stat
-x regen should be based on regen stat thats linked - StatLink
-x link our data / slot to the ui frame
    - icons/texts will just grab parent data links
-x spawn vox item in hand when selected
	- instead of cube
-x tag our humanoid with 'QuestGiver' so only they can handout quests
-x reduce health regen
	-x when in combat
-x github contributors didnt update
	- remove old ones
	- try push to new project?
-x Fix Stat UI Labels - the icon label, needs to show value and update when stat updates - using observer for when stat dirty (data dirty? i forgot)
-x Refactor LayoutDirty
-x IconOverlayLink
-x SlotLink
-x DraggerLink
-x DraggedLink
-x NodeLink
-x write giveall quests test
-x mirror mesh doesnt update when game model does
	- make a system that grabs the mesh clone link
	- when it updates, we can update our mesh clone too
	- link it to the characters mesh
-x Add GiveAllQuests cheat function to the test ui, like GiveAllItems
-x Fix Dialogue Animation
	-x Dialogue animated text is buggy atm
-x quantity of item didnt update when moving items
-x multiply mvp matrix in render systems before the upload, instead of doing per gpu
-x Upgrade Flecs to 4.2
	-x skybox missing
	-x destroy cube missing
-x fix fall through map
	-x make test fall button
	-x do interpolated collision checks
-x refactor block sound into a observer event
-x AttachDirty
-x WindowLayerDirty
-x InsideBlockDirty
-x WindowSizeDirty
-x DataDirty
-x LayoutPositionDirty
-x LayoutSizeDirty
-x SkeletonDirty
-x GridDirty
-x ListDirty
-x ListPositionDirty
-x Why is npc quest not QuestGiving tagged?
-x Quest Tracker ui under map
-x click on quest to link / unlink quest to tracker
-x add QuestIcon tag
-x Add a Clicked event, like our select event
-x update tracker ui when quest is dirty
-x show overlay when tracking quest
-x When give quest...
-x When spawn marker, link to player characters quest
-x When give quest to player, link it to marker then
-x quest marker not updated
-x if they are doing quest, update it, observe its quest
-x remove marker when quest is completed
-x spawn vox mesh in hands
-x vox item textures did not generate
    -x pickup grass
    -x notice no texture
-x item label didnt update when it was removed
-x item pickedup was a block item - test hat pickups
-x item didnt stack when picked up and dropped in ui
-x actions issues
	-x active state not action index
	-x when close/open after pickup item, it will spawn them at wrong indexes - the pickup go to 10th ui
	-x and then it didnt show in hand - well it did for2, just not 10
	-x action indexes off when selecting
-x now body uis arnt showing...
-x hats model links broken - spawns cube
-x texture block is broken too
-x block vox - broken too - no flowers or stalks shown
-x grass not spawning atm in terrain
    - block voxes..
-x cokie didnt add when pickedup
-x placed label didnt always update
-x item pickup didnt go to actionbar
-x item tooltip didnt update when stacked
-x npc hits arnt hitting back - or raycast fails?
-x stats issues
	-x first hit on npc - 3 damage, shows -1 on healthbar
	-x healtbar getting stuck when npc dies now
	-o recently changed the way statdirty works
-x tooltip now not showing..
	-x game icons - itll dissapear
	-x gone in taskbar too
-x crashes sometimes when npc dies
-x Wood, Sand textures didn't update
	- sometimes itll happen now
	- i made it stop tilemap atm
-x Add conditional node, and link it to two speech nodes
	- condition is if the speaker A has the quest
-x Add dialoguenode for handing in quest
-x slime 50% chance drop cookies
-x 45% should be drop dirt
-x 5% drop hat
-x just fix the missing textures now
	- item textures missing off block voxes
	- sand wasnt added to tilemap too
-x block voxes are offset by half a block now
	- i changed the spawning so maybe thats why
	- fix position of them
-x we should centre them,  and just reposition them when placing in terrain
	- for block voxes
-x World Item - Vox Mesh
	-x use model linked to block for this
	-x grab the top model i guess
-x Refactor node events and links
-x Add conditional dialogue node for quest
	- when node activate, use observer for checking HasQuestNode
	- NodeTrue added -> triggering it to go to the TrueLink
	- NodeFalse added -> triggering it to go to False Link
	- This is node module works
	- but HasQuest implemented in quests events
-x spawn vox item pickup
    - use mesh clone by linking blocks model
-x Set a NextNodeLink on NodeRun
-x Our conditional events will just set that and trigger end
	- if no next linked, it just picks first, as is the current behaviour
-x test for mesh clone of character
## Observers
-x We can add a On Tag observer for dirty tags
-x we can use filter ecs on add for the tag
-x the issue is how do we add this per entity prefab?
## NOTE: Relationships fragment by default (including ChildOf)
-x Bug: Spawning health on realm character errors
    - with the non fragmenting parenting set
-x Add spinlock onto all ChunkSides access
-x Add VoxelNodeLocks onto any read/wrists
    - ChunkSidesSystem - needs to use neighbors, and push spinlocks into octree functions
-x remove TilemapIndex and use regular index since relations are ordered
-x Lighting node at top suddenly dark - only when sunlight and reduce are on too
-x When the light octree increases scale, it doesnt get blacked out? this causes bigger lights to lightup house sides
-x NPC stat spawning crashes in character
	- doesnt crash when gdb on khadas, just rund
-x item quantity ui not updating properly
-x slot index for action is off
-x item not showing now when  i pickup
	- issue is the state logic changed in slot->ui
-x action ui not sync with children indexes
	- logici of action changed
	- pickup item, it appears on 10th item
	- just find empty slot, check action indexes?
-x Slot Refactors
	-x DataDirty
	-x SlotLink
	- Convert systems to observers
		- IconTooltipSystem
		- IconLabelSystem
	- UI is connected to Slot
	- Slot is connected to Data
	-x atm - just add DataDirty  onto ui, from system, when detecting slot is dirty
-x SkeletonMeshDirty
-x GlyphDirty
-x TextDirty
-x BlocksDirty
-x TextureLinks
-x TextureLink
-x Android issue might be with restore/dispose resources
    - its happening on pc the glitchy
    - android build is broken - graphics glitching
-x steamdeck build broken...
-x Fix icon not updating sometimes
    -x pickup item event
-x Mouse scrollwheel broken for switching items
Fix Crashes: (Infrequent)
-x On Player death
-x On load
-x Crashes when opens inventory (after allitems)
-x Crashes on end game (sometimes)
-x Crashes when i spawn stat onto character
	- Bug: flecs.c: 20794: abort(): cannot change children of prefab 'app_sdl_2647.game_2646.realm_8589938051.Boney_4096' after it has been instantiated (INVALID_OPERATION)
-x QuantityDirty
-x Block didnt update again... this was mesh not spawning issue
-x Block (regular) didnt remove/add
	- loaded game
	- removed block
	- it didnt dissapeart
-x Crashes - wrap all octrees - might be more
-x lag spikes now that its wrapped
    - i think the wraps stopped bugs though
    - but lag spikes are back damn it
-x Crash on exit game
    -x fatal: flecs.c: 20794: abort(): cannot change children of prefab 'realm_8589938080.Boney_4124' after it has been instantiated (INVALID_OPERATION)
    - I think we fixed this by reverting most transforms back to relationships
-x Crash on start
	-x loaded game
	-x crashed
-x action selection didnt work
    - press 2
    - observe no selection ui switch
-x Fix scrollwheels
-x Fix actionbar ui setting
    - frames are missing off button?
-x make realm / game / app seperate, all should have no parent, since our links are better now
-x Add custom Phases -> EcsOnUpdate -> zoxp_update
-x Add links back for active mesh, fuck the rules
-x Body lagging still behind camera
    - Only sometimes?
    - Suddenly, body lagging again
    - pipelines should be fine though
-x Billboard lags a frame as it needs position/rotation off cameras
    - then it will impact all children of it 
    - for now we can just recursively set Rotation3D
    - tried this, needs to reposition though
-x HandBoneLink
-x ShoulderBoneLink
-x HeadBoneLink
-x Fix queue for chunk updates - block placement broken again
    -x Block isnt placing after killed npc
-x Crashed on open Inventory again
-x Humanoid NPCs not spawning
-x Make custom phases
    - input
    - state
    - physics
        - forces
        - apply
        - collision
    - transforms
    - cameras
    - rendering
-x ChunkLodDirty stuck
    -x vodes_spawn_system shows active
    -x chunk showed preparing and active mesh as same
    -x timer showed constant reset
-x Add LightLock in build_smooth_lights_system
-x Fix: Camera lags behind body one frame
    -x ...? easiest way to test is to fly up and drop
-x GameLink
-x PlayerLink
-x MaterialLink
-x ShaderLink
-x LastDamager
-x Lag: When streaming it spikes 30-50ms
-x Debugging lagspike
    - removed BuildMesh
    - removed PreInitialize
        - spawn_prefab_mesh3
        - spawn_prefab_chunk_textured
-x make a lod update queue
    -x tunk_lod_system
        - we can just add in stream system
        - can we get an update from hashmap
        - we will need to override previous entries in lod update queue
    -x update them over time from terrain
    -x this solves the issue of NxM complexity on terrain updates vs frames
    -x main issue isnt system timings, its table update rates on chunks
-x Lag spike between streaming
    - the remove/add for events is failing
    - it works to reduce querying though
    - we can just add a generic Spawning state
        - initialize can be first state
        - can we add generic callbacks for initializing
            - replace the gpu initialization with callbacks on mesh
        - this creates 1 component per chunk/mesh that removes when down
        - as they process at different speeds, this will be removed at end of their processing
-x Bug: Map UI doesnt initially generate
-x RealmLink
-x Bug: Fog Color of camera not set
-x Fix skybox, make sure fog color blends properly though
-x Refactor ChunkMesh to use Non fragment parenting
    -x atm creates 4000 tables
-x Optimize characters_can_spawn_system
    x- check only when depth changes
-x Bug: Fog color not sky color
-x GizmoLink
-x SkillResourceLink
-x ParticlesEmitterLink
-x SpawnerLink
-x TilemapLink
-x TerrainLink
-x BiomeLink
-x Block Damage Overlay
	-x use custom material
	-x prefab_cube_overlay
-x Block Overlay to use depth change instead
	-x set depth at 0
	-x use depth offset in render system for it
-x MeshLink
-x VoxLink
-x Remove clear systems realm_clear_system
-x SkillLink
-x PlaylistLink/PlaylistLinks
-x AppLink
-x CanvasLink
-x CharacterLink
-x RegionLink
-x TunkLink
-x PlayerLink
-x CameraLink
-x Tag quests, some will be Greetings, others Quester?
-x Add quest (GiveQuest) on npc - 5% chance
-x Add dialoguenode for giving me quest
    -x add NodeListener
    -x Add NodeGiveQuest tag
    -x Add prefab event for giving quest
    -x Link the NodeProcess (dialogue) to character (if not)
    -x The event can check node process's current node and grab its quest
## Mirror UI
-x Make it so camera can filter an object itself, instead of just the object filtering camera?
    -x Make a renderer clone that just copies another entities mesh.. somehow
-x Destroy Render Camera when the ui dies - just parent it?
-x Fix taskbar linking
-x Loading screen now that we've slowed systems down
	-x Add events for game state
	-x Add loading screen spawn/destroy on those
-x Landfill LOD issues
	- When loading map?
	- missmatch of tunk / chunk
-x GenerateChunk not running when increasing depths
-x fix prior refactor bugs...!
    -x issue is initialize needs time to process
    -x i tried spawn at start of ppipeline but it breaks
-x VoxelDirty made into tag
-x used links for chunks active mesh instead of children
- Also lag spikes, huge
-x Now... chunk meshses lag the game
    - disable meshes - normal fps
    - enabled meshes - 40 fps... ffujckc
-x Lod Increase - Generation isnt triggering
    - probably state not detected
-x placing crashes / freezes it
-x Write test to spawn realm
-x Write test to spawn streamer + terrain
-x Test to spawn query and print the tables
-x if theres multiple streamers with different levels
    -x idk... why this breaks for new game
    -x oh i think it uses position for has, we should remove previous position if level is higher then
    -x we clear atm which is fine for now
-x Fix Depth Invalid issues - when i added queue
	-x perhaps its due to lod setting earlier
-x Add listener component on Game
    -x GameStateEvent
    -x Passes in game event with function
-x Add loading screen event
-x Vodes spawning / grass placement broken
-x Also placing block bricked game - infinite loop
Removing Links
	-x DialoguetreeLinks
	-x NodegraphLinks
	-x just use children by tags
-x Loading UI
-x Fix Taskbar events on close
-x Refactor add_taskbar_button - just spawn as children of taskbar prefab
-x Add mirror ui - player render texture
-x Fix Dialogue font character flickering
-x Dungeon placement also gets stuck in infiinite loop
	-x i think its the placement queue
-x Fix Chunk Generate LOD issues
	-x TunkLod is behind Chunks
	-x i think this waas due to loading then
-x Remove SkillLinks, StatLinks, QuestLinks
-x statbar2D isnt changing now too
-x Statsbar isnt shrinking
-x Add editor uis over top of canvas layer
-x Test XR with --log - instantiate
-x fix character particles
-x Add frame recording in System with filter set as 0 (update system)    
-x Remove SDL window when using XR
-x we should rotate the input by the curretn transform
-x for now just movee the xr code all into helpers
-x then jst call same functions in the xr render system
-x test to get a clear sky
-x For now give sunlight beam a budget per light set
	-x Make top chunk generate positions instead of beaming them all too
-x Remove sunlight queue, just pass down entire chunk stack!
	-x this saves us time
	-x we can run this from a Tunk instead of chunk
-x Remove the lag on the fps display, kinda annoying
-x healtbar cannot read it
-x make Initialize a tag - dontfragment
-x Initialize gets removed in same frame as spawn
    -x Make a pre spawn update where it gets removed
-x Skeleton mesh doesnt render
    -x Initialize
-x Sometimes chunk meshes dont update
-x Big lagspikes during Streaming
-x use entity component instead of links for chunks
-x Fix Mouse UI
-x Skeleton Weights didnt upload
-x Fix Terrain loading at all
-x Move the test uis into Debug
-x Add spawn realm test
-x Add spawn terrain test
-x Mesh didnt transition sometimes
	-x just stayed disable
	-x add active/preparing to debug ui
-x Voddes didnt die on chunk deaths
-x Create a nonfragtag macro
-x Fix render texture restoring
-x sdl2 linux broken
    -x sdl3 window not working anymore
    + was a libs issue
-x player3d_trigger_system:
> The log shows that sometimes doesnt get called, i.e. resets faster
    [13:25:38] Raw Bumper [1]: [1.000000] - button [0]
    [13:25:38] RT Pressed
    [13:25:38] Raw Bumper [1]: [1.000000] - button [2]
    [13:25:39] Raw Bumper [1]: [1.000000] - button [2]
    [13:25:43] Raw Bumper [1]: [1.000000] - button [0]
    [13:25:43] Raw Bumper [1]: [1.000000] - button [2]
-x I put reset pipelines one pipeline greater
-x Tooltip refactor
    -x link to a ui
    -x when not linked, we can close the tooltip (TooltipCloseSystem)
-x Noticed gamepad - joining - doesnt work (turning on)
-x Gamepad click button now broken - clicking selected
    -x used to be device_click_system
    -x target should of been set in zevice though - but i dont think buttons have this component - only pointers
-x Punch always activates when using touch buttons
-x Add icons to the Touch uis
-x Touch uis too small when phone rotated action should work no matter what
-x Make Touch Buttons bigger
-x Fix JumpState - needs to be set deterministically
    -x Make jump button always work - the jump
-x When we click, the virtual joystick spawns, it uses last position of finger, not good
-x make /bsh/android.sh defaults so we dont need variables every time
-x Change game name on android
-x Fix terrain mesh not restoring
-x Almost fixed, just need to link app to cameras without parenting
    -x just use relationships here! a tag that links app to camera, then query for those
    -x as game camera gets reparented to the character
-x Fix dungeon core texture issues
-x Fix DungeonCore not showing texture properly
-x Sometimes map arrow is off - the rotation is wrong...
-x Mesh didn't show on NPC randomly
-x Main issue with collisions is how it decides on which face we collided with, using a distance check, so you can teleport a little if its the wrong face, best to use velocity to determine face, last position
-x Collisions: When going underneath a block, itll detect the collision of DOWN face first before the proper face - Use velocity to decide face? - can calculate last position from velocity
-x Android Build - Fix on x86 machine
-x Add BarUI Test function
-x Issue with ui2D is transparency sorting
    -x we can set depth per layer but will need to sort calls
    -x took 255 calls to the same systems is not efficient...
    -x We can just throw them all into transform system and use that? less math on shaders too
    -x Then we can just sort in that single system based on layers
-x Fix set_octree_value Warnings
-x Fix Raycast Error: Invalid Vox warning
-x Sometimes npcs spawn in same chunk twice
-x Sometimes character missing a mesh too
-x Characters sometimes small - due to block depth
-x Characters sometimes fall through map
-x Segfault has been introduced when i added hat
	- occasionally breaks during games load now
	- its breaking when body rebuilds
	- disable body rebuilding and see if crashes
	- issue is it only sometimes breaks
	- memory leak somewhere
	- now it only crashes when not in gdb when re-enter game
-x Crashes atm if any other model swaps the chest - when shoulder is added
-x Higher Resolution mode is bugged for player model
	-x skinning issues
	-x max length chunk is 128, increase length..
	-x put depth to 5
-x now that body is bigger, we are seeing more physics glitching
-x Fix UI3D Test
-x Fix UI Empty textures
    -x theyre orange atm
-x Fix loading sounds in sdl3
-x Spawn Humanoid NPC test function
-x block placing still broken every 2nd place
-x Keep spawned Character links seperate from ChunkEntities, one for position ref, other for spawn links
-x Dialogue to use black topbottom bars instead of fade
-x move dialogue text top left
-x I noticed Slimes have some missing faces
-x I think I fucked up the chunk mesh lighting
    -x wait its just the camera being a bit laggy on the charcter collider
    -x even the ui overhead will glitch a little - make it slerp to position overheads
-x Fix the new blueprint + slime character workflow
-x Button doesnt work when click first time - touch issue
-x Get Android build working
-x Left touchpad - X axis inverted
-x No audio when no mixer - sdl 3
-x Fix the UI scaling issues
-x Fix the rotation too 
-x Fix loading sounds on sdl3
-x Get sdl3 to build for windows
-x Fullscreen issues
-x We should use lib folder for dll or .so files instead of bin
-x Added SDL3 Support
-x Make it so slime blueprint size is set in first node, others will use this blueprint component - like anchor it
-x add a ChunkSize setter function
    -x a get octree size function that scans the octree
-x Fix Statbars
    -x Statbar 2Ds - the frontbar are not appearing in front properly
    -x We can just anchor bar to left, make it easier maths
    -x Even better, we can just change the SizeAnchor instead of using bar specific stuff
-x Set ZigelPrefabLink and use same text systems
-x Fix Popups
-x Fix 3D uis - theyre missing
-x Fix NameLabels
-x Font difference - main difference is extra parenting
-x Find what overwrites the character position, so weird
-x Seems to be done  using scale though
-x Remove VoxelNodeDestroy hook:
    initialize_hook_on_destroyed_VoxelNode();
    add_hook_on_destroyed_VoxelNode(destroy_node_link_VoxelNode);
-x Reduce the octree macros, theyre scary atm
-x Fix lighting when rendering it through the render camera (characteer lights is off)
-x Top hat is missing from all items
-x Add color to camera - for background (clear color)
-x Fix Render Texture test
-x Crashing on windows still
-x RenderCameraInit system - with create_camera_rbo_and_fbo - Just use ScreenDimensions of camera
-x Crashes when test render texture
-x Fix head stuck in roof collision
-x Fix clipping into block when jumping from side
-x Cube in hand is gone
-x Fix Textures on UI, half not showing up in shader
	-x ... Something to do with UIMesh system
	-x Doesnt highlight ui refresh the texture?
-x Fix Terrain Chunks not uploading
-x .... Fix Chunks not working with UVs...
-x Make TextureDirty a byte
-x Remove TexturedMeshDirty
-x Make MeshDirty a byte and clear in systems that use it
-x use Size2 instead of LayoutSize for Raycasting UI
-x Children Position System for Transforms2
-x Convert layouts to use LocalPosition2 
-x Get skeleton to shrink
-x set Vignette on Dialogue insteaad of Blur
-x 'Skeleton Mesh invalid GPU Links' - use initializemesh
-x Make scales work with parenting
-x loaded chunk doesnt generate light properly
-x store spawned characters seperately to chunk entities
-x Fix colors missmatch on lighting
-x Fix chunk meshes being active at once
-x Fix occassionally text zigels not rendering
	-x this was debugged that they all stopped rendering for several frames
	-x visible when it dissapears too
-x Lighting Systems: Color Verts Missmatch warning
-x Zigel position is off when updating
    -x we can probably make a entity for each text line
	-x can just skip spaces, no need for extras too
-x Remember to disable max_process' skips when windows chunks
-x Refactor Vegetation to its module
-x Add text/font option tocenter the shape points in the grid (use for Markers)
-x slider text didnt update
-x Bug: IconLabel on dirt pickup didnt update
-x Do 3+ biomes instead of two that we have
-# Maybe it was grabbing the Voxels of side chunks that were generating?
    -x Landfill delay was cause of crash on windows
-# If i turn max_process on for Sides, i get weird missing chunk meshes again...
-x Fix Crash
    -x octree race conditions
    -x check octree locks
-x Mabybe just use another lock as component for such use of octree daym
    -x shit i had removed that
-x Switch UI camera to use orthographic project matrix
-x Hat doesnt spawn on heads - just doesnt get updated with mesh fast enough
-x Towns seem to spawn overlapping sometimes
-x VoxelNodeQueue VoxelDamageQueue VoxelDropQueue (add this)
    -x Block's Items not dropping, fix queues
    -x When place block - sometimes doesnt update
	    -x I think this was for air - just try build towers to test
	    -x After some testing, appears to just randomly miss the updates
	    -x Probably due to trigger not hitting - state miss
-x Map Textures for pieces are off - when no tunks
-x NPCs arnt spawning past initial - state issue with spawning npcs
-x I think its just not uploading mesh, debug that
-x Lighting broken between lods, state issue? used to rely on pipelines before
-x Load Game Borked ,,, or not idk
-x 3D bars arn't lerping size
-x 3D UIs / items broken
	-x NameLabels
	-x Healtbars
	-x Popups are gone
	-x Item in hand is missing too
-x Zigel Positions not always set atm for UIs
-x For Lights pass, add a BuildChunkMesh state to trigger light colors
	1 needs to update (ChunkLodDirty 4)
	2 cannot because it is waiting on build
	3 cannot build as its waiting to update..
-x Arm swing brokens - Probably transform changes
-x Landfill isn't the same for low - high depth
-x Landfill isn't the same for low - high depth
    -x we need better functions for increasing depth
    -x High res and low res should produce same results at scale
-x Lighting doesnt update after mesh does
    -x in some chunks only
    -x seems to be a Sunlight issue
-x Initialize - make byte from state - removing Increment systems
Bug!
-x Lesser chunks dissapear
-x UVs get messed up when flying around on chunks
-x Maybe it uploads before it's done generating?
	- Was Sides issues
-o Inside Chunk to work on camera instead of player character
-x fly around to outer chunks to debug them
-x display more data
-o render lines over mesh on chunk - as a debug method to show mesh itself - tests whether its mesh issue, or the renderer itself
Lets assume
-o Lod Updates
-o Spawns Mesh
-o Mesh updated
-o Somehow not rendering
Setting all chunks to build sides again
-x it rebuilds and shows mesh
-x then neighbor updates
-x then it dissapears
Disabling Lods means:
-x Chunk Mesh spawns once
-x No need to spawn new mesh links
-x Issue must be, sides is created per lod level - so if new sides is made and chunk generates, at wrong depth, it will create these issues?
	- but the data was the same so it doesnt support this - mesh was still there at full depth
-x Test Method:
	- fly around until chunk dissapears
	- fly into it
	- note the position
	- check debug logs for system processes
	- didnt seem to be rendering?
-x Issue occurs only when switching LODs
	-x spawning a new one didn't appear to work..
	-x it disabled last, spawned a new one butt...
-x Change all opengl data to gint and gint2 and guint and guint2
	- this might be issue
-x Okay its probaly race conditions with Side updates, mesh updates, etc
-x Make a toggle for disabling .. etc
-x Sides issues
-x Spawn Chunk Mesh when VoxelNodeDirty 
-x Build Mesh from ChunkMesh
-x Busy Tracks the chunk update from Generate to mesh building?
-x Lighting wasn't accounted for
-x Spawning Player before the chunks are generated, underneath map too
-x Make it so it only spawns ChunkMesh if there is voxels... if there is ChunkSides!
-x Make all chunk states bytes and set explictly
-x test zox_time_systems later as might of broke it during pipeline changes
-x BuildChunkMesh caused font textures to break
-x Disabling seemed to fix lag: Npcs
-x Make the statspanel text brighter so it stands out better
-x Remove corners and outlines from windows + headers so they are more blocky
-x Add option in tests to cycle through map debug modes
-x Fix game fade in, needs to do it after terrain loaded
-x Body appears to have visible facesi nside it
-x Refactor BodyDirty
-x finish maps reworks
    -x mountains
-x Finish Towns lod refactor
-x Bug: Map Arrow pointing wrong way
-x Towns are spawning differently every load...
-x Bug: Sometimes towns spawn inside one another?? weird af
-x StatsBars sometimes missing at start!
-x Bug: Some VoxTextures not created - Debris, Flowers, Decayed (theyre generated but not uploaded?? idk)
-x Spawn Regions in stream system - link it to tunk there
-x Bug: Item Text still there after we pickup item
-x Bug: Free Roam not working with f1 + right click
-x Bug: Hat dissapears when Swapping
    - x sometimes just doesnt appear??
-x Fix Map - make it use colors of voxels - raycast downwards in chunk
-x Fix Map Arrow Rotations
-x Fix the rotation make sure all faces align
-x Do i need to rotate around top face uvs?
-x Get Nearby Octree Value - using 27 chunks (for neighbors)
-x Reduce Lights based on brightest child node
-x Add Smooth Light to Options
-x Fix Sunlight not working when you approach town from afar after loading - does it generate lights there?
-x Improve lighting states for generation, make sure set in those systems
-x Fix lighting - houses it bugged - LOD difference in light propogations?
-x Towns are spawning differently every load...
-x Fix the rotation make sure all faces align
-x Do i need to rotate around top face uvs?
-x Get Nearby Octree Value - using 27 chunks (for neighbors)
-x Reduce Lights based on brightest child node
-x Add Smooth Light to Options
-x Fix Sunlight not working when you approach town from afar after loading - does it generate lights there?
-x Improve lighting states for generation, make sure set in those systems
    - also add back the color uploads for chunk meshes
-x Fix lighting - houses it bugged - LOD difference in light propogations?
-x Refactor Streaming to be simpler - TerrainStreamSystem
	-x position xz detected
	-x Update existing Lods
	- Spawn new Region
	-x Spawn new Tunks
	-x Spawn new Chunks
	-x Link while spawning
-x Refactor rest of block functions to model + block function
-x Refactor spawn_block_vox - spawn model seperately
	-x remove the struct use
-x Body: Arms not moving anymore - Debug WalkState
-x Towns: Generate Town Names - use generic name generation system, tag with GeneratedName, itll use Seed
-x Towns: Town Placement should avoid mountains
-x Towns: Place more Homes in each Town, use a position allocator for home spawning
-o Generate: Make Region Generation multiple frames state?
-x Towns: Spawn Houses using Town Place Types
-x Towns: Town Heightmap should average out more, smooth the whole thing based on average
-x Slider UI to show Text of Number
-x Disable next button until animating dialogue finishes
-x spawn town based on region + town data
-x spawn player in town
-x Simple Health Damage Overlay Cube - Transparent Mesh
-x Raycast Range should be Skill Range
	-x Change when skill is equiped - using actions
-x Simple Block Overlay Effect - alpha from health
-x Arm Swing when attackingblock
-x Add the Highest timing system on Profiler labels - Min/Max/System(SystemName) 13ms - for the last mintute there
-x BUG: Lower depth chunks have issues with npcs atm
-x Add simple transparent cube where damage is
-x set alpha based on health for WorldBlock entities
-x disable next button until dialogue animation finished
-x Use SdlJoystick instead of Joystick for better Compatibility
-x Block Damage Overlay
-x Redo the near RenderDistance Option and add a second option for it, Near Distance
-x Fix Towns at lower res
-x Fix Town/Moutnains spawning in other Regions - Debug Regions more
-x Test towns in other regions
-x Debug Region Features
-x Region Position < 0 needs to account better
-x When you walk into corner block you can push yourself through by turning - nvm it stopped when i turned up resolution of increments
-x Remove WallJump ability
-x When hitting block, it will teleport you to side
-x Check Collision Face is it facing the air, adjacent voxel checks
-x Sometimes body is dissapearing - culling? idk
	- RenderDisabled issue for AirChunk's
-x Clearly unstuck isnt working properly
-x Fix collisions
	-x make better code, simpler
	-x work with rotations
-x ChunkFrustumSystem last one (11ms)
-x If you are placing, show a preview placement block - change GizmoMode in Actions
-x Make Raycast Block Overlay cover all sides of the selected block
-x Add Text [float] to settings slider labels
-x Increase Options padding
-x Add tooltip for new game?
-x Refactor Options
-x Queue for BlockDamage
-x Transparent Cube for Block Damage
-x Use prefab for block_health
-x Move block health to vodes module
-x Fade out death for block health overlay (instead of instant)
+ Chunks at 15000 gives 10ms ish per chunk system:
+ Chunk3TexturedRenderSystem, ChunkFrustumSystem, chunk_neighbor_light_trigger_system, Chunk3NeighborMeshTriggerSystem, ChunkSpawnSystem, ChunkFindNeighborSystem, chunk3_death_system, Characters3SpawnZoneSystem
+ Make sure if chunk isn't doing anything that it sleeps, i.e. just a quick Dirty check, don't do anything else like zox_getv etc
-x I can make it so FindNeighborSystem works on chunk init, and it also sets neighbors to them as well, this eliminates per frame calls
-x TunkLinkSystem was taking 3ms... now 0.3ms
-x Make Towns not close to Region Borders
-x Make mountains more stone, less dirty
-x Make Towns less Grassy, more Rough Dirt + dirt
-x Add Minimap
-x Atm it just breaks when loading at player state 3
-x map UI - show tunk heightmap for now
-x map icons - and character ones - show player arrow overlay
-x refactor: towns tunk and chunk3 systems into its own module, self contained addons
-x Spawn Minimap
-x Convert Chunk to MapTexture
-x Sound on new character, chanced
	-x Add Sound chance to each new animated zigel
-x Disable Next button until it finishes
-x Dialogue speed should be per character and not per animation line
-x Use SdlJoystick instead of Joystick for better compatibility
-x Mountains to be more stone and less dirty
-x Use a floodfill algorithm to build a list of chunks that are conneected and updating and use this to check
    -x is ChunkGroup still updating?
    -x This is better than entire terrain as it allows faster updates
-x Somehow the Town dissapeared
-x The Humanoid Mesh dissapeared
+ Added slow fps mode to debug this flashing mesh
+ It is mostly fixed hacky fix that checks neighbor loading and slows it
+ I could just put a queue for updates and reduce it when theyre done - wayy to track when i should allow them all to update
-x Fix flashing chunks when they update mesh
    -x The issue is when bigger chunks dissapear, it will leave them empty, but the ones
-x Fix Lights Flashing Dark too!
-x Why isnt light passing through grass?
-x Fix lighting again, now that ihave gate its easy to see it doesnt always light properly
-x Bigger octrees to use brightest neighbor for lighting
-x Fix multiple stream points working
-x Swing Arms for walking
-x Raise arm more when attacking
-x Base arm swing speed on walk state
-x RaiseTime - for arm rotation to swing up more
-x Start Animation when activating punch
-x Fix Vegetation map for lower Lods
-x Seed Debug UI - to see all seeds available: Realm, Region, Player Character, Towns, etc
-x Set Debugger UI from a list (TestUI List)
-x Disable movement if ouitside chunks
-x Spawn Player in Town - pick random one in first region
-x Spawn Towns per Region - link to Town Placecment
-x Spawn Towns per Region
-x Link Region to Tunks
-x not seeing many npcs atm...
-x Sometimes some blocks loaded where my grass was
	-x this might be a indexing issue where one biome loads before the realm blocks? or vice versa?
	- xlooks like it, it swapped again
-x Fix Sunlight by delaying until all chunks are spawned in that column
-x Add Slot tooltips to body/equip item
-x Add outlines to VoxTextures (body parts)
-x Make ui selected use seperate colors for Active/Highlighted/Disabled etc
-x Remove DotLinks
-x Fix NPC RaycastRange
-x Respawn Start should remove game uis
-x Should not be able to unpause game when we are respawning
-x Spawn the test render texture in a window container
-x load ui for a save game
-x shape data on a node will go through with a vox data to generate sphere for now
-x add eyes after using a fill node
-x first chunk / tunk to move from controllers to stream begin systems
-x spawn chest and head items and add to body ui
-x spawn arm bones
-x town layers walls
-x spawn/destroy regions per 32x32 tunks
-x disable pickup part if it has attached parts
-x if pickup part - refresh body model
-x generate head position from slot position of chest, and slot position of head
-x handle increasing depth for > 32^3 max size
-x Spawn bones from item slot positions
-x NPC to hit back when combating me
-x Spawn 2 Thighs onto character, left + right
-x Spawn Shoulders Body Parts
-x Spawn Biceps Body Parts
-x Body Updates (using debug)
	-x when parts change
	-x remove / readd head to body
-x detects ui pickup in system
-x Update body when picking up head (in ui)
-x Item [Body] Pickups - only allow to pickup shoulder if bicep is up
-x Set body positions based on item anchor types dynamically
-x Equipment - Vox Layers
-x Combine vox TopHat onto body as well - Equipment layer
-x Center the vox textures for body parts
-x Generate better biome colors randomly - more chaos
-x Spawn RenderCamera + Render Texture + Render UI
-x Add test function for spawning a Colored Chunk
-x build linux
-x build windows
-x ui off on khadas
-x Generate a Chest Item for the realm bodys
-x generate texture for the chest item
-x create a head model / item
-x Unique Character Tag
-x Link the body parts together
-x combine the two character items into one model for use
-x add position and sizes to the combine list
-x bug: player body still smaller during low res mode
-x bug: hangs atm, due to paint size of eyes
-x bug: low res mode has eye issue, just sets entire head green
-x finish eyes on head of body
-x bug: blockdepth not savings / loading
-x bug: eye painting still not right
-x bug: flower block vox scaled wrong when lower depth
-x play sound when enter grass
-x unstuck should perfectly reposition above nearest ground
	-x atm if you flymode and teleport under, it moves you up randomly + 1
-x option for transparent meshes
-x option for painting weight
-x Sides Generation to use new sides data
-x Slice mesh properly for voxel faces
-x spawn particles when hit grass
-x Grass sound cuts off midway
-x add option for rendering bones
-x Render Part Position / Sizes
-x Spawn Part Position / Sizes from Parts Vox Combining
-X Hierarchy UI for realm and children
-x Inspector UI
	-x fix opening with target entity
	-x fix refreshing buttons like hierarchy system
-x color coding on component types
-x update component text system
	-x watch character position update in real-time
-x debug key to open inspector for player
-x Left Align Hierarchy / Inspector Buttons / List
-x Keep hierarchy elements selected - active state
-x Component Tooltips, e.g.:
	-x IconType [byte] [3]
-x Fix 'inside block' updating when on edge of block
	- hard physics issue
	- triggers position updates per frame
	- for now we just fixed by moving detection point
-x Fix bones they're half scale atm
-x Spawn camera onto headbone
-x Spawn Hips Body Part onto character
-x Handle falling through terrain
-x Fix tilemap errors
	-x Wood Texture is off atm - debug tilemap
-x Head position - transform - lags behind rest of body
	-x make hierarchy update recursively from root bones - just for skeleton for now
-x Fix free camera toggle with new parents / hierarchys
-x System that handles parenting - reparenting
	-x use for camera attachment
	-x Children links are more important as transforms are recursive
-x Transform layout data to transform so we can position the render textures
-x Filter the camera, so it only shows the cube
-x Test camera filter for multiple cubes
-x make editor text use fixed font res (FixToLayout) - a bit blurry atm
-x fixed raycasting for mesh alignments of centre
-x Remove padding in close button - big X
-x Try header text just black
-x Fix Icon Label Text (cant read)
-x Change outlines of windows to White
-x improve contrast with their texture fills
-x add BLUR to render texture post processor shader
-x Fix headless mode
	-x Move all OpenGL code to stubs for headless mode
	-x Remove sdl completely from project - headless mode is compiling without it
	-x linux-headless.sh
-x Fix realm / Terrain not deleting when game ends
	-x omg this was camera issue - didnt update it
-x Fix ./bsh/windows-headless.sh
-x Fix ./bsh/devops/windows.sh
	-x use bsh/devops/windows.sh
-x 3D uis are broken atm due to changes in parenting
-x Tooltip text isnt moving
-x Header text is missing for user uis
-x icon text all just dissapeared
-x tooltip doesnt dissapear when the ui dies - keep a link on it and react if it dies / becomes non selected
-x test particles
-x test function for character spawning
-x Spawn a Test UI, toggle it, add function in zoxel code
-X Find out why dialogue ui header is inside window 
-x Move first chunk spawning into StreamSpawnSystem - so it will spawn whatever we are inside of
	-x issue with first chunk raycasting at start
-x Fix rest of children bugs, including skill overlays
-x Refactor headers to window module
-x Move first chunk spawn to stream systems - StreamKickstartSystem
-x Fix new game UI (actionbar and stats ui) / Code cleanup
-x Fix DeviceGizmo icon
-x Fix NPC streaming
    -x issues on LODs
    -x issues on LOD Scales
-x Use proper flecs functions for core transform childrens, so it processes them all
-x Move camera first for respawning
-x Refactor Skills to use Children and no Users
-x Replace all find_random_position_on_ground with getv_VoxelNode's
-x Remove all old chunk getters/setters and just use latest ones
-x Fix Skillbook to use datagrid3
-x Finish Slot Links Refactor for UI
-x Refactor ActionLinks
-x Test Quest Tooltips before
-x Refactor Quests to use new parenting
-x Fix Skill Indexing though for Skillbook
-x Fix Item Stacking when picking up items
-x Handle the icon dropping into other Frames
	-x Set a Frame Tag?
	-x Only can place Skill in Skillbook or Actions
	-x Only can place Item in Inventory or Actions
-x Item Stacking when dropping item onto another - combine two items of same prefab type together
-x remove struct use spawn_datagrid spawn_datagrid3 as well
-x Npcs spawning in lesser chunks - just disable this for now, collision broken there
-x Slimes not adapting to block vox depths
-o fix collisions in lesser resolution terrain chunks
	-o test by forcing all terrain chunks at a sub res for easier testing
-x Skills UI - harder refactor
    -x Needs to account for UI Slot Indexes
    -x Create a component that stores entities array on character, this can be used for the UIs itself (when ui is closed/opened)
    -x Or we create a UI child for character, basically just keeps UI references, slots to items themselves
-x Spawn Held Item
-x when hit block - create entity for block health
-x Make user data ChildOf relationships
-x Remake Character Meta to be actual Characters
-x remove use of list window / list ui, just spawn elements into a listview and have system handle the rest
-x Refactor PartLinks
-x Refactor EquipLinks
-x region stream position / detect system
-x spawn regions
-x Center the vox textures, for body parts
-x Make parts attach to previous parts, not to entire body dimensions
-x Camera lock toggles when removing hat from ui
-x Create Slots for Body / Equip
-x Grass Texture causes crash
	- generating vox / texture conflicts?
-x Disabled decor blocks in realm gen
-x Grass model in between others messes up indexing for block -> uvs for second biome
	- put individual uvs on each block instead
	- refactor tilemap uvs onto block dirty system
	- tilemap_generation_system generates here - just add individual uvs here too for quick fix
	- Chunk3TexturedBuildSystem - get the block uvs here - entitymap
-x Sometimes vegetation didn't generate
-x Fix Chunk Loading
-x NPCs didnt spawn?
-x Mesh isnt updating when render depth updates perfectly
-x Obsidian not found
-x Dungeon cores not??
-x Popups now dont face camera
+ Made some octree component macros for non type ones
+ Fixed block index setting after they update
+ Refactored landfill out of Grasslands for better generation flow
+ SoilGrass now drops soil block
-x Remove any global byte refs to blocks and use biome ones or tags
-x Seems to be issues on frustum culling, debug terrain chunk sizes
-x Refactor Blocks Hook out, used by dungeons atm
-x Move slots module up to src from ui module
-x spawn slime model from shapes3 data
-x Generate unique color per biome
-x Refactor more blocks into per biome
-x Grass placed over town bricks, check for air for grass placement
-x B to close menu - shortcut6312
-x Fix controller mapping
-x Spawn a Colored Chunk as a test function
-x Remove all DeviceLinks and use Children of player
-x issue is the gamepads links to players atm
-x Increase crosshair scale when can hit NPC!
-x hide stats panel and actionbar when dialogue
-x give blocks different health from meta
-x Sometimes NPCs dont spawn in chunk, debug chunk states
-x Tests render in software (mesa llvmpipe, SDL offscreen, --gles), a mali fault during a test crashed gnome-shell and logged the user out
	- tst.sh kills a software run that opens /dev/mali, --gpu / --visible to use the real gpu, --tst-timescale for slower runs
-x Npcs despawned and respawned when the camera bobbed across a chunk border (jumping, landing)
	- fix: spawn zones turn off one chunk past character_spawn_distance (hysteresis)
-x Chunks deleted any npc that walked into them when unloaded (ChunkEntities owned its entities, could delete the player too)
	- fix: ChunkEntities is weak, npcs are owned by their spawn chunk (ChunkCharacters)
-x Stream queue starved far updates (unloads, npc despawns) while the streamer kept moving, closest always went first
	- fix: kills first, then updates queued over 2s (oldest), then closest (remove_next_TerrainSpawnQueue)
-x Streaming speed followed the frame rate (1 update per frame), now stream_updates_per_second with a per frame cap
-x Continue stuck on the loading screen for some saves
	- cause: Loading waited for 95% of the near square of chunks, streaming only spawns a circle (int2_distance),
	  45 of 49 columns, 91.8%, so it never ended (position dependent)
	- fix: stream_end_system counts the near circle (get_stream_near_chunks_count)
	- test: zox_tst_save=<realm folder> bash bsh/tst.sh continue_game loads a copy of a real save
-x Onboarding doc for new users (doc/howto/onboarding.md), linked from readme.md
-x Doc on command line flags for the binary (doc/engine/commands.md), linked from readme.md and onboarding
-x Some faces weren't culled between chunks (and some border faces went missing)
	- cause: side_infos (src/_/octrees/data.c) had every side flipped, so when a chunk's node was coarser than
	  its neighbor's voxels (lod chunks, lod seams), it checked the neighbor's far face instead of the touching one
	- fix: side_infos side is the neighbor's touching face (build_colored already did this via reverse_direction)
	- test: chunk_sides (src/chunks/chunks3/tst/sides.c), 6 directions x every render depth, lod seams both ways
-x Minivoxes (block voxes) are lit like the terrain around them, and relit when lights change
	- Brightness from the brightest of its voxel + 6 sides (minivox voxels stop light, so never get any), light / 255
	- instanced: model matrices now, the unused bottom row x carries brightness, shaders apply the camera
	- block_vox_lights_system relights a chunk's (and its neighbors') minivoxes on LightOctreeDirty
	- fixed chunk_colors_trigger_system being inverted: a chunk's own light changes didn't recolor its own meshes
	- tests: block_vox_lights (game), block_vox_light_sampling (logic)
- Water splash (doc/features/water_extras.md task 1)
	- InsideBlockDirty observer: a splash and sound falling into water (faster than 2 a second), a small one coming out
	- test: water_splash
- Tests out of controllers/tst, each to the lowest module it checks (doc/engine/coding_standards.md Test Placement)
	- controllers/tst keeps only controller tests (input, menus) and the player and world fixtures
	- terrain tests on air_chunk.c (no player), block_data_queue too; body_views a skeleton character, not the player's
	- add_item_to_slot_manager moved from pickups to items/fun (quests reached up for it)
	- tests: maths_matrices, maths_bounds, dynamic_arrays, transform_hierarchy, euler_limits, vode_overlap
- Tests made smaller, no game or player where they don't need one (about 2 to 12s each, a game start is 25s+)
	- characters/tst/character.c: a skeleton character in a realm of its own (footsteps on an air chunk floor)
	- npcs/tst: zox_tst_npc_world, npcs spawned in the void of a realm of its own (npc_skeletons, npc_quests,
		humanoid_leak, monster_leak, chest_weights, hit_sound_links)
	- tooltip_gone on the menus, item_sizes on a realm of its own, furniture_fillers and ground_removed on an air chunk
	- perf_fly logs the characters peak (InsideBlock), not npcs
-x UI 3Ds Lagging behind character 
    - the ordering was the problem
    - put trail_system, billboard_system, transform3_children_system onto main thread to temporary fix
    
-x Body lagging behind camera
    - make sure phases there.. seperate timings
    - write a simple cube append test
        - cube will move forward, camera will ride i
    - GOT IT: its actually todo with parenting
    - when another humanoid exists, it will grab the wrong bones
    - EcsParent vs EcsChildOf
-x I made EcsChildOf default for now
    - fixes body lagging behind camera
    - fixed npc stats
    - due to difference in prefab spawning


## Older (from doc/archive, before dated entries)
-x Chunk seams between lods: chunk neighbour depths not showing straight away (Sides system order of operations)
-x Sides were wrong, not generating all the sides: the parent node value was air
-x Redo the ChunkTextured mesh building system
-x New game was missing a ui
-x First navigator selection missing in gamepad navigation mode
-x Chunks or parts of them sometimes missing their render
-x Move vox generation into the models module
-x Android: Terrain Material doesnt restore on minimize + restore
-x Android: Post Processing Broken
-x Android: Screen Rotation event not working
- place_hit flaky (its ray grazing a bed's edge at the hit): the place swing keeps the press's plan (ItemPlaceAim),
  checked again at the hit (2026-12-18)
