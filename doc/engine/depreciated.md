# Deprecated Patterns

Legacy forms kept here so the main guides describe only current practice. Existing code may still contain these while their
refactors are completed; do not add new uses.

## Module lifecycle and listener patterns

- **`InitializeEvent` listener arrays are deprecated.** Do not add function pointers to an app or prefab with
  `add_to_InitializeEvent`. React with Flecs observers on the relevant lifecycle or event tag instead.
- **Function-hook lifecycle lists are scheduled for removal.** Do not add new `add_hook_*` registrations for app boot,
  file loading, prefab spawning, or GPU disposal/restoration. Use the ECS pipeline, observers, or a direct call from the
  owning module's flow. This includes `on_boot`, `files_load`, `spawn_prefabs`, and `gpu_dispose` / `gpu_restore`.
- **Legacy destruction callbacks are being replaced by observers.** New cleanup belongs in `OnRemove` observers rather
  than another destructor or callback list. Cleanup should react to removal without callers knowing its internals.

## Byte states (`zoxc_state`)

A byte: `zox_dirty_trigger` (1) → `active` (2) → `end` (3) → `none` (0), one step a frame by its increment system
(src/_/flecs/comm/state.c). Existing machines retain this form where their steps are used:

- something waits on `end` (the player state machine moves on at its third frame),
- writers check "nonzero" to wait out a change in flight (the game state's 3 frame guard),
- or code reads it as "still pending" (streaming).

`zoxc_state_remove(T)` removes the byte at `end` instead of resetting it to zero, so its increment and reader queries
skip settled entities. Use it only when the idle-query saving outweighs the table moves from adding and removing the
component. `RenderDepthDirty` uses it; the much more frequent `RenderDistanceDirty` measured worse with it
([experiments](experiments.md)).

Use the event, observer and readiness forms in [States and Change Events](states.md) for new code rather than adding
an ordinary byte state.

## More

This is bad dependency loops here
- remove controllers/tst/depreciated.c

Remove these when module work is done:
- remove module_dependencies.txt
