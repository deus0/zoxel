# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 0. Highest priority
1. [ ] [saves] lag and crashes since the saves work: loading a save stalls its frames (the Quest's GL build: sim
      150-570 ms a frame, 2 s at worst, 3 then 31 of 125 chunks after a minute, a tiny save: realm.txt and
      blocks.txt only); found on the desktop (--continue --profile on a copy of the save), fixed, then rechecked
      - 12-21 not reproduced on the desktop (release, a tiny save of realm.txt and blocks.txt, --continue against a new
        game, profiled): Vulkan loads in ~1050 frames at 121fps, slowest 71ms, then plays at 98fps, slowest 24ms, the
        same as a new game (99fps, slowest 70ms); GL warm the same. GL's first launch (an empty shader cache) stalls
        4.3s on vox_gpu_count_system and 2.3s on vox_gpu_mesh_system, its shaders compiled at first use, a new game
        too. Next: the Quest with --profile on its save (or its save pulled off it), the stall may be its driver's
3. [ ] [xr] Quest baseline playable: its slow frames 20fps in release (the perf tests were terrain alone, not the
      game: perf_stream_game and an XR run instead). Its defaults done (xr_lower_graphics_defaults): post processing
      off for now, fades on (its near chunks are closer), fewer npcs (wild 7.8 to 5.9 round the player); next
      optimise till it holds
      - 12-21: a Quest profile (release, 4000 frames): the cpu's frame 10.1ms, the headset showed 27fps in the house
        and 84 outside: the gpu's the limit there. Spikes: skeleton_mesh_gpu_system 68ms once (a character's mesh),
        basic3_render_system ~30ms in three frames, viewport_clear_system 20ms once
      - 12-21 in work: the profiler's raw export (profile <name> / profile end: frames.csv, systems.csv, names.csv
        in tst/profile/<name>/; doc/design/tools.md), the gpu's frame time (vulkan timestamps), the cpu over every
        thread, memory, entities, draws and indices; bsh/tools/profile_summary.sh sums it up (fps, 1% low, systems
        by average, the 10 slowest frames whole). Next: tst/vr/perf.txt on the Quest, the town's middle to a house
        (goto town / goto house)
      - 12-21 the walk after the body meshes' split (tst/vr/profile/town_walk): 80fps, lowest low 8fps (131ms, frame
        2268): combine_vox_system 85.6ms (model_grids.md goal 4, in work). Its cause too, a town's arrival: frames
        2264-2270 (7 frames) terrain_characters_spawn_system spawns the town's npcs (17 bodies: bones, equips, clothes,
        body combines) with its chunks' vodes (225) and meshes (~400): ~750-1200 commands a frame, merges ~19ms and
        observers ~20ms each of those frames (the walk's only frames over 20ms of both). Which observers and
        components: a rerun with --ids. Fix to agree on (spread the npcs' spawn over frames, or cheaper observers)
6. [ ] [parts] a body's combine off the Quest's frame (65-127ms a body, its 1% lows in a town: tst/vr/profile): the
      clothes' bone resolve is half of it (10ms of 21 on the PC, 23 flood layers over 43k voxels). General fix: the
      bone octree's weights grown by a cellular automaton through the mask's open spots, one rule for every part and
      garment, at any depth (doc/howto/mistakes.md, niche solutions); its placing (8ms) and bone write (4ms) next
      - grids, 2026-12-21: parts unpacked once, the body placed in a grid and built once (octree_from_grid), the
        flood reads only the unset: 30-31 to 24-26ms on the PC (Block Res 6), the same voxels and bones
      - looks wrong in game: moving the arms moves the shirt's torso. The bones follow the mask; the shirt's sleeves
        are as deep as the torso at Block Res 6 (a slab at each side, its slice in tst clothes_res6), so they swing
        with the arms: the shirt graph's sleeves to fit the arm (an art pass)
      - parked: one garment fitted to each wearer, its fits cached (doc/plans/clothes_fit.md)
      - clothes fitted per build (gear_builds_spawn, combine_fitted), bones grown from the body a part a turn,
        stopping at air and set bones: lands at finer Block Res (cloth several voxels thick); at Block Res 4 the cloth is
        one voxel thick, a side and a sleeve one wall: pose the character models (arms out from the torso) for those
      - the player's shirt isn't one of its builds' (a log in build_body_parts: no build model for it, a body of
        build 0.99 0.75 wore the average's, stretched): find why its vox has no build group (npc shirts do?)
      - 12-21 the walk's lowest lows now (36 fps, 28ms): a gpu spike (frame fences 17ms in viewport_clear, the gpu's
        frame 30ms), skeleton_mesh_gpu_system 12.6ms (a character's mesh), a 27ms frame outside the systems
      - valgrind can't run here (the system's libraries use AVX-512): time a system with temporary logs
      - 12-21 next: the combine on octrees, no flattened arrays (doc/plans/model_grids.md goal 5): flattening is much of
        its cost (each part's walk into a grid 1-2ms at depth 7, the garment masks 0.5-1ms); placing octree to octree
        (a part's closed node placed whole) and the bone growth a cellular automaton over the octree. Measured so far
        (goal 4, PC depth 7 a body): place 3.5ms, bones 2.0 (1.6 as a flattened automaton, branch
        model-grids-combine, held), octree 0.6, bone write 0.6, slowest 9.6; split in two stages, not worth it
5. [ ] [rendering] ray (occlusion) culling of chunks, for fps: a check after the frustum's
      (doc/plans/occlusion_culling.md, its step 0 measures first)
      - step 0 done (tst occlusion_count): rays miss hidden chunks, gpu depth chosen
      - the gpu depth trial built (branch trial-gpu-occlusion 7d62a7f19): no holes, it hides 83% of the house's
        indices, none over open land; 2-5% slower on the PC (cpu bound). Next: the Quest's gpu time first (towns and
        mountains are common), then each eye's own depth pyramid (xr draws each eye in its own pass)
## 0.5 Quest play test 2026-12-21
1. [ ] [xr] the stat pane on the left wrist: its transforms broken on the Quest (fine in the simulator), smaller
      - 12-21 fixed in the simulator (31ee863b3): full stats hide their bars, the pane drew 4x larger (its metres
        per pixel kept now) and hidden bars drew whole (3D meshes ignore scale); tst xr_wrist_stats checks both.
        Next: seen on the headset
2. [ ] [xr] start on the left controller's menu button: pauses and resumes in the simulator (tst xr_continue), an input
      only, no label (2026-12-22). The simple controller's bindings now suggested before the touch's: after it, a Quest 2
      was reported to take the simple ones, and menu to fire on Y too. Next: menu and Y pressed on the headset, the log's
      "hand's profile" lines should name oculus/touch_controller
3. [ ] [xr] the dialogue's size and place, checked on the headset (capped like the menus now)
4. [ ] [blocks] placed terrain blocks fade in (doc/design/blocks.md; vox blocks do, tst furniture_place): shown
      first as a cube fading in, into the chunk's mesh once shown. Placing writes the octree at once (chunks3/sys/queue.c), so the
      mesh has to leave a new block out till its cube has shown (report placed-block-fade)
6. [ ] [ui] a 3D window on a bone as an engine feature and test, not xr_wrist_stats (2026-12-21: wrist
      stats shouldn't be a test, a bone ui3 window should; xr_wrist_stats flaked on CI, 36 to 36 pixels): 1) a module
      test in src/ui/canvas3: a window following a bone entity (FollowTargetLink, FollowOffset), at its offset as
      the bone moves and turns, its metres per pixel kept as its content shrinks; 2) xr/fun/wrist.c placing the pane
      through that path, not its own; 3) xr_wrist_stats out once both hold
7. [ ] [android] black screen and a frozen phone on return from Home (a phone, 2026-12-21), while
      gpu_restore_android passed on the emulator: it only counts gpu links 10 frames after, on the menu. 1) restore
      smoke tests per material on desktop vulkan (no game: render_smoke's fixture, one material each): the time to
      the first drawn frame, the slowest frame while restoring, the screen after like the one before; 2) the cause
      (restoring everything in one frame? the swapchain?) fixed; 3) gpu_restore_android on the phone. First lead (desktop vulkan, gpu_restore_game,
      2026-12-21): the restore took ~8.6s to frames restored (4394 buffers, 170 textures, 173 programs) and left
      1224 meshes drawing where 679 drew before: hidden or far meshes restored too

