# Doing

Work running or queued now, and who has it. Finished items go to [done.md](done.md); the list behind them is
[current.md](current.md). The local model queue: `bash ~/projects/zoxai/bsh/status.sh`.

## Local model queue (zoxai)
Every task taken from a doc/todo file, its file named (decided 2026-12-22); done ones go to done.md.
| task | item | state |
|---|---|---|
| settings-reset-marks | current.md 0.5, item 5: Options' Reset | queued, resumes |
| summon-step1 | [summon.md](../plans/summon.md) goal 1 | queued, resumes |
| test-windows-g1 to g4 | current.md 3, item 5: render tests' windows | queued |
| aesthetic-town-stall, light-flood-crash, level-blocks-spawned, tables-stream-stall, touch-play-abort, ui3-occlusion-centre, resize-edge-wobble, game-tests-reduce | bugs.md: each its bug (reports) | queued |
| flake-npc-flee-hurt, flake-sky-clouds, flake-doorway-turned, flake-glow-light-segv, flake-end-game-cleanup | bugs.md flaky tests (reports: minimal fixtures, assertions kept) | queued |
| town-view-seed, tst-nosaves-pids, dark-relight-test | bugs.md test fixes | queued |
| clothes-unripped-holes | current.md 3, item 1 | queued |
| perf-idle-span, perf-fly-span, ui-leaks-fixture | stats/slowest.md speedups | queued |
| realm-delete-confirm, part-slot-tooltips, loading-realm-stage, loading-cancel, dpad-slider, selected-label, window-maximize-resize, map-markers-outlines | ui.md | queued |
| pickup-delay, grass-particles-colour, pickup-event, rarity-realm-colours, placement-lock | gameplay.md | queued |
| npc-skill-range, death-event, death-camera | characters.md | queued |
| noise-vignette-sky, sim-vs-render-distance | rendering.md | queued |
| chunk-seed-npcs | world.md | queued |
| terminal-scroll | engine.md | queued |
| icon-bake-fixture | modularity.md | queued |
| perf-stream-edge, xr-variant-merge, xr-ui-settles, pose-rig-fixture | next.md | queued |

## Workers
- realm generation by work tags (current.md 5 item 1, doc/plans/realm_generate.md), core removes Generating at a count of 0
- dirty states to tags (refactors.md Priority): stream and render distance landed, render depth next
- sounds (doc/plans/sounds.md step 5): a playing sound's speed and gains worked out in ecs, doppler first
- a body's combine made cheaper (the bone flood as a cellular automaton), then split across frames if it halves
  it: [model_grids.md](../plans/model_grids.md) goal 4
- zoxai: the speed bench and research (its doc/research), the slot scheduler

## Next up
- summon goals 2-3, test_windows goals 3-4, player_shirt goal 2, tests_tidy goal 4: once their earlier goal is in
- the Quest walk's lowest lows after the combine (tst/vr/perf_walk.txt)
