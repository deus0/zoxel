# Zoxel coding standards

Use [patterns](../patterns/_.md) for working examples and [architecture](architecture.md) for the reasons
behind the conventions. Check [deprecated patterns](depreciated.md) before copying an older implementation.

## Aggregation Files

Each `_.c` gathers its directory's sources in declaration order. Include a subdirectory's `_.c` once.
These are compilation inputs. Only add include guards when repeated inclusion is actually required.
The `src/_/` module owns foundations shared across the engine. Keep feature-specific helpers with the feature.

## Module Folders

Group code by the responsibility it owns. Create a submodule when it has distinct behavior and registration.
Use only the sections needed. [Onboarding](../howto/onboarding.md#inside-a-module) lists the folder names.

## Module Files

Start `_.c` with a short description of the module's purpose. A `Uses:` line can summarize major dependencies.
Include sections and keep `import_<module>` focused on registration. Call `zox_module` first to establish
the namespace, define components before using them and register tests under `zox_tests`.

### Module Dependencies

The build infers the dependency order and generates public headers. Keep implementation details `static`.
A missing symbol in an isolated build usually calls for checking ownership or the public interface.
See [module isolation](../patterns/modules.md) and [header generation](modules.md).

### Build Tooling

Keep build and maintenance generators in `bsh/devops`, test scripts in `bsh/tests`, tools in `bsh/tools`, lookups (where a
module, system or observer is) in `bsh/find` and checks of the source without the game in `bsh/lint`.
Write project tooling in Bash or C only. Use the existing toolchain and discuss new dependencies before introducing them.

## Components

Use PascalCase for components and tags. Name the value or state independently of the system that uses it.
Pair each `zoxc_*` declaration with its matching `zoxd_*` registration. Tags use `zox_tag`.
See [components](../patterns/components.md) and [allocated values](../patterns/collections.md).

### Generic Components and Tags

Fewer components is a goal. Before adding one, look for a generic one that already holds that kind of value, and
organise with tags:

* **Generic values, tags for meaning.** A burn is a debuff entity tagged `Burn` (and `Dot`) with generic `Damage`,
  `Rate` and `DamageTime`, not a `BurnRate` and a `BurnTime`.
* **Shared things are the realm's, linked.** The realm spawns its debuffs (burn, poison) once; a skill links the ones it
  puts on (`OnHitLinks`), and a hit instances them. Prefer an entity plus a link to copying data onto every user.
* **Check existing owners.** Core has `Count` and `Busy`. Look up values such as `DestroyInTime`, `Color`,
  `Bounds3D` and `Scale3` before adding equivalents. Use [links](../patterns/links.md) for entity references.
* **Tags, not byte states.** Systems filter on tags: `SkillHit` added when a hit is tried, not a stage byte of 2.
* **One value each.** Never pack different meanings into a struct or a vector. A `float2` of one range (min, max) is
  fine; a rate and a duration in one is not.
* **Derive, don't store.** A heading from a target position, an attacker's position through its link, a particle
  count from the time.

See the [burn prefab](../../src/skills/pre/burn.c) and its [realm definition](../../gam/zoxel/characters/sys/skills.c).

## System Files

Keep each system with its owner under `sys/`. Use `void name_system(iter* it)`, bracket its work with
`zox_sys_on_begin()` and `zox_sys_on_end()` for profiling, and follow the definition with
`zoxd_system(name_system)`. Run `bash bsh/tst.sh lint_systems`. Macro-generated increment systems are
an exception to ordinary naming checks.

### System Logic

Declare access in field order. Read inputs through const pointers and write only declared outputs.
Keep the calculation in ordinary C. Scale per-second rates by `zox_delta_time`. Explain ordering, lifetime or an unusual
main-thread requirement where the reason would otherwise be hard to recover.

### System Placement

Register in `sys/_.c`. Choose a phase by the data that must be ready. For repeated work use
[systems](../patterns/systems.md). For transitions register [observers](../patterns/events.md) in `eve/_.c`.
Verify hidden reads through other queries against [thread safety](thread_safety.md).

### Test Placement

Put a test in the module whose code it checks, not the module whose data happens to exercise it.

Use the lowest module that owns the behavior and can see everything the test uses. Higher modules may still produce the data: a test can watch whatever the game spawns.

For example, `icon_bake` checks that a model's picture waits for its model. Body part items give it the most icons to watch, but it lives in `meshing/meshing3/tst/`, beside the system, not in `parts/tst/`.

[Tests and fixtures](../patterns/tests.md) covers setup and failure controls. Use fixture content for
engine checks. Only tests of generated content should rely on a game's particular blocks, items or quests.
Generic controller checks belong in `src/controllers/tst`. Put full player journeys in `gam/zoxel/tst`
and register them as game tests. Add streaming only when it is part of the behavior under test. See [the test guide](../howto/tests.md) for chunk, player and world helpers.

## Naming

Use lowercase module names and snake_case functions. Entity and module functions use established prefixes and a consistent word order:

- **Individual entities:** action, type, distinctive name, then variant. `spawn_<name>()` creates an entity instance
  and normally returns its `entity`, for example `spawn_material_basic3()` or `spawn_shader_cloud()`. This still
  applies when a system fills its GPU data later.
- `spawn_prefab_<name>()` creates a prefab, for example `spawn_prefab_material()`.
- **Module groups:** `zox_`, responsibility, then module. `zox_prefabs_<module>()` creates the module's prefabs;
  `zox_systems_<module>()` registers its systems and `zox_components_<module>()` registers its components. These group
  module setup; they do not introduce hook lists.
- `zox_shaders_<module>()` spawns the module's group of shaders and their materials, for example
  `zox_shaders_rendering2()`, `zox_shaders_lines3()` and `zox_shaders_weather()`. Use `spawn_shader_<name>()` or
  `spawn_material_<name>()` for one instance instead.
- `import_<module>()` imports a module and its declared dependencies.
- **Callbacks:** subject, then role suffix. `<name>_system()` is an ECS system callback and `<name>_event()` is an
  observer callback. Registration determines when either runs.

Keep the action first: `spawn_material_basic3()`, not `material_spawn_basic3()`. Follow the owning module's dimension
suffix (`lines2`, `lines3`, `rendering2`, `rendering3`, `particles3`); do not add a `D` after it. See
[engine/naming.md](naming.md) for more valid and invalid examples.

Do not replace `spawn_` with `request_` or `create_` merely because completion is deferred. The function still spawns
the same kind of entity. Use `create_` for plain non-entity data, such as a material's uniform-location struct.

Never name anything `near`, `far` or `small`. Windows' headers define `near` and `far` as empty macros (minwindef.h)
and `small` as `char` (rpcndr.h), so `const float far = 100;` becomes `const float = 100;` and the Windows build
fails, a comma list's `axis = face / 2, far = face % 2` too. Name what it is instead: `near_plane`, `far_distance`,
`is_far`, `small_depth`. `bash bsh/tst.sh lint_builds` builds for Windows (mingw) to catch them.

## Macros End With ;

A macro used as a statement doesn't hold its own `;`, the call does, so it reads like a function call.

- `#define zox_get(e, T) ecs_get(world, e, T)`, called `const Health* health = zox_get(e, Health);`
- Expression macros used inline (`zox_getv(e, Seed) * 2`) take none, of course.
- Old macros that hold their own `;` are fixed as they're touched.

## Entities, Not Ids

Refer to things by their entity, not by an id or kind number looked up later.

- Link the entity (`zox_link`, `zox_set_link`), don't store an enum index and search for a match.
- Data a kind shares (a material's sound, a block's stats) is an entity the kind links, not a row picked by id.
- Tags mark what an entity is (`HitSoundVoiced`, `BlockStone`), not a byte compared against constants.
- e.g. a block links its hit sound entity (`HitSoundLink`, [sounds.md](../modules/sounds.md)), no lookup by material id.

## Flecs

Flecs is used through the `zox_` macros in `src/_/flecs/mcr/`, raw flecs stays inside `src/_/flecs/`.

- Types: `ecs`, `entity`, `iter`, `query` (`src/_/flecs/_.c`), not `ecs_world_t`, `ecs_entity_t`, `ecs_iter_t`,
  `ecs_query_t`. A parameter can keep the name the macros expect: `query* query` for `zox_sys_query_begin()`.
- Calls: `zox_add`, `zox_setv`, `zox_get_link`.., not `ecs_*` in module code. Missing one? Add a macro to `mcr/`.
- `bash bsh/tst.sh lint_style` fails on a new raw call, and on a new variable outside ECS ([no globals](architecture.md#reactions-are-observers-on-event-tags)), tests aside.
- Discuss new Flecs features such as custom events or traits before adopting them.
- Use [events](../patterns/events.md) for discrete changes and [states](states.md) for multi-step transitions.
  Check `pipeline_syncs` after a scheduling change.
- flecs.c itself is patched by `bsh/devops/flecs_fix.sh`, each patch in [flecs_patches.md](flecs_patches.md).

## Logs

The default log stays short: what someone needs to see, and nothing every frame or every boot that's fine.

- `zox_loge` / `zox_logw`: something's wrong. Expected cases aren't (a missing optional folder, an icon wayland refuses).
- `zox_logv`: details for debugging (paths, settings chosen, events like a splash), only with `--verbose`.
- `zox_log`: rare and worth reading every run, or behind a local `dbg_log` flag while debugging.
- Builds without logging drop them; tests log with `[tst]`.

## Commits

- Short messages: one lower case line saying what changed, i.e. `terrain scales with the stream height`.
- Keep implementation rationale near the code. See [commit format](../howto/onboarding.md#9-git) for optional details.

## Code Size

The codebase stays manageable by staying small. Measure what a change adds:

- `bash bsh/stats/code.sh` before and after: lines of code per module, tests apart, modules over their baseline flagged
  (`--save` sets a new baseline after a deliberate change, committed)
- reuse functions and components before adding (a tag says what an existing value means on its entity, Generic
  Components and Tags); no duplicated logic; delete what the change makes redundant
- a change that looks big for what it does gets simplified before it's committed; a new component says why no existing
  one fits

## Open questions

The project has no general rule yet for `const` on local variables.