## 0.6 Started and left open (looked back over 2026-12-23)
In work ones are in [doing.md](doing.md): far regions unloading then continents, sounds, the next inputs steps.
1. [ ] [terrains] far regions unload, a margin past the window: today they stay once spawned ([world.md](world.md) Regions).
      A region holding changes stays
2. [ ] [terrains] continents, 32 x 32 regions each (a setting), one more level on the stream queue
      ([world_simulation.md](../plans/world_simulation.md) Levels), after 1
3. [ ] [saves] a saved chunk holds the realm's time it was left at, so a load knows how long to fast forward. Only edited
      chunks save today: the rest need a stamp as they unload
4. [ ] [regions] a region's height and biome maps beside its climate's
5. [ ] [biomes] worlds look alike: seeds 2, 3, 5 and 9 have the same biome shapes shifted (`bash bsh/tool.sh maps --seeds
      1-12`). Drawn again with the noise fix, then the cause if they still do
6. [ ] [heights] the jungle's heights make a regular diagonal grid of small dips
7. [ ] [towns] roads in pieces: seed 666 leaves out 43% of its links, 343 pieces, the largest joining 8% of its towns. Waits
      on whether roads grow by history ([highways.md](../plans/highways.md)); by region is parked on branch highways
8. [ ] [sounds] [sounds.md](../plans/sounds.md) steps left: the length made ahead from recent frame times, noise vibrato and
      breath while playing (5), old and new instruments compared by pitch and loudness (6), voices (7). The main menu's
      theme still generates by the old functions
