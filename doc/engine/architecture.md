# Architecture

## Patterns we stick to

Trace a feature from [module registration](../patterns/modules.md) to its data, the event or system
that changes it, and the test that observes the result. [Patterns](../patterns/_.md) gives short examples.
[Deprecated patterns](depreciated.md) explains differences in older modules.

### Reactions are observers on event tags

- Observe a state transition such as `InTown` or a distinct event such as `TownLeft`. Choose a regular
  tag when a system must filter on it. For an observer-only notification, use `zoxd_nf_tag` and let its
  owner clear it. [Registration macros](../../src/_/flecs/mcr/component_registration.c) define
  `zoxd_tag_event` as a regular tag.
- **The core `Dirty` is the most common one** (`src/_/com`, non fragmenting, `dirty_cleanup_event` removes it): use
  it for "this entity changed" when no more specific tag says what changed:
  `zox_on_add(fn, [in] players.PlayerState, [none] players.Player, [none] core.Dirty)`.
- **Keep event state even when nothing reads it yet** (`Dirty`, `Begin`, `End`, `Initialize` on a changed entity):
  it makes update state consistent within a phase, so a module reacts by observer without depending on which phase
  the change happened in or planning around phase order. Don't remove it to save time
  ([mistakes](../howto/mistakes.md), event state removed for speed).
