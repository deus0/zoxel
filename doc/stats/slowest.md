# The 15 slowest tests, what eats each one, one speedup

From doc/stats/results.md's After column (2026-12-04, debug, llvmpipe, run alone). Realm generation costs
~3.5s per entry and every full-game test pays it once; boot is ~0.3s for all. Checks stay intact in each.

1. menu_flow 33.7s — 13 stages, enters the realm twice; the doubling is the test's point (38 checks). Speedup: keep both entries; swap fixed between-stage frame waits for state waits.
2. lod_refine_borders 24.9s — setup is cheap (terrain_depth 2); the time is the chunk gen, lighting and meshing the test drives for its 30 border checks. Speedup: none free; a small window trims llvmpipe fill only.
3. perf_idle 24.8s — the 6s span (zox_tst_perf_idle_span) plus full-game boot; the check needs only frames > 0. Speedup: shorten the span to the frames the check needs.
4. bed_respawn 22.2s — the full-game boot gate; the respawn delay is already fast-forwarded. Speedup: an air-chunk/fixture setup like the door tests (goal 4), if the bed needs no terrain.
5. lod_swap_borders 21.8s — as lod_refine_borders, terrain_depth 3, 30 checks. Speedup: same; keep.
6. perf_fly 21.6s — the 5s fly span (zox_tst_fly_seconds) over the full game; the check needs only crossings > 0. Speedup: shorten the span to just past the first crossing.
7. ui_leaks 21.6s — checks leaks over menu stages only; it never needs the game. Speedup: a menu-only fixture, no realm boot.
8. glow_views 20.1s — already an air chunk on a 128x128 window with a shared ready fn; the cost is mesh build, settle waits and screenshot readback under llvmpipe. Speedup: keep; the readback is the check.
9. gpu_restore_game 19.5s — kept in the whole game on purpose; 22 checks, 596 meshes restored, waits for terrain and lighting to settle. Speedup: none; keep.
10. player_respawn 19.3s — the full-game boot gate; the death screen is already fast-forwarded. Speedup: as bed_respawn, a fixture if the respawn path allows.
11. glow_relight 19.1s — air chunk, NULL setup; the cost is room generation, settle waits and readback. Speedup: goal 4 moves it onto the door air-chunk pattern, sharing the ready fn.
12. ui3_overlap 18.4s — ui3_occlusion_setup plus level_setup, two rounds with screenshot readback. Speedup: trim level_setup's extent; the readback rounds are the check.
13. coop_respawn 18.1s — as player_respawn: the boot gate, death screen already fast-forwarded. Speedup: as bed_respawn.
14. pipeline_syncs 17.4s — needs the whole game: flecs counts merges only between active systems, so npcs, towns and terrain must run. Speedup: none; keep.
15. perf_terrain 15.9s — already a world_only fixture; the time is its two stream steps, which are the check. Speedup: keep.

Net: six tests gain (menu_flow, perf_idle, perf_fly, ui_leaks, bed_respawn, player_respawn/coop_respawn share a
fixture idea), glow_relight follows goal 4, and the rest are kept with the reason above.
