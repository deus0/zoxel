# Deprecated patterns

Use this page when nearby code and the [current examples](../patterns/_.md) disagree. Commit IDs identify
the relevant change for `git show`. Check the old behavior and its tests before migrating a caller.

| Old shape | Current shape |
|---|---|
| `zox_setv(slot, DataLink, item)` | `zox_set_link(world, slot, DataLink, item)` |
| Register a callback with `add_to_InitializeEvent` | Observe `apps.App` and `core.Initialize` with `zox_on_add` |
| Collect rows into a fixed array | Walk matching rows or collect with `zox_each_collect` before moving them |
| Set a shared generation byte and scan for its value | Add the generic `Generate` tag (or a GenerateX tag where one entity has several generators) and query it with the entity's kind in the owning system |

## Entity reference components

A `zoxc_entity` field held a runtime handle. Deleting its target left callers responsible for detecting a
stale reference. The link migrations (`167ca002f`, `1a7580853`) moved relationships such as `DataLink`
to ECS pairs. Use [single or multiple links](../patterns/links.md), and `zox_on_unlink` for side effects.
Use a [parent](../patterns/hierarchy.md) when the relationship owns a subtree.

**Still present.** [Core](../../src/_/com/_.c) declares `Target` and [Windows](../../src/ui/windows/com/_.c)
declares `WindowTarget`. Check replacement, clearing and teardown behavior before converting them.
Component IDs used for reflection and stable save IDs have different purposes.

## Module lifecycle and listener patterns

App and prefab listener arrays (`add_to_InitializeEvent`) and `add_hook_*` lists dispatched boot, file,
prefab and GPU callbacks in registration order. They hid dependencies and made initialization sensitive
to import order. App initialization (`aeacff410`) and GPU lifecycle (`f8ec938b4`) moved to module-owned
[observers](../patterns/events.md). Register local setup in the import and react to the appropriate app
event. See [Rendering](../../src/rendering/_.c).

**Migration status.** The old initialization and GPU hook registrations are gone. Specific callback
components such as [ClickEvent](../../src/ui/interaction/com/_.c) remain. They serve individual interactions.
For removal side effects use an unlink or component removal observer. Keep the constructor, copy, move and
destructor hooks that own [allocated values](../patterns/collections.md).

## Centralized controllers

Imports once called file, shader and graphics setup across modules. A central caller had to know each
consumer's order, and loading a single feature pulled in unrelated implementations. `de08c5388` removed
`src/imports`. [Saves](../../src/saves/ins/files.c) discovers files, [Sounds](../../src/sounds/sys/_.c)
processes its tagged jobs and [its observer](../../src/sounds/_.c) reacts to `Loaded`. Use tags, links
and the pipeline to expose readiness.

**Still present.** [App boot](../../src/apps/eve/boot.c) calls the Saves and Sounds setting builders
directly. [Rendering](../../src/rendering/sys/settings.c) shows a module subscribing to app initialization.
The Controllers directory also contains real input and game integration code. Responsibility determines
whether a dependency belongs there.

## Fixed-capacity collections

Temporary arrays capped waiting identities, equipment slots and characters. Overflow silently dropped work
or delayed it a frame. `0be6915ae` moved these walks to [growable collections](../patterns/collections.md).
Iterate directly where safe. Collect first when immediate changes move rows and dispose the result.
[save_identify_batch](../../src/saves/tst/identify_batch.c) exercises the old boundary.

**Still present.** [Launch help](../../src/_/args/help.c) and the [test registry](../../src/_/tst/_.c)
have explicit capacities. Check their limits before extending them. A fixed mathematical shape or validated
wire-format limit is a different constraint.

## Unnecessary main-thread systems

Running an ordinary reader on the main thread to force ordering can split a worker group twice and idle
other cores. In `075147388`, [biome linking](../../src/biomes/sys/_.c) became threaded and an
[observer](../../src/weathers/sys/_.c) starts the sky tween at the merge. Keep calculation on workers
and identify the actual writer, reader and [synchronization point](../patterns/systems.md).

**Still present by design.** Entity creation, context-bound GPU calls and some shared resources use
main-thread groups. [Chunk culling](../../src/streaming/sys/_.c) joins an existing group after camera
writes because its second query hides the dependency (`633766d01`). Verify ordering with `pipeline_syncs`
and exercise the real scene before changing it.

## Byte states (`zoxc_state`)

An increment system advances `trigger → active → end → none` one step per frame, even scanning settled
rows. For a one-shot change, use a fresh event edge. For ongoing work, use a queryable work tag and
remove it on completion. `8dd1c8e48` made `Dirty` a non-fragmenting event. `Refresh` schedules `Update`
for systems that need a later pass. Repeated refreshes can keep `Update` present, so observing its addition
can miss changes. See [core update logic](../../src/_/sys/update.c).

**Still present.** Player transitions depend on the end step, game state uses a multi-frame guard and
streaming checks pending work. Preserve these timing contracts. `zoxc_state_remove` removes the byte at
the end, trading idle scans for table moves. [Rendering](../../src/rendering/com/_.c) uses it for
`RenderDepthDirty`. The more frequent `RenderDistanceDirty` measured worse with removal, and is gone since 2026-12-22 (the
set of `RenderDistance` is the event).
See [states](states.md) and [experiments](experiments.md).

## Game catalogues in engine code

Hard-coded block designs in Models made every game inherit one game's palette and shape choices.
`0229f887f` moved Zoxel's designs into [game blocks](../../gam/zoxel/blocks/_.c). Keep general graph
operations in the engine and build [realm data](../patterns/realms.md) in the game.

**Remaining boundary.** [Engine graph helpers](../../src/models/ins/block_graphs.c) still define shared
kinds. Check how other games use a kind before moving it. [Adding a block](../patterns/blocks.md) follows
one design through generation and testing.


## Hand-maintained module ordering

A dependency manifest and manual include order could make a misplaced call build while hiding an ownership
cycle. The old manifest is gone. Infer dependencies from sources and verify the owner with an isolated build.
For example, repair a load-time dependency by moving the loader to the asset owner. See [module isolation](../patterns/modules.md)
and [the old manifest failure](../howto/mistakes.md#do-not-edit-the-temporary-module-manifest-to-hide-an-ownership-error-2026-12-06).

## Shared dispatch bytes and process arrays

A shared generation byte made each system walk rows assigned to other work. A fixed `values[4]` beside a
graph silently dropped further values. Use `generate_begin(world, e, zox_id(GenerateTilemap))` to publish
specific work and shared readiness. Store graph values on the run via `node_variable_write`.
Some existing state machines still use byte steps where callers depend on their timing.
See [generation helpers](../../src/_/fun/generate.c) and [process variables](../patterns/nodes.md).
