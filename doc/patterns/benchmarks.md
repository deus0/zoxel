# Benchmarks

Profile the slow scenario first. Identify the busiest phase, system and unit of work. A high total can mean
one expensive operation or many cheap visits. Count both. See [profiling](../howto/profiling.md).

## Measure one change

1. Keep a correctness check for the result. Fix the seed set, workload, detail, backend, build flags and
   machine. Decide whether setup and warm-up belong inside the timed interval.
2. Register a [test](tests.md) and mark it with `zox_tst_set_perf(name)`. Emit stable metric names and units
   through `zox_tst_perf`. The report treats smaller values as better. [WFC](../../src/models/wfc/tst/perf_wfc.c)
   reports both total time and the slowest seed. [Terrain frames](../../src/terrains/voxel/tst/frames.c)
   report a median and spread.
3. Repeat the control and candidate on the same build configuration. Compare variation, worst frames,
   memory and visible work as well as throughput. A faster run that drew fewer chunks measures a different
   workload. Profile merges when moving work between phases.
4. Record the hypothesis, workload, measurements and decision in [experiments](../engine/experiments.md).
   Restore the simpler implementation if the result is within noise.

```sh
bash bsh/tests/perf.sh perf_wfc --release
```

The [runner](../../bsh/tests/perf.sh) compares against `doc/stats/perf.md` when present. Its 10% flag
is a review cue. Use `--save` to create or update that report deliberately. A stress test checks correctness
under high load with `zox_tst_set_stress`. A capture tool produces evidence for inspection. Keep noisy timing
comparisons out of ordinary pass/fail checks.
