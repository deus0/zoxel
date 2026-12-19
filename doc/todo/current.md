# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 1. CI green
2b. [ ] [ci] red since 4ab535b84 (2026-12-19, CI run 50392865920), each its own fix:

## 2. XR wrap up
5. [ ] [xr] blank icons: every icon draws in the simulator (tst xr_icons, GL and Vulkan), the Quest checked at the
       end; the 7th tab is the action bar's own (lit while it's shown, no window), kept as doc/design/ui.md says
6. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
8. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
       passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles)
12. [ ] [xr] the black screen seen once on the headset: reproduce, or close it if it doesn't come back
13. [ ] [xr] multiview in one pass with post processing on, both backends: the eyes drawn once into a 2 layer target,
        the post pass (outlines, bloom, tonemap, the eye overlays) once with multiview, no per eye loop; checked on the
        colour cubes fixture (no realm: per eye against both, post on and off, the path taken logged), the game after
14. [ ] [xr] GL multiview on the Quest: the same realm's per eye and multiview compared in run (a huge blocks scare
        was another random realm)


## 3. Test fixes
## 4. Bugs
## 5. Features in work
## 5b. Content in work
37. [ ] [blocks] block swatches from the realm theme (branch swatch1, done, merged after Moss's blocks): realm 1's
        glow an acid yellow green, plants follow the grass (blue, pink), the anvil's face a big pale slab
36. [ ] [blocks] new solid blocks, one at a time (Moss; sandstone, basalt, red sand, limestone, peat in work), a file each in gam/zoxel/blocks/ins (doc/patterns/blocks.md),
        colours from the realm theme: gravel, clay, ice (a block friction property in the blocks module, physics
        reads the block underfoot: slippery), mossy stone
## 6. Plans and audits
29. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game; then
        the links table rerun quiet and merged if it holds (doc/plans/octrees.md)
30. [ ] [collections] tunk maps on quadtrees, a worktree trial, by node not by sample (doc/plans/tunk_quadtrees.md)

## 7. Tidy (after the build work)
33. [ ] [all] remove duplicates only (code done another way), never unfinished work (neurals, 2D)
## Quest playtest notes 2026-12-14
- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- the calibration scene is in next.md (xr body calibration); 3D huds over the closing lids (only the load ui over
  them) later
