# Profiling

Something's slow: a load, a stream, a spike while playing. Every piece of work is a named system, so the profiler
names what's slow. Profile first, read the slow systems' code second, git history last (mistakes.md, 2026-12-20).

## The one line

    bash bsh/tool.sh profile                                   # a new game, 90 seconds, the dev build on the gpu
    bash bsh/tool.sh profile --continue <saves folder>         # a save slot (one pulled off the Quest)
    bash bsh/tool.sh profile --bin bin/perf_vk/perf_vk.bin --tst perf_terrain --stress --far 8 --vertical 3 \
        --gpu_meshing --novsync                                # terrain alone: load, idle, screenshot, stream

## A run, recorded: raw files and a summary

The engine writes raw data and a tool sums it up (doc/design/tools.md): a new question is a new tool, not an engine
change. Any running game with its control pipe (`--control`, src/debug/ins/control.c) records on two lines:

    profile <name>      # starts: frames.csv, systems.csv into tst/profile/<name> (the Quest's: files/tst/profile)
    profile end         # closes them, writes names.csv

- frames.csv, a row a frame: wall ms, systems, merges, observers, the gpu's ms (Vulkan timestamp queries round each
  submit, read when its fence is done), flecs' commands (adds, removes, sets, deletes) and tables made, the process's
  cpu ms over every thread, its memory (MB), entities alive, draws and indices drawn, and the cpu's waits on the gpu
  (fences, idles, readbacks: ms, and where its longest was)
  , the time no system ran (before its first and after its last; its largest gap between two and the system before
  it: flecs' syncs or a thread the os held), and flecs' own frame (its whole progress), syncs and rematching (flecs adds a frame's time as the next
  begins: a row's are the frame before's, the summary pairs them)
- systems.csv, a row a system a frame it ran: its start and end (us), ms (longest thread), cpu ms (every thread),
  runs, rows, draws and indices (the gpu draws recorded inside its span: a camera's render system running others
  counts theirs too); names.csv: each system's id, name and whether it's multi threaded
- observers.csv, a row an observer a frame it took 0.01ms or more: its name, ms and calls; the summary lists each
  slowest frame's slowest observers
- the summary: `bash bsh/tools/profile_summary.sh tst/profile/<name> [frames shown, 10]` (bsh/tools/profile.c,
  built when it changes; bash and C only, no python or awk) writes summary.txt beside them: fps, the lowest low first (the
  slowest frame as fps: the hitch a player feels, a 1% low averages it away), median, 1% low; the average frame split; cores busy, memory, entities, draws and triangles; the gpu's average, median and
  1% high, gpu or cpu bound; the systems by average (their worst, cpu, frames run); the drawing systems by
  indices (what the gpu's time goes on); then the slowest frames whole,
  each system's start, length, ms, cpu, runs and rows, as a timeline, and its waits on the gpu
- record what a player does: a teleport (`goto`) inside the recording is the script's own frame (the control pipe's,
  hundreds of ms), its lowest low; tst/vr/perf_walk.txt walks and looks round a town instead
- control's `goto town|house <reach>` walks there (the Town's or Home's middle), `wait <frames>`: a script walks a
  route and records only its part, the walk to its start left out

On the Quest (a release `--tests` build installed: `bash bsh/android/build.sh zoxel --release --signed --tests --vulkan
--xr --install`), a play script drives it, its battery checked and the headset muted (quest.sh):

    zox_quest_pkg=org.zoxel.xr bash bsh/vr/quest.sh play tst/vr/perf.txt

`tst/vr/perf.txt` walks to the town's middle, records `town_to_house` walking to a house, and ends; no screenshots
while recording. quest.sh pulls the files to tst/vr/profile/<name>/ and prints the summary; the app's log is
tst/vr/play.log. On the PC the same lines go through `bash bsh/tool.sh play` (bsh/tools/play.sh).

Comparing two runs: both must do the same work. A run where no body was combined against one where several were
isn't a fix's measure (2026-12-21: 29 to 75 fps 1% low, mostly the combines missing); check the systems that ran.

### Timing a change inside a system

- A system's span shows it's slow; for which step, add `zox_profile_part` (below) or a temporary `get_time_ms()` log
  round the steps, removed before committing.
- A speedup that should change nothing: hash its output before and after (a body's voxels and bones, its octrees
  read into a grid with `octree_fill_grid`) on a fixed seed (`zox_tst_seed=666`), and compare the hashes too.
- valgrind (callgrind) can't run on the desktop: the system's libraries use AVX-512, which it doesn't decode.

## The engine's report

The game's own Vulkan dev build (built if missing, `--build` rebuilds), offscreen on the GPU: no display needed, it
names the GPU it ran on first (`vulkan device [... RADV ...]`; lavapipe there means a sandboxed shell hid /dev/dri,
run it outside; doc/howto/tests.md, Software or the GPU). It prints each phase's report as the game logged it
(the profiler, src/_/profile/fun/report.c):

    [idle]: [360] frames, fps [359.5] (the game alone [470.9]) 1% low [262.4], median [2.70ms], over 33ms [0], ...
    [idle]: an average frame [2.77ms]: systems [1.62ms] (gpu waits in them [0.02ms]) flecs [2.11ms] (syncs [10.0]
        merges [0.01ms] observers [0.00ms] rematch [0.00ms] its own [0.48ms]) between frames [0.66ms] (the profiler
        [0.64ms] the test [0.00ms]); tables made [0.0] commands [2] observer calls [7]
    [idle]:   145ms   0.40ms a frame  camera_render3_system (held [0.74ms] cpu [0.73ms] runs [2.0] rows [2] a frame)
    [idle]:   125ms   0.35ms a frame  the other [297] systems that ran (of [651])
    [idle]: modules, ms a frame: render_cameras [0.42], lights3 [0.23], sdl [0.16], sounds [0.10], ...
    [load]: observers, ms (calls) a frame: on_gravity_voxels [0.081] (28.0), net_voxel_generated_event [0.032] ...
    [load]: flecs, a frame: adds [472] removes [378] sets [29] deletes [0] merge calls [10.0] tables made [4.18]
        observer calls [3084] (ours [477] the profiler's id counters [0] [0.00ms] flecs' own [2607])
    [load]: moved most (adds, removes): rendering.BuildMesh +23507 -23606, rendering.MeshDirty +23219 -23183, ...
    [idle]: 1% lows, [3] frames at [14.0ms]: sound_generate_system [11.26ms], camera_render3_system [0.51ms], ...
    [idle]: frame [210] [12.63ms]: systems [11.45ms] ... (a snapshot: one frame's timings, its 3 slowest)
    [idle]: frame [210]'s systems: sound_generate_system [9.74ms], camera_render3_system [0.61ms], ...

How to read a phase:
- the frames line: fps, the game alone's (the profiler's and a test's own work taken off: compare this one with an
  unprofiled run), the 1% low (the slowest 1% of frames), median and spikes
- an average frame: systems (their spans' union, real time), the gpu waits inside them (fences, readbacks: a snapshot
  names the longest, `zox_gpu_waited`), flecs (the pipeline: systems, syncs, merges, its own work between),
  between frames (outside the pipeline: the profiler's and the test's own work, after the frame's end), and the
  structural work: tables made, commands merged, observer calls
- each system (its 40 slowest, 0.005ms a frame and up): real ms a frame (its longest run on one thread), held (its
  first start to its last end: how long it kept the frame, its gaps included), cpu (every thread's runs summed), runs
  and rows (entities given) a frame: cpu far over real is a multi threaded system; rows say how much it was given
- modules: their systems summed (a system's top module): which part of the engine to look at
- observers: ours (`zox_observer`, timed while profiling), the slowest, ms and calls a frame
- flecs: its commands by kind, merge calls, tables made, observer calls split into ours, the profiler's and its own
  (structural moves are what merges and observers cost: an add or remove moves an entity to another table)
- moved most (`--ids`): the components added and removed most, what drives the merges. Two observers on every add
  and remove count them, 0.5 to 0.8ms a busy frame of flecs' dispatch, so they're off unless asked
- parts: named steps inside systems (`zox_profile_part(name)` times the rest of its block, test builds only), ms and
  runs a frame: which step of a big system is the slow one. Parts nest (one inside another counts in both); keep them
  in the code, they replace the temporary counters below
- 1% lows: the systems' time in the slowest frames; snapshots: the slowest frames whole

Phases are the game's state (menu, loading, playing; `run` before the game's first state), or a test's stages when it
names them (`zox_profile_set_phase`: perf_terrain's load, idle, screenshot, stream). Each is reported when it ends,
the last when the game closes (ctrl + c, the tool's timeout). Its log is tst/profile/profile.log.

`--save` puts the report in doc/stats/profile.md, its exact command above it: one file, the current profile. Save
after a change that moves the numbers; `git diff doc/stats/profile.md` (or `git log -p` on it) shows which systems,
modules and parts moved, and when.

The GPU driver's shader cache is kept in tst/profile/cache, warm like a player's second launch (a cold one compiles
the GPU mesher's pipelines, ~0.5s in a load frame); `--cold` empties it first, to measure a first launch.

Options: `--release` (what players run; debug's cpu costs are several times release's, dev's fine to optimise in,
release has no system spans), `--seconds`, `--window`, `--soft` (lavapipe, no gpu: render systems far slower),
`--bin <build>` (another build, i.e. an older commit's), `--tst <test>` (a test, from a build with the tests:
`--bin bin/perf_vk/perf_vk.bin --tst perf_terrain --stress --far 8`), and anything else goes to the game (`--far 16`).
Use it every time: one command, the same report, runs compare.

Each rendering setting's cost, off against all on: `bash bsh/tool.sh perf_settings --bin <build>` (outlines, bloom, hdr;
`perf_terrain` standing still and flying, average fps and slowest frame a line).

## 1. Measure it

For a part of the game alone, pick the test that times it, and note its number before changing anything:

- `bash bsh/tst.sh perf_terrain`: terrain alone, `[metric] perf_terrain load: settled in [s]`, then idle and stream
  steps. `perf_stream_game`: the whole game walked then flown. `perf_idle`, `perf_stream`, `perf_fly`, `perf_place`.
- `bash bsh/tests/perf.sh [tests]`: the perf tests' numbers against the last report (doc/stats/perf.md once saved),
  `--save` adds this commit's section.
- Run it twice, nothing else on the machine: other sessions' builds and tests, and the local model (Moss's
  llama-server shares the GPU), slow a run by a quarter or more. `uptime` before and after.
- Compare the same settings: a number from doc/stats with another far, build or renderer isn't a baseline.
- The desktop's gpu is in its cpu (a Ryzen 7940HS's Radeon 780M): they share one power budget and memory, so gpu work
  slows every cpu system alike (outlines on: systems, flecs and the profiler all 1.35x slower). Idle fps against
  another render setting measures the gpu's draw on the cpu, not the code: compare an old commit with its own post
  pass state (11-20 had none, so `--nopost`: 1070 idle fps against its 825).
- Run the binary by hand only with `--tst` (it saves to a throwaway folder, src/saves/pathing): before 2026-12-20 a
  hand run wrote the player's settings.cfg with its `--far`, `--novsync` and `--nopost`.

## 2. Profile it

- While playing: `--profile` logs each frame over 25ms (`--profile-ms 11` for another limit, 0 for every frame)
  with its slowest systems, merges, observers, commands and tables made (src/_/profile); the profile tool
  above runs it and sums it.
- In a test: `zox_tst_profile_frame(world)` each frame of the slow phase, then `zox_tst_profile_log(world, name)`:
  the average frame (systems, merges, observers, the rest), the slowest frames and their systems.
  `zox_tst_profile_log_matching(world, name, "light")` sums the systems with a word in their name.
- Sort the systems by their total over the phase, not their worst frame: a system at 15ms every frame costs more
  than one 200ms spike (the profile tool does).
- A game killed by a timeout loses its buffered logs: run it line buffered (`stdbuf -oL -eL`, the tool does).

- A system's time is its span: `zox_sys_on_begin` opens it, it closes when the function returns (any return).
  One without it shows only flecs' estimate (logged as "has no span"), add it to see it.
- The profiler is core's (src/_/profile), after flecs: the spans (mcr), its phases wrapped round the
  pipeline's (dat: zoxp_dbg_begin, zoxp_dbg_end), flecs' times, the gpu waits, the report.
- Profiling changes the timings: profile to find what's slow, measure without it.

## 3. Read the top systems

- Split a big system with parts (`zox_profile_part`, above) before reading it all. For finer counts, a temporary counter (entities visited, queued, skipped,
  its ms) logged every 60 frames. Numbers like "walks 7000 children to queue 900" show the fix.
- The usual causes: walking every child or entity to find a few (a query over a tag or a changed component instead),
  testing every queued item when a few are taken a frame, re-sorting a queue that hasn't changed, work waiting on a
  per frame budget (`zox_sys_budget`) that something else spends.
- A load can be slow with every frame fast: count frames, and what each phase's budget lets through a frame.
- Remove the counters before committing.

## 4. Check the fix

- The same test, the same settings, twice; then the tests that cover the system (its module's).
- Record the before and after in doc/stats/metrics.md: a dated section, the exact bash command above its numbers
  (env, build and run, as run), then the machine, its load (`uptime`, what else ran) and the numbers.
