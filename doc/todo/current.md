# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 0. Highest priority
1. [ ] [saves] lag and crashes since the saves work: loading a save stalls its frames (the Quest's GL build: sim
      150-570 ms a frame, 2 s at worst, 3 then 31 of 125 chunks after a minute, a tiny save: realm.txt and
      blocks.txt only); found on the desktop (--continue --profile on a copy of the save), fixed, then rechecked
2. [ ] [rendering] chunk flicker, game breaking (Quest and PC): a chunk's mesh, even the house the player stands in,
      missing for a frame while nothing moves; seen by tst play_still and bsh/tools/blinks.sh, standing at far 16.
      No push till it's fixed
3. [ ] [xr] Quest baseline playable: its slow frames 20fps in release (the perf tests were terrain alone, not the
      game: perf_stream_game and an XR run instead). Its defaults done (xr_lower_graphics_defaults): post processing
      off for now, fades on (its near chunks are closer), fewer npcs (wild 7.8 to 5.9 round the player); next
      optimise till it holds
4. [ ] [rendering] chunk visibility, after the flicker fix (core change: measured first)
      - a tag on each mesh (Invisible is a byte now): the draw queries skip hidden meshes
      - set by better passing to children: a chunk's cull reaches its meshes
      - set by the spawn setters: a new or reused mesh takes its chunk's, never a stale copy
5. [ ] [rendering] ray (occlusion) culling of chunks, for fps: a check after the frustum's
      (doc/plans/occlusion_culling.md, its step 0 measures first)
## 1. CI green

## 2. XR wrap up
2. [ ] [xr] blank icons: every icon draws in the simulator (tst xr_icons, GL and Vulkan), the Quest checked at the
      end; the 7th tab is the action bar's own (lit while it's shown, no window), kept as doc/design/ui.md says
3. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
4. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
      passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles)
## 3. Test fixes
5. [ ] [tests] render tests' windows: each the smallest its checks need (zox_tst_set_args "--window WxH", app arg
      --window), screenshots 0.73 GB in tst/ (block_vox_graphs, font_glyphs_fill, hdr_bloom, hdr_target, xr_eyes, the
      post processing toggles most); doc/howto/tests.md's render tests section says how
7. [ ] [tests] tests use their own cameras, the game camera spawns only in a game: one behind a test's view still
      draws the whole land (perf_terrain drew it twice, zox_tst_views_only only hides its view); perf_terrain uses
      the game camera till then, back to its own view after
## 4. Bugs
6. [ ] [xr] the options window about 90% of an eye's width on the Quest (62% in the simulator, half to 60% wanted:
      doc/design/ui.md); why the headset's differs
## 5. Features in work
## 5b. Content in work
## 6. Plans and audits
8. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game; then
      the links table rerun quiet and merged if it holds (doc/plans/octrees.md)
10. [ ] [profile] the fps pass at far 8, 16 (the game's setting) and 24 against 11-20, each profiled
      (doc/howto/profiling.md)
9. [ ] [collections] tunk maps on quadtrees, a worktree trial, by node not by sample (doc/plans/tunk_quadtrees.md)
      measured for memory and speed, judged by memory (the nodes smaller); slow algorithms optimised after

## 7. Tidy (after the build work)
## Quest playtest notes 2026-12-14
- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- the calibration scene is in next.md (xr body calibration); 3D huds over the closing lids (only the load ui over
  them) later
