# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 1. CI green
2b. [ ] [ci] red since 4ab535b84 (2026-12-19, CI run 50392865920), each its own fix:

## 2. XR wrap up
5. [ ] [xr] blank icons (tabs, stats, items, action bar) and the game menu's empty 7th tab: in the xr simulator's eye
       screenshots first, the Quest at the end
6. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
8. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
       passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles)
12. [ ] [xr] the black screen seen once on the headset: reproduce, or close it if it doesn't come back


## 3. Test fixes
## 4. Bugs
## 5. Features in work
## 5b. Content in work
36. [ ] [blocks] new solid blocks, one at a time (Moss), a file each in gam/zoxel/blocks/ins (doc/patterns/blocks.md),
        colours from the realm theme: gravel, clay, ice (a block friction property in the blocks module, physics
        reads the block underfoot: slippery), mossy stone
## 6. Plans and audits
29. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game; then
        the links table rerun quiet and merged if it holds (doc/plans/octrees.md)
30. [ ] [collections] tunk maps on quadtrees, a worktree trial, by node not by sample (doc/plans/tunk_quadtrees.md)

## 7. Tidy (after the build work)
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
