# Doing

Work running or queued now, and who has it. Finished items go to [done.md](done.md); the list behind them is
[current.md](current.md). The local model queue: `bash ~/projects/zoxai/bsh/status.sh`.

## Local model queue (zoxai)
Every task taken from a doc/todo file, its file named (decided 2026-12-22); done ones go to done.md.
| task | item | state |
|---|---|---|
| summon-build | [summon.md](../plans/summon.md) goal 1 | queued, resumes |
| test-windows-g1 to g4 | current.md 3, item 5: render tests' windows | queued |
| tables-stream-stall, touch-play-abort, ui3-occlusion-centre, resize-edge-wobble | bugs.md: each its bug (reports) | queued |
| flee-fixed-step, sky-clouds-drawn | bugs.md flaky tests, their fixes | queued |
| town-view-seed, tst-nosaves-pids | bugs.md test fixes | queued |
| streamer-margin | next.md Streaming: a margin at chunk edges | queued |
| xr-one-window-fix | current.md: one game window open at a time | queued |
| ui-leaks-fixture | stats/slowest.md speedups | queued |
| realm-delete-confirm, part-slot-tooltips, loading-realm-stage, loading-cancel, dpad-slider, selected-label, window-maximize-resize, map-markers-outlines | ui.md | queued |
| pickup-delay, grass-particles-colour, pickup-event, rarity-realm-colours, placement-lock | gameplay.md | queued |
| npc-skill-range, death-event, death-camera | characters.md | queued |
| noise-vignette-sky, sim-vs-render-distance | rendering.md | queued |
| chunk-seed-npcs | world.md | queued |
| terminal-scroll | engine.md | queued |
| icon-bake-fixture | modularity.md | queued |
| perf-stream-edge, xr-variant-merge, xr-ui-settles, pose-rig-fixture | next.md | queued |

## Workers
- tunk maps on quadtrees (current.md 9, doc/plans/tunk_quadtrees.md): biome and town maps are on them, next heights and vegetation,
  then a raised lod refining what it has
- dirty states to tags (refactors.md Priority): stream, render distance and render depth landed, next the light octree and npc spawn zones
- sounds (doc/plans/sounds.md): the length made ahead from how long recent frames took (100ms at least, about 500 at most: less work in
  play, no gaps while a world loads), then step 5, noise, vibrato and breath as effects on a playing sound
- roads and highways ([world.md](world.md) Towns): ways compared ([highways.md](../plans/highways.md)), waiting on whether they grow in a
  simulated world. The maps tool shows what regions planned
- a body's combine made cheaper (the bone flood as a cellular automaton), then split across frames if it halves
  it: [model_grids.md](../plans/model_grids.md) goal 4
- zoxai: the speed bench and research (its doc/research), the slot scheduler

## Next up
- summon goals 2-3, test_windows goals 3-4, player_shirt goal 2, tests_tidy goal 4: once their earlier goal is in
- the Quest walk's lowest lows after the combine (tst/vr/perf_walk.txt)