- **No listener lists** (the old `*Event` components a module added function pointers to, i.e. `GameStateEvent`,
  `PlayerStateEvent`), **no global function pointer hooks**, **no system that scans for a change** ("is it dirty
  this frame?"). A system that only reacts is an observer.
- **Register observers in the module's `eve/_.c`** (its `zox_events_*` function), next to the reactions they call.
- **A change made inside an observer can't add the same event tag again**: the entity still has it, so nothing fires.
  Set a target instead, a component that's only there while a change waits (`PlayerStateTarget`), and let the
  owner's system apply it next frame and **remove it once used**. Don't keep it with a "none" value to manage.
- **No new global variables: state is in ECS** (2026-12-23), a component, link or child of what owns it, so two realms can
  differ and it's saved and deleted with its owner. No file level caches. Const tables and a module's settings (`set/`) are
  fine; what a function works with is a local struct it passes on.
- **Default to worker systems.** Use the main thread for creation, graphics context access or another
  demonstrated constraint. A queued delete alone does not require it. Verify cross-worker reads with
  [the phase and merge guide](../patterns/systems.md).

### Links, not entity fields

- **Point one entity at another with a link**: `zox_link`, declared with `zoxd_nf_link` (one target, linking again
  replaces it) or `zoxd_nf_links` (many). Not a raw `entity` in a component or a `Target` you manage by hand.
  Links clean up better: they're flecs's own relationships, so a deleted target unlinks itself, nothing points at a
  dead entity, and any extra cleanup goes in `zox_on_unlink`. See [Links](links.md).
- **Links have no order.** When order matters (a list's rows), use ordered children (`ChildIndex`), and links for
  what each one points at (a virtual list's slots: `RowTargetLink` to the entity a slot shows, `ListStartLink` to
  the first shown row).

### Types are tags

- **A kind of thing is a tag, not a string or a byte to compare.** Flecs stores types as ids: a tag is matched by
  queries and found among children (`zox_get_children_by_id`) with no lookups of our own. A node's pin is its child
  tagged with its role (`PinShape`, `PinColor`, a module adds its own: `PinTexture`), found by `find_node_pin`; its
  `ZoxName` is only a label for the editor.
- **Work tags select pending jobs.** Give each generator a queryable tag so it visits only its own rows.
  A shared dispatch byte made each generator inspect every row and once allowed a write through an inherited
  prefab field. [Generation helpers](../../src/_/fun/generate.c) pair the specific work tag with
  `Generating` for consumers waiting on any generator. For example, `generate_begin(world, e, zox_id(GenerateTilemap))`
  sets both. Call `generate_end` with the same tag when finished.
- **Use ECS relationships for entity lookups**: a tag or a link already is the index.

### Data lives in entities

- **Rely on flecs: keep data in entities and walk them** (queries, children, links). Don't copy rows into an array
  or malloc per refresh. A list of thousands of entities spawns only the rows that show and walks the tree to fill
  them, it doesn't mirror the tree.
- **Derive what you can** (a count from a walk, a search from its bar's text field) instead of storing a copy that
  can go stale.
- **Don't duplicate a parent's authoritative data on its children.** Read it through the parent or link during the pass.
  Copies such as a chunk's distance repeated on every mesh need synchronization and inevitably go stale during spawn,
  deletion and deferred merges. A temporary ordered view for one pass is fine; another stored source of truth is not.
- **Few components, one value each**, generic ones reused (onboarding, House Rules).

### Prefer simple, reversible changes

- **Start with the smallest correct change**: a direct calculation, an existing helper or one component before a new
  cache, queue, state machine or pipeline phase. More machinery needs a demonstrated problem it alone solves.
- **Keep state in ECS with a clear owner and lifetime.** Derive temporary values during a pass rather than adding
  shadow state outside entities. A local loop variable is fine; a new cache is a design decision, not a free optimization.
- **Measure one hypothesis at a time.** Use a control and repeat runs, especially for differences below 0.1ms. Check
  worst frames, idle time and loading as well as averages. Performance claims must not rely on reduced detail.
- **Revert neutral, regressed or unproven experiments.** Correct output alone does not justify extra bandwidth,
  persistent memory, structural churn or a more difficult lifecycle. Record useful measurements in
  [experiments.md](experiments.md), then restore the simpler code.
- **Delete superseded implementations instead of commenting them out.** Version control preserves the old code;
  documentation preserves conclusions that still matter. Live files should show the current design, not its abandoned alternatives.

### Deferred changes become visible at a merge

In deferred code, creation, structural changes and deletion queue commands until a merge. That can
happen later in the same frame. Direct output writes change their fields in place. See
[instances](../patterns/instances.md) and [worker ordering](thread_safety.md).

- **A just-spawned entity's queued values are unavailable.** `zox_getv` dereferences the component pointer. Pass the values you already
  have (`scrollview_fit_list_size(world, list, size, ...)`), or react in an observer once it's there.
- **Put the event tag on the entity set up last**: the queued changes land entity by entity, so a window's `Dirty`
  fires before its list has its components, the list's after (the hierarchy, the files window, the search bar).
- **A just deleted entity still looks alive in the same code**: hide an element and reuse it (the search bar) rather
  than delete and relayout around it at once.

### Code goes where it belongs

- **A feature lives in the module that owns that kind of thing, with its tests there**: docking in `src/ui/docks`, the search bar
  in `src/ui/windows`, masks in `src/ui/masks`, the dropdown and virtual list in `src/ui/widgets`; the editor only
  uses them. Don't add code to whichever module happens to need it first.
- **Load order is the module order** (`src/modules.h`, worked out from what each module uses): don't reach into another module's includes to
  get at something early. Move the code to the module that owns it.
- **`zox_` wrappers, not `ecs_*`**, core (`src/_`) included: raw `ecs_*` calls only inside the wrappers themselves
  (src/_/flecs/mcr, dat). Add a wrapper there when one is missing (i.e. `zox_is_scene_root`, src/_/flecs/mcr/children.c;
  `zox_phase_depend`, src/_/flecs/dat/pipelines.c).
- **Functions before macros**: a function (`static inline` in a header-like file) is type checked, shows in stack
  traces and profilers, and inlines the same. A macro only for what a function can't do: declare something in the
  caller's scope (`zox_sys_on_begin`'s span guard), paste a name (`zox_set_enabled(T, ...)`: `ecs_id(T)`), or compile
  away in a build (spans without tests). Keep the macro thin, its work in functions it calls.

### Decoupling modules

A module publishes the data needed by its consumers. A [central controller](depreciated.md#centralized-controllers) would couple their startup order and dependencies.

- **Tags answer what a system should process.** A module's systems query its own asset and state tags; no central caller is
  needed to start that work.
- **Links connect related entities.** A file can link to its module-owned file type; the relationship needs no function pointer.
- **Observers react to changes.** `Loaded`, `Dirty` or a more specific event triggers the owning module's response.
- **Phases order shared work.** GPU creation and uploads use the existing GPU/upload phase, not a central list of module calls.
- **Each module owns its setup and cleanup.** Another module may supply data or an event, but does not execute that setup for it.

[Saves](../../src/saves/ins/files.c) discovers a file. The [Sounds importer](../../src/sounds/sys/_.c)
selects sound jobs and the [registration observer](../../src/sounds/_.c) handles `Loaded`.

### Component names carry their module

`zox_module(sounds)` puts that module's components in its Flecs namespace. Use the qualified name wherever a system or observer declares its fields, especially from another module:

```c
zox_on_add(sound_debug_event,
    [in] sounds.SoundData,
    [none] sounds.Sound,
    [none] core.Dirty,
);
```

Do not use a bare cross-module `Sound`, add a duplicate global component, or write a manual `extern` to make an unresolved reference compile. The isolation scanner and Flecs registration both need an unambiguous owner. If `sounds.Sound` is unresolved, fix the owning declaration or dependency closure; the error is not a reason to bypass the module boundary.

## Events vs Systems

| Requirement | Mechanism | Example |
|---|---|---|
| React once when something changes | [Observer](../patterns/events.md) | Show a tooltip on selection |
| Keep updating while a condition holds | [Worker system](../patterns/systems.md) | Animate the selected element |
| Start expensive work on a change | Observer queues a work tag, a system consumes it | Generate a mesh |
| Run once after dependent data arrives | [Readiness event or pending target](states.md) | Apply a requested state after setup |

## Events on tags

An add event (`zox_on_add`) only fires when the tag **wasn't already there**.

- A tag that lingers, or can be added again before it's removed, misses events. `Update` is one: a
  process dirtied again keeps its `Update`, so quest nodes hooked on it never ran.
- A system that removes the tag it works on loses a change made in that same merge: the add found the tag there, then the
  removal ran. Drop the tag first and read after: `zoxc_dirty(T)` and its systems (`TDirty` goes, `TUpdate` lasts the next
  frame) do it, as the sky's colours (2026-12-24).
- Hook events on a tag added once per transition, i.e. `Begin` when a process moves to a node
  (see [nodes.md](../modules/nodes.md)), or a state component going `zox_dirty_trigger` → `zox_dirty_active`.
- When an event doesn't seem to fire, log at the top of the callback first: was it called at all?

## Which kind of event (measured)

`flecs_event_costs` and `flecs_event_scaling` compare event forms. A non-fragmenting notification
avoids two table moves and the cost of copying all the entity's other components. See the
[measurements](states.md#what-they-cost) for the tested counts and component sizes.

Emit gameplay events where the transition happens. Walking out of a town emits `TownLeft`. Deleting
a character can also remove `InTown`, but teardown should not play departure music. Use removal
observers for [resource cleanup](../patterns/hierarchy.md).

An observer at the merge can run earlier than a system waiting for `Update`. Check that prerequisites
such as icon sizes are ready before laying out a grid. Test dependent flows when timing changes.
Some [multi-step transitions](depreciated.md) deliberately have a guard lasting several frames.

## Allocated Components

Most components are plain values. A few hold memory, and free it when they're removed:

- **Arrays** (`zoxc_arrayd`, `zoxc_text` i.e. `TextData`, `zoxc_entities`): a length and a pointer
- **Node trees** (`VoxelNode`): voxel octrees, see the `octree_*` tests
- **Hashmaps**: lookups by id or name, i.e. files by name

See [collections and ownership](../patterns/collections.md) for storage, iteration and release.
