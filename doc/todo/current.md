# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 1. CI green
2b. [ ] [ci] red since 4ab535b84 (2026-12-19, CI run 50392865920), each its own fix:
    - [ ] [xr] xr_body_placed_event reads any OnSet of Position3D as a placement: give it its own placed tag/event (the
          save notifier tripped it, 2026-12-19)
    - [ ] [android] render_smoke crashes (SIGSEGV in glDrawElements from basic3_render_system) on the emulator's GL ES,
          no compute ("opengl compute is not supported"); new in 186869ebb (CI 50423356051), passed at 2f6e95304
    - [ ] [lights] a segfault in flood_light (light_flood_system, a worker thread) while the player spawns, once in
          perf_place --release (2026-12-19)
    - [ ] [xr] xr_wall_lids on the new body fixture: "the eyes in a block, the lids [0.73], not shut" (CI 77fc8e54a)
    - [ ] [vodes] door_rays: "open, [0] rays at the door found its neighbour, [12] nothing", likely the door's hinge move
    - [ ] [players] player_continue_npcs: the app closed before the test finished (CI 77fc8e54a)
    - [ ] [actions] guard_pitch: looking level the hand is out of view (new in 186869ebb)

## 2. XR wrap up
5. [ ] [xr] blank icons (tabs, stats, items, action bar) and the game menu's empty 7th tab: checked again on the Quest
       by scripted screenshots
6. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
8. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
       passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles)
10. [ ] [xr] debug hands with fingers on the menu (in work)
12. [ ] [xr] the black screen seen once on the headset: reproduce, or close it if it doesn't come back


## 3. Test fixes
17. [ ] [tests] gpu restore registered as a test for both OpenGL and Vulkan (the binary / shard builds for it)

## 4. Bugs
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

## 5b. Content in work
36. [ ] [blocks] new solid blocks, one at a time (Moss), a file each in gam/zoxel/blocks/ins (doc/patterns/blocks.md),
        colours from the realm theme: gravel, clay, ice (a block friction property in the blocks module, physics
        reads the block underfoot: slippery), mossy stone
39. [ ] [bones] jump and run: a crouch before takeoff (~0.1s), bent arms, a longer landing dip (in work); run, fall
        and the air tuck done

## 6. Plans and audits
27. [ ] [ecs] a phase and pipeline audit: every phase's systems, its merges (main thread systems between multi
        threaded ones), what each phase is for; fewer phases and merges, the pipeline_syncs limit back down (14 for
        now, the saves' journal systems, 2026-12-19)
27c. [ ] [xr] the xr tests still entering a new game (xr_play's flow, ~60s of it each: done.md 27b's audit) onto
        fixtures, their checks kept: xr_hand_axes (box hand fingers), xr_ghost_hand (the realm's hand item), xr_lean
        (a box body of a game body's proportions: on the box one the eyes go into it turning round, bending walks),
        xr_wrist_stats (stats), the huds' (xr_actions, xr_huds, xr_actionbar, xr_window_follow, xr_billboards,
        xr_pointing, xr_terminal, xr_fps, xr_talk, xr_ui_over, xr_ui_steady, xr_hand_rays, xr_gizmo_hands,
        xr_pointer_triggers, xr_menus_actionbar, xr_one_window: the ui fixture with an xr camera)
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
