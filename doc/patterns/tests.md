# Tests

Place a check beside the behavior it protects, in the lowest module that can see its inputs. Reproduce a
reported bug through its real path first. Reduce the fixture while keeping the failure observable.
A game journey and a focused regression check answer different questions.

## Pick the smallest fixture

| What the assertion needs | Starting point |
|---|---|
| A calculation | Ready immediately, as in [maths](../../src/maths/tst/_.c) |
| One system or relationship | Bare entities with just the queried components |
| A rendered menu | `zox_tst_set_setup(name, NULL, 1)` and the app marker when a window or GPU is required |
| Lit voxels | [A chunk parent](../../src/lights/tst/chunk3_parent.c) and fixture blocks |
| A collision or edit | [A small world](../../src/terrains/voxel/tst/world_only.c) and a direct air chunk |
| Player input, saves or streamed gameplay | [Game tests](../../gam/zoxel/tst) with the required player or level setup |

## Exercise both sides of a transition

The [beacon system](systems.md) only reads a linked position. A bare entity suffices. Use a point exactly at
the default radius, then move outside it. The boundary distinguishes `<=` from `<`. Requiring the lit state
before leaving catches a system that never ran.

```c
// src/beacons/tst/_.c
static entity test_beacon;
static entity test_character;
static byte saw_light;

static byte beacon_range_ready(ecs* world) {
    if (!test_beacon) {
        const entity town = zox_new();
        test_character = zox_new();
        zox_setv(test_character, Position3D, ((float3) { 4, 0, 0 }));
        test_beacon = spawn_beacon(world, prefab_beacon, town, float3_zero,
            ((color) { 255, 255, 255, 255 }));
        zox_link(world, test_beacon, CharacterLink, test_character);
    }
    if (!saw_light) {
        zox_tst_waiting = "beacon lit at distance 4";
        if (!zox_has(test_beacon, BeaconLit)) {
            return 0;
        }
        saw_light = 1;
        zox_setv(test_character, Position3D, ((float3) { 5, 0, 0 }));
        return 0;
    }
    zox_tst_waiting = "beacon off at distance 5";
    return !zox_has(test_beacon, BeaconLit);
}

static void beacon_range_check(ecs* world) {
    zox_tst_check(saw_light && zox_valid(test_beacon) && !zox_has(test_beacon, BeaconLit),
        "expected a live beacon lit at 4 and off at 5, entity [%llu]", (unsigned long long) test_beacon);
}

void zox_tsts_beacons(ecs* world) {
    (void) world;
    zox_tst_add("beacon_range", beacon_range_ready, beacon_range_check, 10);
    zox_tst_set_setup("beacon_range", NULL, 1);
}
```

Include the test and call its registration under `zox_tests` as in [modules](modules.md). Run this example
with `bash bsh/tst.sh beacon_range --module beacons` once the example module exists. The harness polls
`ready` until it succeeds and calls `check` once. For long waits, update `zox_tst_progress` with a meaningful
measure such as completed items. A frame counter can hide a stalled operation.

## Prove the check can fail

An **antithesis** is a deliberately wrong outcome the fixture must distinguish from the intended one.
For this example, temporarily change the comparison to `<` in a disposable build. The test should time out
waiting for light at 4. Restore `<=` and rerun. For a permanent check, compute the wrong prediction independently
and assert it differs from the expected result on the chosen inputs. [Chunk borders](../../src/lights/tst/sides.c)
compare prepared borders with a deliberately incomplete center-only update.

- Track the exact subject. A nearby NPC's hit can satisfy a global hit counter. An old drawable mesh can
  satisfy a replacement test. Wait for the new identity, completed upload and any fade the assertion depends on.
- Sample animation at known marks with [`zox_tst_animation_run_at`](../../src/items/tst/quantity_zero.c). For images, request a fresh capture, wait for
  completion and inspect the result. For input, drive the actual control. See [playtesting](../howto/playtest.md).
- Identify by data, not by look. Tell a shirt's cell from skin by the part or model that placed it, not by its
  colour: a generated colour near skin flips the check run to run. Check generated content only where its own
  data covers (a design's neck cut or pattern hole isn't a failure).
- Keep fixture data local. Picking the first NPC can select a dead or unloading character. Check eligibility
  and supply a known dialogue unless the test specifically checks generated content.

## Select the runner

Regular checks run in the owning suite. `zox_tst_set_app` marks an app dependency and `zox_tst_set_full`
requires the full application. Mark long player journeys with `zox_tst_set_game`. Captures are
[tools](../engine/tools.md), not tests. Use `zox_tst_set_stress` for large correctness loads and `zox_tst_set_perf` for
[benchmarks](benchmarks.md). See [harness](../../src/_/tst/_.c) and [test commands](../engine/tests.md).

```sh
bash bsh/tst.sh node_variables --module nodes
bash bsh/tst.sh node_variables --unity
bash bsh/tst.sh all --module nodes
```

Use a distinct `zox_tst_dir` for concurrent logs. Set distinct `zox_tst_out` names when builds could share a
binary, including release builds.
Reuse `--nobuild` only with the same target, flags and current sources.
