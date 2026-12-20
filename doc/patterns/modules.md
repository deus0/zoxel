# Modules and isolation

Find the module that defines the behavior. Search for a component declaration, the system registration and
the test name. Open the owner's `_.c` to see which files it includes and which registrations actually run.

```sh
rg -n 'zox_tag\(CharacterLink\)|zoxd_nf_link\(CharacterLink\)' src
rg -n 'in_town_system|TownLeft' src/towns gam/zoxel
```

Characters owns `CharacterLink` because many features can point at a character. Towns detects a departure.
The game decides what music to play. A lower module can publish an event without depending on its consumers.
See [Characters](../../src/characters/com/_.c), [Towns](../../src/towns/sys/in_town.c) and
[game reactions](../../gam/zoxel/eve/_.c).

## Add a module

For a new top-level owner, make an entry file under `src/beacons/`. Include each section once in declaration order.
Subdirectories use their own `_.c` to include individual files. A submodule shares its top-level build
object and header. Follow the parent's registration for it.

```c
// src/beacons/_.c — beacons that light when a linked character enters range
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_beacons(ecs* world) {
    zox_module(beacons);
    zox_components_beacons(world);
    zox_prefabs_beacons(world);
    zox_systems_beacons(world);
    zox_events_beacons(world);
#ifdef zox_tests
    zox_tsts_beacons(world);
#endif
}
```

`zox_module` establishes the namespace for registrations. Use the registered name in query terms.
For example, `src/colors` registers [`colorz`](../../src/colors/_.c), so a color field is `[in] colorz.Color`.
Keep private helpers `static`. The build infers dependencies, generates `src/modules.h` and public `_.h`
files and compiles each top-level owner. Change its source to change its interface.

## Check the boundary

```sh
bash bsh/build.sh --module nodes
bash bsh/tst.sh all --module nodes
```

Replace `nodes` with the source folder name. An isolated build uses the selected module and its dependency
closure. If only the game builds, check for a higher-level fixture, private symbol or accidental include.
Pass lower-level data into the helper, move the behavior to its owner, or move the integration test to the
lowest layer that sees both sides. Adding an `extern` or changing generated order hides the missing boundary.

See [Markers](../../src/markers/_.c), [module builds](../engine/modules.md) and
[the isolation runner](../../bsh/tst.sh).

## Follow an asset from discovery to use

The file path and state on the job let multiple modules cooperate without a central list of loaders.

1. [Sounds](../../src/sounds/ins/file.c) creates a file-type prefab for `sounds` and `.wav` and tags
   it `SoundFile`. [Discovery](../../src/saves/ins/files.c) instances each matching file under the
   manager, sets `FolderPath` and `FileTypeLink` and adds `Loading`.
2. The [sound query](../../src/sounds/sys/_.c) selects `SoundFile` jobs with `core.Loading` in `zoxp_files`.
   The [loader](../../src/sounds/sys/load.c) decodes the samples, releases temporary storage and calls
   [file_loaded](../../src/saves/fun/files.c) to clear `Loading` and add `Loaded`.
3. [Sounds](../../src/sounds/_.c) observes `Loaded` for its type. [FilesReady](../../src/saves/sys/files_ready.c)
   means the manager has no loading children. Decoding can fail, so a consumer needing samples must
   also check the actual sound data.

For a new format, check success and malformed input, including whether startup can finish. See
[asset formats](../engine/imports.md) and the [former central controller](../engine/depreciated.md#centralized-controllers).
