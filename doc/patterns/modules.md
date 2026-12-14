# Modules

A module is a folder under `src/` (engine) with a `_.c` and an `import_<name>` function. Nothing lists it: the build
finds the folder and orders it by what it uses ([engine/modules.md](../engine/modules.md)).

```text
src/beacons/
    _.c        the module: header, includes, import
    com/_.c    components and tags
    pre/_.c    prefabs
    ins/_.c    spawn functions (instances)
    fun/_.c    plain functions
    sys/_.c    systems
    eve/_.c    observers (events)
    tst/_.c    tests
```

```c
// src/beacons/_.c
/*
 * +--------------------------------------------------------+
 * | Zox Module: Beacons                                    |
 * |                                                        |
 * |  Glow - Range - Players near                           |
 * |                                                        |
 * +--------------------------------------------------------+
 */
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"

void import_beacons(ecs* world) {
    zox_module(beacons);
    zox_components_beacons(world);
    zox_prefabs_beacons(world);
    zox_systems_beacons(world);
    zox_events_beacons(world);
}
```

- the import only registers; the work lives in the sections
- one module owns one kind of thing: put code in the module that owns it, not the first one that needs it
- a game's content (colours, names, tables) comes from realm data in `gam/`, not hard coded in the engine

Real: [src/markers/_.c](../../src/markers/_.c) (small), [src/towns](../../src/towns).
