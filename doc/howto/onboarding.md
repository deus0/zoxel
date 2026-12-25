# Onboarding

Start with [build and run](#2-build-and-run), then trace a feature through [its module](#3-where-things-live),
[system](#4-reading-a-system) and [tests](#7-tests). For a specific change, use the
[task index](../patterns/_.md). Check [architecture](../engine/architecture.md#patterns-we-stick-to)
and [past mistakes](mistakes.md) before choosing an approach.

## 1. The Big Picture

- Zoxel is a procedural voxel RPG written in **C (gnu99)**. Use the existing C and shell toolchain. The
  [header generator](../../bsh/devops/header.c) derives module interfaces from source.
- It's built on **[Flecs](https://www.flecs.dev)**, an ECS (Entity Component System) library.
- SDL3 handles windows, input and audio. Desktop builds default to [Vulkan](../engine/vulkan.md).
  Use `--opengl` for OpenGL. The test runner defaults to OpenGL and accepts `--vulkan`.
- One codebase builds several games. The games live in [gam](../../gam), and `zoxel` is the main one.

### ECS in 60 seconds

If ECS is new to you, this is all you need to start:

- An **entity** is just an id (`entity` is a 64 bit integer). It has no data of its own.
- A **component** is a small piece of data attached to an entity, e.g. `Position3D`, `RenderDistance`.
  A component with no data is a **tag**, e.g. `Npc`, `Chunk3`.
- A **system** is a function that runs every frame over every entity that has a set of components.
  You don't loop over the world yourself: you declare "I want entities with A and B", and Flecs hands you arrays of them.
- A **prefab** is a template entity. New entities are instanced from prefabs, so they start with the right components.
- An **event** reacts once when something happens, rather than checking every frame.
  See [Architecture](../engine/architecture.md) for when to use an event and when to use a system.

The whole game is entities: the window, the player, the camera, every chunk of
terrain, every NPC, every UI button.

To write one of each, copy from [Patterns](../patterns/_.md): a module, components, systems, events, prefabs,
instances and a spawn system, each a small example with the real macros.

## 2. Build and Run

Do this once, to fetch and patch Flecs into `inc/flecs`:

```bash
bash bsh/devops/flecs.sh
```

Then:

| Command | What it does |
|---|---|
| `make build` / `make run` | release build / build with logs and timings and run |
| `make dev` / `make rund` | build debug with logs / build and run debug |
| `make gdb` | debug build under gdb |
| `bash bsh/build.sh zoxel --logs` | debug build only, without running (build.sh builds dev by default, `--release` for an optimised one) |
| [Build targets](../../makefile) | [Build guide](build.md) |

Binaries go in `bin/zoxel_<os>_<arch>_..._dev/` (debug) and similar folders for release.
`bin`, `inc`, `lib`, `obj` and `ext` aren't in git.

Pass `--logs` to include log output. The ordinary release build omits it.

### Platforms

The engine builds for these, all from the same code:

| Platform | Arch | Rendering | Build |
|---|---|---|---|
| Linux (and SteamOS) | x64, arm | OpenGL, Vulkan | `bash bsh/build.sh` (dev, `--release`, `--opengl`), release zips with `bash bsh/devops/docker.sh --release` |
| Windows | x64 | OpenGL, Vulkan | `bash bsh/devops/windows.sh` (`--release`) in git bash (installs gcc with winget if it's missing) |
| Android | arm | OpenGL ES, Vulkan | `bash bsh/android/build.sh zoxel --release --signed` (`--vulkan`), see [Android](android.md) |
| Android XR (OpenXR) | arm | OpenGL ES, Vulkan | `bash bsh/android/build.sh zoxel --release --signed --xr` |
| Web (emscripten) | wasm | WebGL 2 | `bash bsh/devops/web.sh zoxel --release` |

- Windows headers define macros with common names (`far`, `near`, `min`, `max`): don't use them as identifiers,
  or the Windows build breaks while Linux is fine. Build with `bsh/devops/windows.sh` when you touch shared code.
- `long` is 32 bits on Windows (64 on Linux): use `ulong` and `lint` (64 bits everywhere) or `uint64_t`, never
  `long` for ids, keys, times or seeds, and print them with `%llu` / `%lld` and a cast.
- Platform code sits behind `#ifdef` (`zox_windows`, `zox_linux`, `zox_android`, `zox_web`, `zox_xr`), so keep it out of
  gameplay modules.
- Every target, its output and CI's nightly builds: [DevOps](../engine/devops.md).

Useful game flags (pass them to the binary, the full list is in [Commands](../engine/commands.md)):

| Flag | Effect |
|---|---|
| `--autostart` | skips the menus, straight into a new game |
| `--continue` | skips the menus, continues the newest save (a new game if none) |
| `--tiny` / `--medium` / `--large` | terrain stream size |
| `--windowed` / `--fullscreen` | window mode |
| `--headless` | no window |
| `--background` | hidden window, no sound (what tests use) |
| `--novsync` / `--vsync` | vsync |

## 3. Where Things Live

```text
src/
    main.c          the entry point: init flecs, add modules, spawn the game, run the loop
    modules.h       generated every build: the modules in the order they use each other, and their imports
    _/              core types, Flecs wrappers, timing, logging, argument handling and the test harness
    settings/       setting entities, control types and terminal commands
    maths/          vector and matrix operations, rotations, geometry, random distributions and noise
    <module>/       one folder per subsystem: npcs, terrain, chunks, ui, skills, combat...
gam/                the games (zoxel, zixel, zedit, zeland...) built on the engine
bsh/                build, package and test scripts
doc/                docs index (_.md), engine/, modules/, features/, design/, plans/, and todo/, where every todo goes (no lists in the other docs)
res/                resources (textures, models, sounds)
```

The build derives module order from source. [Module isolation](../patterns/modules.md) shows how to
trace a dependency and test it. [Engine modules](../engine/modules.md) describes generated headers,
objects and game targets.

### Inside a module

Start at `_.c`. It includes the sections of the module and defines `import_<module>`. Follow the includes
and registrations into the folders below. The [dependency report](../stats/dependencies.md) is generated
by `bash bsh/devops/module_deps_doc.sh`.

| Folder | Holds |
|---|---|
| `_.c` | the module header comment, includes, and `import_<module>(world)` |
| `com/` | components and tags (`zoxc_*` declares, `zoxd_*` defines) |
| `dat/` | plain C structs and data |
| `set/` | module defaults and configuration |
| `pre/` | prefabs (templates for new entities) |
| `ins/` | instancing: `spawn_*` functions that create entities from prefabs |
| `fun/` | plain helper functions |
| `eve/` | events (one-shot reactions) |
| `sys/` | systems, and `sys/_.c` registers them with `zox_system(...)` |
| `io/` | saving and loading files |
| `dbg/` | debug tools and spawners |
| `tst/` | automated tests |

[src/npcs](../../src/npcs) is a small, readable example: start with its
[_.c](../../src/npcs/_.c), then [sys/_.c](../../src/npcs/sys/_.c), then
[sys/can_spawn.c](../../src/npcs/sys/can_spawn.c).

[Coding Standards](../engine/coding_standards.md) has the full rules for folders, naming and layout.

### Deprecated module patterns

Legacy lifecycle hooks, listener arrays and destruction callbacks are in [Deprecated Patterns](../engine/depreciated.md). Do not add
new uses; follow the observer and module-owned flow rules above.

## 4. Reading a System

Open the [NPC registration](../../src/npcs/sys/_.c) beside [its callback](../../src/npcs/sys/can_spawn.c).
Find `characters_can_spawn_system` in both.

1. `zox_system` selects a threaded pass in `zoxp_update`. The query restricts it to terrain chunks.
2. The first two fields are `[in] rendering.RenderDepth` and `[in] rendering.RenderDistance`.
   The first two `zox_sys_in` calls read those columns in that order.
3. The next two fields are writable. `zox_sys_out` locates each array and `zox_sys_o` selects a row.
   A `[none]` term filters matches without providing a value.
4. Follow other reads, such as a parent lookup, to the systems that write those values. Check when the
   data becomes visible across workers. [Systems and phases](../patterns/systems.md) includes a complete
   example, optional field handling and the merge check.

For a single entity, `zox_get` returns a pointer you can check for optional data. `zox_getv` reads a known
component's value directly. For example, in a function with `ecs* world` and a live `chunk`, an optional
render distance can be inspected with verbose logging.

```c
const RenderDistance* distance = zox_get(chunk, RenderDistance);
if (distance) {
    zox_logv("chunk distance [%u]", (unsigned) distance->value);
}
```

Initialize frequently updated components when spawning. Adding a missing component can change the table
and force extra work. For changes to existing data in a system, prefer its declared output fields.

### Hierarchies

Choose a [parent](../patterns/hierarchy.md) for lifetime ownership and a [link](../patterns/links.md) to
refer to another entity. [Prefabs](../patterns/prefabs.md) can own children too. A newly spawned instance's
children are available after deferred changes merge. Pass known inputs along during setup.

## 5. House Rules

- **Find the cause.** Reproduce the reported path before reducing it to a test. Sky noise once followed
  head motion because the shader used screen coordinates. Sampling by direction fixed both eyes and
  preserved world rotation. See [the shader](../../res/shaders/skybox.frag).
- **Keep data with its owner.** Reuse [components and tags](../patterns/components.md), derive values
  where possible and keep [game content](../patterns/realms.md) in the game. Use [collections](../patterns/collections.md)
  for variable-sized work and keep cleanup in the owner.
- **Use the wrappers.** Raw Flecs calls belong inside `src/_/flecs`. Add missing wrappers there.
  Use [events](../patterns/events.md) for transitions and worker systems for continuing work.
- **Check scheduling.** Main-thread systems can introduce two merges. Check actual ordering with
  `bash bsh/tst.sh pipeline_syncs` after changing phases or threading. See [thread safety](../engine/thread_safety.md).
- **Keep changes small.** Run `bash bsh/stats/code.sh` before and after source changes. Explain what a new
  component or cache adds. [Coding standards](../engine/coding_standards.md) covers placement and naming.

## 6. Logs

Use the following levels in builds with logging enabled.

| Call | For | Shown |
|---|---|---|
| `zox_loge(...)` | something is wrong (counted: the default test threshold is 100) | always |
| `zox_logw(...)` | something is off but the game goes on | always |
| `zox_log(...)` | rare lines worth reading every run | always |
| `zox_logv(...)` | details: paths, settings chosen, events like a splash | only with `--verbose` |

- Expected cases aren't errors: a missing optional folder, an icon wayland refuses. Use `zox_logv`, or nothing.
- Nothing every frame. To trace a system while you debug it, a local flag keeps it quiet otherwise:
  `byte dbg_log = 0;` then `if (dbg_log) zox_log(...)`.
- Builds without `--logs` skip log arguments. Keep side effects outside logging calls. `--verbose` adds details.
- Tests log with a `[tst]` prefix; tst.sh reads those lines, so keep that prefix for test output.
- More in [Coding Standards](../engine/coding_standards.md) (Logs).

## 7. Tests

Before committing a code change, run the tests that cover the changed behavior and affected modules.
Use the automated test harness to run a focused test or a module's suite.

```bash
bash bsh/tst.sh list            # list tests
bash bsh/tst.sh player_spawn    # build debug + run one test
bash bsh/tst.sh all --module nodes  # run the tests for one module
bash bsh/tst.sh stream_npcs --repeat 5   # for intermittent bugs
bash bsh/tst.sh player_spawn --gdb    # backtrace on a crash
bash bsh/tst.sh player_spawn --vulkan # the same test on the vulkan backend
```

- Exit code 0 means pass. The runner prints the location of a failed run's log. By name, module-owned
  tests can run in isolation. Add `--unity` for the full application.
- For a bug, add a regression check that distinguishes the broken result. Start with
  [fixtures and antithesis](../patterns/tests.md), then use the [test catalogue](../engine/tests.md).
- To reproduce a save issue, `zox_tst_save="/path/to/realm" bash bsh/tst.sh continue_game` runs with a copy.

### Small and fast: test only what you check

Wait for a condition, such as a grounded player with solid ground below, and report progress during long
operations. Reuse bare entities or a menu camera where possible. Bulk fixtures can use `zox_bulk_spawn`
from immediate setup. The harness exits after checking. Keep optional captures behind a flag so ordinary
runs only pay for evidence they use. Compare test log timestamps from `[tst] running` to `PASSED`.
See [fast tests](tests.md) for the fixture ladder and [benchmarks](../patterns/benchmarks.md) for timing.

### Playtesting

Use the [playtest guide](playtest.md) for manual controls and the shell control pipe.

For a UI, rendering, input or complex gameplay bug, a passing ECS check does not prove the real interaction works. Use this loop:

1. Reproduce the symptom in the real rendered flow first. Reuse an existing visible scenario where possible.
   On Wayland, run `SDL_VIDEO_DRIVER=wayland bash bsh/tst.sh <name> --visible`.
2. Drive the visible interaction with real input where practical. Scripted input is supporting evidence, not a substitute for inspecting the result.
3. Capture the decisive states with `zox_tst_ui_capture("name.bmp")` (a `.png` name instead to open it). Wait for `zox_screenshot_request` to clear before changing that state. If a slow fixture needs its completion paused for the capture, restore it immediately afterward and keep the same assertions.
4. Inspect the actual image, including close crops for small effects. A queued entity, valid texture link or correct component value can still be invisible.
5. Delete old captures before a rerun so a stale image cannot pass as new evidence. Keep only the final reviewed images and useful logs.

Do not mark the work done from tests alone: inspect screenshots for visual states and the resulting behavior for input and gameplay. If ordinary startup or input is broken, fix or report that limitation instead of claiming the result was verified.

## 8. Doing a Task

Tasks are tracked in plain markdown:

| File | Holds |
|---|---|
| [current.md](../todo/current.md) | this week's tasks, in priority order |
| [next.md](../todo/next.md) | the features next; every other feature by area, linked from it |
| [bugs.md](../todo/bugs.md) | bugs, failing and flaky tests, play test findings |
| [refactors.md](../todo/refactors.md) | code to restructure, cleanup and performance work |
| [ideas.md](../todo/ideas.md#future) | bigger ideas for later |
| [Design overview](../design/overview.md#goals) / [ideas.md](../todo/ideas.md#new) | bigger features and new modules |
| [done.md](../todo/done.md) | finished work: move items here, marked `-x`, with a line on the cause and fix |

The loop:

1. Pick a task from [next.md](../todo/next.md), [bugs.md](../todo/bugs.md) or [refactors.md](../todo/refactors.md).
2. Find the module: search for a component or system name from the task (`rg -n NpcSpawnZone src`).
3. Read that module's `_.c` and `sys/_.c` first, to see what it owns and what runs.
4. Make the change in the module's style. Logs help: `zox_log` behind a `dbg_log` flag in a debug build (section 6).
5. Run the tests that cover the change and the modules it affects.
6. Move the item to [done.md](../todo/done.md), then commit the task: its code, tests and docs in one commit.

Before pushing, run `bash bsh/tst.sh lint_builds`. This also checks the `make run` timing flags and
Flecs patch application. See [past build failures](mistakes.md#run-lint_builds-before-every-push-2026-12-21).

## 9. Git

- Work on `master`, a commit per task: the task's code, its tests and its docs together, not a commit per step or
  per fix along the way (fold those into the task's commit before pushing). Short lower case messages (`fixed windows
  build errors`). Several people commit here: check `git status` and `git log` first, and only commit your own
  files, by path.
- **Commit messages:**
  - The header (first line) is one contained idea or task, not a list: usually under 5 words, lower case
    (`jumping into doors`, `gravity any direction`). No commas or "and" joining several changes: those go in the
    dot points, or in commits of their own.
  - Keep it to the change itself: nothing about how it was made, and no trailers at the end.
  - Details go after a blank line, as dot points:

  ```text
  windows crash logs

  - the crash handler writes the faulting module and its offset
  - test logs are unbuffered, so a crash keeps its last lines
  ```

- Docs and comments date a decision (`decided 2026-12-22`) and never name who made it.
- Pull with rebase, so the history stays one line: `git config pull.rebase true` (a plain pull merged and split it).
- **Two remotes in one.** `origin` fetches from GitHub, but pushes to GitHub *and* Codeberg:

  ```bash
  git remote -v
  # origin  git@github.com:deus0/zoxel.git (fetch)
  # origin  git@github.com:deus0/zoxel.git (push)
  # origin  git@codeberg.org:deus/zoxel.git (push)
  ```

  So `git push origin master` sends to both, but `git pull` only sees GitHub. If a push lands on one and is
  refused by the other (it's behind, someone pushed only there), the two drift apart and every later push stalls.
- **When they've drifted**, don't force push. Bring the other one in, then push to both:

  ```bash
  git fetch git@codeberg.org:deus/zoxel.git master   # what Codeberg has (FETCH_HEAD)
  git log --oneline HEAD..FETCH_HEAD                  # commits only it has
  git merge FETCH_HEAD                                # or rebase unpushed work onto it
  git fetch origin && git merge origin/master         # and GitHub's, if it has any of its own
  git push origin master                              # now a fast forward on both
  ```

  To check they match: `git ls-remote git@github.com:deus0/zoxel.git master` and the same for Codeberg give the
  same hash.

## 10. Where Next

- [Patterns](../patterns/_.md) walks through implementation tasks and points to real code.
- [Engine reference](../engine/_.md) covers architecture, builds, platforms, tools and runtime behavior.
- [Module reference](../modules/_.md) and [features](../features/_.md) explain individual subsystems.
- [How-to guides](_.md) cover profiling, testing, playtesting and starting a game.
- [Documentation index](../_.md) links design, editor, plans, measurements and project tasks.
