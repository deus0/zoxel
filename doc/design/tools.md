# Tools

How the dev tools work, for the people (and scripts) measuring the game.

## Data out, summaries apart

- the engine exports raw data, nothing summed: every frame, every system in it, as files in a folder
  (i.e. the profiler's tst/profile/<name>/: frames.csv, systems.csv, names.csv)
- a tool reads that folder and summarises it: fps, lows, the slowest frames whole, systems by average
- a new question is a new summary over the same data, not another log line in the engine; the data stays to look
  at again, or to compare runs
- tools are bash and C (a small C program built by its script, as bsh/devops/header.c): no python, no awk

## Profiling a run

- begin and end it while the game runs, from a play script (the control pipe: `profile <name>`, `profile end`),
  so a part of play is measured: walk to the town's middle, begin, walk to a house, end
- the same on the Quest as on a PC: its folder pulled off the headset, summarised on the PC
- the slowest frames kept whole, like a profiler's timeline: every system's start, length, threads and rows
