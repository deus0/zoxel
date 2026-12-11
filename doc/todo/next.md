# Zox Next

Refactors (after the build work, before the test work: healthy code first):
- cleanup old / dead code: only code already implemented another way (a duplicate), not unfinished work (neurals, 2D)

Tests:
- the test level never shrinks the terrain: tst.sh adds --tiny to every test, which counts as a size from the
	command line, so zox_tst_level_terrain keeps lod far 3, y 3 (63 chunks; held_item 145s of cpu on a core). A fix
	lets it shrink --tiny (far 1, y 1); xr_sim_eyes then fails (its ground under the horizon): check what each test
	needs before applying it
- gpu restore should register both opengl / vulkan as tests
	- the binary / shard needs to respond to this when building
- cleanup tst folder, each module should make a sub folder with its test output
- cleanup bin, move tests to tst/bin/
- reorganize bsh folder, theres alot of loose files, needs more folders
- minimize bash files etc
- fix githubs tests page (pages project) - atm shows no tests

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
