# Realm data and game content

Put reusable behavior in `src/`. Put the choices that define one game in `gam/<game>/`. A realm is the
owner of a particular world's definitions. A definition can be shared by many users while each instance
keeps its own changing values.

## Trace a definition to an instance

1. The engine defines the reusable kinds and operations. A [skill instance](../../src/skills/ins/user.c)
   is created from the selected prefab and parented to its user.
2. The game builds the realm's catalogue. In [Zoxel's skills](../../gam/zoxel/characters/sys/skills.c), burn and
   poison are defined once for the realm. Skills link the effects they apply through `OnHitLinks`.
3. Put mutable state on the user or effect instance. Changing one user's progress must leave the shared
   definition and other users intact. Give saved kinds [stable keys](persistence.md).

For beacons, the engine supplies the range check and spawn function. A game could pick a large variant for
harbors and choose its glow from the realm palette. Derive random choices from a named role so adding an
unrelated pick keeps existing results reproducible.

```c
// Within the game's realm setup, with its theme available.
const lint seed = seed_of(realm_seed, "harbor beacon", 0);
const color wood = realm_color(world, realm, (theme_pick) theme_pick_wood);
const color glow = vary_color(wood, seed, 0.5f);
```

Use the same role and index for the same definition across loads. Use distinct indices for siblings.
Test repeatability with a fixed seed, then inspect more than one realm. The [weapon rack](../../gam/zoxel/blocks/ins/weapon_rack.c)
combines a reusable graph, a role seed and per-realm swatches. See [adding a block](blocks.md),
[theme picks](../../gam/zoxel/colors/sys/colors.c) and [seeds](../engine/seeds.md).
