# Benchmarks

Profile the slow scenario first. Identify the busiest phase, system and unit of work. A high total can mean
one expensive operation or many cheap visits. Count both. See [profiling](../howto/profiling.md).

## Choose what to time

An isolated function microbenchmark times repeated calls on prepared inputs. Build with optimizations, warm up,
time a batch with a monotonic clock, and consume or check its results so the compiler preserves the work.
Report time per call and the input size. The neural benchmark prepares its brains before timing
`neural_evaluate`. [Function benchmark](../../src/neurals/tst/benchmark.c)

An application performance test runs the real pipeline. Use it for frame time, load time, worker merges,
GPU waits or interactions between systems. A cheaper function call may have little effect on the whole frame.
Measure both levels when claiming both improvements. [Fixed streaming route](../../gam/zoxel/world/tst/terrains/perf_stream_game.c)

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
