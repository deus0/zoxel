# Tests tidied: their own results, host speed, their time

Why: doc/todo/refactors.md's Tests items. Concurrent runs of bsh/tst.sh write the same tst/shard_* and
tst/results.tsv (corrupting both: a lock, one run at a time); some tests check frame counts or wall clock, so they fail under load; the slowest
tests cost every suite run. Each goal small, one area.

## Goal 1: one tst.sh run at a time on the shared results
Pattern: doc/howto/tests.md
bsh/tst.sh: a lock (flock on a file in tst/) round the runs that write tst/shard_* and tst/results.tsv: a second run
waits for the first and says so (its own folders would pile up to clean). A run that writes none of them (a single
test with zox_tst_results set elsewhere) doesn't take it. Bash only. Test: two runs at once (bash bsh/tst.sh
player_spawn & bash bsh/tst.sh furniture_place): the second waits, both PASSED, results.tsv has both. Commit
'tst: one run at a time on the shared results' and stop.

## Goal 2: tests that depend on host speed (a report, no code)
Pattern: doc/howto/tests.md
Find the checks that count frames or wall clock for correctness (grep src/*/tst and gam/*/tst for frame counts in
checks, get_time_ms / seconds in a check, fixed frame waits): list each with file:line, what it waits for, and the
state or simulated time it should wait on instead. Under 40 lines. No code, no commit.

## Goal 3: the slowest tests (a report, no code)
Pattern: doc/howto/tests.md
From doc/stats/results.md (and tst/results.tsv if there), the 15 slowest tests: for each, what takes its time
(read its ready and check, its fixture or full game, its window) and one way to make it faster without weakening its
checks (an air chunk or fixture instead of the game, a smaller window, fewer frames). Under 40 lines. No code.

## Goal 4: door tests on an air chunk
Pattern: doc/howto/tests.md
After goal 3's report. refactors.md: door_light, door_sky and glow_relight (src/vodes/doors/tst/_.c, terrain's
glow_relight) moved to an air chunk as door_load is (find what door_load uses), no player: a few seconds each.
Written once goal 3 confirms it.

## Goal 5: the tests' face readbacks shared (a report, no code)
Pattern: doc/patterns/tests.md
refactors.md: tests each read back drawn faces (cpu meshes and gpu ones) and look up a voxel's face themselves, with
their own vertex strides, packed directions and gpu command reads. List each copy (grep the tests for mesh readbacks,
zox_gpu_storage_read, packed direction decodes) with file:line, and propose one shared helper set (where it lives,
its functions, which tests move to it). Under 40 lines. No code, no commit.
