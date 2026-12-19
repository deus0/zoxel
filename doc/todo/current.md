# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 1. CI green

## 2. XR wrap up
5. [ ] [xr] blank icons: every icon draws in the simulator (tst xr_icons, GL and Vulkan), the Quest checked at the
       end; the 7th tab is the action bar's own (lit while it's shown, no window), kept as doc/design/ui.md says
6. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
8. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
       passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles)
12. [ ] [xr] the black screen seen once on the headset: reproduce, or close it if it doesn't come back
13. [ ] [xr] multiview in one pass with post processing on, both backends (doc/plans/multiview.md, its handoff): the eyes drawn once into a 2 layer target,
        the post pass (outlines, bloom, tonemap, the eye overlays) once with multiview, no per eye loop; checked on the
        colour cubes fixture (no realm: per eye against both, post on and off, the path taken logged), the game after;
        gl and vulkan done (tst xr_multiview, xr_multiview_nopost); the Quest: vulkan matched, gl's one pass runs
        but its reference (each eye alone) wrote no second eye (a blit into an array's layer), copied by
        glCopyImageSubData now, to check on the Quest


## 3. Test fixes
38. [ ] [tests] render tests' windows: each the smallest its checks need (zox_tst_set_args "--window WxH", app arg
        --window), screenshots 0.73 GB in tst/ (block_vox_graphs, font_glyphs_fill, hdr_bloom, hdr_target, xr_eyes, the
        post processing toggles most); doc/howto/tests.md's render tests section says how
## 4. Bugs
## 5. Features in work
## 5b. Content in work
## 6. Plans and audits
29. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game; then
        the links table rerun quiet and merged if it holds (doc/plans/octrees.md)
30. [ ] [collections] tunk maps on quadtrees, a worktree trial, by node not by sample (doc/plans/tunk_quadtrees.md)

## 7. Tidy (after the build work)
## Quest playtest notes 2026-12-14
- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- the calibration scene is in next.md (xr body calibration); 3D huds over the closing lids (only the load ui over
  them) later
