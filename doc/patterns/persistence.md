# Persistence and serialization

First identify the format. [Options](settings.md) use the app's configuration file. Terrain edits have
[chunk files and block remapping](../modules/saves.md#chunk-files). A character and its owned gameplay
state use a journal. The steps below apply to gameplay trees.

## Opt in to the tree

1. Decide which facts must survive a restart. A beacon's customized range could persist. Whether the
   character is currently in range can be recomputed. After defining the float, opt in with
   `zox_add(zox_id(GlowRange), Saved)`. This marks the **definition**, affecting eligible instances.
2. For a persistent relationship, mark its definition with both `Saved` and `SavedLink` as
   [Slots does for DataLink](../../src/slots/com/_.c). The journal needs a resolvable identity or
   definition path for the target. A runtime entity handle is local to its world.
3. Parent the instance first. Call `save_identify_child(world, child, parent)` as in
   [user skills](../../src/skills/ins/user.c). An identified or pending parent qualifies its child
   for `SaveIdentify`. The [writable pass](../../src/saves/sys/identify.c) assigns IDs and retries failures.
   Every member on the path to the nearest `Saver` needs identity. A nested saver starts a new file.
4. Name definitions by stable role under their owner using `zox_set_persistent_name`. Display text and
   runtime creation order can change. Follow [persistent child slots](prefabs.md#persistent-child-slots)
   for generated children so replay matches the existing child instead of duplicating it.

[Eligibility](../../src/saves/fun/eligibility.c) also checks `SaveLod`. Omitting a value below its detail
threshold differs from explicitly removing it. Use the [journal pipeline](../../src/saves/sys/journal.c)
for changes, including moves and removals. A successful flush clears `SaveDirty`. Failed writes keep
pending changes for retry. Exercise [unload and replay](../../src/saves/tst/unload.c) before releasing
a tree that may still have unsaved work.

## Check the boundary

For an eligible fixed-size value, [save_component and load_component](../../src/saves/fun/component.c)
operate on a caller-owned buffer. This example exercises a single value between two live entities in a test.

```c
byte buffer[sizeof(GlowRange)];
const size_t written = save_component(world, source, zox_id(GlowRange), buffer, sizeof(buffer));
zox_tst_check(written == sizeof(buffer) &&
    load_component(world, destination, zox_id(GlowRange), buffer, written) &&
    zox_getv(destination, GlowRange) == zox_getv(source, GlowRange),
    "range failed to round-trip [%zu bytes]", written);
```

The helper uses native representation and requires the exact length on load. Journal framing, typed fields,
links and prefab reconciliation belong to the [tree format](../modules/saves.md#transaction-framing).
When changing a key or type, exercise old records. A later known field must survive an unknown field.
A truncated record must fail without leaving a partial tree. Reload twice and verify IDs, links and child counts.

See [schema fixtures](../../src/saves/tst/schema.c), [old names](../../src/saves/tst/former_name.c)
and [player save integration](../../src/controllers/tst/player_game_saves.c).

```sh
bash bsh/tst.sh save_tree_schema --module saves
bash bsh/tst.sh save_identify_batch --module saves
```