9. [ ] [xr] leave a game to the menu, start another: the camera's offset was read after it was removed (fixed with the
      spawn path), never tried on the headset or by a test
10. [ ] [tests] clothes fails by world, a shirt never drawn: seed 3193637593 (3's item 1 has another seed)
11. [ ] [tools] the maps tool's step costs by lod: a span only times a whole system. `--chunks` over 3 x 3 regions passed its
      600s once, on a busy machine: see if it does on a quiet one
12. [ ] [tools] disk: and/ holds 7 GB of Android builds, which are old. obj/ clears its own now (2026-12-23, 18 to 5 GB)
13. [ ] [git] old branches: which hold work master hasn't (settings-reset and the squashed ones look landed), then dropped

## 1. CI green
1. [ ] [tests] a check for tests no suite runs: the full suite leaves headless tests and verified modules' app tests to
      their module's build, one under #ifndef zox_module_universe is in neither. From the runner's own lists (bsh/tst.sh
      list_tsts), a scan of the source can't tell a test's kind (tried 2026-12-23). None now but a stress test

## 2. XR wrap up
2. [ ] [xr] blank icons: every icon draws in the simulator (tst xr_icons, GL and Vulkan), the Quest checked at the
      end; the 7th tab is the action bar's own (lit while it's shown, no window), kept as doc/design/ui.md says
3. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
4. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
      passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles). One path fixed
      2026-12-23: a window closed by resume or death left its frame on, and the next opening opened it again
## 3. Test fixes
1. [ ] [parts] a shirt isn't worn at all by seed: clothes fails at Block Res 4 to 6 with seed 666 (zox_tst_seed=666), the
      shirt's front 447 skin holes of 959 cells, none of its voxels or colours in the body. Not a ripped one (read
      2026-12-22, it has no RippedCloth), and the same at 62ec5299c. Likely the same as the player's shirt not being
      one of its builds' (above): find what the combine drops it for
      - a body's colours past 255 are dropped, their voxels holes (none yet, the player's body uses 23). Agreed 2026-12-24: list
        them all, then merge the closest two halfway till they fit (color_rgbs_merge, then combine_vox_system)
      - found 2026-12-24, for the shirt fitting work: nothing is dropped. The body wears its build's own model
        (part_build_model), the test looks for the item's. gear_builds_spawn gives each build another seed (seed + i * 1209),
        so its colours differ from the item's. One seed for all, and the test reading the build's model, should do it
5. [ ] [tests] render tests' windows: each the smallest its checks need (zox_tst_set_args "--window WxH", app arg
      --window), screenshots 0.73 GB in tst/ (block_vox_graphs, font_glyphs_fill, hdr_bloom, hdr_target, xr_eyes, the
      post processing toggles most); doc/howto/tests.md's render tests section says how
7. [ ] [tests] tests use their own cameras, the game camera spawns only in a game: one behind a test's view still
      draws the whole land (perf_terrain drew it twice, zox_tst_views_only only hides its view); perf_terrain uses
      the game camera till then, back to its own view after
## 4. Bugs
6. [ ] [xr] the options window about 90% of an eye's width on the Quest (62% in the simulator, half to 60% wanted:
      doc/design/ui.md); why the headset's differs
      - 12-21: capped at 35-40% (886c69641), level with the eyes; the Quest play test showed it ~30% wide, all in
        view. Next: the dialogue's on the headset (0.5's 3)
## 5. Features in work
## 5b. Content in work
## 6. Plans and audits
8. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game; then
      the links table rerun quiet and merged if it holds (doc/plans/octrees.md). The kind is there already
      (zox_tst_set_stress), what is missing is a many chunks load on world_only and vox_blocks
10. [ ] [profile] the fps pass at far 8, 16 (the game's setting) and 24 against 11-20, each profiled
      (doc/howto/profiling.md)
      - 12-21: idle at far 8 is pixel bound (1280x720 481 fps, 320x180 830, the baseline's 834): --nooutlines alone
        770, --nobloom 611, yet outlines and bloom both off 526 and --nohdr 529 (a toggle's other path? unsettled).
        Parked for the Quest's lowest lows; the outlines pass first when picked up

## 7. Tidy (after the build work)
## Quest playtest notes 2026-12-14
- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- the calibration scene is in next.md (xr body calibration); 3D huds over the closing lids (only the load ui over
  them) later
