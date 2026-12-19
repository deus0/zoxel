# Tests

A test is two functions and one line to register them, in the module's `tst/` folder:

- **ready**: called every frame; returns 1 once the world is in the state to check. Until then it sets
  `zox_tst_waiting` (logged if it times out) and drives the test (moves things, presses buttons)
- **check**: called once, after ready; `zox_tst_check(condition, "message [%i]", value)` for each thing to check
- **register**: `zox_tst_add(name, ready, check, timeout)` in the module's tests function

Run one with `bash bsh/tst.sh <name>`. More: [howto/tests.md](../howto/tests.md), [engine/tests.md](../engine/tests.md).

## 1. Pure logic: no world, ready at once

The simplest kind, for a function: give it inputs, check its outputs.

```c
// src/beacons/tst/glow.c
// tst: beacon_glow, the glow falls off with distance: full at the beacon, none past its range
//  - run: bash bsh/tst.sh beacon_glow

byte zox_tst_beacon_glow_ready(ecs* world) {
    (void) world;
    return 1;       // nothing to wait for
}

void zox_tst_beacon_glow_check(ecs* world) {
    (void) world;
    zox_tst_check(beacon_glow(0, 4) == 1, "glow at the beacon is [%f], wants 1", beacon_glow(0, 4));
    zox_tst_check(beacon_glow(2, 4) == 0.5f, "glow at half range is [%f], wants 0.5", beacon_glow(2, 4));
    zox_tst_check(beacon_glow(5, 4) == 0, "glow past its range is [%f], wants 0", beacon_glow(5, 4));
}
```

- say the expected value in the message, with the actual one: a failure reads as the answer
- real: [src/colors/tst/hsv.c](../../src/colors/tst/hsv.c), [src/collections/octrees/tst/_.c](../../src/collections/octrees/tst/_.c)

## 2. In the world: stages, waiting for states

Most tests spawn something, do something to it, and wait for the result. Keep a stage number; each frame ready does
the current stage's step and moves on when its state is reached.

```c
// src/beacons/tst/lit.c
// tst: beacon_lit, a beacon lights while a player is near and goes out when they leave
//  - a beacon spawned on a fixture block, a player moved beside it, then away
//  - run: bash bsh/tst.sh beacon_lit
byte zox_tst_bl_stage = 0;
entity zox_tst_bl_beacon = 0;
byte zox_tst_bl_was_lit = 0;

byte zox_tst_beacon_lit_ready(ecs* world) {
    const entity player = zox_get_link(world, zox_players[0], CharacterLink);
    switch (zox_tst_bl_stage) {
        case 0:
            zox_tst_waiting = "the player spawned";
            if (!zox_valid(player)) {
                return 0;
            }
            zox_tst_bl_beacon = spawn_beacon(world, (float3) { 0, 0, 0 });
            zox_setv(player, Position3D, ((float3) { 1, 0, 0 }));     // inside its range
            zox_tst_bl_stage++;
            return 0;
        case 1:
            zox_tst_waiting = "the beacon lit, the player beside it";
            if (!zox_has(zox_tst_bl_beacon, BeaconLit)) {
                return 0;
            }
            zox_tst_bl_was_lit = 1;
            zox_setv(player, Position3D, ((float3) { 20, 0, 0 }));    // far out of range
            zox_tst_bl_stage++;
            return 0;
        case 2:
            zox_tst_waiting = "the beacon out, the player gone";
            return !zox_has(zox_tst_bl_beacon, BeaconLit);
    }
    return 1;
}

void zox_tst_beacon_lit_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_bl_was_lit, "the beacon never lit with the player beside it");
    zox_tst_check(!zox_has(zox_tst_bl_beacon, BeaconLit), "the beacon stayed lit with the player gone");
}
```

- each stage waits for a **state** (`BeaconLit` added), never a number of frames or seconds: a slow machine or a
  debug build only makes it take longer, never fail
- `zox_tst_waiting` names what it's waiting for, so a timeout says where it stuck
- a long wait reports progress (`zox_tst_progress(value)`, a value that changes as it gets closer), or the test
  fails fast as stalled
- when a replacement should draw, remember the original mesh entity and wait for a different drawable one. Both
  frames may have one drawable mesh. When a screenshot checks the finished result, also wait for its fade to end.
- if the check needs samples between animation marks, drive the real system one mark at a time and wait for
  generation or capture to finish before advancing. `zox_tst_animation_run_at` samples a system without advancing
  the rest of the world.
