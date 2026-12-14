# Zox Next

## This week (to 2026-12-17): bug fixes and polish, no new features
- headset tests before VR is wrapped up: multiview with a moving head (real tracking), the Vulkan build (both eyes
  upright, fps against GL, its multiview), the battery watched (doc/howto/playtest.md)
- VR UX from the play tests: triggers only click in pointer mode, one game window at a time, the action bar kept
  in the game menu, stat bars on the right wrist, debug hands with fingers on the menu (in work)
- VR rendering: post effects (outlines, bloom, tonemap, HDR) as settings in VR, defaults as desktop (in work); the
  street lamp's scale, chunks and block voxes fading in (in work)
- stress tests on fixture blocks (no game data), a stress test kind (tst.sh stress), perf_stream_game; then the
  links table rerun quiet and merged if it holds (doc/plans/octrees.md)
- inputs: an audit and a plan for fewer, cleaner input actions and the controller systems that read them
- bugs.md: its test fixes and game tests to reduce, the light flood crash, place_hit's aim; kept up to date
- Moss: bigger contexts (64k, 128k) for grunt work
- placing: the block goes in at the press's cell (where the preview was), its rules checked again at the hit
- vox blocks fade out as they stream out: popped out first as a detached copy (as cracks pop one out), the copy
  fades then is deleted, the vode removed at once as now; loaded again mid fade, it fades back in; a chunk deleted
  outright (teleport) takes them at once
- outlines: a cheaper pass as a second option, compared by screenshots after the user's VR look
- quadtrees (collections/quadtrees, doc/plans/tunk_quadtrees.md): the module and its tests, then a worktree trial
  of tunk maps on them, by node not by sample
- after quadtrees, CI's failing tests (the 2026-12-14 run): rerun each in its module build as CI does, then Moss
  fixes the ones still failing, one a run: block_break_dispatch, bone_rebuild, icon_clone, mask_select, model_shapes,
  placement_preview, place_mesh, place_mesh_top, sky_clouds, slider_track, slime_tentacle, text_fit_grow,
  text_recolor, tooltip_fit3, window3_placed, window_close_navigable, window_list_clip3, window_list_fit3,
  window_respawn, xr_door, xr_door_down
- then, by Moss with vision: a pot plant block, a home's table lamp a
  pot plant 1 in 5. Its graph as the table lamp's (models/ins/block_graphs.c: a pot of its Color, soil, leaves in
  two greens), a BlockPotPlant tag, spawned by spawn_home_block (gam/zoxel/sys/blocks.c), a case in tst
  block_vox_graphs; Moss drafts it and looks at bash bsh/tool.sh view_blocks (zox_tst_block=pot plant,
  tst/debug/block_views/) until it reads as one; homes (towns/fun/home.c) pick it by their seed

Features waiting for after the bug week are in todo.md ("From next, after the bug week"): first lit blocks then
mossy dirt, xr hands and controllers as separate devices, settings perf tests.


Bugs:
- some windows dont resize with window
	- map ui
		- scale outward and crop?
		- or update which chunks are shown
		- keep chunk pixel distance the same
	- id ui
		- image should shrink based on the % if the side its on
		- text should resize too (its on right panel)
	- mirror ui
		- scale to fit?
- door model + animation
	- doesnt sit properly in the block dimensions when opened etc
- xr was broken, it was only black when i rendered it, must of been a regression
	- trouble to reproduce
- block placement lags
	- move to next chunk
	- place a block
	- notice visible lag
	- a place rebuilt all 6 neighbours' meshes, now only those past the edge it's on (tst perf_place, edit_neighbours)
	- left: the head camera crossing into the next chunk steps the whole stream (doc/engine/experiments.md), check
	  on the Quest if the lag's still there
- pose jump when rebuild body
	- vox model difference
	- e.g. if character becomes shorter by removing feet, it shouldn't move

XR play test (2026-12-14):
- blank icons (tabs, stats, items, actionbar) on the headset; the game menu's 7th tab opens nothing: check again
- the character wedged in a one block hole (a step back frees it)
- no villagers met in town at night, none on the map; xr halves npc spawning (src/xr/_.c character_spawn_rate_max 2)
- later: the 3D huds over the closing lids (only the load ui over them); a calibrate scene

Refactors (after the build work, before the test work: healthy code first):
- cleanup old / dead code: only code already implemented another way (a duplicate), not unfinished work (neurals, 2D)

Tests:
- model_shapes (gam/zoxel/tst/models) back to the engine, a test of general model shapes: it relies on game content now
- the game tests in gam/zoxel/tst back to their modules one at a time, each with a fixture of what it uses
- gpu restore should register both opengl / vulkan as tests
	- the binary / shard needs to respond to this when building
- cleanup tst folder, each module should make a sub folder with its test output
- cleanup bin, move tests to tst/bin/
- reorganize bsh folder, theres alot of loose files, needs more folders
- minimize bash files etc
- fix githubs tests page (pages project) - atm shows no tests
- tilemap in the full game: with the game's 51 blocks its dirt tiles don't match their textures (84 checks), in
  terrains' own build it passes; the tilemap baked before the textures change, or a real bug
- water_flow, oil_flow step on a 0.25s wall clock (~7s), stream_unload counts frames as progress (its stall check
  never fires)

Ponderings:
- coding style: do we need const, it seems to take up alot of eye space atm

## Quest playtest notes 2026-12-14

- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- colours: realms' colours don't differ enough, is the sky set by the realm's colours?
- post processing in VR (the vignette, under water, the fade): its comfort on the headset, wearing it
- XR calibration scene: after a new realm, before the character spawns: a 3D cube gizmo of your body in front of you,
  hold LT and RT for 5 seconds to confirm your arm length (3D ripples round the gizmo's hands as it counts), height
  and arm length labels; a calibrate button in the game menu returns to it
