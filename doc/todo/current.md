# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 1. CI green
1. [x] [bodies] body_death: a bone sinks under the floor on CI's slow frames (bugs.md)
2. [x] [tests] GitHub's tests page (the pages project) shows no tests (shows them: 830, 2026-12-18)
2a. [ ] [tests] the badge red: "19 module suites lost" (meta.json missing_modules): which module jobs write no results

## 2. XR wrap up
3. [x] [xr] multiview: the world moves with the head on the headset: find it (render_eyes, view.glsl, gl.c / vulkan.c)
       and fix it
4. [x] [xr] multiview on the headset: a head fixture (a scripted turn on the located pose), xr_multiview run on the
       Quest, its passes compared by screenshots, then its fps
5. [ ] [xr] blank icons (tabs, stats, items, action bar) and the game menu's empty 7th tab: checked again on the Quest
       by scripted screenshots
6. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
7. [x] [xr] triggers click only in pointer mode
8. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
       passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles)
9. [x] [xr] the action bar kept in the game menu (06f15ac45, tst xr_menus_actionbar)
10. [ ] [xr] debug hands with fingers on the menu (in work)
11. [ ] [xr] no villagers met in town at night, none on the map: xr halves npc spawning (src/xr/_.c
        character_spawn_rate_max)
12. [ ] [xr] the black screen seen once on the headset: reproduce, or close it if it doesn't come back

12a. [ ] [xr] turning post processing off flips the headset's view (2026-12-17; the eye pass flip, f587932aa,
       src/xr/fun/eye_target.c: the view without the eye target drawn as before it)
12b. [ ] [xr] the options window too big and set too high in view, hard to use (ui.md)

## 3. Test fixes
13. [x] [tests] water_flow, oil_flow: wait on states, not a 0.25s wall clock (~7s)
14. [x] [tests] stream_unload: its stall check never fires, frames count as progress
15. [ ] [tests] bugs.md: its test fixes, the light flood crash, place_hit's aim
16. [ ] [tests] tilemap in the full game: with the game's 51 blocks its dirt tiles don't match their textures (84
        checks); in terrains' own build it passes: baked before the textures change, or a real bug
17. [ ] [tests] gpu restore registered as a test for both OpenGL and Vulkan (the binary / shard builds for it)

## 4. Bugs
18. [ ] [blocks] the block goes in at the press's cell (where the preview was), its rules checked again at the hit:
        check what's left after "blocks: limit placement to solid ground"
19. [ ] [streaming] placing a block lags after moving into the next chunk: the camera crossing a chunk steps the
    whole stream (doc/engine/experiments.md); an engine bug, measured on desktop (tst perf_place)
20. [ ] [blocks] the door model sits in its block's bounds when open, its animation too
21. [ ] [bodies] a rebuilt body keeps its pose: removing its feet doesn't move it
22. [ ] [physics] the character wedged in a one block hole (a step back frees it)
23. [ ] [ui] windows that resize with their window: the map (its chunks' pixel size kept, more or fewer chunks shown),
        the id card (its image shrinks with its side, its text too), the mirror (scaled to fit)

## 5. Features in work
24. [ ] [ui] a toggle group, purely ui: an entity holding a toggle and a sub panel under it (more toggles, any
        entities), the panel hidden while it's off; settings just uses it
25. [ ] [settings] post processing as a toggle group (outlines, bloom, tonemap, HDR, vignette under it), defaults as
        desktop: all off in VR to check the fps without it (in work)
26. [ ] [streaming] fading as things stream, half done: chunks, block voxes and characters fade in; fading out
    is left: a vox block popped out as a detached copy (as cracks pop one out) that fades then is deleted, the vode
    removed at once; loaded again mid fade, it fades back in; a chunk deleted outright (teleport) takes them at once

## 6. Plans and audits
28. [ ] [inputs] an audit and a plan for fewer, cleaner input actions and the controller systems that read them
29. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game; then
        the links table rerun quiet and merged if it holds (doc/plans/octrees.md)
30. [ ] [collections] tunk maps on quadtrees, a worktree trial, by node not by sample (doc/plans/tunk_quadtrees.md)

## 7. Tidy (after the build work)
31. [ ] [tests] model_shapes (gam/zoxel/tst/models) back to the engine, on general model shapes, not game content
32. [ ] [tests] the game tests in gam/zoxel/tst back to their modules one at a time, each with a fixture of what it
        uses
33. [ ] [all] remove duplicates only (code done another way), never unfinished work (neurals, 2D)
34. [ ] [tests] tst/: a sub folder per module for its output; bin/'s tests to tst/bin/
35. [ ] [bsh] loose files into folders, fewer bash files
## Quest playtest notes 2026-12-14
- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- the calibration scene is in next.md (xr body calibration); 3D huds over the closing lids (only the load ui over
  them) later