- real: [src/towns/tst/home_light.c](../../src/towns/tst/home_light.c),
  [src/npcs/tst/npc_talk.c](../../src/npcs/tst/npc_talk.c),
  [gam/zoxel/tst/actions/bone_rebuild.c](../../gam/zoxel/tst/actions/bone_rebuild.c)

## 3. Setup: a small world of its own

An engine test makes only what it needs, with its own fixture blocks and models, not the game's realm: the game's data
changes, and the test should not.

```c
// before the world starts: a small far distance, no npcs
void zox_tst_beacon_lit_setup() {
    zox_tst_world_setup();          // an empty world, no realm content
    terrain_lod_far = 1;
    disable_npcs = 1;
}

void zox_tsts_beacons(ecs* world) {
    zox_tst_add("beacon_glow", zox_tst_beacon_glow_ready, zox_tst_beacon_glow_check, 30);
    zox_tst_add("beacon_lit", zox_tst_beacon_lit_ready, zox_tst_beacon_lit_check, 120);
    zox_tst_set_setup("beacon_lit", zox_tst_beacon_lit_setup, 0);   // 0: no menus, straight into the world
}
```

- real fixtures: [src/terrains/voxel/tst/vox_blocks.c](../../src/terrains/voxel/tst/vox_blocks.c) (its own blocks),
  [src/terrains/voxel/tst/world_only.c](../../src/terrains/voxel/tst/world_only.c)

## 4. Kinds

Most tests are checks, run by `tst.sh all` and CI. Mark the others when you register them:

| Mark | What it is | Runs in |
|---|---|---|
| (none) | a check | all, CI, its module's build |
| `zox_tst_set_app(name)` | needs the app (a window, a gpu) | all, CI |
| `zox_tst_set_full(name)` | needs every module (the full app) | all |
| `zox_tst_set_game(name)` | a whole game flow | `bsh/game_tests/run.sh` and the XR job for simulator game flows |
| `zox_tst_set_perf(name)` | measures speed, logs numbers | `bsh/tests/perf.sh` |
| `zox_tst_set_stress(name)` | lots of work at once, checks nothing breaks | `bash bsh/tst.sh stress` |
| `zox_tst_set_tool(name)` | a capture to look at, checks nothing | by name only |

## 5. A bad test: flaky

This one passes on the author's machine and fails one run in three elsewhere:

```c
// BAD: don't copy
int zox_tst_bad_frames = 0;

byte zox_tst_bad_talk_ready(ecs* world) {
    zox_tst_bad_frames++;
    if (zox_tst_bad_frames == 100) {
        // (1) the first npc found, whatever state it's in
        ecs_iter_t it = ecs_each_id(world, zox_id(Npc));
        ecs_each_next(&it);
        zox_tst_bad_npc = it.entities[0];
        // (2) the game's realm data: its first dialogue
        start_dialogue(world, zox_tst_bad_npc, realm_dialogues[0]);
    }
    // (3) after 300 frames it "must" be open by now
    return zox_tst_bad_frames > 300;
}

void zox_tst_bad_talk_check(ecs* world) {
    // (4) one look at the end, nothing about how it got there
    zox_tst_check(dialogue_open(world), "no dialogue");
}
```

What's wrong:

1. **Any npc:** the first found may be dead, or leaving (fading out as it streams away, deleted a moment later).
   npc_talk did this: it failed 2 runs in 4 once npcs faded out, until it skipped leaving ones
2. **The game's data:** a change to the realm's dialogues breaks an engine test; make a fixture
3. **Frames as time:** 300 frames is 5 seconds at 60 fps and 30 on a slow build; wait for the state instead
4. **An empty message:** "no dialogue" says nothing; say what was expected and what was found

The fix is the pattern in 2 and 3: pick an npc that can talk (`!zox_has(npc, Dead) && !zox_has(npc, MeshFadeOut)`),
give it a fixture dialogue, wait for `DialogueUI` to exist with `zox_tst_waiting` set, and check what you saw on the
way.

**If a test fails only sometimes**, it's a real bug in the test or the game, not bad luck: run it 5 times
(`for i in 1 2 3 4 5; do bash bsh/tst.sh name --nobuild; done`), find what differs between a pass and a failure, and
fix that.

## Checklist

- [ ] one test, one behaviour, named for it (`beacon_lit`)
- [ ] a header comment: what it checks, how, `run:` line
- [ ] waits for states, never frames or seconds
- [ ] its own fixtures, not the game's data
- [ ] messages with the expected and the actual value
- [ ] passes 5 runs in a row
