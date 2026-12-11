# Zox Next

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
- flaky under a full run (pass alone): door_rays (the player waited 110s on terrain loading, 8 shards), stream_npcs
  (once: an inactive chunk kept an npc outside its spawn margin, a race in chunk deactivation), network_join_game,
  touch_actions
- tilemap in the full game: with the game's 51 blocks its dirt tiles don't match their textures (84 checks), in
  terrains' own build it passes; the tilemap baked before the textures change, or a real bug
- water_flow, oil_flow step on a 0.25s wall clock (~7s), stream_unload counts frames as progress (its stall check
  never fires)

Ponderings:
- coding style: do we need const, it seems to take up alot of eye space atm

Polish:
- run performance tests on git and add to reports
	- new section on pages
- visual fly test, watch the camera fly, show a graph over the top of fps
	- camera just flys through world
	- visually see the speed ups
	- /flytest - opens a window with the render texture to this test camera - running in a seperate thingo

Bugs:
- if i have questlog open, the quest doesnt add properly when i get a new one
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
- npc labels should only be spawning when near npcs
	- like 8 range? half a chunk distance
	- atm they all are visible
	- they should fade out, a fade distance .5-.75 chunks away
- pose jump when rebuild body
	- vox model difference
	- e.g. if character becomes shorter by removing feet, it shouldn't move
