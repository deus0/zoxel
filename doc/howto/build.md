# Zoxel Build System

One guide: what to run, where the binaries land, and every flag it takes.

## Make targets

⟡ **Zoxel Build System** ⟡

- ▶ **build**    — Build release for `$(GAME)`
- ▶ **dev**      — Build debug
- ▶ **run**      — Run release
- ▶ **rund**     — Run debug
- ▶ **gdb**      — Debug in gdb
- ▶ **val**      — Debug in valgrind
- ▶ **prerelease** — Release build with logs and timings (check before a commit)
- ▶ **test**     — Run a test: `make test name=<test>` (all without a name)
- ▶ **tests**    — Run every test (`bash bsh/tst.sh all`)

- ▶ **pick**     — Pick & build game
- ▶ **runp**     — Pick & run game

- ▶ **package**  — Package game (auto)
- ▶ **clean**    — Clean build & dist
- ▶ **flecs**    — Rebuild Flecs ECS
- ▶ **convert**  — Convert raw/ assets (fonts, music) into res/, kept out of game builds

On Windows make works from PowerShell or Git Bash. It needs [Git for Windows](https://git-scm.com), whose bash runs
the scripts, and the build installs its compiler (WinLibs) with winget if there is none. `res` in a build's folder is a
junction there, so no admin rights or developer mode. A folder an older build copied is kept beside it as `res.copied`.

## Building directly: bsh/build.sh

The make targets above call `bash bsh/build.sh`; you can run it yourself with the
flags below. Everything has a default: no arguments means a dev (debug) build for
this machine's OS, with vulkan graphics.

### Game & output

- `bash bsh/build.sh <game>` — the first argument that isn't a flag is the game
  name; sources and the output name follow from it. No game given: it builds
  whatever the repo defaults to.
- `--out <name>` — write the binary to `bin/<name>/<name>.bin` instead of the
  default output name.
- `--package` — after building, package the game (zip it) instead of leaving a
  loose binary.
- `--run` — after building, run the binary.
- `--windows` — build for Windows.
- `--static` — link the runtime libs statically (on by default), so the binary
  carries its libs and runs elsewhere; `--sdl2` / `--sdl3` pick which SDL the
  static link uses.

### Debug & release

- `--debug` — dev build: `zox_tests` defined, no optimization, dev binary
  (`-dev` suffix). This is the default.
- `--release` — turn debug off: NDEBUG, `-O3`, link time optimization, and no
  `zox_tests`.

### Logging & timing

- `--logs` — build with logging on.
- `--nologs` — build with logging off.
- `--timings` — build with the timing systems on.
- `--untimed` — build without them.
- `--verbose` — show the full compile/link lines.
- `--native` — build for the fastest native code path on this machine.

### Graphics & window

- `--vulkan` — vulkan graphics (the flagship, default).
- `--opengl` — opengl graphics (the fallback).
- `--headless` — no window at all, for test servers.
- `--sdl` — window lib SDL (default); `--sdl2` / `--sdl3` choose its version.
- `--mesa` — use mesa for the opengl static builds.

### Checks & extra

- `--check` — compile and link without optimization or staging: a build check.
- `--syntax` — syntax check only, no binary staged.
- `--check-modules` — check every source unit compiles standalone.
- `--libraries` — debug linux only: each of the game's sub modules is a library beside the program (`libgame_blocks.so`), loaded as it starts.
- `--module <name>` — build one module's tests.
- `--nonet` — build without network.
- `--profiler` — build with the profiler hooks.
- `--server` — build the headless server build.
- `--docker` — build inside the docker toolchain.

### Test builds

A debug build defines `zox_tests` itself. To run the perf tests against a
release build, define them by hand (see doc/stats/metrics.md):

```bash
zox_extra_dflags="-Dzox_tests" bash bsh/build.sh zoxel --release
```

## Where the binaries go

- Dev builds: `bin/$(GAME)-dev.bin`
- Release builds: `bin/$(GAME).bin`
- `--out <name>`: `bin/<name>/<name>.bin`
- `--package`: the packaged zip under the package path.

## Quest & Android

See doc/howto/android.md for the whole flow. The short version, a signed Quest
build with tests and xr:

```bash
bash bsh/android/build.sh zoxel --release --signed --tests --vulkan --xr --install
```

Flags mirror the desktop script (`--debug`, `--release`, `--logs`, `--opengl`,
`--sdl`, `--verbose`, `--unsigned`/`--signed`, `--tests`, `--xr`,
`--install`); the APK lands in `bin/`, and `--install` pushes it to the phone
with adb. Android needs its own toolchain: `bash bsh/android/prepare.sh` sets
it up once.